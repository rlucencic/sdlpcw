/*
 * Amstrad PCW 8256, 8512, 9256 and 9512 with SDL 3.
 *
 * The Pi's side (window, sound, keyboard, setup screen, web page, console,
 * settings, the data folder) is the shared runtime in ../sdlemu, the PCW
 * esp32pcw's (../esp32pcw/components/pcw); this file plugs one into the
 * other, as esp32pcw's main/main.c does on the boards (and mostly is that
 * file): memory, settings, keyboard map, disks, status, console. No ROMs:
 * the PCW boots from the disk in A:. Gamepads give the cursor keys (the
 * keyboard map's joystick byte too), Space, Return and EXIT (the
 * runtime's keys for a machine without joysticks).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include "emu/log.h"
#include "emu/thread.h"
#include "emu/emu.h"
#include "pcw.h"
#include "settings.h"

static const char *TAG = "main";

static const char *const model_names[] = { "8256", "8512", "9256", "9512", "9512+", "PCW10", "" };
static const char *const model_full[] = { "Amstrad PCW8256", "Amstrad PCW8512", "Amstrad PCW9256",
                                          "Amstrad PCW9512", "Amstrad PCW9512+", "Amstrad PCW10" };

static pcw_config_t s_cfg;

/* Both the SDL and console threads post deltas. Only the emulation
 * thread touches the AMX counters (the guest drains them on reads). */
static emu_mutex_t mouse_lock = EMU_MUTEX_INIT;
static int mouse_dx, mouse_dy;
static uint8_t mouse_buttons;

static void mouse_input(int dx, int dy, uint8_t buttons)
{
    emu_mutex_lock(&mouse_lock);
    mouse_dx += dx;
    mouse_dy += dy;
    mouse_buttons = buttons;
    emu_mutex_unlock(&mouse_lock);
}

static void key_frame_tick(void);

static void run_frame(void)
{
    key_frame_tick();
    emu_mutex_lock(&mouse_lock);
    pcw_mouse(mouse_dx, mouse_dy, mouse_buttons);
    mouse_dx = mouse_dy = 0;
    emu_mutex_unlock(&mouse_lock);
    pcw_run_frame();
}

/* ---- Memory: the largest model's RAM at the start (changing the model
 * needs no restart)
 */
static void reserve_memory(void)
{
    settings_load();
    s_cfg.ram = malloc(PCW_RAM_MAX);
}

static void storage(bool sd_card)
{
    emu_set_drive_info(sd_card ? "Disks in the data folder's pcw/" : "No data folder: no disks");
}

static FILE *s_printer_file;
static char s_printer_path[256];
static uint32_t s_printed;

static void printer_out(void *ctx, uint8_t byte)
{
    (void)ctx;
    if (!s_printer_file && s_printer_path[0]) {
        s_printer_file = fopen(s_printer_path, "ab");
    }
    if (s_printer_file) {
        fputc(byte, s_printer_file);
        fflush(s_printer_file);
        s_printed++;
    }
}

static bool start(void)
{
    if (s_cfg.ram == NULL) {
        emu_set_message("Not enough memory: see the log.");
        return false;
    }
    emu_mutex_lock(&mouse_lock);
    mouse_dx = mouse_dy = mouse_buttons = 0;
    emu_mutex_unlock(&mouse_lock);
    s_cfg.model = settings.model;
    s_cfg.ram_size = settings_ram_kb() * 1024;
    s_cfg.wide_a = settings.wide_a;
    if (!pcw_init(&s_cfg)) {
        emu_set_message("The PCW could not be set up: see the log.");
        return false;
    }
    if (s_printer_file) {
        fclose(s_printer_file);
        s_printer_file = NULL;
    }
    s_printer_path[0] = 0;
    const char *prn = getenv("PCW_PRINTER");
    if (prn && prn[0]) {
        snprintf(s_printer_path, sizeof(s_printer_path), "%s", prn);
    } else if (disks_ready()) {
        snprintf(s_printer_path, sizeof(s_printer_path), "%s/PRINTER.TXT", disks_folder());
    }
    pcw_set_printer(s_printer_path[0] ? printer_out : NULL, NULL);
    EMU_LOGI(TAG, "%s, %u KB", model_full[settings.model], settings_ram_kb());
    return true;
}

/* 720 x 256, its lines doubled: 720 x 512 one to one, black around it
 * (the PCW's pixels are twice as high as wide)
 */
static void screen_mode(emu_screen_t *mode)
{
    mode->width = PCW_SCREEN_WIDTH;
    mode->height = PCW_SCREEN_HEIGHT;
    mode->hz = PCW_SCREEN_HZ;
    mode->view_w = PCW_SCREEN_WIDTH;
    mode->view_h = PCW_SCREEN_HEIGHT * 2;
}

/* ---- Keyboard ----
 *
 * By position (a UK/US keyboard onto the PCW's), and where a PC has no such
 * key, as JOYCE has it: Esc EXIT, ` STOP, Ctrl ALT (CP/M's control key),
 * Alt and the Windows keys EXTRA, Caps Lock ENTER (LocoScript's menus take
 * ENTER, not RETURN, and keyboards without a keypad have no other), Scroll
 * Lock SHIFT LOCK; F1, F3, F5, F7
 * f1, f3, f5, f7 and F2, F4, F6, F8 the same keys shifted; Insert CUT,
 * Home COPY, Page Up PASTE, Delete DEL->, End CAN, F9 or Print Screen PTR,
 * F10 or Pause STOP, F11 [+], F12 [-]; the cursor keys; the numeric
 * keypad onto the PCW's cursor block where JOYCE puts it.
 */
enum {
    MOD_PASS = 0,       /* leave physical Shift as held */
    MOD_PLAIN,          /* force PCW SHIFT up */
    MOD_SHIFT,          /* force PCW SHIFT down */
};

typedef struct {
    uint8_t key, mod;   /* key: PCW key | 0x80 (0 = none) */
} pcw_kmap_t;

#define K(n)        ((n) | 0x80)
#define PASS(n)     { K(n), MOD_PASS }
#define PLAIN(n)    { K(n), MOD_PLAIN }
#define SHIFTED(n)  { K(n), MOD_SHIFT }

static const pcw_kmap_t usage_to_pcw[0x68] = {
    [0x04] = PASS(69), [0x05] = PASS(54), [0x06] = PASS(62), [0x07] = PASS(61),     /* a b c d */
    [0x08] = PASS(58), [0x09] = PASS(53), [0x0A] = PASS(52), [0x0B] = PASS(44),     /* e f g h */
    [0x0C] = PASS(35), [0x0D] = PASS(45), [0x0E] = PASS(37), [0x0F] = PASS(36),     /* i j k l */
    [0x10] = PASS(38), [0x11] = PASS(46), [0x12] = PASS(34), [0x13] = PASS(27),     /* m n o p */
    [0x14] = PASS(67), [0x15] = PASS(50), [0x16] = PASS(60), [0x17] = PASS(51),     /* q r s t */
    [0x18] = PASS(42), [0x19] = PASS(55), [0x1A] = PASS(59), [0x1B] = PASS(63),     /* u v w x */
    [0x1C] = PASS(43), [0x1D] = PASS(71),                                           /* y z */
    [0x1E] = PASS(64), [0x1F] = PASS(65), [0x20] = PASS(57), [0x21] = PASS(56),     /* 1 2 3 4 */
    [0x22] = PASS(49), [0x23] = PASS(48), [0x24] = PASS(41), [0x25] = PASS(40),     /* 5 6 7 8 */
    [0x26] = PASS(33), [0x27] = PASS(32),                                           /* 9 0 */
    [0x28] = PASS(PCW_KEY_RETURN),
    [0x29] = PASS(PCW_KEY_EXIT),        /* Esc */
    [0x2A] = PASS(PCW_KEY_DEL_LEFT),    /* Backspace */
    [0x2B] = PASS(PCW_KEY_TAB),
    [0x2C] = PASS(PCW_KEY_SPACE),
    [0x2D] = PASS(25),                  /* - _ */
    [0x2E] = PASS(24),                  /* = + */
    [0x2F] = PASS(26),                  /* [ { */
    [0x30] = PASS(17),                  /* ] } */
    [0x31] = PASS(22),                  /* \ -> 1/2 @ */
    [0x32] = PASS(19),                  /* non-US # -> # > */
    [0x33] = PASS(29),                  /* ; : */
    [0x34] = SHIFTED(48),               /* ' -> Shift+6 (') */
    [0x35] = PASS(PCW_KEY_STOP),        /* ` */
    [0x36] = PASS(39),                  /* , */
    [0x37] = PASS(31),                  /* . */
    [0x38] = PASS(30),                  /* / ? */
    [0x39] = PASS(PCW_KEY_ENTER),       /* Caps Lock */
    [0x42] = PASS(PCW_KEY_PTR),         /* F9 */
    [0x43] = PASS(PCW_KEY_STOP),        /* F10 */
    [0x44] = PASS(PCW_KEY_PLUS),        /* F11 */
    [0x45] = PASS(PCW_KEY_MINUS),       /* F12 */
    [0x46] = PASS(PCW_KEY_PTR),         /* Print Screen */
    [0x47] = PASS(PCW_KEY_SHIFT_LOCK),  /* Scroll Lock */
    [0x48] = PASS(PCW_KEY_STOP),        /* Pause */
    [0x49] = PASS(PCW_KEY_CUT),         /* Insert */
    [0x4A] = PASS(PCW_KEY_COPY),        /* Home */
    [0x4B] = PASS(PCW_KEY_PASTE),       /* Page Up */
    [0x4C] = PASS(PCW_KEY_DEL_RIGHT),   /* Delete */
    [0x4D] = PASS(PCW_KEY_CAN),         /* End */
    [0x4E] = PASS(12),                  /* Page Down */
    [0x4F] = PASS(PCW_KEY_RIGHT),
    [0x50] = PASS(PCW_KEY_LEFT),
    [0x51] = PASS(PCW_KEY_DOWN),
    [0x52] = PASS(PCW_KEY_UP),
    [0x54] = PASS(30),                  /* keypad / */
    [0x55] = PASS(PCW_KEY_PTR),         /* keypad * */
    [0x56] = PASS(PCW_KEY_MINUS),       /* keypad - */
    [0x57] = PASS(PCW_KEY_PLUS),        /* keypad + */
    [0x58] = PASS(PCW_KEY_ENTER),       /* keypad Enter */
    [0x59] = PASS(15), [0x5A] = PASS(7), [0x5B] = PASS(6),          /* keypad 1 2 3 */
    [0x5C] = PASS(13), [0x5D] = PASS(14), [0x5E] = PASS(5),         /* keypad 4 5 6 */
    [0x5F] = PASS(20), [0x60] = PASS(12), [0x61] = PASS(4),         /* keypad 7 8 9 */
    [0x62] = PASS(PCW_KEY_KP0),         /* keypad 0 */
    [0x63] = PASS(PCW_KEY_DOWN),        /* keypad . */
    [0x64] = PASS(22),                  /* non-US \ (left of Z) -> 1/2 @ */
};

static const pcw_kmap_t shifted_to_pcw[0x39] = {
    [0x1F] = SHIFTED(22),               /* @ (Shift+2) */
    [0x20] = PLAIN(19),                 /* # (Shift+3) */
    [0x34] = SHIFTED(65),               /* " (Shift+') -> Shift+2 */
    [0x36] = SHIFTED(28),               /* < (Shift+,) */
    [0x37] = SHIFTED(19),               /* > (Shift+.) */
};

/* Modifiers $E0-$E7: LCtrl LShift LAlt LGUI RCtrl RShift RAlt RGUI */
static const uint8_t modifier_to_pcw[8] = {
    PCW_KEY_ALT, PCW_KEY_SHIFT, PCW_KEY_EXTRA, PCW_KEY_EXTRA,
    PCW_KEY_ALT, PCW_KEY_SHIFT, PCW_KEY_EXTRA, PCW_KEY_EXTRA,
};

static uint8_t s_modifiers;
static int s_force_shift, s_suppress_shift;
static bool s_cur_shift;
static uint8_t s_key_count[PCW_KEYS];
static pcw_kmap_t s_held[256];
static emu_mutex_t s_key_lock = EMU_MUTEX_INIT;
static struct {
    bool active;
    bool pressed_sent;
    bool released;
    uint8_t usage;
    uint8_t key;
    int wait;
    int hold;
} s_defer;

static void pcw_key_ref(uint8_t key, bool down)
{
    if (key >= PCW_KEYS) {
        return;
    }
    bool was = s_key_count[key] > 0;
    s_key_count[key] = down ? s_key_count[key] + 1 : s_key_count[key] ? s_key_count[key] - 1 : 0;
    bool now = s_key_count[key] > 0;
    if (was != now) {
        pcw_key(key, now);
    }
}

static void sync_shift(void)
{
    bool shift = (s_force_shift > 0) || ((s_modifiers & 0x22) && s_suppress_shift == 0);
    if (shift != s_cur_shift) {
        s_cur_shift = shift;
        pcw_key_ref(PCW_KEY_SHIFT, shift);
    }
}

static void key_frame_tick(void)
{
    emu_mutex_lock(&s_key_lock);
    if (s_defer.active) {
        if (!s_defer.pressed_sent) {
            if (--s_defer.wait <= 0) {
                pcw_key_ref(s_defer.key, true);
                s_defer.pressed_sent = true;
            }
        } else {
            if (s_defer.hold > 0) {
                s_defer.hold--;
            }
            if (s_defer.released && s_defer.hold <= 0) {
                pcw_key_ref(s_defer.key, false);
                s_suppress_shift--;
                sync_shift();
                s_defer.active = false;
            }
        }
    }
    emu_mutex_unlock(&s_key_lock);
}

/* A key that more than one PC key presses: down while any of them is */
static void modifier(int bit, bool pressed)
{
    uint8_t key = modifier_to_pcw[bit];
    uint8_t mask = 0;
    for (int i = 0; i < 8; i++) {
        mask |= modifier_to_pcw[i] == key ? 1u << i : 0;
    }
    emu_mutex_lock(&s_key_lock);
    bool was = (s_modifiers & mask) != 0;
    s_modifiers = pressed ? s_modifiers | (1u << bit) : s_modifiers & ~(1u << bit);
    if (key == PCW_KEY_SHIFT) {
        sync_shift();
    } else {
        bool now = (s_modifiers & mask) != 0;
        if (was != now) {
            pcw_key_ref(key, now);
        }
    }
    emu_mutex_unlock(&s_key_lock);
}

static void hid_key(uint8_t usage, bool pressed)
{
    if (usage >= 0xE0 && usage <= 0xE7) {
        modifier(usage - 0xE0, pressed);
        return;
    }
    emu_mutex_lock(&s_key_lock);
    if (usage >= 0x3A && usage <= 0x41) {
        /* F1-F8: the four function keys, the even ones shifted */
        static const uint8_t fkey[4] = { PCW_KEY_F1F2, PCW_KEY_F3F4, PCW_KEY_F5F6, PCW_KEY_F7F8 };
        int n = usage - 0x3A;
        if (pressed) {
            if (!s_held[usage].key) {
                s_held[usage] = (pcw_kmap_t){ K(fkey[n >> 1]), (n & 1) ? MOD_SHIFT : MOD_PASS };
                if (n & 1) {
                    s_force_shift++;
                    sync_shift();
                }
                pcw_key_ref(fkey[n >> 1], true);
            }
        } else if (s_held[usage].key) {
            s_held[usage] = (pcw_kmap_t){ 0, 0 };
            pcw_key_ref(fkey[n >> 1], false);
            if (n & 1) {
                s_force_shift--;
                sync_shift();
            }
        }
        emu_mutex_unlock(&s_key_lock);
        return;
    }
    if (pressed) {
        if (s_held[usage].key) {
            emu_mutex_unlock(&s_key_lock);
            return;
        }
        pcw_kmap_t m = { 0, 0 };
        bool shift = (s_modifiers & 0x22) != 0;
        bool other = (s_modifiers & ~0x22) != 0;
        if (shift && !other && usage < sizeof(shifted_to_pcw) / sizeof(shifted_to_pcw[0]) &&
            shifted_to_pcw[usage].key) {
            m = shifted_to_pcw[usage];
        } else if (usage < sizeof(usage_to_pcw) / sizeof(usage_to_pcw[0]) && usage_to_pcw[usage].key) {
            m = usage_to_pcw[usage];
        }
        if (!m.key) {
            emu_mutex_unlock(&s_key_lock);
            return;
        }
        s_held[usage] = m;
        if (m.mod == MOD_SHIFT) {
            s_force_shift++;
            sync_shift();
            pcw_key_ref(m.key & 0x7F, true);
        } else if (m.mod == MOD_PLAIN) {
            bool was_shift = s_cur_shift;
            s_suppress_shift++;
            sync_shift();
            if (was_shift) {
                if (s_defer.active) {
                    if (s_defer.pressed_sent) {
                        pcw_key_ref(s_defer.key, false);
                    }
                    s_suppress_shift--;
                }
                s_defer.active = true;
                s_defer.pressed_sent = false;
                s_defer.released = false;
                s_defer.usage = usage;
                s_defer.key = m.key & 0x7F;
                s_defer.wait = 3;
                s_defer.hold = 2;
            } else {
                pcw_key_ref(m.key & 0x7F, true);
            }
        } else {
            pcw_key_ref(m.key & 0x7F, true);
        }
    } else {
        pcw_kmap_t m = s_held[usage];
        if (!m.key) {
            emu_mutex_unlock(&s_key_lock);
            return;
        }
        s_held[usage] = (pcw_kmap_t){ 0, 0 };
        if (s_defer.active && s_defer.usage == usage) {
            s_defer.released = true;
        } else {
            pcw_key_ref(m.key & 0x7F, false);
            if (m.mod == MOD_SHIFT) {
                s_force_shift--;
                sync_shift();
            } else if (m.mod == MOD_PLAIN) {
                s_suppress_shift--;
                sync_shift();
            }
        }
    }
    emu_mutex_unlock(&s_key_lock);
}

/* ---- Setup screen choices ---- */

static int model_get(void)
{
    return settings.model;
}

static void model_set(int i)
{
    if (i >= 0 && i < PCW_MODEL_COUNT) {
        settings.model = i;
        settings_save();
    }
}

static const char *const drive_a_names[] = { "Standard", "80-track (Gotek)", "" };

static int wide_a_get(void)
{
    return settings.wide_a ? 1 : 0;
}

static void wide_a_set(int i)
{
    settings.wide_a = i != 0;
    settings_save();
}

static const emu_choice_t choices[] = {
    { "Model", model_names, model_get, model_set, false },
    { "Drive A", drive_a_names, wide_a_get, wide_a_set, false },
};

/* ---- Disks ---- */

static const char *const extensions[] = { ".dsk", NULL };
static const char *const drive_names[] = { "A:", "B:" };
static const disks_size_t sizes[] = {
    { 184320, "180 KB (CF2)" },
    { 737280, "720 KB (CF2DD, 3.5\")" },
};

static bool has_ext(const char *name, const char *ext)
{
    size_t n = strlen(name), e = strlen(ext);
    return n > e && strcasecmp(name + n - e, ext) == 0;
}

static bool accepts(int drive, const char *name)
{
    return has_ext(name, ".dsk");
}

static bool insert(int drive, const char *path)
{
    return accepts(drive, path) && pcw_disk_insert(drive, path);
}

static const disks_config_t disks = {
    .folder = "pcw",
    .extensions = extensions,
    .description = "Disks (.DSK, extended .DSK)",
    .title = "Disks",
    .button = "Disks",
    .nvs_namespace = "pcwdisks",
    .drives = PCW_DRIVES,
    .drive_names = drive_names,
    .new_prefix = "BLANK",
    .new_extension = ".dsk",
    .sizes = sizes,
    .size_count = sizeof(sizes) / sizeof(sizes[0]),
    .max_upload = 2 * 1024 * 1024,
    .insert = insert,
    .eject = pcw_disk_eject,
    .path = pcw_disk_path,
    .write_protected = pcw_disk_write_protected,
    .create = pcw_disk_create,
    .accepts = accepts,
};

/* Disk writes go back to their files from here (the stats thread), between
 * frames, once nothing has been written for a second; and at the end
 */
static void flush(void *arg)
{
    pcw_disk_flush();
}

static void shutdown(void)
{
    pcw_disk_flush();
    if (s_printer_file) {
        fclose(s_printer_file);
        s_printer_file = NULL;
    }
}

static void every_second(void)
{
    static int dirty_for;
    if (pcw_disk_dirty()) {
        if (++dirty_for >= 2) {
            emu_paused(flush, NULL);
            dirty_for = 0;
        }
    } else {
        dirty_for = 0;
    }
}

/* ---- Status: the web page's machine card, a short line a row ---- */

static void status(emu_json_t *j, int section)
{
    char text[256];
    if (section == EMU_STATUS_ROWS) {
        pcw_status_t s;
        pcw_get_status(&s);
        snprintf(text, sizeof(text), "%s: a Z80A at 4 MHz (IM %u, interrupts %s), %u KB RAM%s", model_full[pcw_model()],
                 s.im, s.ei ? "on" : "off", settings_ram_kb(), s.waiting ? "; waiting for a boot disk in A:" : "");
        emu_json_row(j, "System", text);

        char blocks[4][24];
        for (int i = 0; i < 4; i++) {
            if (s.page[i] & 0x80) {
                snprintf(blocks[i], sizeof(blocks[i]), "%u", s.page[i] & 0x7F);
            } else {
                snprintf(blocks[i], sizeof(blocks[i]), "%u/%u", (s.page[i] >> 4) & 7, s.page[i] & 7);
            }
        }
        snprintf(text, sizeof(text), "Blocks %s, %s, %s, %s at 0000h, 4000h, 8000h, C000h; the keyboard at 3FF0h of block 3",
                 blocks[0], blocks[1], blocks[2], blocks[3]);
        emu_json_row(j, "Memory", text);

        unsigned roller = ((s.roller >> 5) << 14) | ((s.roller & 0x1F) << 9);
        pcw_model_t m = pcw_model();
        const char *ink = m >= PCW_MODEL_9256 ? "white" : "green";
        char shown[24];
        if (!s.video_on || !(s.video & 0x40)) {
            snprintf(shown, sizeof(shown), "blank");
        } else if (s.video & 0x80) {
            snprintf(shown, sizeof(shown), "black on %s", ink);
        } else {
            snprintf(shown, sizeof(shown), "%s on black", ink);
        }
        snprintf(text, sizeof(text), "720 × 256, %s; Roller-RAM at %05Xh, first line %u%s", shown, roller,
                 s.origin, s.video_on ? "" : "; the video controller off");
        emu_json_row(j, "Screen", text);

        static const char *const fdc[] = { "", "", "the NMI", "the interrupt", "nowhere" };
        pcw_disk_status_t ds;
        pcw_disk_status(&ds);
        snprintf(text, sizeof(text), "uPD765A: .DSK, extended .DSK; its interrupt to %s%s; %lu NMIs",
                 s.fdc_mode <= 4 ? fdc[s.fdc_mode] : "?", ds.motor ? "; motor on" : "", (unsigned long)s.nmis);
        emu_json_row(j, "Disks", text);
        emu_json_row(j, "Sound", s.beep ? "The beeper: on" : "The beeper: off");
        if (s.daisy) {
            snprintf(text, sizeof(text), "Daisy wheel: ready, idle; %lu commands, %lu characters (%s, %u bytes); "
                     "its interrupts %s", (unsigned long)s.daisy_commands, (unsigned long)s.daisy_chars,
                     s_printer_path[0] ? "PRINTER.TXT" : "nowhere", (unsigned)s_printed,
                     s.daisy_ints ? "on" : "off");
        } else {
            snprintf(text, sizeof(text), "Dot matrix: ready, paper in (%s, %u bytes)",
                     s_printer_path[0] ? "PRINTER.TXT" : "nowhere", (unsigned)s_printed);
        }
        emu_json_row(j, "Printer", text);
        emu_json_row(j, "Keyboard", "By position; Esc EXIT, Caps Lock ENTER, ` STOP, Ctrl ALT, Alt EXTRA, "
                     "F1-F8 f1-f8, Ins CUT, Home COPY, PgUp PASTE, End CAN, F9 PTR, F11 [+], F12 [-]; "
                     "gamepads: the cursor keys");
        return;
    }
    pcw_disk_status_t ds;
    pcw_disk_status(&ds);
    for (int d = 0; d < PCW_DRIVES; d++) {
        const char *name = disks_name(d);
        snprintf(text, sizeof(text), "track %u", ds.track[d]);
        uint64_t free_bytes = 0, size = 0;
        pcw_disk_space(d, &free_bytes, &size);
        emu_json_drive_space(j, drive_names[d], name, pcw_disk_write_protected(d), ds.light == d, ds.reads[d],
                             ds.writes[d], name ? text : NULL, free_bytes, size);
    }
}

/* ---- Console ---- */

static void console_info(char *buf, size_t len)
{
    pcw_status_t s;
    pcw_get_status(&s);
    snprintf(buf, len, "frames %lu PC %04Xh%s", (unsigned long)s.frames, s.pc, s.waiting ? " waiting for a boot disk" : "");
}

/*   k <n>              tap PCW key number n (byte * 8 + bit of the keyboard map, e.g. 18 RETURN)
 *   K <n> <0|1>        key n down (1) or up (0)
 *   T <text>           type text (\n is RETURN)
 *   R <model>          restart as model 0 8256, 1 8512, 2 9256, 3 9512, 4 9512+, 5 PCW10
 *   M <dx> <dy> <mask>   AMX motion, buttons 1 left, 2 right, 4 middle
 */
static bool console_command(const char *line)
{
    switch (line[0]) {
    case 'k': {
        unsigned key = strtoul(line + 1, NULL, 10);
        pcw_key(key, true);
        usleep((80) * 1000);
        pcw_key(key, false);
        return true;
    }
    case 'K': {
        unsigned key = 0, down = 0;
        if (sscanf(line + 1, "%u %u", &key, &down) == 2) {
            pcw_key(key, down);
        }
        return true;
    }
    case 'T': {
        char text[200];
        const char *s = line + 1;
        while (*s == ' ') {
            s++;
        }
        size_t n = 0;
        for (; *s && n < sizeof(text) - 1; s++) {
            if (s[0] == '\\' && s[1] == 'n') {
                text[n++] = '\n';
                s++;
            } else {
                text[n++] = *s;
            }
        }
        text[n] = 0;
        pcw_type(text);
        return true;
    }
    case 'M': {
        int dx, dy, buttons;
        if (sscanf(line + 1, "%d %d %d", &dx, &dy, &buttons) != 3 ||
            dx < -32768 || dx > 32767 || dy < -32768 || dy > 32767 || buttons < 0 || buttons > 7) {
            return false;
        }
        mouse_input(dx, dy, (uint8_t)buttons);
        return true;
    }
    case 'R': {
        int model = 0;
        if (sscanf(line + 1, "%d", &model) == 1 && model >= 0 && model < PCW_MODEL_COUNT) {
            settings.model = model;
            settings_save();
            emu_restart();
        }
        return true;
    }
    default:
        return false;
    }
}

/* ---- The machine ---- */

static const emu_machine_t machine = {
    .name = "Amstrad PCW",
    .short_name = "PCW",
    .view_width = 844,                  /* 720 x 512 at 600 lines high (screen_mode() keeps 1:1) */
    .scale = EMU_SCALE_NEAREST,
    .reserve_memory = reserve_memory,
    .storage = storage,
    .start = start,
    .reset = pcw_reset,
    .run_frame = run_frame,
    .screen_mode = screen_mode,
    .screen_signature = pcw_screen_signature,
    .render_line = pcw_render_line_rgb565,
    .audio_hz = PCW_AUDIO_HZ,
    .audio_enable = pcw_audio_enable,
    .audio_render = pcw_audio_render,
    .audio_pending = pcw_audio_pending,
    .hid_key = hid_key,
    .hid_mouse = mouse_input,
    .choices = choices,
    .choice_count = sizeof(choices) / sizeof(choices[0]),
    .disks = &disks,
    .status = status,
    .console_info = console_info,
    .console_command = console_command,
    .typing = pcw_typing,
    .every_second = every_second,
    .shutdown = shutdown,
};

int main(int argc, char **argv)
{
    return emu_main(&machine, argc, argv);
}

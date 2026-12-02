# sdlpcw: the Amstrad PCW 8256 and 8512 on Linux and macOS through SDL 3

esp32pcw's PCW (`../esp32pcw/components/pcw`, platform independent) on
the sdlemu runtime (`../sdlemu`, its CLAUDE.md: the workflow, the Pi, the
lessons), the Z80 and the uPD765 esp32emu's (`z80` in T-states without
contention, as esp32pcw's sdkconfig; `upd765`, `diskspace` for CP/M's
free space). The machine's own behaviour, lessons and tests are
esp32pcw's CLAUDE.md; this project is the glue. Ported 2026-12-02.

## Layout

| Path | What |
|---|---|
| `src/main.c` | The PCW as an `emu_machine_t`: esp32pcw's `main/main.c` through `../sdlemu/tools/port_glue.py` and `port_finish.py`, then by hand: the header comment, the drive info ("the data folder's pcw/"), the memory comment, the Keyboard row's "gamepads: the cursor keys". `shutdown()` flushes the disks (`flush()`'s) |
| `src/settings.c`, `settings.h` | esp32pcw's, as they are (NVS `pcw`: `model` 0 8256, 1 8512) over the settings file (`emu/nvs.h`) |
| `CMakeLists.txt` | The core's sources globbed (`CONFIGURE_DEPENDS`); `CONFIG_Z80_TIMING_TSTATES` (esp32pcw's `sdkconfig.defaults`); cores `z80 upd765 diskspace` |

No ROM and no `rom_store.c`: the core does the PCW's boot program itself
(track 0's first sector of the disk in A: to F000h, run from F010h, if its
bytes add up to FFh); with no boot disk in A: the screen stays black and
the card says "waiting for a boot disk in A:". The runtime still makes an
empty `pcw/roms/`. No `gamepad()`: the PCW has no joystick port, so the
runtime's pads give keys (the cursor keys, which the core also writes to
the keyboard map's joystick byte, Space, Return, EXIT for Escape). Keep
`src/main.c` in step with esp32pcw's `main/main.c` (sdlemu's CLAUDE.md,
"Following the siblings").

## Build, run, check

```sh
../sdlemu/tools/pi.sh sdlpcw build
../sdlemu/tools/pi.sh sdlpcw headless cpm.dsk     # or run: the window here
../sdlemu/tools/console.sh i 'T dir\n' u @2 's /tmp/x.png'
```

Console: the runtime's (`h`) and esp32pcw's: `k <n>` taps PCW key number
n (the keyboard map's byte * 8 + bit: 18 RETURN, 47 Space, 8 EXIT; held
80 ms), `K <n> 0|1` holds one, `T <text>` types (`\n` RETURN; the core's
table, a key every few frames, after what's still being typed), `R
<model>` restarts as 0 8256, 1 8512. Setup screen: Start `t 900 554`,
Disks `t 112 554`. The web API's drives count from 1: 1 A:, 2 B:.
`/api/new?size=184320` makes a blank 180 KB CF2 disk (its format record
in sector 1; 720 KB blanks aren't made: DISCKIT on the PCW).

The smoke test (`../sdlemu/tools/smoke.py pcw`) needs no disk of the
user's: smoke.py makes `keys.dsk` (`pcw_disk()`), whose boot sector
(`PCW_BOOT`, hand-assembled, 169 bytes) sets up the Roller-RAM screen and
draws the keyboard map's 11 bytes ORed into those seen so far as a grid
(a row a byte, bit 0 leftmost, a cell filled for a key that has been
down). It types `Hello,PCW!` and holds the pad's up and A; the reference
(`tests/smoke/pcw.png`) has SHIFT, H, E, L, O, the comma, P, C, W, 1 and
RETURN lit from the text, UP and Space from the pad.

Checked (2026-12-02, esp32pcw ae5a677; a scratch data folder and
settings file):
- Built clean: the Linux PC (GCC 13.3, SDL 3.4.20) and the Pi (GCC 15.2,
  a fresh configure: 0 warnings).
- With no disk: the setup screen (Model 8256 / 8512, Sound, Disks), Start,
  a black screen at 50 frames a second, the card "waiting for a boot disk
  in A:".
- The smoke test's boot disk, on the Linux PC and the Pi: booted at once
  from the command line's image, the grid drawn (the window 844 x 600, the
  720 x 256 picture's lines doubled, the cells square), typing through `T`
  and `u`, the pad's keys through `hid_key()`'s map; the card's rows (the
  blocks, the Roller-RAM at 04000h, the FDC's interrupt nowhere, the drive
  at track 0 with 173 KB free of 175 as CP/M counts the format record). The
  smoke test passed twice running on the Pi.
- The web API on the Linux PC: `/api/new?size=184320` made `BLANK0001.dsk`
  (EDSK, the format record in sector 1, not a boot disk), `PUT
  /api/drive/2` put it in B: (its free space on the card); A:'s disk was
  remembered from the run before.
- CP/M Plus 1.4 on the Linux PC (the 8512; a copy of the user's
  collection's `CPM Plus v1.4.dsk`, J14CPM3.EMS on it, given on the
  command line: a full path, as it's taken from the current folder): the
  banner ("v 1.4, 61K TPA, 2 disc drives, 368K drive M:") ~10 s after the
  start, `DIR`; Mallard BASIC 1.29 (`print 2+2`), a line saved with `save
  "hi",a`, back with `system`, `TYPE HI.BAS` and `DIR HI.*` (the screen
  scrolling); after `q` the image rewritten as EDSK with the file in it,
  and in a new process (A: remembered) `TYPE HI.BAS` again.

The PCW's software: the user's collection (ask for it; their memory has
where). Not yet: the window by hand and a real keyboard; the beeper
heard; LocoScript; B:'s 720 KB disks; CP/M on the Pi (the smoke test's
boot disk only there).

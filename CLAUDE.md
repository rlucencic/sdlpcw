# sdlpcw: the Amstrad PCW 8256, 8512, 9256 and 9512 on Linux and macOS through SDL 3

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
| `src/settings.c`, `settings.h` | esp32pcw's, as they are (NVS `pcw`: `model` 0 8256, 1 8512, 2 9256, 3 9512) over the settings file (`emu/nvs.h`) |
| `CMakeLists.txt` | The core's sources globbed (`CONFIGURE_DEPENDS`); `CONFIG_Z80_TIMING_TSTATES` (esp32pcw's `sdkconfig.defaults`); cores `z80 upd765 diskspace` |

No ROM and no `rom_store.c`: the core does the PCW's boot program itself
(track 0's first sector of the disk in A: to F000h, run from F010h, if its
bytes add up to FFh, on the 9512 01h); with no boot disk in A: the screen stays black and
the card says "waiting for a boot disk in A:". The runtime still makes an
empty `pcw/roms/`. No `gamepad()`: the PCW has no joystick port, so the
runtime's pads give keys (the cursor keys, which the core also writes to
the keyboard map's joystick byte, Space, Return, EXIT for Escape). Keep
`src/` in step with esp32pcw's `main/` (sdlemu's CLAUDE.md, "Following the
siblings"): followed to esp32pcw `f18a940` (2026-12-02): `f9a71f8`'s
keys (Caps Lock ENTER, Scroll Lock SHIFT LOCK; `f18a940`, F4's locks at
power-on, is the core's); before, `31cf4eb`: `1a2f568`'s 9256
and 9512 (the model names, the 720 KB blank, the Screen row's white, the
Printer row; esp32emu `8893108`'s uPD765 drive lines with it); `31cf4eb`'s
picture at the Tab5's height, filtered, is the boards' (`BOARD_LCD_V_RES >
600`): the window keeps the MaTouch's branch, 720 x 512 with sharp
pixels.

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
<model>` restarts as 0 8256, 1 8512, 2 9256, 3 9512. Setup screen: Start
`t 900 554`, Disks `t 112 554`. The web API's drives count from 1: 1 A:, 2
B:. `/api/new?size=184320` makes a blank 180 KB CF2 disk, `size=737280` a
720 KB one (80 tracks, two sides; both with their format record in sector
1).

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
- With no disk: the setup screen (Model, Sound, Disks), Start,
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

- The same on the Pi (a scratch data folder and settings, the disk a
  copy): the 8512's banner, `DIR`, Mallard BASIC, a line saved and
  `TYPE`d, 50 frames a second at ~1% of a core; in a new process as an
  8256 (`--choice Model=8256`, A: remembered) "112K drive M:" and `TYPE
  HI.BAS` read the file the last one wrote.

- The 9000s on the Linux PC (esp32pcw 1a2f568, esp32emu 8893108; the
  user's Gotek collection): the 9512 with `Boot (9512).dsk` (J25CPM3, its
  boot sector adding up to 01h) to CP/M Plus on the white screen, its
  PROFILE setting up the daisy wheel (the card's Printer row: 96
  commands, its interrupts on), `DIR`; the 9256 with `CPM Plus v1.12
  (720K).dsk` (J12CPM3) the same; on both and on the 8512 (CP/M Plus 1.4)
  `pip b:=a:pip.com` onto a blank 720 KB disk from the web API in B:, `DIR
  B:` listing it. The 9512 and 9256 the same on the Pi (the build check's
  program, `/tmp/sdlemu-ci/sdlpcw/sdlpcw`), 50 frames a second at ~1% of a
  core; the smoke test with the new uPD765 lines passed twice.

- LocoScript on the 9256 (the megapack's `PCW_System_Disks/
  PCW9256_System_Disks/pcw9256_01.dsk`, a copy), on the Linux PC and the
  Pi: its Disc management screen ~25 s after the start ("Printer idle", A:
  572k free, 20 files); `c` (Create new document), a name typed over
  DOCUMENT (`k 16`, DEL->, for the letters left over), ENTER (`k 85`, the
  keypad's Enter), the LETTERS template in the editor, a line typed, EXIT
  (`k 8`), ENTER on Finish editing: SDLPCW.000 in LETTERS (570k free, 3
  writes); in a new process (A: remembered) the cursor down three times
  (`k 86`), `e`, ENTER: the document with the line typed before.

- Games (2026-12-02, the 8512, the Gotek collection's `USB/Games`): Head
  Over Heels, Knight Lore, Batman and Last Ninja 2 into play (the cursor
  keys move their characters), Bounder and Jetpack ASCII playing (the
  latter takes Space only held: `K 47 1`, ~0.5 s, `K 47 0`; a tap is
  missed), Match Day II to its First half screen, Loopz to its level
  menu, Fruity Frank to its level menu (Return, ENTER and 1 didn't choose
  one). Fairlight's disk has no `.EMS`: booted, its sector beeps four
  times and waits for Space, then reboots (the PCW's own boot sector
  finding no system file); from CP/M Plus with it in B:, `b:f` runs it.
  Batman, Match Day II and Last Ninja 2 page the CPC way (F0-F3 bit 7
  clear) without writing F4: they ran into data until esp32pcw's
  `pcw_reset()` started F4 with every slot locked (F1h, as JOYCE; the
  boot program never writes F4).
- More games (the same day): La Abadía del Crimen, The Living Daylights,
  Target Renegade, Tetris (Mirrorsoft), Xecutor and Tomahawk into play;
  The New Zealand Story, Pac-Mania, Barbarian, Steve Davis Snooker,
  Phantomas 2 and Spirits past their titles; Astro Marine Corps and
  HeroQuest at their menus (the keys tried didn't start them); Starglider
  from CP/M with its disk in A: (swapped in after CP/M starts; from B: its
  loader stalled after 30 sectors) up to its novella word protection.
  Strike Force Harrier: the Gotek image is only its game disk (no boot
  sector); the Drive archive's `Strike Force Harrier Boot.dsk` boots CP/M,
  asks for the game disk in A:, and the game starts. Tomahawk's protection
  reads sector 1 of an extra track 40 and sets TC after its last byte (EOT
  9, no sector 2 there): esp32emu's uPD765 now ends such a command
  normally, as the chip does while it looks for the next sector.

The PCW's software: the user's collection (ask for it; their memory has
where). Not yet: the window by hand and a real keyboard; the beeper
heard.

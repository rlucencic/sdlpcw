<h1 align="center">sdlpcw</h1>

<p align="center">
  <b>An Amstrad PCW 8256, 8512, 9256, 9512, 9512+ or PCW10 in SDL 3.</b><br>
  A Z80A at 4 MHz, 256 or 512 KB, the 720×256 green or white screen, 3" and 3.5" drives for
  CP/M Plus and its software, the 9512's daisy-wheel controller. No ROMs needed: like the real
  machine, it boots from disk.
</p>

<p align="center">
  <img alt="Raspberry Pi 5" src="https://img.shields.io/badge/Raspberry%20Pi-5-c51a4a">
  <img alt="Linux arm64 and amd64" src="https://img.shields.io/badge/Linux-arm64%20%7C%20amd64-333">
  <img alt="macOS arm64" src="https://img.shields.io/badge/macOS-arm64-333">
  <img alt="SDL 3" src="https://img.shields.io/badge/SDL-3-1d4ed8">
  <img alt="Z80A" src="https://img.shields.io/badge/CPU-Z80A-555">
  <img alt="MIT licence" src="https://img.shields.io/badge/licence-MIT-green">
</p>

<p align="center">
  <b>Work in progress:</b> started in December 2026. LocoScript, CP/M Plus, Mallard BASIC and
  the games tried so far run; not everything has been tested.
</p>

<p align="center">
  <img alt="CP/M Plus v1.4 on a PCW8512: the banner with 61K TPA and a 368K drive M:, DIR of the start-of-day disk, and Mallard-80 BASIC 1.29 running a FOR loop that prints squares and square roots" src="docs/images/cpm-plus.png" width="49%">
  <img alt="CP/M Plus on a PCW9512, white on black: its PROFILE setting up the daisy wheel and copying programs to drive M:, then DIR of the 720 KB boot disk" src="docs/images/cpm-9512.png" width="49%">
  <br>
  <img alt="LocoScript on a PCW9256, white on black: its Disc management screen with drives A:, B: and M:, the groups LETTERS, SAMPLES, CONT and TEMPLATE and their documents" src="docs/images/locoscript-9256.png" width="49%">
  <img alt="The setup screen in the window: Model 8256, 8512, 9256 or 9512, the sound, Disks and Start" src="docs/images/setup.png" width="49%">
  <br>
  <sub>CP/M Plus 1.4 on a PCW8512 from its start-of-day disk, Mallard BASIC from the same disk;
  CP/M Plus on a PCW9512 from a 720 KB disk; LocoScript on a PCW9256 from its system disk; the
  setup screen.</sub>
</p>

sdlpcw runs [esp32pcw](https://github.com/rlucencic/esp32pcw)'s Amstrad PCW on 64-bit Linux
(arm64 and amd64) and Apple Silicon macOS. SDL 3 provides the window, sound and input. The
machine is the same code as on the ESP32 boards: esp32pcw's platform-independent core and
[esp32emu](https://github.com/rlucencic/esp32emu)'s Z80 and uPD765 cores, on
[sdlemu](https://github.com/rlucencic/sdlemu), the family's desktop runtime: a setup screen in
the window, sound, the host's keyboard, a web page on your network and a console.

It belongs to the SDL desktop family of the ESP32 emulators:
[sdlzx](https://github.com/rlucencic/sdlzx) (ZX Spectrum),
[sdlcpc](https://github.com/rlucencic/sdlcpc) (Amstrad CPC),
[sdlcbm](https://github.com/rlucencic/sdlcbm) (Commodore 64 and 128),
[sdlcoco](https://github.com/rlucencic/sdlcoco) (Tandy Color Computer 2 and 3),
[sdlgs](https://github.com/rlucencic/sdlgs) (Apple IIGS),
[sdlmsx](https://github.com/rlucencic/sdlmsx) (MSX1 and MSX2),
[sdlxl](https://github.com/rlucencic/sdlxl) (Atari 800XL and 130XE),
[sdlste](https://github.com/rlucencic/sdlste) (Atari STE),
[sdlpc](https://github.com/rlucencic/sdlpc) (IBM PC/XT and PC/AT),
[sdlmac](https://github.com/rlucencic/sdlmac) (Macintosh Plus, SE, Classic),
[sdlmac2](https://github.com/rlucencic/sdlmac2) (Macintosh LC and II),
[sdlmac3](https://github.com/rlucencic/sdlmac3) (Macintosh LC II and LC III),
[sdlarc](https://github.com/rlucencic/sdlarc) (Acorn Archimedes),
[sdlami](https://github.com/rlucencic/sdlami) (Amiga 500, 2000, 600, 1200),
[sdlql](https://github.com/rlucencic/sdlql) (Sinclair QL),
[sdlelectron](https://github.com/rlucencic/sdlelectron) (Acorn Electron),
[sdloric](https://github.com/rlucencic/sdloric) (Oric Atmos),
[sdlcoupe](https://github.com/rlucencic/sdlcoupe) (SAM Coupé).

## PCW9512+ and PCW10

Both use 3.5-inch drives. For the 9512+ choose a daisy-wheel boot disk
(tested with Boot (9512).dsk). For PCW10 use a dot-matrix boot disk
(tested with CP/M Plus v1.12 720K). Both ran `DIR` at the CP/M prompt.
The console accepts `M dx dy buttons` for AMX input. Add 1 for left,
2 for right and 4 for middle. Send `M 0 0 0` to release the buttons.
The pcw9512plus and pcw10 smoke tests run Z80 code that reads the
deltas and buttons through ports A0h, A1h and A2h.

## Features

**The machine**
- **Four models**, chosen on the setup screen:
  - the PCW8256 (256 KB) and the PCW8512 (512 KB), green screens, A: a 3" CF2 (180 KB), B:
    the 8512's 80-track, two-sided CF2DD (720 KB), the dot-matrix printer
  - the PCW9256 (256 KB, white), 3.5" 720 KB drives with the later floppy wiring, the
    dot-matrix printer
  - the PCW9512 (512 KB, white), 3" 720 KB drives, its own boot program, the daisy-wheel
    printer controller
- No ROMs: the PCW's boot program (load track 0's first sector of the disk in A: and run it)
  is done by the emulator, and everything else comes on disk
- The Z80A at 4 MHz in T-states, RAM in 16 KB blocks paged in through ports F0h-F3h (and the
  CPC-style paging)
- The 720×256 screen through the Roller-RAM: any line anywhere in the first 128 KB,
  scrolling, inverse video, blanking; every line shown twice, as the PCW's pixels are twice
  as high as wide
- The 300 Hz timer interrupt, the flyback, the floppy controller's interrupt and NMI
- The uPD765A with two drives, wired as each model's; `.dsk` and extended `.dsk` images,
  written back to their files
- The keyboard as the PCW sees it (16 bytes in memory block 3, the keyboard joysticks
  included), the beeper, a printer controller (dot-matrix or daisy-wheel) that accepts
  everything

**Around it**
- **A window** of its own (X11 or Wayland on Linux), resizable, full screen with Ctrl+Alt+F
- **Setup screen** in the window, first thing at start and any time with Ctrl+Alt+M: the
  model, the sound's volume, the drives (insert, eject, new blank 180 KB and 720 KB disks),
  Start / Back / Restart, Reset
- **The computer's keyboard**: symbolic US / Apple ISO mapping for punctuation, with the PCW's special keys
- **Web page** at `http://<the computer>:8080/`: drop disk images (or ZIP files) onto it,
  insert them, make blank ones, and watch the machine live: its memory map, the screen's
  registers, the floppy controller, each disk's free space as CP/M counts it
- **Sound** through SDL (PipeWire, PulseAudio or ALSA), the machine paced by the clock
- **Console** on the terminal and on `127.0.0.1:6400`: keys, typing, disks, screenshots

## Getting started

### 1. What you need

- 64-bit Linux (including Raspberry Pi 5), Apple Silicon macOS, or Windows x64 or ARM64
  (Visual Studio's C compiler) with SDL 3.4 or newer. See
  [desktop build dependencies](https://github.com/rlucencic/sdlemu#building).
- [esp32emu](https://github.com/rlucencic/esp32emu), [sdlemu](https://github.com/rlucencic/sdlemu)
  and [esp32pcw](https://github.com/rlucencic/esp32pcw), cloned next to this project
- PCW disk images (`.dsk`): a CP/M Plus start-of-day disk to boot from, LocoScript, games.
  Amstrad's software is not part of this repository.

### 2. Build

```sh
git clone https://github.com/rlucencic/esp32emu.git
git clone https://github.com/rlucencic/sdlemu.git
git clone https://github.com/rlucencic/esp32pcw.git
git clone https://github.com/rlucencic/sdlpcw.git && cd sdlpcw
cmake -S . -B build -G Ninja && cmake --build build
```

### 3. First start

1. `build/sdlpcw`: the setup screen opens in a window.
2. Put the disks into `~/sdlemu/pcw/` (or drop them on the window or the web page), choose a
   boot disk for A: on the **Disks** page and click **Start**: CP/M Plus's banner and its `A>`
   prompt follow in a few seconds. With no boot disk in A: the screen stays black, as a real
   PCW's does.

## Using it

| To | Do |
|---|---|
| Get back to the setup screen | Ctrl+Alt+M (the machine waits meanwhile) |
| Full screen | Ctrl+Alt+F |
| Run as fast as it goes (warp) | Ctrl+Alt+W, again for real speed |
| Take a screenshot | Ctrl+Alt+S (into `~/sdlemu/screenshots`), or the console's `s` |
| Insert a disk | The setup screen's **Disks** page, drop it on the window or the web page, or name it on the command line: `build/sdlpcw cpm.dsk` |
| Start straight into the machine | `build/sdlpcw -S`, with the setup screen's rows as `--choice`: `build/sdlpcw -S --choice Model=8256` |

Disks live in `~/sdlemu/pcw/`, settings in `~/.config/sdlemu/settings.ini`; the inserted disks
are remembered across starts. `build/sdlpcw --help` lists the options.

Keyboard, symbolic (US / Apple ISO layout) for typed punctuation and shifted symbols, with the
PCW's own special keys where JOYCE puts them: Esc EXIT, Ctrl ALT (CP/M's control key), Alt and
the Windows keys EXTRA, Caps Lock ENTER (LocoScript's menus take ENTER, and a keyboard without a
keypad has no other), Scroll Lock SHIFT LOCK, F1-F8 f1-f8 (the even ones the same keys shifted),
Insert CUT, Home COPY, Page Up PASTE, Delete DEL→, Backspace ←DEL, End CAN, F9 or Print Screen
PTR, F10 or Pause STOP, F11 [+], F12 [-], the cursor keys; the numeric keypad onto the PCW's
cursor block. A gamepad gives the cursor keys (which the PCW's software also reads as a
joystick), Space (A, X), Return (B, Y, Start) and EXIT (Back).

## How it works

```mermaid
flowchart LR
  subgraph emu [Emulation thread]
    EMU["Emulation<br>Z80A · Roller-RAM screen<br>uPD765A · beeper"]
  end
  subgraph main [Main thread]
    WIN["Window · setup screen<br>SDL 3"]
  end
  subgraph others [Other threads]
    WEB[Web page :8080]
    CON[Console :6400]
  end
  EMU -- picture --> WIN
  EMU -- sound --> SND[SDL audio]
  WIN -- keys --> EMU
  DATA[("~/sdlemu<br>pcw")]
  EMU <--> DATA
  WEB <--> DATA
```

- **[esp32pcw](https://github.com/rlucencic/esp32pcw)'s `components/pcw`**: the PCW, platform
  independent: the same code runs on the ESP32 boards.
- **`src/main.c`**: the glue, esp32pcw's `main/main.c` ported: memory, the model, the keyboard
  map, the drives and status.
- **[sdlemu](https://github.com/rlucencic/sdlemu)**: the window, the setup screen, sound,
  input, the web page, the console, the data folder and the settings.
- **[esp32emu](https://github.com/rlucencic/esp32emu)**: the Z80 and the uPD765.

## Development

```sh
../sdlemu/tools/pi.sh sdlpcw build      # from another computer: sync to the Pi, build there
../sdlemu/tools/pi.sh sdlpcw run        # its window on this computer (ssh -C -Y)
../sdlemu/tools/pi.sh sdlpcw headless cpm.dsk   # no window: drive it through the console
../sdlemu/tools/console.sh i 'T dir\n' u @1 's /tmp/shot.png'   # typing, a picture
```

`CLAUDE.md` has the details: the layout, how it was ported, the checks; esp32pcw's own
`CLAUDE.md` has the machine's.

## Limitations

- Checked through the console and screenshots on the Pi 5 and a Linux PC: LocoScript on a
  PCW9256 (a document created, typed into, saved and opened again after a restart); CP/M Plus
  1.4 on a PCW8512 and a PCW8256 (`DIR`, Mallard BASIC, a program saved to the disk and read
  back after a restart); CP/M Plus on a PCW9512 and a PCW9256 from 720 KB disks; PIP onto blank
  720 KB disks in B:; sdlemu's smoke test (a boot sector of its own: the screen, typing, the
  gamepad's keys); games: Head Over Heels, Knight Lore, Batman, Last Ninja 2, Bounder, Match
  Day II, Fairlight and Starglider (from CP/M), Jetpack ASCII, Loopz, La Abadía del Crimen, The
  Living Daylights, Target Renegade, Tetris, Xecutor, Tomahawk, Strike Force Harrier, The New
  Zealand Story, Pac-Mania, Barbarian, Steve Davis Snooker. Not yet by hand in the window, or with the
  sound heard.
- Printer output (dot-matrix and daisy-wheel) is appended to `PRINTER.TXT` in `~/sdlemu/pcw/` (or `PCW_PRINTER` if set).
- Ctrl+Alt with F, M, G, W, S, R, Q or Return is the window's, not the PCW's ALT+EXTRA.
- Over X forwarding (`ssh -Y`) every changed picture crosses the network.

## Credits

- John Elliott's "PCW Hardware" notes, and JOYCE, his PCW emulator, to check behaviour against
  (esp32pcw)
- Jacob Nevins' description of the PCW's boot sequence, from oscilloscope traces
- The Z80 core and the uPD765 are esp32emu's own
- [SDL](https://libsdl.org) 3 for the window, the sound and the input

## Licence

[MIT](LICENSE). The PCW's software (CP/M Plus, LocoScript, Mallard BASIC) belongs to its owners
and is not included.

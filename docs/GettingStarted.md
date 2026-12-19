# Getting Started

## Requirements

* TI-99/4A
* At least 128 KB of SAMS memory (32 × 4 KB pages)
* A storage device supported by a DSR (TIPI, floppy controller, HFDC, IDE,
  SCSI, ramdisk, and others)
* A FinalGROM99, a compatible 256 KB flash cartridge, or the console ROM
  replacement build

Some features, such as the TIPI-specific commands, require the matching
hardware.

## Starting ForceCommand

On a FinalGROM99, choose `AUTOCMD3` to load the GROM autostart routine and the
ROM. This skips the title screen and starts ForceCommand immediately. Choose
`FORCE CMD3` to load the ROM without the autostart GROM.

See [Installation](Installation.md) for cartridge images, the TIPI `FC` tree,
console ROM builds, emulators, and `deploy.sh`.

On startup ForceCommand detects the display, sets the current working directory
to the first drive found, sets `CONFIGROOT=<first-drive>.CONFIG.` for shared
program configuration, and prompts:

```text
[1100.DSK1.]
$
```

If a file named `AUTOCMD` exists on the first drive, ForceCommand runs it
instead of showing the title screen and playing the startup beeps. The `drives`
command lists devices in search order; the first device is where `AUTOCMD` is
looked for.

## First commands

Command keywords are case insensitive. TI file system names are case sensitive.

```text
[1100.DSK1.]
$ dir

Diskname: BLANK Available: 1440 Used: 65407

Name       Type    Reclen Sectors
---------------------------------
EDIT80     PROGRAM        32
MENU       DIS/VAR 80     1

[1100.DSK1.]
$ cd TIPI.GAMES.

[1000.TIPI.GAMES.]
$ help dir
```

`help` lists commands and topics. `help <topic>` shows details for one topic.
Commands and shell topics are listed separately.

Use `pwd` to print the current working directory, and `cd ..` to go to the
parent directory. A path may be qualified with a CRU base (for example
`1100.DSK1.`) when more than one device has the same name.

## Display modes

ForceCommand detects the VDP and starts in the best supported text mode:

* TMS9918A/TMS9929A: 40×24 text.
* V9938/V9958: 80×26 text.
* F18A: 80×24 text with per-character color attributes.
* PICO9918: 80×24, 80×48, or 80×60 text.

`width 40|80` changes the width, and `height 24|26|30|48|60` changes the
height when the current display supports it. `f18a` explicitly selects the
F18A personality on a V9938/F18A hybrid card and starts 80×24 mode. Use
`height 30` for 80×30, or `height 48`/`height 60` on a PICO9918.

F18A probing is never automatic. On a CaDD hybrid, `f18a` permanently switches
the card to F18A mode; a power cycle is required to return to V9938 mode.
`f18a lock` leaves the F18A locked, re-detects the base VDP, and initializes
the corresponding text mode: 80×26 on a V9938/V9958 base, otherwise 40×24.

In 80-column modes, `echo` and `type` understand ANSI escape sequences for
cursor movement, clearing, and color. `color` sets the foreground and
background colors.

## Shell basics

* [Commands](Commands.md) — full command reference.
* [Scripting](Scripting.md) — batch files, labels, comments, and `AUTOCMD`.
* [Shell Features](Shell.md) — aliases, redirection, pipelines, `more`, status,
  and history.
* [Variables](Variables.md) — environment variables and prompt customization.
* [FCARC Archives](FCARC.md) — create and extract archives.

## Exiting

`exit` quits ForceCommand. In autostart mode ForceCommand restarts.

# ForceCommand for the TI-99/4A

ForceCommand is a command-line shell and launcher for the TI-99/4A, in the
spirit of MS-DOS `COMMAND.COM` and MSX-DOS. It provides file management,
batch scripting, output redirection, pipelines, and a C API for extension
programs.

ForceCommand 3.0 requires SAMS memory; at least 128 KB (32 pages) is required.
It does not start on a plain 32K system.

## Documentation

### User guide

* [Getting Started](GettingStarted.md) — requirements, startup, first commands,
  display modes
* [Commands](Commands.md) — complete command reference
* [Scripting](Scripting.md) — batch files, labels, comments, `AUTOCMD`
* [Shell Features](Shell.md) — aliases, redirection, pipelines, `more`, status,
  history
* [Variables](Variables.md) — environment variables and prompt customization
* [FCARC Archives](FCARC.md) — create and extract archives
* [Change Log](ChangeLog.md) — release history, including
  [ForceCommand 3.0](ChangeLog-3.0.md)

### Developer guide

* [Executables](Executables.md) — executable format, loading, memory use
* [C SDK](fcsdk.md) — setting up a GCC 1.33 project with the ForceCommand SDK
* [API Guide](APIGuide.md) — calling conventions and API overview
* [API Reference](API.md) — generated reference for all 210 API functions
* [Memory Map](MemoryMap.md) — CPU, VDP, and SAMS layout
* [Text UI API](TUI.md)
* [Sound API](Sound.md)

### Hardware and installation

* [Hardware Compatibility](Compatibility.md)
* [Installation](Installation.md) — cartridge images, TIPI `FC` tree,
  emulators, `deploy.sh`
* [Building](Building.md) — prerequisites, build targets, VS Code setup

### Additional executables

* [DISKIMAGE](diskimage.md)
* [FCMENU](fcmenu.md)
* [FONT](font.md)
* [FTP](ftp.md)
* [TELNET](telnet.md)
* [VIRGIL99](virgil99.md)
* [FCARC / FCUNARC](FCARC.md)

## Minimum requirements

* TI-99/4A
* 128 KB SAMS memory
* Some filesystem device
* A FinalGROM99, a compatible 256 KB flash cartridge, or the console ROM
  replacement build

## Download binaries

The latest binaries are posted in the first post of the Atariage thread:

[ForceCommand on Atariage](https://atariage.com/forums/topic/290966-force-command-ver-20-kinda-like-commandcom-from-1985-no-tipi-required/)

The release archive `forcecmd_3.0.1.zip` contains the cartridge and console ROM
images, the RPK, support files under `FC/BIN`, and the C SDK. The build also
produces `fcsdk_3.0.1.zip` for releasing the C SDK separately.

## Development system

The author develops and tests with:

* TI-99/4A
* SAMS
* F18A VGA adapter
* FinalGROM99
* TIPI
* Texas Instruments Floppy Disk Controller

```{toctree}
:hidden:
:maxdepth: 2
:caption: User guide

GettingStarted
Commands
Scripting
Shell
Variables
FCARC
ChangeLog
ChangeLog-3.0
```

```{toctree}
:hidden:
:maxdepth: 2
:caption: Developer guide

Executables
fcsdk
APIGuide
API
API-2.x
MemoryMap
TUI
Sound
tms9900gcc-Ubuntu-Installation-Guide
```

```{toctree}
:hidden:
:maxdepth: 2
:caption: Hardware and installation

Compatibility
Installation
Building
```

```{toctree}
:hidden:
:maxdepth: 2
:caption: Additional executables

diskimage
fcmenu
font
ftp
telnet
virgil99
```

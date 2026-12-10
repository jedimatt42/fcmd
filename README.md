# ForceCommand

ForceCommand is a command-line shell and launcher for the TI-99/4A. It provides
directories, batch scripting, command aliases, output redirection, pipelines,
archives, and a C API for extension programs.

**ForceCommand 3.0 requires at least 128 KB of SAMS memory.** It does not start
on a plain 32K system.

Highlights:

* Directory support on TIPI, SCSI, IDE, HFDC, ramdisks, and floppy controllers
* 40- and 80-column text modes on TMS9918A, V9938/V9958, F18A, and PICO9918
* ANSI terminal output, colors, `width`/`height`, and the `f18a` command
* Scripts with labels, comments, conditionals, and an `AUTOCMD` startup script
* Aliases, `>`/`>>` redirection, `|` pipelines, and `more` paging
* EA5 loading and FinalGROM99 cartridge switching
* FCARC archives and a C SDK with 209 API functions

## Quick start

Prerequisites: xdt99, Python 3.8+, and
[tms9900-gcc 1.33](https://github.com/mburkley/tms9900-gcc).

```bash
make clean
make
```

This produces the cartridge image `build_0x6000/FCMD3C.bin`, the console ROM
image `build_0x0000/FCMD_0000.bin`, the GROM files, `FCMD3.RPK`, the support
tools, the C SDK, and the standalone `fcsdk.zip` SDK release.

For cartridge images, TIPI support files, emulators, and `deploy.sh`, see
[Installation](docs/Installation.md).

## Documentation

Full documentation lives in [`docs/`](docs/README.md):

* [Getting Started](docs/GettingStarted.md)
* [Command Reference](docs/Commands.md)
* [Scripting](docs/Scripting.md)
* [Shell Features](docs/Shell.md)
* [Variables](docs/Variables.md)
* [Executables and API](docs/Executables.md)
* [C SDK](docs/fcsdk.md)
* [Installation](docs/Installation.md)
* [Building](docs/Building.md)
* [Change Log](docs/ChangeLog.md)

The built-in `help` command lists commands and topics; `help <topic>` shows
details for one topic.

## Downloads

The latest binaries are posted in the first post of the Atariage thread:

[ForceCommand on Atariage](https://atariage.com/forums/topic/290966-force-command-ver-20-kinda-like-commandcom-from-1985-no-tipi-required/)

## License

MIT — see [LICENSE](LICENSE).

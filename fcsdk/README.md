# ForceCommand SDK for C

The ForceCommand SDK contains the headers and linker scripts needed to build
ForceCommand executables with the TMS9900 GCC toolchain.

| File | Description |
| --- | --- |
| `fc_api.h` | Data structures, constants, and function declarations for the ForceCommand API |
| `fc.ld` | Linker script with runtime symbols for the GCC environment and the executable header magic (`fc_magic`) |
| `ioports.h` | Constants and inline utilities for VDP memory-mapped I/O port access |
| `kscan.h` | Mode-5 keyboard scan codes that are not in the printable ASCII range |
| `vocab.h` | Constants for the TI Speech Synthesizer PHROM vocabulary |

A ForceCommand executable starts with a 12-byte header at `>A000`. See
[Executables](https://github.com/jedimatt42/fcmd/blob/main/docs/Executables.md)
for the header format and loader rules.

## Setting up a project

See the [ForceCommand C SDK guide](https://github.com/jedimatt42/fcmd/blob/main/docs/fcsdk.md)
for toolchain requirements, project layout, the executable header, linker
scripts, Makefile, build steps, and SAMS paged programs with **gcc 1.33**.

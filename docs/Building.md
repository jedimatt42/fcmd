# Building ForceCommand

## Prerequisites

* xdt99 suite — [xdt99 repository](https://github.com/endlos99/xdt99)
* Python 3.8 or newer
* tms9900-gcc 1.33 — [tms9900-gcc repository](https://github.com/mburkley/tms9900-gcc)

The build also uses `make`, `zip`, and the `tms9900-*` binutils installed with
the cross compiler.

## Build everything

```bash
make clean
make
```

This builds both ROM variants, the support programs, the C SDK, the examples,
the release archive `forcecmd_3.0.zip`, and the standalone SDK archive
`fcsdk.zip`.

Build products:

| Target | Output |
| --- | --- |
| Cartridge build | `build_0x6000/FCMD3C.bin`, `build_0x6000/FCMD3G.bin`, `build_0x6000/FCMD3.RPK` |
| Console ROM build | `build_0x0000/FCMD_0000.bin`, `build_0x0000/FCMDG1.bin` |
| Support tools | `FC/BIN/*` |
| SDK | `fcsdk/fc_api.h`, `fcsdk/fc.ld`, and the support headers; packaged as `fcsdk.zip` |

`FCMD3C.bin` is the 256 KB (32 × 8 KB bank) cartridge image. The console ROM
image is 512 KB and retains the original console ROM at the top of the image.

## Individual targets

```bash
make build_0x6000     # cartridge build only
make build_0x0000     # console ROM build only
make subdirs          # example and utility programs
make fcsdk.zip        # standalone C SDK archive
make support           # FC/ support files
make apitest-dsk       # build APITEST.DSK from the API test programs
make test-fcarc        # host-side archive tool tests
```

`make clean` removes the build directories, generated link files, the RPK,
`APITEST.DSK`, and the release zip.

## Editing source

ROM bank assignment comes from each source file's `#define MYBANK BANK(n)`.
`scripts/gen-linkfile-m4.py` generates the linker script, and
`scripts/makeapi.py` generates both the API table and `fcsdk/fc_api.h`. Because
the API table and the SDK header are generated together, rebuild the ROM and all
executables after changing the API.

## Visual Studio Code

The clangd extension works well, but you need `bear` to generate the compile
database:

```bash
make clean
bear -- make
```

This creates `compile_commands.json` for clangd.

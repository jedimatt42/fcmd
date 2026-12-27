# AGENTS.md

## What This Is

ForceCommand (`fcmd`) for the TI-99/4A: a command-line shell and launcher
distributed as `FCMD3G.bin` and `FCMD3C.bin` for FinalGROM99, and as `FCMD3.RPK`
for emulators. ForceCommand requires SAMS memory (at least 128 KB).

## API compatibility

Future changes must maintain source and binary compatibility for the
ForceCommand (fc) API. Do not break existing executables: preserve API function
names and signatures, public struct layouts, constants, executable magic, and
API table order. Extend the API by adding new entries rather than changing or
reordering existing ones.

## Versioning

ForceCommand uses Semantic Versioning (`MAJOR.MINOR.PATCH`). The version is
stored in `APP_VER` in `src/main.h` and is used for release archive names.

- The API, executable format, and scripting must remain compatible when the
  major version does not change.
- Increment the minor version for new features.
- Increment the patch version for bug fixes.
- Change the version in every commit.
- If version information is already modified but uncommitted, do not increment
  it again unless semantic versioning requires an increment relative to the
  previously committed version.
- Changes to built in help documentation count toward versioning. Changes to
  external only docs do not count toward needing to roll the product version.

## Development commands

```sh
make                 # build all binaries (xdt99, python3.8+, tms9900-gcc required)
make clean
make test-fcarc      # host-side archive tool tests
```

See `README.md` for deployment, the `FC/` TIPI tree, and FinalGROM details.

## JS99'er emulator testing

A global OpenCode skill `js99er` documents the local JS99'er agent bridge for
running and debugging ForceCommand output. Load it with `@js99er` or the
`skill` tool before driving the emulator. It covers screen sampling,
keystrokes, CPU/VDP state, settings, breakpoints, console ROM/GROM loading,
screenshots, and TIPI files.

Quick start:

```sh
cd /home/matthew/dev/ti994a/js99er-angular && npm run agent-bridge
# open http://localhost:4200/#/?agentBridge=1
node /home/matthew/dev/ti994a/js99er-angular/tools/agent.cjs health
```

- Load `FCMD3.RPK` through the emulator UI or the bridge's `action loadCartridge`.
- Copy the `FC/` tree to `~/tipi_disk/TIPI.FC` for TIPI testing; ensure the
  `tipi` setting is `FULL` (or `MOUSE`).
- ForceCommand needs `ram` set to a SAMS size of at least `SAMS1M`.

# Installing ForceCommand

ForceCommand 3.0 requires at least 128 KB of SAMS memory. It does not start on a
plain 32K system.

## Cartridge images

| File | Use |
| --- | --- |
| `FCMDC.bin` | 256 KB cartridge ROM (32 × 8 KB banks) |
| `FCMDG.bin` | GROM with the `AUTOCMD` entry and power-up routine |
| `FCMD.RPK` | MAME and JS99'er cartridge package containing the ROM and GROM |
| `FCMD_0000.bin` | 512 KB console ROM replacement image |
| `FCMDG1.bin` | Patched GROM 1 that autoboots the console ROM build |

`FCMDC.bin` needs a flash cart that can hold the full 256 KB image.
128 KB-limited flash carts cannot run it.

### FinalGROM99

Copy `FCMDC.bin` and `FCMDG.bin` to the FinalGROM99 SD card. The menu shows two
entries:

* `AUTOCMD` — loads the GROM autostart routine and the ROM, skipping the
  TI-99/4A title screen and starting ForceCommand immediately.
* `FORCE CMD` — loads the ROM without the autostart GROM.

The `fg99` command can switch to other cartridge images on the same SD card.

### Console ROM replacement

The `0x0000` build replaces the console ROM. Deploy both `FCMD_0000.bin` and the
patched `FCMDG1.bin`. `FC/BOOT` is an EA5 utility that clears the console-ROM
bank and returns to ForceCommand after running another cartridge.

## TIPI support files

Copy the `FC` directory to the TIPI as `TIPI.FC`, preserving subdirectories:

| Path | Contents |
| --- | --- |
| `FC/LOAD` | Shim for the `XB` command; requires FinalGROM99 and TIPI |
| `FC/FCMD` | EA5 utility for FinalGROM99 to reload `FCMDG.bin` |
| `FC/FCMDXB` | XB INT/VAR 254 program for FinalGROM99 to reload `FCMDG.bin` |
| `FC/BOOT` | EA5 program for console ROM builds to switch back to ForceCommand |
| `FC/BIN` | Command utilities and fonts: CHARSET, DISKIMAGE, FCARC, FCUNARC, FCMDANSI, FCMENU, FONT, FTP, MDOSANSI, MDOSFONT, MSXFONT, SAMPLE, SAY, SERVER, TELNET, VIRGIL99 |

Do not flatten `FC/BIN`; the utilities are expected in `TIPI.FC.BIN`.

`deploy.sh` copies the built `FC` support files to `$TIPI_DIR/FC`. If
`TIPI_DIR` is not set, it prints a reminder and copies nothing.

```bash
#!/bin/bash

make clean
make -j 12

# Optional: regenerate example/gcc/say/sample.spc from sample.wav
export PYWIZ_DIR=$HOME/github/python_wizard
make -C example/gcc/say sample.spc

# Point at the root of the TIPI disk, not at TIPI.FC
export TIPI_DIR=/media/tipi/tipi_disk
./deploy.sh
```

## Emulators

### Classic99

Add a uniquely numbered `[UserCart]` section to the Classic99 ini file:

```ini
[UserCart0]
name=Force Command
rom0=8|00000|40000|<path-to-your-files>/FCMDC.bin
rom1=G|6000|2000|<path-to-your-files>/FCMDG.bin
```

### MAME and JS99'er

Load `FCMD.RPK`, which contains both the ROM and the autostart GROM.

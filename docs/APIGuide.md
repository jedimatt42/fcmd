# ForceCommand API Guide

ForceCommand exposes ROM routines to extension programs, so executables can
participate in the current screen mode, use the terminal and filesystem, manage
SAMS memory, and draw graphics. The API acts something like a BIOS for
ForceCommand programs.

There are example programs and build systems in
[`example/gcc`](https://github.com/jedimatt42/fcmd/tree/main/example/gcc).

The GCC cross-compiler toolchain targeting the TMS9900 is a prerequisite:

* [tms9900-gcc install guide](tms9900gcc-Ubuntu-Installation-Guide.md)

## API functions

ForceCommand 3.0 exports **209 functions**. They provide terminal and keyboard
access, file and level-2 I/O, SAMS management, string and number conversion,
graphics, text UI widgets, sound lists, mouse input, speech, TIPI sockets, and
other conveniences.

* [API Reference](API.md) — signatures and API indices for every function
* [API calling convention](../internal-docs/api-calling.md) — detailed ABI notes
* [Graphics API](../internal-docs/graphics.md)
* [Text UI API](TUI.md)
* [Sound API](Sound.md)

The API is **not source or binary compatible with ForceCommand 2.x**. Rebuild
the ROM and all executables together. The executable magic changed from `>FCFC`
to `>FC03`, and most 2.x `fc_` names were normalized to subsystem prefixes.

## SDK headers

The generated SDK is in [`fcsdk/`](../fcsdk/README.md). See the
[C SDK guide](fcsdk.md) for setting up a GCC 1.33 project. The SDK contains:

* `fc_api.h` — all API function declarations, structures, and constants
* `fc.ld` — linker script with runtime symbols and `fc_magic`
* `kscan.h` — mode-5 keyboard codes
* `ioports.h` — VDP I/O macros and inline helpers
* `vocab.h` — speech synthesizer vocabulary constants

Include `fc_api.h` from C:

```c
#include <fc_api.h>

int main(char* args) {
    term_puts("Hello World\n");
    return 0;
}
```

## Calling convention

The API uses the tms9900-gcc calling convention. The first seven `int`-sized
arguments are passed in `r1`–`r7`, return values are in `r1`, `r10` is the stack
pointer, and `r11` is the return address. Parameters must be `int`-sized;
8-bit parameters do not pass or return correctly through the banked call ABI.

The client side is an inline wrapper generated in `fc_api.h`:

```c
#define FC_SYS       *(int *)0x2000
#define FC_API_INDEX (*(volatile int *)0x2002)

#define DECL_FC_API_CALL(index, func, return_type, arg_sig, args)     \
    static inline return_type func arg_sig                            \
    {                                                                 \
        FC_API_INDEX = (index);                                       \
        return_type(*tramp) arg_sig = (return_type(*) arg_sig)FC_SYS; \
        return tramp args;                                            \
    }
```

The fixed low-memory words are:

| Address | Name | Meaning |
| --- | --- | --- |
| `>2000` | `FC_SYS` | address of `fc_api()`, the API entry point |
| `>2002` | `FC_API_INDEX` | API index for the current call |
| `>2004` | `FC_SAMS_TRAMP` | address of `stramp()`, the SAMS bank trampoline |
| `>2006` | `procInfoPtr` | internal process/SAMS page information |

The API index deliberately does **not** travel in `r0`. The TI C backend uses
`r0` as a scratch register when setting up calls with eight or more arguments,
which corrupted dispatch. The index now travels in the fixed word at `>2002`.

Banked-callable functions must take **at most seven** `int` arguments. The bank
trampolines adjust `r10`, so stack arguments are misaligned. Pass a pointer to a
structure for larger parameter sets. Variadic APIs are not supported. Callbacks
from banked routines run with bank 0 mapped and may call API functions; keep
callback signatures to seven arguments or fewer as well.

### Assembly example

```tms9900
FC_TERM_PUTS  EQU >005C

HELWOR  TEXT 'Hello World'
        BYTE 0
        EVEN

        LI R1, HELWOR
        LI R0, FC_TERM_PUTS
        MOV R0, @>2002        ; FC_API_INDEX
        MOV @>2000, R9        ; FC_SYS
        BL *R9
```

All registers follow the GCC convention. Save any registers you need to
preserve.

## API areas

* **Terminal (`term_*`)** — character and string output, cursor movement,
  keyboard scan, line input, colors, and the system bar.
* **Variables (`var_get`, `var_set`)** — read and write the environment
  dictionary. `var_set` returns a status code instead of printing errors.
* **Strings and conversion (`str_*`, `hex_*`)** — copy, compare, tokenize,
  convert integers, and format floats.
* **Filesystem (`dsr_*`, `lvl2_*`, `path_*`)** — DSR open/read/write/status,
  catalogs, EA5 loading, direct level-2 I/O, CPU-buffer I/O, directory
  operations, and path parsing.
* **SAMS (`sams_*`)** — allocate, free, map, and read back pages.
* **Graphics (`gfx_*`, 27 functions)** — TMS9918A, V9938/V9958, and
  F18A/PICO9918 modes; pixels, lines, boxes, circles, ellipses, paint, vector
  strings, tiles, sprites, palettes, page selection, and block copy.
* **Text UI (`tui_*`, 65 functions)** — caller-provided memory pool, windows,
  borders, titles, scrolling, buttons, checkboxes, labels, lists, menus,
  progress bars, text fields, dialogs, focus navigation, and mouse events; see
  [Text UI API](TUI.md).
* **Sound (`snd_*`)** — play CPU-resident sound lists without the console
  interrupt player; see [Sound API](Sound.md).
* **Mouse (`mouse_*`)** — read buttons, move, show/hide, and select pointer
  style.
* **Speech (`speech_*`)** — detect and control the speech synthesizer.
* **TIPI and network (`tipi_*`, `tcp_*`, `tls_*`, `sockbuf_*`)** — TIPI
  messages, TCP/TLS sockets, and buffered line/stream reads.
* **Program control (`exec_cmd`, `fc_exit`)** — run a ForceCommand command line
  and return its status, or leave an executable with a status.
* **F18A GPU (`f18a_gpu_*`)** — copy, fill, execute, query, and call GPU code.

## ANSI terminal

`term_putc` and `term_puts` interpret ANSI terminal sequences for cursor
movement, clearing, and color. In 80-column F18A/PICO9918 modes, the terminal
supports ANSI graphics characters.

Examples:

* set color: `ESC [ 3 0 ; 1 0 6 m`
* move cursor to the top-left: `ESC [ 1 ; 1 H`
* clear the screen: `ESC [ 2 J`

Terminal output and `term_kscan` are not safe while a graphics mode is active.
Graphics modes make terminal output inert, disable scrolling, and run
`term_kscan` with interrupts disabled.

## Direct display access

Use `gfx_get_info` to fetch the live VDP mode, name/pattern/colour/sprite table
addresses, screen size, and capabilities. The older `display_info` API was
removed in 3.0; use `gfx_get_info` and `sys_info` instead.

`ioports.h` provides macros and inline helpers for direct VDP port and memory
access. See the [Memory Map](MemoryMap.md) for the VRAM layout of each text and
graphics mode.

## Migrating from 2.x

Rebuild all executables against the 3.0 SDK. Renaming only the `fc_` prefix is
not enough; use the generated `fc_api.h` as the reference. Common renames:

| 2.x | 3.0 |
| --- | --- |
| `fc_tputs` | `term_puts` |
| `fc_tputc` | `term_putc` |
| `fc_getstr` | `term_gets` |
| `fc_kscan` | `term_kscan` |
| `fc_vars_get` / `fc_vars_set` | `var_get` / `var_set` |
| `fc_exec` | `exec_cmd` |
| `fc_uint2str` / `fc_uint2hex` | `str_from_uint` / `hex_from_uint` |
| `fc_atoi` / `fc_htoi` | `str_to_int` / `hex_to_int` |
| `fc_datetime` | `time_get` |
| `fc_find_dsr` | `dsr_find` |
| `fc_parse_path_parm` | `path_parse` |
| `fc_display_info` | `gfx_get_info` and `sys_info` |
| `fc_tipi_mouse*` | `mouse_*` |
| `fc_tcp_*` | `tcp_*` |
| `fc_tipi_*` | `tipi_*` |

The [ForceCommand 3.0 changelog](ChangeLog-3.0.md) lists the complete API
changes. The old 2.x reference is preserved as [API 2.x](API-2.x.md).

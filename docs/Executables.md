# Executables

ForceCommand executables are program images that co-operate with the shell. The
ForceCommand API is available to them, so they can use the same terminal I/O,
file access, SAMS memory management, graphics, text UI, and other services as
the shell.

Executables are linked at `0xA000` and may use the upper 24 KB of memory
expansion. ForceCommand 3.0 requires SAMS and every executable gets its own SAMS
pages, including a private 4 KB C stack.

See the [examples](https://github.com/jedimatt42/fcmd/tree/main/example/gcc) for
complete GCC projects, and the [C SDK guide](fcsdk.md) for setting up a new
project with gcc 1.33.

## Executable header

The header is at `>A000`. The first word must be the magic `>FC03` for
ForceCommand 3.x. The 2.x magic `>FCFC` is rejected.

The current header is 12 bytes:

```asm
    data fc_magic           ; >FC03 for ForceCommand 3.x
    data >8000 | sams       ; bit 15 marks the extended header; low 15 bits = page count
    data safe               ; >FCFC if the program leaves the screen safe
    data main               ; entry point
    data gpu_blob_block     ; file block containing the optional GPU blob
    data gpu_blob_length    ; GPU blob length in bytes
```

Because the extended header is 12 bytes, code begins at `>A00C`. Zero for the
GPU block or length means there is no GPU blob.

The original 4-word header layout is also accepted (Expanse emits this form):

```asm
    data fc_magic   ; valid ForceCommand executable
    data sams       ; SAMS page count; 0 for a flat 24K image
    data safe       ; >FCFC if the program leaves the screen safe
    data main       ; entry point
```

With the 4-word header, bit 15 of `sams` is clear and code begins at `>A008`.
The magic is defined by `fcsdk/fc.ld` as the symbol `fc_magic`, so headers do
not need to repeat the value.

### Header fields

* **SAMS page count** — low 15 bits of the second word. Zero means a flat
  executable: six SAMS pages are allocated and mapped at `0xA000`–`0xFFFF`, and
  up to 24 KB of the file is loaded. A nonzero value is the number of code
  pages; ForceCommand also allocates at least four data pages and one private
  stack page.
* **Screen-safe flag** — `>FCFC` means ForceCommand does not reset the screen
  when the program returns. Any other value causes ForceCommand to restore the
  display mode and clear the screen.
* **Entry point** — address of `main`. It must be within the first 8 KB when
  SAMS pages are specified.
* **GPU blob** — optional F18A/PICO9918 GPU routine appended after the CPU
  image. See [F18A GPU](../internal-docs/f18a-gpu.md).

## Loading and memory use

A flat executable is loaded into six freshly allocated SAMS pages mapped at
`0xA000`–`0xFFFF`.

A paged executable alternates its code pages at `0xA000` and `0xB000`, and maps
data/BSS pages at `0xC000`–`0xF000`. The loader allocates:

```text
code pages + max(4, data pages) + 1 private stack page
```

The stack page is mapped at `0x3000` only while the program runs. The shell's
stack page is preserved while a child runs, so nested executables each get a
fresh 4 KB stack. The pages are freed when the executable returns.

Examples:

| Program | Code pages | Data pages | Stack | Total |
| --- | --- | --- | --- | --- |
| FCARC | 8 | 4 | 1 | 13 |
| FCUNARC | 10 | 4 | 1 | 15 |

See [Memory Map](MemoryMap.md) for the complete SAMS and CPU layout.

### Register use on entry

| Register | Purpose |
| --- | --- |
| R1 | address of the unparsed command arguments; also the return code |
| R10 | GCC stack pointer |
| R11 | return address to ForceCommand |
| WP | `0x8300` |

`main` has the signature:

```c
int main(char* args);
```

`args` is the remaining text of the command line; ForceCommand does not parse
arguments for the program. Return `0` for success. A nonzero value is reported
as `error result: n`. `fc_exit(n)` (also available as `exit(n)`) leaves
immediately and returns the same status.

## Calling the API

The external API entry point is at `>2000` and the API index is passed in the
fixed word at `>2002`:

```c
#include <fc_api.h>

int main(char* args) {
    term_puts("Hello\n");
    return 0;
}
```

The GCC header `fcsdk/fc_api.h` defines inline wrappers for all 209 API
functions. The first seven `int` arguments are passed in `r1`–`r7`, and the
return value is in `r1`. Banked-callable functions must take at most seven
arguments; use a struct pointer for more. Parameters must be `int`-sized.

The ROM, SDK header, and executables must be rebuilt together. The ABI changed
in 3.0: the index moved from `r0` to `>2002`, public structures changed, and
most 2.x `fc_` names were renamed to subsystem prefixes.

For assembly programs, the generated header provides the API index constants:

```tms9900
FC_TERM_PUTS  EQU >005C
FC_SYS        EQU >2000

HELWOR  TEXT 'Hello World'
        BYTE 0
        EVEN

        LI R1, HELWOR
        LI R0, FC_TERM_PUTS
        MOV R0, @>2002        ; FC_API_INDEX
        MOV @FC_SYS, R9
        BL *R9
```

See [API Guide](APIGuide.md), [API Reference](API.md), and
[API calling convention](../internal-docs/api-calling.md) for the complete
details.

## Banked executables

SAMS-banked executables can split code into 8 KB banks and call across them
with `FC_SAMS_BANKED` and `FC_SAMS_VOIDBANKED`. Define each banked function with
`FC_SAMS(bank_id, function_name)` in the module that implements it, and compile
with `-DSAMS_CURRENT_BANK=n` so each caller knows its own bank.

```c
FC_SAMS_BANKED(0, int, refresh_title_screen, (int bgcolor, int fgcolor),
               (bgcolor, fgcolor));
```

SAMS-banked calls also have the seven-argument limit.

Force Command owns the F18A GPU's private 2 KB GRAM. It uploads its own small
base image at `>4000` after F18A/PICO9918 detection and mode setup, in text
and TMS9918A-compatible graphics modes alike, and does not depend on the
F18A's resident preload: 1.C does not provide one, and 1.9's catalog routines
are not used.

The base image provides one built-in routine, `BLKCPY`, plus a mailbox for
calling executables' own compiled GPU routines. The public API exposes block
copy/fill, base information, and the compiled-routine dispatcher.

All five functions return `GFX_OK` (0) on success or a negative `GFX_ERR_*`
status code. They report `GFX_ERR_UNSUPPORTED` when the active VDP is not an
F18A-compatible device. On F18A/PICO9918 hardware the GPU base is installed by
every supported mode setup -- the text layouts (including the 40x30 default
and the 80x24/30/48/60 attribute modes) and the TMS9918A-compatible graphics
modes (Graphics 1, Graphics 2, and Multicolor) -- so the public GPU API is
available in all of them.

`gfx_get_info()` reports `GFX_CAP_F18A_GPU` in those modes, which is the
supported way to detect the public GPU API before calling it.

## GPU Routine Vectors

Only one built-in vector is defined:

| Constant | Value | Routine | Purpose |
| -------- | ----- | ------- | ------- |
| `F18A_GPU_BLKCPY` | 0 | `BLKCPY` | Block copy or block fill. |

The former catalog vectors (`FONTLD`, `GETINF`, `GETIDX`, `BLOBLD`) are not
part of Force Command's GPU base and are no longer defined.

`f18a_gpu_exec()` accepts only `F18A_GPU_BLKCPY`; every other vector returns
`GFX_ERR_UNSUPPORTED`.

## The `BLKCPY` Parameter Block

Force Command stages `BLKCPY` arguments in normal VRAM at `>3F00`:

| Address | Contents |
| ------- | -------- |
| `>3F01` | flags; 0 = copy, nonzero = fill |
| `>3F02-03` | source address |
| `>3F04-05` | destination address |
| `>3F06-07` | byte count |
| `>3F0E` | done: `0` busy, `>FF` done |
| `>3F0F` | status: `0` OK |
| `>3F10` | fill byte / scratch |

`BLKCPY` copies `len` bytes from `src` to `dst`. When `flags` is zero the
source address increments and the data is copied. When `flags` is nonzero the
source is read once and that byte is written to every destination byte -- a
block fill. `f18a_gpu_copy()` and `f18a_gpu_fill()` wrap these two modes.

Force Command reserves VRAM `>3F00-3F6B` for the GPU workspace: the mailbox
and parameter block at `>3F00-3F2F`, the base image staging area at
`>3F30-3F6B`, and the 32-byte bootstrap at `>3F10-3F2F` only during a base
upload. All supported text and TMS9918A-compatible graphics layouts keep this
range clear.

## The `F18aGpuInfo` Structure

`struct F18aGpuInfo` is declared in `fc_api.h` with the following layout:

```c
struct F18aGpuInfo {
  int version;              // base magic, >FC01
  int free_addr;            // (unsigned) first free GPU GRAM address
  int vector_table;         // (unsigned) host BLKCPY entry
  int user_vector_table;    // (unsigned) active app entry, or 0
};
```

**Size:** 8 bytes (4 ints), **Alignment:** 2

The `unsigned int` fields are 16-bit values. Use them where a GPU/VRAM address
is expected; values live in the 16-bit address space. `free_addr` starts at
`>403C`. `user_vector_table` is nonzero only while an executable with a
compiled GPU blob is active; programs without a GPU blob read 0.

## The `GpuCall` Structure

`struct GpuCall` is the argument/result block for `f18a_gpu_call`:

```c
struct GpuCall {
  char func;                // function ID written to >3F01
  char status;              // GPU status byte read from >3F0F
  int  arg[6];              // arguments written to >3F02-0D
  int  result[6];           // results read from >3F20-2F
};
```

**Size:** 26 bytes, **Alignment:** 2

The `unsigned char` fields are bytes; the `unsigned int` arrays hold 16-bit
word values.

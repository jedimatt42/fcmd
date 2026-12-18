# ForceCommand memory map

This document describes the memory model that ForceCommand presents to
executables and extension programs. Addresses are CPU addresses unless marked
as SAMS page numbers or VRAM addresses.

ForceCommand reserves its internal layout. Applications must use the API to
read variables, access files, allocate SAMS pages, and query VDP tables; they
must not depend on internal addresses beyond the fixed API entry words listed
below.

## CPU address space

| Range | Use |
| --- | --- |
| `0x0000–0x1FFF` | Console ROM, or ForceCommand for the console-ROM build |
| `0x2000–0x2FFF` | ForceCommand lower-expansion workspace |
| `0x3000–0x3FFF` | C stack window (shell or active executable) |
| `0x4000–0x5FFF` | DSR ROM space and SAMS mapper registers |
| `0x6000–0x7FFF` | ForceCommand cartridge ROM bank window |
| `0x8000–0x9FFF` | device space; speech synthesizer at `>9000` |
| `0xA000–0xFFFF` | Executable code, data, and image memory |

The lower 8 KB expansion (`0x2000–0x3FFF`) belongs to ForceCommand. It holds the
API entry words, global data, the DSR list, the system dictionary (variables
and aliases), the shell heap, and the C stack. The exact layout below the stack
is internal and changes as the shell grows; executables must not write there.

`0x4000–0x5FFF` is not general-purpose RAM on a standard TI-99/4A. It is where
DSR ROMs are paged in and where the SAMS mapper registers live when SAMS is
enabled. SAMS RAM can be mapped only at `0x2000–0x2FFF`, `0x3000–0x3FFF`, and
`0xA000–0xF000` in 4 KB windows; `0x8000` and `0x9000` cannot be used for SAMS
RAM.

## API entry words

The fixed words used by every executable API call are part of the contract:

| Address | Name | Meaning |
| --- | --- | --- |
| `>2000` | `FC_SYS` | address of the ForceCommand API entry point |
| `>2002` | `FC_API_INDEX` | API index for the current call |
| `>2004` | `FC_SAMS_TRAMP` | address of the SAMS bank trampoline |
| `>2006` | `procInfoPtr` | reserved for ForceCommand process state |

The actual API dispatch table is in ROM. Applications call it through `FC_SYS`
and `FC_API_INDEX`; they do not need the ROM table address.

The C stack occupies `0x3000–0x3FFF` and grows down from `0x4000`. The shell and
each executable use a different physical SAMS page in that same window.

## SAMS page assignment

SAMS is required. At least 128 KB (32 pages of 4 KB) must be present. The
initial page allocation at startup is:

| SAMS page | Mapped at | Contents |
| --- | --- | --- |
| 0 | `0x2000` | ForceCommand lower-expansion data/globals |
| 1 | `0x3000` | Shell C stack |
| 2 | `0xB000` | Command history |
| 3 | `0xC000` | Command history |
| 4 and above | `0xA000`–`0xFFFF` | Executable code/data pages |

Pages 4 and above are assigned as programs load. An executable also receives
one private stack page, mapped at `0x3000` only while that program runs. The
page number is not stable: use the `sams_alloc_pages` API rather than assuming
that a particular page is free or that pages above 3 are available.

## Executable memory

A flat executable is loaded into six SAMS pages mapped at `0xA000–0xFFFF`.
A paged executable uses:

| Range | Contents |
| --- | --- |
| `0xA000–0xBFFF` | Current 8 KB code bank |
| `0xC000–0xFFFF` | Data/BSS window |
| `0x3000–0x3FFF` | The executable's private C stack |

The loader allocates the code pages, at least four data pages, and one stack
page. Nested executables each receive a fresh stack page; the caller's stack
page is restored before control returns. See [Executables](Executables.md) for
the header format and loading rules.

`sysinfo /m` reports the live dictionary end, the current stack pointer, and
the SAMS page mapped at `0x3000`.

## VDP memory

Addresses in this section are VDP VRAM addresses. Text and TMS9918A-compatible
modes use `0x0000–0x3FFF`. V9938/V9958 bitmap modes use the larger VRAM
address space and may place tables above `0x3FFF`.

The table addresses below are what ForceCommand programs for each mode. Use
`gfx_get_info` at runtime to read the live name, pattern, color, and sprite
table addresses rather than assuming the values in this document.

Unlisted VRAM is unused by ForceCommand for that mode. The PAB, filename
buffer, and file data buffer are reserved for DSR and level-2 I/O; applications
must not reuse them for their own data.

### F18A/PICO9918 GPU workspace

When F18A/PICO9918 GPU support is active, this VRAM is reserved:

| Range | Use |
| --- | --- |
| `0x3F00–0x3F2F` | GPU mailbox and parameter block |
| `0x3F30–0x3F6B` | GPU base image staging |

The 32-byte bootstrap occupies `0x3F10–0x3F2F` only during a base upload; the
mailbox is not used until the upload completes. The text and
TMS9918A-compatible graphics layouts below keep the GPU workspace at
`0x3F00–0x3F6B` clear, so the F18A/PICO9918 GPU is available in all of those
modes.

## Text modes

### 40x24 text (TMS9918A/TMS9929A, V9938/V9958, F18A)

| Range | Contents |
| --- | --- |
| `0x0000–0x03BF` | Name table |
| `0x0800–0x0FFF` | Character pattern table |
| `0x2160` | PAB |
| `0x2300–0x23FF` | Filename/parameter buffer |
| `0x2400–0x34FF` | File data buffer (17 sectors) |
| `0x3F00–0x3F6B` | F18A/PICO9918 GPU workspace, when active |

### 80x24 text (V9938/V9958)

| Range | Contents |
| --- | --- |
| `0x0000–0x077F` | Name table |
| `0x1000–0x17FF` | Character pattern table |
| `0x2160` | PAB |
| `0x2300–0x23FF` | Filename/parameter buffer |
| `0x2400–0x34FF` | File data buffer (17 sectors) |
| `0x3F00–0x3F6B` | F18A/PICO9918 GPU workspace, when active |

### 80x26 text (V9938/V9958)

| Range | Contents |
| --- | --- |
| `0x0000–0x081F` | Name table |
| `0x1000–0x17FF` | Character pattern table |
| `0x2160` | PAB |
| `0x2300–0x23FF` | Filename/parameter buffer |
| `0x2400–0x34FF` | File data buffer (17 sectors) |
| `0x3F00–0x3F6B` | F18A/PICO9918 GPU workspace, when active |

### F18A/PICO9918 80x24 attribute text

| Range | Contents |
| --- | --- |
| `0x0000–0x077F` | Name table |
| `0x0800–0x0FFF` | Sprite pattern table |
| `0x0A00–0x0A7F` | Sprite attribute table (overlaps sprite patterns) |
| `0x1000–0x17FF` | Character pattern table |
| `0x1800–0x1F7F` | Position attribute table |
| `0x2160` | PAB |
| `0x2300–0x23FF` | Filename/parameter buffer |
| `0x2400–0x34FF` | File data buffer (17 sectors) |
| `0x3F00–0x3F6B` | GPU workspace, when active |

### F18A 80x30 attribute text

| Range | Contents |
| --- | --- |
| `0x0000–0x095F` | Name table |
| `0x0800–0x0FFF` | Sprite pattern table (overlaps the name table) |
| `0x0A00–0x0A7F` | Sprite attribute table |
| `0x1000–0x17FF` | Character pattern table |
| `0x1800–0x215F` | Position attribute table |
| `0x2160` | PAB |
| `0x2300–0x23FF` | Filename/parameter buffer |
| `0x2400–0x34FF` | File data buffer (17 sectors) |
| `0x3F00–0x3F6B` | GPU workspace, when active |

### PICO9918 80x48 attribute text

| Range | Contents |
| --- | --- |
| `0x0000–0x0EFF` | Name table |
| `0x0F00–0x0F7F` | Sprite attribute table |
| `0x1000–0x17FF` | Character and sprite pattern table |
| `0x1800–0x26FF` | Position attribute table |
| `0x2700` | PAB |
| `0x2900–0x29FF` | Filename/parameter buffer |
| `0x2A00–0x3AFF` | File data buffer (17 sectors) |
| `0x3F00–0x3F6B` | GPU workspace, when active |

### PICO9918 80x60 attribute text

| Range | Contents |
| --- | --- |
| `0x0000–0x12BF` | Name table |
| `0x1300–0x137F` | Sprite attribute table |
| `0x1380–0x263F` | Position attribute table |
| `0x2640` | PAB |
| `0x2800–0x2FFF` | Character and sprite pattern table |
| `0x3000–0x30FF` | Filename/parameter buffer |
| `0x3100–0x3CFF` | File data buffer (12 sectors) |
| `0x3F00–0x3F6B` | GPU workspace, when active |

## TMS9918A-compatible graphics modes

### Graphics 1 (tile graphics)

| Range | Contents |
| --- | --- |
| `0x0000–0x02FF` | Name table |
| `0x0300–0x037F` | Sprite attribute table |
| `0x0380–0x039F` | Color table |
| `0x0800–0x0FFF` | Character pattern and sprite pattern table |
| `0x2800–0x28FF` | Filename/parameter buffer |
| `0x2900–0x34FF` | File data buffer (12 sectors) |
| `0x3A00` | PAB |
| `0x3F00–0x3F6B` | GPU workspace, when active |

Graphics 1 is a tile mode. The character and sprite pattern tables intentionally
share `0x0800–0x0FFF`; use the tile and sprite APIs rather than pixel calls.

### Graphics 2 (bitmap graphics)

| Range | Contents |
| --- | --- |
| `0x0000–0x17FF` | Pattern (bitmap) table |
| `0x1800–0x1FFF` | Sprite pattern table |
| `0x2000–0x37FF` | Color table |
| `0x3800–0x3AFF` | Name table |
| `0x3B00–0x3CFF` | File data buffer (2 sectors) |
| `0x3D00–0x3DFF` | Filename/parameter buffer |
| `0x3E00` | PAB |
| `0x3F00–0x3F6B` | GPU workspace, when active |
| `0x3F80–0x3FFF` | Sprite attribute table |

The F18A/PICO9918 GPU workspace is kept clear of the Graphics 2 tables, so
GPU acceleration is available together with Graphics 2 sprites.

### Multicolor

| Range | Contents |
| --- | --- |
| `0x0000–0x07FF` | Pattern table |
| `0x0800–0x0AFF` | Name table |
| `0x1000–0x17FF` | Sprite pattern table |
| `0x1B00–0x1B7F` | Sprite attribute table |
| `0x2800–0x28FF` | Filename/parameter buffer |
| `0x2900–0x34FF` | File data buffer (12 sectors) |
| `0x3B00` | PAB |
| `0x3F00–0x3F6B` | GPU workspace, when active |

Multicolor has no color table; color comes from the four bytes of each
pattern definition.

## V9938/V9958 graphics modes

### Graphics 3

| Range | Contents |
| --- | --- |
| `0x0000–0x17FF` | Pattern (bitmap) table |
| `0x1800–0x1AFF` | Name table |
| `0x1C00–0x1CFF` | Filename/parameter buffer |
| `0x1D00` | PAB |
| `0x1E00–0x1FFF` | File data buffer (2 sectors) |
| `0x2000–0x37FF` | Color table |
| `0x3F00–0x3F6B` | GPU workspace, when active |

Graphics 3 uses the TMS9918A-compatible name/pattern/color layout but is
displayed by a V9938 or V9958. It does not use sprites.

### Graphics 4 and Graphics 5 (two pages)

| Range | Contents |
| --- | --- |
| `0x0000–0x69FF` | Page 0 bitmap |
| `0x7000–0x77FF` | Sprite pattern table |
| `0x7A00–0x7A7F` | Sprite attribute table |
| `0x8000–0xE9FF` | Page 1 bitmap |
| `0xEC00` | PAB |
| `0xEF00–0xEFFF` | Filename/parameter buffer |
| `0xF000–0xFDFF` | File data buffer (14 sectors) |

Both pages are 32 KB apart. ForceCommand currently requires the display page
and draw page to be the same. These modes use the V9938/V9958 palette, not a
VRAM color table.

### Graphics 6, Graphics 7, and YJK

| Range | Contents |
| --- | --- |
| `0x0000–0xD3FF` | Pattern/bitmap table |
| `0xD400` | PAB |
| `0xD500–0xD5FF` | Filename/parameter buffer |
| `0xD600–0xFBFF` | File data buffer (38 sectors) |

These modes use the V9938/V9958 palette. Graphics 7 and the three YJK modes use
one byte per pixel with a 256x212 bitmap; Graphics 6 is 512x212 with one byte
per two pixels. They do not use sprites in the ForceCommand API.

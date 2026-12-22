The Level 2 API wraps the TI Disk Memory Manager's "level 2" subprograms -- the
low-degree routines every mass-storage DSR exports through its BASIC call list.
These bypass PABs and record semantics entirely: files are treated as chains of
256-byte blocks, and whole volumes can be read, written, formatted, renamed,
protected, and navigated directory-by-directory.

Force Command builds the required Level-2 Parameter Block (LPEB) in scratchpad
RAM, locates the named subprogram on the card, and invokes it with the correct
workspace and CRU conventions.

## Core Concepts

### Parameters shared by all calls

| Parameter | Meaning |
| --------- | ------- |
| `crubase` | CRU base of the controller card (from `struct DeviceServiceRoutine.crubase` -- see [DSR API](dsr.md)). |
| `iocode` | 16-bit device descriptor produced by `path_to_iocode`: high byte = unit number (plus `>80` CPU-buffer flag, handled internally), low byte = family operation set (`>10` floppy/WDS-style, `>20` Myarc/SCSI, `>80` IDE, `>90` HDX). |
| `filename` | **Bare 10-character TI name only** -- no device prefix, no directory. Left-justified; the API pads it **in place with spaces** (buffers must be at least 11 bytes and writable). The directory must already be selected with `lvl2_setdir`. |

### AddInfo (file metadata block)

`lvl2_input*` and `lvl2_output*` exchange file metadata through the
`struct AddInfo` declared in `fc_api.h`:

```c
struct AddInfo {
  int  buffer;        // data buffer address (CPU; VDP-assigned for non-CPU variants)
  int  first_sector;  // 0-based block index within the file (in); total block count (out on info query)
  char flags;         // TI FDR attribute byte: bit0 program, bit1 internal, bit3 protected, bit7 variable
  char recs_per_sec;  // records per sector
  char eof_offset;    // byte offset of EOF within the last sector
  char rec_length;    // logical record length
  int  records;       // total record count -- BYTE-SWAPPED ("swizzled") TI FDR field
};
```

Two hard requirements:

1. The structure **must live in scratchpad RAM** (`>8300`-`>83FF`) -- FC passes
   it to the device as a one-byte offset from `>8300`. In practice, use a
   variable you have placed at a scratchpad address; FC's own callers use
   `>8320`. A pointer outside scratchpad silently corrupts the transfer.
2. It **may not be NULL** -- the calls read and write it unconditionally.

`records` mirrors the on-disk FDR word and is stored byte-swapped; apply a word
swap (`(x >> 8) | (x << 8)`) before using it.

### Return values

Every call returns a status byte: `0` = success. Non-zero values follow the
device family's conventions; the HFDC/Myarc/TIPI-style bits are:

| Bit | Value | Meaning |
| --- | ----- | ------- |
| 0 | `>0001` | no directory entry available (create failed, dir full) |
| 1 | `>0002` | file already exists |
| 2 | `>0004` | write protected |
| 3 | `>0008` | not found |
| 4 | `>0010` | file protected (attribute) |
| 5 | `>0020` | damaged file / CRC |
| 6 | `>0040` | end of file / beyond end |
| 7 | `>0080` | error (master bit) |

FC-injected codes to watch for: `0xFF` = operation not supported by the card
(no such level-2 subprogram) or insufficient VDP staging space; `0xFE` = path
too long for `lvl2_setdir` (> 39 characters).

### VDP vs CPU buffer variants

Devices that support the CPU-buffer convention (bit 7 of the unit byte --
TIPI, IDE, Myarc, Geneva, Horizon RAMDISK) transfer data directly between CPU
memory and the controller. On classic devices, the `_cpu` functions fall back
transparently: data is staged through FC's VDP file buffer (`>2400`, capacity
4352 bytes = 17 blocks) and copied for you. Plain `lvl2_input`/`lvl2_output`
**always** use the VDP buffer, and FC overwrites `addInfo->buffer` with the
VDP address; a block count greater than the staging capacity returns `0xFF`
without touching the device.

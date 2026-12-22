These functions manage the 32K banking registers of a **SAMS** memory
expansion (Sega Anthropomorphic SAMS compatible, as used by the Force Command
card). SAMS hardware divides CPU memory into sixteen 4K "slots" (`>0000`
through `>F000`), each of which can map any 4K **page** of installed memory (a
16 MB card has 4096 pages). Force Command uses SAMS to host its own banked
code, per-process memory, and a paging heap.

The public API provides raw page mapping and FC's linear page allocator:
`sams_map_page`, `sams_alloc_pages`, `sams_free_pages`, and
`sams_read_page`. See [Memory Map](../MemoryMap.md) for the layout and
allocation rules.

## Constants and Layout

| Item | Value |
| ---- | ----- |
| SAMS CRU base | `>1E00` (byte form; bit base `>F000`) |
| CRU bit 0 | map-register write enable -- every map write is bracketed by SBO/SBZ 0 |
| CRU bit 1 | mapper enable (RAM visible when set; console/ROM returns when cleared) |
| CRU bit 2 | wait-state control (set = fast / no wait states) |
| Map register for 4K block `n` | CRU byte address `>4000 + 2n` |
| Reserved pages | page 0 mapped at `>2000`, page 1 at `>3000`; allocation starts at page **2** |

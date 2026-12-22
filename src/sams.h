#ifndef SAMS_H
#define SAMS_H 1

#include "banking.h"

extern int sams_next_page;
extern int sams_total_pages;

// SAMS page currently mapped at >3000 (the active C stack page).
extern int sams_stack_page;

// Minimum number of 4K pages required at boot.
// 32 pages is 128K, the smallest SAMS card that was produced.
#define SAMS_MIN_PAGES 32

// determine how many SAMS pages are available, or 0 if no SAMS detected.
int init_sams();

// set default mappings back
inline void inl_map_page(int page, int location) {
  __asm__(
    "LI r12, >1E00\n\t"
    "SRL %0, 12\n\t"
    "SLA %0, 1\n\t"
    "SWPB %1\n\t"
    "SBO 0\n\t"
    "MOV %1, @>4000(%0)\n\t"
    "SBZ 0\n\t"
    "SWPB %1\n\t"
    :
    : "r"(location), "r"(page)
    : "r12");
}

// raw CPU-visible word of the mapper register for the 4K slot (>A000..>F000)
static inline unsigned int inl_read_mapper(int slot) {
  unsigned int word;
  __asm__ __volatile__(
    "LI r12, >1E00\n\t"
    "SBO 0\n\t"
    "MOV *%1, %0\n\t"
    "SBZ 0\n\t"
    : "=r"(word)
    : "r"(0x4000 + ((((unsigned int)slot) >> 12) << 1))
    : "r12");
  return word;
}

// page held by a mapper register word. The CPU sees the page byte-swapped, and a
// 1M card repeats it in both bytes, so mask to the installed page count.
static inline int inl_mapper_page(unsigned int word) {
  unsigned int page = ((word & 0xFF) << 8) | (word >> 8);
  return page & (sams_total_pages - 1);
}

// map a logical page number into the target address
void sams_map_page(int page, int addr);

// return first logical page number of allocated block of pages.
// or -1 if not enough pages are available.
int sams_alloc_pages(int count);

// frees highest pages back to system. If you allocated 3, and free 2, you still have your first page.
// returns new top page
int sams_free_pages(int count);

// read the SAMS page number currently mapped at a 4K-aligned slot address.
// Returns the page ID, or -1 if slot is not in range 0xA000-0xF000.
int sams_read_page(int slot);

struct SamsInformation {
  int next_page;
  int total_pages;
};

// memory info
void sys_sams_info(struct SamsInformation* info);

/**
 * Maps a physical SAMS page into a 4K CPU slot.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `page` | `int` | Physical page number, `0` to `sys_sams_info().total_pages - 1`. Bits the card does not have are dropped; the page is not checked. |
 * | `addr` | `int` | Any address in the target 4K block -- only the top four bits matter (`addr >> 12`). `0xE800` behaves as `0xE000`. |
 *
 * **Returns:** nothing; there is no error path. Any 4K block (`>0000`..`>F000`)
 * can be remapped, but mapping below `>A000` will almost certainly break your
 * running code and stack, and mapping at `>2000`/`>3000` disturbs FC's API
 * tables.
 *
 * **Details:**
 *
 * - Implemented as the hardware CRU sequence: enable map writes (SBO 0), write
 *   the page byte to the map register for that block, disable (SBZ 0). Because
 *   map registers are word-addressed, the write touches the neighboring slot's
 *   byte too -- map multi-block ranges in **ascending order** so each neighbor is
 *   rewritten correctly immediately after.
 * - FC's heap windowing and banked-call trampoline manipulate `>E000`/`>F000`
 *   and `>A000`/`>B000` behind your back. Do not `sams_map_page` into those
 *   slots while handles are live, or save/restore them around your own use (see
 *   [Memory Map](../MemoryMap.md#sams-page-assignment)).
 */
DECLARE_BANKED_VOID(sams_map_page, BANK(0), bk_map_page, (int page, int addr), (page, addr))
/**
 * Reserves `count` contiguous SAMS pages from FC's global page allocator.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `count` | `int` | Number of 4K pages to take. |
 *
 * **Returns:** the **first page number** of the reserved block. The allocator is
 * a pure bump pointer -- it **does not fail and never returns -1**: if you ask
 * for pages past the end of installed memory you get page numbers that map
 * nothing. Check capacity yourself with `sys_sams_info` (`next_page + count
 * <= total_pages`) before allocating.
 *
 * **Details:** `sams_free_pages` only unwinds the most recent allocation, so
 * treat this as stack discipline. FC's own allocations (process code/data banks)
 * share the same counter -- everything you allocate is reclaimed when your
 * process exits.
 */
DECLARE_BANKED(sams_alloc_pages, BANK(0), int, bk_alloc_pages, (int count), (count))
/**
 * Releases the `count` most recently allocated pages.
 *
 * **Parameters:** `count` pages to unwind.
 *
 * **Returns:** the new first-free page number (i.e. the updated allocator
 * position). There is no underflow check and no validation that you allocated
 * `count` -- freeing fewer pages than you took leaves the earlier pages claimed.
 */
DECLARE_BANKED(sams_free_pages, BANK(0), int, bk_free_pages, (int count), (count))
/**
 * Reads back the page currently mapped into a CPU slot. FC decodes the SAMS mapper register on every call, so the answer reflects the hardware, including mappings made directly by other code.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `slot` | `int` | Slot address: one of `0xA000`, `0xB000`, `0xC000`, `0xD000`, `0xE000`, `0xF000` (values inside the range behave as the containing 4K block). |
 *
 * **Returns:** the page id mapped there, or **-1** if `slot` is outside
 * `0xA000..0xF000`.
 *
 * **Details:** the value is read from the hardware on each call, not from a cache, so it stays correct after FC's bank trampoline, `resetSams`, or the heap windowing code. Pages above 255 are returned in full on cards that have them.
 *
 * ## Usage Notes
 *
 * - Save the existing mapping (`sams_read_page`) before remapping a slot, and
 *   restore it afterwards -- other code assumes the default layout: code in
 *   `>A000`/`>B000`, data `>C000`+, heap windows `>E000`/`>F000`.
 * - `sams_alloc_pages` + manual mapping is the right tool for big flat buffers
 *   (screen captures, data logs): allocate N contiguous pages, map one on
 *   demand, index within the 4K window.
 * - The heap handles are the right tool for many small variable-lifetime
 *   objects.
 *
 * ## See Also
 *
 * - [System Information API](sys.md) -- `sys_sams_info` for capacity checks.
 * - [Memory Map](../MemoryMap.md) -- the CPU, VDP, and SAMS layout.
 */
DECLARE_BANKED(sams_read_page, BANK(0), int, bk_read_page, (int slot), (slot))
/**
 * Reports the state of FC's SAMS page allocator.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `info` | `struct SamsInformation*` | Destination (declared in `fc_api.h`). |
 *
 * **Returns:** nothing.
 *
 * ```c
 * struct SamsInformation {
 *   int next_page;    // next unallocated physical page (bump pointer)
 *   int total_pages;  // pages detected in the expansion (0 = no SAMS)
 * };
 * ```
 *
 * **Details:** pages 0 and 1 are reserved (FC's `>2000`/`>3000` tables), and FC
 * has already carved out its own banks and this process's code/data pages below
 * `next_page`. Free capacity for your program is therefore
 * `total_pages - next_page` pages; check before `sams_alloc_pages` (which never
 * fails on its own). See [SAMS API](sams.md).
 *
 * ## See Also
 *
 * - [SAMS Memory API](sams.md) -- allocation and mapping.
 * - [DSR API](dsr.md) -- device records and file I/O.
 */
DECLARE_BANKED_VOID(sys_sams_info, BANK(0), bk_sams_info, (struct SamsInformation* info), (info))

#endif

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

DECLARE_BANKED_VOID(sams_map_page, BANK(0), bk_map_page, (int page, int addr), (page, addr))
DECLARE_BANKED(sams_alloc_pages, BANK(0), int, bk_alloc_pages, (int count), (count))
DECLARE_BANKED(sams_free_pages, BANK(0), int, bk_free_pages, (int count), (count))
DECLARE_BANKED(sams_read_page, BANK(0), int, bk_read_page, (int slot), (slot))
DECLARE_BANKED_VOID(sys_sams_info, BANK(0), bk_sams_info, (struct SamsInformation* info), (info))

#endif

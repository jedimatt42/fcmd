#include "banking.h"
#define MYBANK BANK(14)

#include "main.h"
#include "terminal.h"
#include "commands.h"
#include "runext.h"
#include "parsing.h"
#include "strutil.h"
#include "dsrutil.h"
#include "lvl2.h"
#include "terminal.h"
#include "variables.h"
#include "globals.h"
#include "sams.h"
#include "setupScreen.h"
#include "detect_vdp.h"
#include "runScript.h"
#include "procinfo.h"
#include "f18a_gpu.h"
#include "fileblocks.h"
#include <vdp.h>
#include <conio.h>

int loadExecutable(const char* ext, int* cmd_type);
int loadFromPath(const char *ext, const char *entry, int* cmd_type);
int loadFlatFormat(struct DeviceServiceRoutine* dsr, int iocode, char* filename, struct AddInfo* addInfoPtr);
int prepareMemory();
int checkFormat(struct DeviceServiceRoutine* dsr, int iocode, char* filename, struct AddInfo* addInfoPtr, int* pages);
int loadPagedFormat(struct DeviceServiceRoutine* dsr, int iocode, char* filename, struct AddInfo* addInfoPtr, int pages);


#define BIN FC_EXE_MAGIC
#define SCREEN_SAFE 0xFCFC
#define SCRIPT 0x0001

#define FMT_ERR -1
#define FMT_EXE 1
#define FMT_SAMS 2

/* Bit 15 of the sams word marks the extended header. */
#define FCH_EXT 0x8000

struct FCProgramHeader {
  int magic;
  int sams;
  int safe;
  int start;
  int gpu_blob_block;
  int gpu_blob_length;
};

static int gpu_blob_block;
static int gpu_blob_length;

#define SAMS_REG(x) *((volatile int*)(0x4000 + (x << 1)))

/*
 * Record the pages the SAMS mapper is actually using. sams_map_shadow only
 * tracks mappings made through sams_map_page(); Expanse's bank switches write
 * the mapper registers directly, so the shadow can name a page that is no
 * longer mapped. The mapper register holds the page in its high byte.
 */
void __attribute__((noinline)) snapshotSAMS(int* snapshot) {
  for(int i=0; i<6; i++) {
    int reg;
    __asm__(
        "LI r12, >1E00\n\t"
        "SBO 0\n\t"
        "MOV *%1, %0\n\t"
        "SBZ 0\n\t"
        : "=r"(reg)
        : "r"(0x4014 + (i << 1))
        : "r12");
    snapshot[i] = ((unsigned int)reg) >> 8;
  }
}

void __attribute__((noinline)) restoreSAMS(int* snapshot) {
  for(int i=0; i<6; i++) {
    bk_map_page(snapshot[i], 0xA000 + (i << 12));
  }
}

/*
 * Allocate one SAMS page for an executable's private C stack. The page is
 * mapped at >3000 just before the program is entered, so the shell's page 1
 * stays intact.
 */
static int allocateStackPage() {
  if (sams_next_page + 1 > sams_total_pages) {
    tputs_rom("Not enough SAMS pages for program stack\n");
    return -1;
  }
  return bk_alloc_pages(1);
}

int handleExecutable(char *ext)
{
  int cmd_type = 0;
  int err = 0;
  int gpu_pushed = 0;
  struct GpuFrame gpu_frame;

  // The ProcInfo for this level lives on the caller's stack page. It is
  // valid while loading, but not while a child executable runs on its own
  // page. The active copy is kept in page 0.
  struct ProcInfo* parentProc = procInfoPtr;
  struct ProcInfo procInfo;
  procInfo.prev = 0; // unused; context restore is explicit in this function
  procInfo.base_page = 0;
  procInfo.exit_sp = 0;
  procInfo.exit_resume = 0;
  procInfo.exit_status = 0;
  procInfo.exit_active = 0;
  procInfo.exit_page = 0;
  procInfo.ret_addr = 0;
  procInfo.stack_page = -1;
  procInfo.saved_r12 = 0;
  procInfoPtr = &procInfo;

  int samsSnapshot[6];
  snapshotSAMS(samsSnapshot);

  err = loadExecutable(ext, &cmd_type);

  if (err) {
    tputs_rom("unknown command: ");
    bk_tputs_ram(ext);
    bk_tputc('\n');
    if (procInfo.base_page != 0) {
      bk_free_pages(sams_next_page - procInfo.base_page);
    }
    restoreSAMS(samsSnapshot);
    procInfoPtr = parentProc;
    return err;
  }

  if (cmd_type == BIN) {
    /*
     * setupScreen can relocate the filesystem buffers. Remember where the
     * loader put the GPU blob before calling it.
     */
    unsigned int gpu_blob_vram = vdp_filesystem_file_buffer & 0x3FFF;

    int stackPage = allocateStackPage();
    if (stackPage < 0) {
      bk_free_pages(sams_next_page - procInfo.base_page);
      restoreSAMS(samsSnapshot);
      procInfoPtr = parentProc;
      return 1;
    }
    procInfo.stack_page = stackPage;

    identify_callback old_hook = bk_get_identify_hook();
    int restoreDisplay = *(volatile int*)0xA004;
    int old_nTitleLine = nTitleLine;
    int old_oldcolors = conio_scrnCol;
    if (restoreDisplay != SCREEN_SAFE) {
      // turn bar off, cause app is using the full screen.
      nTitleLine = 0;
      bk_setupScreenEx(displayWidth, displayHeight);
    }

    /*
     * The GPU blob was read into the filesystem file buffer by the loader.
     * Push it after setupScreen so a mode change cannot discard a freshly
     * allocated blob. gpu_push saves the current free pointer/entry even if
     * it fails, so pop always restores the parent's state.
     */
    if (gpu_blob_length > 0) {
      bk_gpu_push(gpu_blob_vram, gpu_blob_length, &gpu_frame);
      gpu_pushed = 1;
    }

    // The parent's hook lives in the parent's code pages, which are not mapped
    // while the child runs. Do not leave a dangling callback installed.
    bk_set_identify_hook(0);

    // Keep the active context resident while the executable's stack page is
    // mapped. Always save the resident context on the caller's (currently
    // mapped) stack page; it may belong to an outer executable even when the
    // immediate caller is a script.
    struct ProcInfo parentActive = activeProcInfo;
    activeProcInfo = procInfo;
    procInfoPtr = &activeProcInfo;

    // Go to bank 0 to actually launch so API tables are visible.
    err = bk_runExecutable(ext);

    // Reclaim the child's GPU allocation. The parent's code is still resident
    // below the child's frame; gpu_pop only restores the free pointer/entry.
    if (gpu_pushed) {
      bk_gpu_pop(&gpu_frame);
      gpu_pushed = 0;
    }

    // run_external() has restored the parent page at >3000. Put the resident
    // context back for the outer executable, if any.
    activeProcInfo = parentActive;
    procInfoPtr = parentProc;

    if (restoreDisplay != SCREEN_SAFE) {
      conio_scrnCol = old_oldcolors;
      nTitleLine = old_nTitleLine;
      // The program did not promise to leave the screen usable. Rebuild the
      // VDP state completely before restoring ForceCommand's display mode.
      bk_vdp_full_init();
      bk_setupScreenEx(displayWidth, displayHeight);
    } else {
      // The program left the display usable but may have changed the colors.
      // Restore the user's colors without clearing the program's screen.
      conio_scrnCol = old_oldcolors;
      if (displayWidth == 80 && vdp_type == VDP_F18A) {
        VDP_SET_REGISTER(VDP_REG_COL, BACKGROUND);
      } else {
        VDP_SET_REGISTER(VDP_REG_COL, FOREGROUND << 4 | BACKGROUND);
      }
    }

    if (err) {
      tputs_rom("error result: ");
      bk_tputs_ram(bk_uint2str(err));
      bk_tputc('\n');
    }

    bk_free_pages(sams_next_page - procInfo.base_page);
    // restore previous sams registers for upper memory expansion
    restoreSAMS(samsSnapshot);
    // Only now are the caller's code pages mapped again, so its callback
    // address is safe to install.
    bk_set_identify_hook(old_hook);
  }
  procInfoPtr = parentProc;
  return err;
}

char* str_token_next(char* dst, char* str, int delim) {
  // return the pointer to the character after the delim following token in original string:str
  // copies token into dst.
  // returns 0 if no following string
  if (!str) {
    dst[0] = 0;
    return 0;
  }

  int i = 0;
  while (str[i] != 0 && str[i] != delim) {
    dst[i] = str[i];
    i++;
  }
  dst[i] = 0;

  char* next = &(str[i]);
  if (*next == delim) {
    return next + 1;
  }
  return 0;
}

int loadExecutable(const char* ext, int* cmd_type) {
  // allow ext to be fully qualified path to command
  if (!loadFromPath(ext, 0, cmd_type)) {
    return 0;
  }

  // look in current directory second, always... regardless of PATH
  if (!loadFromPath(ext, currentPath, cmd_type)) {
    return 0;
  }

  char path[MAX_VAR_VAL + 1];
  if (bk_vars_get(str2ram("PATH"), path, sizeof(path))) {
    char entry[64];
    char *cursor = str_token_next(entry, path, ';');
    // ensure '.' at end of path entry
    if (!bk_str_endswith(entry, str2ram("."))) {
      bk_strcat(entry, str2ram("."));
    }

    while(entry[0]) {
      if (!loadFromPath(ext, entry, cmd_type)) {
	  return 0;
      }
      cursor = str_token_next(entry, cursor, ';');
    }
    return 1;
  }
  return 1;
}

void setDsrAndPath(const char* ext, const char* entry, struct DeviceServiceRoutine** dsr, char* path) {
  char fullname[256];
  fullname[0] = 0;
  if (entry != 0) {
    bk_strcpy(fullname, entry);
  }
  bk_strcat(fullname, ext);
  bk_parsePathParam(fullname, dsr, path, PR_REQUIRED);
}

void clearAddInfo(struct AddInfo* addInfoPtr) {
  addInfoPtr->first_sector = 0;
  addInfoPtr->eof_offset = 0;
  addInfoPtr->flags = 0;
  addInfoPtr->rec_length = 0;
  addInfoPtr->records = 0;
  addInfoPtr->recs_per_sec = 0;
}

int loadFromPath(const char *ext, const char *entry, int* cmd_type) {
  struct DeviceServiceRoutine *dsr = 0;
  char path[256];

  gpu_blob_block = 0;
  gpu_blob_length = 0;

  setDsrAndPath(ext, entry, &dsr, path);
  if (!dsr) {
    return 1;
  }

  if (bk_runScript(dsr, path)) {
    *cmd_type = SCRIPT;
    return 0;
  }

  unsigned int iocode = bk_path2iocode(path);

  int parent_idx = bk_lindexof(path, '.', bk_strlen(path) - 1);
  char filename[11];
  bk_strncpy(filename, path + parent_idx + 1, 10);
  path[parent_idx + 1] = 0x00;

  bk_lvl2_setdir(dsr->crubase, iocode, path);

  // AddInfo must be in scratchpad
  struct AddInfo *addInfoPtr = (struct AddInfo *)0x8320;
  clearAddInfo(addInfoPtr);

  unsigned int err = bk_lvl2_input(dsr->crubase, iocode, filename, 0, addInfoPtr);
  if (err) {
    return 1;
  }

  // Check the type is PROGRAM
  int type = (addInfoPtr->flags & 0x03);
  if (type) {
    *cmd_type = BIN;
    int pages = 0;
    int format = checkFormat(dsr, iocode, filename, addInfoPtr, &pages);
    if (format == FMT_EXE) {
      return loadFlatFormat(dsr, iocode, filename, addInfoPtr);
    } else if (format == FMT_SAMS) {
      return loadPagedFormat(dsr, iocode, filename, addInfoPtr, pages);
    }
  }
  return 1;
}

int checkFormat(struct DeviceServiceRoutine* dsr, int iocode, char* filename, struct AddInfo* addInfoPtr, int* pages) {
  if (addInfoPtr->first_sector == 0) {
    tputs_rom("error, file is empty.\n");
    return FMT_ERR;
  }
  // peek at first block FC header
  addInfoPtr->first_sector = 0;
  int err = bk_lvl2_input(dsr->crubase, iocode, filename, 1, addInfoPtr);
  if (err) {
    tputs_rom("error reading file: ");
    bk_tputs_ram(bk_uint2hex(err));
    bk_tputc('\n');
    return FMT_ERR;
  }
  // just after the AddInfo in scratchpad
  struct FCProgramHeader header;
  bk_vdp_filesystem_memread(addInfoPtr->buffer, (char*)&header,
                            sizeof(struct FCProgramHeader));

  if (header.magic != BIN) {
    // not an FC 3.x executable
    return FMT_ERR;
  }

  int extended = (header.sams & FCH_EXT) != 0;
  int page_count = header.sams & 0x7FFF;

  gpu_blob_block = 0;
  gpu_blob_length = 0;
  if (extended) {
    int block = header.gpu_blob_block;
    int length = header.gpu_blob_length;
    /*
     * Zero fields mean there is no blob. Ignore a malformed descriptor rather
     * than reading a stale filesystem buffer later.
     */
    if (block > 0 && length > 0 &&
        length <= GPU_MAX_BLOB && ((length + 255) >> 8) <= 255) {
      gpu_blob_block = block;
      gpu_blob_length = length;
    }
  }

  if (page_count == 0) {
    *pages = 6;
    return FMT_EXE;
  } else {
    *pages = page_count;
    return FMT_SAMS;
  }
}

int allocatePages(int pages) {
  if (sams_next_page + pages > sams_total_pages) {
    tputs_rom("Not enough SAMS pages remaining\n");
    return 1;  // don't allow nested execution if we don't have space
  }
  int pageStart = bk_alloc_pages(pages);
  procInfoPtr->base_page = pageStart;
  if (pageStart == -1) {
    tputs_rom("Failed to allocate SAMS pages\n");
    return 1; // no more pages, fail the same way
  }
  return 0;
}

/* return true if there is a problem preparing memory */
int prepareMemory() {
  if (allocatePages(6)) {
    return 1;
  }
  // should be good to map upper memory expansion to the new pages.
  for (int i = 0; i < 6; i++) {
    bk_map_page(procInfoPtr->base_page + i, 0xA000 + (i * 0x1000));
  }
  return 0;
}

int loadPagedFormat(struct DeviceServiceRoutine* dsr, int iocode, char* filename, struct AddInfo* addInfoPtr, int pages) {
  clearAddInfo(addInfoPtr);
  bk_lvl2_input_cpu(dsr->crubase, iocode, filename, 0, addInfoPtr);

  int totalBlocks = addInfoPtr->first_sector;
  if (gpu_blob_block > 0 && gpu_blob_block < totalBlocks) {
    totalBlocks = gpu_blob_block;
  }
  int extraPages = (totalBlocks >> 4) - pages;
  if (extraPages < 4) {
    // ensure we have at least enough pages to fill upper memory expansion
    extraPages = 4;
  }
  if (allocatePages(pages + extraPages)) {
    return 1;
  }

  int blockId = 0;
  int page = 0;
  while(page < pages) {
    // every other page goes into A000 or B000
    int loadAddr = 0xA000 + ((page & 1) << 12);
    bk_map_page(procInfoPtr->base_page + page, loadAddr);
    bk_read_file_blocks(dsr, iocode, filename, addInfoPtr, blockId, 16, loadAddr);
    blockId += 16;
    page++;
  }
  // expect the first 2 pages mapped in
  bk_map_page(procInfoPtr->base_page, 0xA000);
  if (pages > 1) {
    bk_map_page(procInfoPtr->base_page + 1, 0xB000);
  }

  // then load the remaining data/bss blocks from disk
  //   totalBlocks - blockId -> 0xC000
  int cpuAddr = 0xC000;
  while(blockId < totalBlocks) {
    bk_map_page(procInfoPtr->base_page + page, cpuAddr);
    bk_read_file_blocks(dsr, iocode, filename, addInfoPtr, blockId, 16, cpuAddr);
    blockId += 16;
    
    if (cpuAddr != 0xF000) {
      cpuAddr += 0x1000;
    }
    page++;
  }
  // pad the upper 16K out with sams pages if the exe is doesn't
  // fill the space.
  while(page < (pages + 4)) {
    bk_map_page(procInfoPtr->base_page + page, cpuAddr);
    cpuAddr += 0x1000;
    page++;
  }

  if (gpu_blob_length > 0 && gpu_blob_block > 0) {
    int blocks = (gpu_blob_length + 255) >> 8;
    if (gpu_blob_length > GPU_MAX_BLOB || blocks > 255) {
      gpu_blob_length = 0;
    } else {
      clearAddInfo(addInfoPtr);
      addInfoPtr->first_sector = gpu_blob_block;
      if (bk_lvl2_input(dsr->crubase, iocode, filename, blocks, addInfoPtr)) {
        gpu_blob_length = 0;
      }
    }
  }

  return 0;
}

int loadFlatFormat(struct DeviceServiceRoutine *dsr, int iocode, char *filename, struct AddInfo *addInfoPtr) {
  if (prepareMemory()) {
    return 1;
  }
  // need to repair ?addInfo? to state before reading the first block
  clearAddInfo(addInfoPtr);
  bk_lvl2_input_cpu(dsr->crubase, iocode, filename, 0, addInfoPtr);

  int totalBlocks = addInfoPtr->first_sector;
  // The GPU blob is appended after the CPU image; do not load it as code.
  if (gpu_blob_block > 0 && gpu_blob_block < totalBlocks) {
    totalBlocks = gpu_blob_block;
  }
  // Allow the file to be larger, but only load the first 24K.
  if (totalBlocks > 96) {
    totalBlocks = 96;
  }

  int err = bk_read_file_blocks(dsr, iocode, filename, addInfoPtr, 0,
                                totalBlocks, 0xA000);
  if (err) {
    tputs_rom("error reading file: ");
    bk_tputs_ram(bk_uint2hex(err));
    bk_tputc('\n');
    return 1;
  }

  if (gpu_blob_length > 0 && gpu_blob_block > 0) {
    int blocks = (gpu_blob_length + 255) >> 8;
    if (gpu_blob_length > GPU_MAX_BLOB || blocks > 255) {
      gpu_blob_length = 0;
    } else {
      clearAddInfo(addInfoPtr);
      addInfoPtr->first_sector = gpu_blob_block;
      if (bk_lvl2_input(dsr->crubase, iocode, filename, blocks, addInfoPtr)) {
        gpu_blob_length = 0;
      }
    }
  }
  return 0;
}

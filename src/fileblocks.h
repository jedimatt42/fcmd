#ifndef _FILEBLOCKS_H
#define _FILEBLOCKS_H 1

#include "banking.h"
#include "lvl2.h"

/*
 * Read a run of 256-byte file blocks into CPU memory. The VDP file buffer is
 * smaller in the 48/60-row text layouts, so split the request into chunks that
 * fit instead of requiring the caller to know the current buffer size.
 */
int read_file_blocks(struct DeviceServiceRoutine* dsr, int iocode,
                     char* filename, struct AddInfo* addInfoPtr,
                     int startBlock, int blockCount, int dest);

DECLARE_BANKED(read_file_blocks, BANK(5), int, bk_read_file_blocks,
               (struct DeviceServiceRoutine* dsr, int iocode, char* filename,
                struct AddInfo* addInfoPtr, int startBlock, int blockCount,
                int dest),
               (dsr, iocode, filename, addInfoPtr, startBlock, blockCount, dest))

#endif

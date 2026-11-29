#include "banks.h"
#define MYBANK BANK(5)

#include "fileblocks.h"
#include "lvl2.h"

int read_file_blocks(struct DeviceServiceRoutine* dsr, int iocode,
                     char* filename, struct AddInfo* addInfoPtr,
                     int startBlock, int blockCount, int dest) {
  int maxBlocks = vdp_filesystem_file_buffer_size >> 8;
  if (maxBlocks < 1) {
    maxBlocks = 1;
  }
  while (blockCount > 0) {
    int count = blockCount > maxBlocks ? maxBlocks : blockCount;
    addInfoPtr->first_sector = startBlock;
    addInfoPtr->buffer = dest;
    int err = bk_lvl2_input_cpu(dsr->crubase, iocode, filename, count, addInfoPtr);
    if (err) {
      return err;
    }
    startBlock += count;
    dest += count << 8;
    blockCount -= count;
  }
  return 0;
}

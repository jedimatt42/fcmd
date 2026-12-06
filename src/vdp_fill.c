#include "banks.h"
#define MYBANK BANK(16)

#include "f18a_gpu.h"

/* Minimum run length where the GPU fill handshake is amortized. */
#define VDP_GPU_FILL_MIN 24

int vdp_fill_fast(unsigned int addr, int value, int count) {
    if (count < VDP_GPU_FILL_MIN) return 0;
    return bk_f18a_gpu_blkfill(addr, value, (unsigned int)count);
}

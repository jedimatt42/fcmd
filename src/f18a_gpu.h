#ifndef _F18A_GPU_H
#define _F18A_GPU_H 1

#include "banking.h"

/*
 * ForceCommand owns the F18A GPU GRAM. The base image is copied to >4000
 * after F18A/PICO9918 detection and mode setup, in text and graphics modes
 * alike. It is staged in VRAM at >3F30; the bootstrap is at >3F10.
 *
 *   >4000  IDLE
 *   >4002  >FC01 magic
 *   >4004  reserved
 *   >4006  host BLKCPY entry (sets done, idles)
 *   >4014  GPU-callable BLKCPY entry (returns via R11)
 *   >4018  BLKCPY core
 *   >403C  first free address
 *   >4700-47FF  GPU stack reserve, R15 = >47FE
 */
#define GPU_BASE_ADDR     0x4000
#define GPU_BASE_MAGIC    0xFC01
#define GPU_HOST_BLKCPY   0x4006
#define GPU_CALL_BLKCPY   0x4014
#define GPU_BLKCPY_CORE   0x4018
#define GPU_FREE_INIT     0x403C
#define GPU_BASE_LEN      0x003C
#define GPU_BASE_STAGE_ADDR 0x3F30
#define GPU_BOOT_ADDR     0x3F10
#define GPU_BOOT_LEN      0x0020
#define GPU_STACK_TOP     0x47FE
#define GPU_STACK_LIMIT   0x4700
#define GPU_MAX_BLOB      (GPU_STACK_LIMIT - GPU_FREE_INIT)

/*
 * CPU-accessible GPU mailbox in VRAM.
 *
 *   >3F00        unused
 *   >3F01        BLKCPY flags / app function ID
 *   >3F02-0D     args / BLKCPY source, destination, length
 *   >3F0E        done: 0 = busy, >FF = done
 *   >3F0F        status: 0 = OK
 *   >3F10        BLKCPY fill byte / scratch
 *   >3F1E-1F     app blob base (R14)
 *   >3F20-2F     return block
 */
#define GPU_PARAMS        0x3F00
#define GPU_FLAGS         0x3F01
#define GPU_ARG0          0x3F02
#define GPU_ARG1          0x3F04
#define GPU_ARG2          0x3F06
#define GPU_ARG3          0x3F08
#define GPU_ARG4          0x3F0A
#define GPU_ARG5          0x3F0C
#define GPU_DONE          0x3F0E
#define GPU_STATUS        0x3F0F
#define GPU_FILLBYTE      0x3F10
#define GPU_APP_BASE      0x3F1E
#define GPU_RETURN        0x3F20

/* The only built-in base vector is BLKCPY. */
#define F18A_GPU_BLKCPY   0

/* Public API results use the graphics error codes from graphics.h. */
struct F18aGpuInfo {
    int version;
    unsigned int free_addr;
    unsigned int vector_table;
    unsigned int user_vector_table;
};

/*
 * Argument block for a compiled GPU routine. func is copied to >3F01;
 * arg[0..5] to >3F02-0D; result[0..5] is read from >3F20-2F.
 */
struct GpuCall {
    unsigned char func;
    unsigned char status;
    unsigned int arg[6];
    unsigned int result[6];
};

/* A saved GPU allocation frame: free pointer and current app entry. */
struct GpuFrame {
    unsigned int free_addr;
    unsigned int entry;
};

/* Public API: callable from external programs through the ForceCommand API. */
int f18a_gpu_info(struct F18aGpuInfo* info);
int f18a_gpu_copy(unsigned int src, unsigned int dst, unsigned int len);
int f18a_gpu_fill(unsigned int dst, int value, unsigned int len);
int f18a_gpu_exec(int vector, int flags, unsigned int src, unsigned int dst,
                  unsigned int len);
int f18a_gpu_call(struct GpuCall* call);

/* Internal support in bank 7. */
int f18a_gpu_init(void);
int f18a_gpu_ready(void);
void f18a_gpu_restore_lock(void);
int f18a_gpu_blkcpy_raw(unsigned int src, unsigned int dst, unsigned int len,
                        int flags);
unsigned int f18a_gpu_get_free(void);
unsigned int f18a_gpu_get_entry(void);
int gpu_push(unsigned int vram_src, unsigned int len, struct GpuFrame* frame);
void gpu_pop(struct GpuFrame* frame);
void f18a_gpu_blkcpy(unsigned int src, unsigned int dst, unsigned int len);
int f18a_gpu_blkfill(unsigned int dst, int value, unsigned int len);
int vdp_fill_fast(unsigned int addr, int value, int count);

#ifdef MYBANK
/* Public API lives in bank 0, which is the API bank. */
/**
 * Fills the caller's structure with the GPU base magic, first free GPU GRAM
 * address, host `BLKCPY` entry, and current executable's app entry.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `info` | `struct F18aGpuInfo*` | Destination record (see the layout above). |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_INVALID` (null `info`), `GFX_ERR_UNSUPPORTED`,
 * or `GFX_ERR_BUSY`.
 */
DECLARE_BANKED(f18a_gpu_info, BANK(0), int, bk_f18a_gpu_info, (struct F18aGpuInfo* info), (info))
/**
 * Copies `len` bytes of VRAM from `src` to `dst` using the GPU's `BLKCPY`
 * routine.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `src` | `int` | (unsigned) source VRAM address. |
 * | `dst` | `int` | (unsigned) destination VRAM address. |
 * | `len` | `int` | (unsigned) byte count; must be > 0. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_UNSUPPORTED` (no F18A-compatible VDP),
 * `GFX_ERR_BUSY` (the GPU did not finish before the timeout), or
 * `GFX_ERR_RANGE`.
 *
 * **Details:** both ranges must lie entirely inside the normal 16 KB VRAM range
 * (`>0000`..`>3FFF`); zero-length and ranges that cross `>3FFF` are rejected.
 * The copy runs synchronously -- the call waits for the GPU to go idle before
 * returning.
 */
DECLARE_BANKED(f18a_gpu_copy, BANK(0), int, bk_f18a_gpu_copy, (unsigned int src, unsigned int dst, unsigned int len), (src, dst, len))
/**
 * Fills `len` bytes of VRAM with one byte value using `BLKCPY` fill mode.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `dst` | `int` | (unsigned) destination VRAM address. |
 * | `value` | `int` | Fill byte, 0..255. |
 * | `len` | `int` | (unsigned) byte count; must be > 0. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_UNSUPPORTED`, `GFX_ERR_BUSY`, or
 * `GFX_ERR_RANGE` (value outside 0..255, or a range outside normal VRAM).
 */
DECLARE_BANKED(f18a_gpu_fill, BANK(0), int, bk_f18a_gpu_fill, (unsigned int dst, int value, unsigned int len), (dst, value, len))
/**
 * Stages the standard `BLKCPY` parameter block and runs it.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `vector` | `int` | Must be `F18A_GPU_BLKCPY` (0). |
 * | `flags` | `int` | 0 = copy, nonzero = fill. |
 * | `src` | `int` | (unsigned) source VRAM address. |
 * | `dst` | `int` | (unsigned) destination VRAM address. |
 * | `len` | `int` | (unsigned) byte count. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_UNSUPPORTED` (vector other than
 * `F18A_GPU_BLKCPY`, or no F18A-compatible VDP), `GFX_ERR_BUSY`, or
 * `GFX_ERR_RANGE`.
 *
 * **Details:** the source and destination ranges are validated exactly as in
 * `f18a_gpu_copy()`.
 */
DECLARE_BANKED(f18a_gpu_exec, BANK(0), int, bk_f18a_gpu_exec, (int vector, int flags, unsigned int src, unsigned int dst, unsigned int len), (vector, flags, src, dst, len))
/**
 * Runs the current executable's compiled GPU routine.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `call` | `struct GpuCall*` | Function ID, arguments, and result buffer. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_INVALID` (null `call`), `GFX_ERR_UNSUPPORTED`
 * (no active app entry, or no F18A-compatible VDP), or `GFX_ERR_BUSY` (the GPU
 * did not report completion before the timeout). If the GPU routine writes a
 * nonzero status byte, that status is returned instead of `GFX_OK`.
 *
 * **Details:** writes `func` to `>3F01`, `arg[0..5]` to `>3F02-0D`, the blob base
 * to `>3F1E`, clears done/status, unlocks the F18A, triggers the current app
 * entry, polls `>3F0E`, then reads `>3F0F` into `status` and the return block
 * into `result[0..5]`.
 *
 * ## Gotchas
 *
 * - On F18A/PICO9918 hardware the public GPU calls work in every supported text
 *   layout and in the TMS9918A-compatible graphics modes (Graphics 1,
 *   Graphics 2, and Multicolor); Force Command installs the GPU base during each
 *   mode setup. On other VDPs the calls return `GFX_ERR_UNSUPPORTED`.
 * - Force Command reserves VRAM `>3F00-3F6B` for the GPU workspace. Graphics 2
 *   rearranges its sprite patterns, name table, PAB, and buffers so that range
 *   stays clear; do not use it for application data in a mode that advertises
 *   `GFX_CAP_F18A_GPU`.
 * - In graphics and standard text modes Force Command re-locks the F18A after
 *   each public GPU call. The enhanced F18A/PICO9918 text layouts remain
 *   unlocked because their attributes and GPU scroll use the enhanced registers.
 * - GPU routines address only the normal 16 KB of VRAM. `>4000` and above is
 *   GPU GRAM, not accessible through `f18a_gpu_copy()`/`f18a_gpu_fill()`.
 * - The calls are synchronous: Force Command triggers the GPU and polls for
 *   completion before returning, so they consume CPU time proportional to the
 *   byte count.
 * - There is no clipping or wrap-around: a copy/fill range that would run past
 *   `>3FFF` is rejected rather than truncated.
 * - `f18a_gpu_call` needs an executable with a compiled GPU blob. Without a
 *   blob, `user_vector_table` is 0 and `f18a_gpu_call` returns
 *   `GFX_ERR_UNSUPPORTED`.
 * - The GPU base is installed by Force Command's F18A/PICO9918 mode setup in
 *   both text and TMS9918A-compatible graphics modes. In the ForceCommand shell,
 *   run `f18a` before a program that uses the GPU; otherwise the F18A personality
 *   is not selected, `gfx_get_info` does not report `GFX_CAP_F18A_GPU`, and the
 *   GPU calls return `GFX_ERR_UNSUPPORTED`.
 * - PICO9918 reports `VDP_PICO9918` but is F18A-compatible; test for either
 *   `VDP_F18A` or `VDP_PICO9918` before using the GPU API.
 *
 * ## See Also
 *
 * - [Graphics API](gfx.md) for `gfx_get_info()`, `GFX_CAP_F18A_GPU`, and the
 *   drawing calls available in the same F18A/PICO9918 modes.
 * - [Video / VDP API](vdp.md) for register-level VRAM access on non-F18A
 *   hardware.
 */
DECLARE_BANKED(f18a_gpu_call, BANK(0), int, bk_f18a_gpu_call, (struct GpuCall* call), (call))

/* Internal helpers live in bank 7. */
DECLARE_BANKED(f18a_gpu_init, BANK(7), int, bk_f18a_gpu_init, (), ())
DECLARE_BANKED(f18a_gpu_ready, BANK(7), int, bk_f18a_gpu_ready, (), ())
DECLARE_BANKED_VOID(f18a_gpu_restore_lock, BANK(7), bk_f18a_gpu_restore_lock, (), ())
DECLARE_BANKED(f18a_gpu_blkcpy_raw, BANK(7), int, bk_f18a_gpu_blkcpy_raw, (unsigned int src, unsigned int dst, unsigned int len, int flags), (src, dst, len, flags))
DECLARE_BANKED(f18a_gpu_get_free, BANK(7), unsigned int, bk_f18a_gpu_get_free, (), ())
DECLARE_BANKED(f18a_gpu_get_entry, BANK(7), unsigned int, bk_f18a_gpu_get_entry, (), ())
DECLARE_BANKED(gpu_push, BANK(7), int, bk_gpu_push, (unsigned int vram_src, unsigned int len, struct GpuFrame* frame), (vram_src, len, frame))
DECLARE_BANKED_VOID(gpu_pop, BANK(7), bk_gpu_pop, (struct GpuFrame* frame), (frame))
DECLARE_BANKED_VOID(f18a_gpu_blkcpy, BANK(7), bk_f18a_gpu_blkcpy, (unsigned int src, unsigned int dst, unsigned int len), (src, dst, len))
DECLARE_BANKED(f18a_gpu_blkfill, BANK(7), int, bk_f18a_gpu_blkfill, (unsigned int dst, int value, unsigned int len), (dst, value, len))
DECLARE_BANKED(vdp_fill_fast, BANK(16), int, bk_vdp_fill_fast, (unsigned int addr, int value, int count), (addr, value, count))
#endif

#endif

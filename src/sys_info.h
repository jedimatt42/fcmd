#ifndef _SYS_INFO_H
#define _SYS_INFO_H 1

#include "banking.h"

#include "dsrutil.h"

/*
  System information structure
*/
struct SystemInformation {
  struct DeviceServiceRoutine* dsrList;
  struct DeviceServiceRoutine* currentDsr;
  const char* currentPath;
  unsigned int vdp_io_buf;
  int vdp_type;
};

void sys_info(struct SystemInformation* info);

/**
 * Fills the caller's structure with core system state.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `info` | `struct SystemInformation*` | Destination record (declared in `fc_api.h`). |
 *
 * **Returns:** nothing.
 *
 * ```c
 * struct SystemInformation {
 *   struct DeviceServiceRoutine* dsrList;     // head of FC's DSR list
 *   struct DeviceServiceRoutine* currentDsr;  // the shell's current device
 *   char* currentPath;                        // the shell's current path, e.g. "DSK1."
 *   int  vdp_io_buf;                          // VDP address of FC's filesystem staging buffer
 *   int  vdp_type;                            // VDP_F18A, VDP_PICO9918, etc.
 * };
 * ```
 *
 * **Field details:**
 *
 * - `dsrList` -- an array of `struct DeviceServiceRoutine` records (FC builds up
 *   to 20 entries) terminated by an entry whose `name[0] == 0`. Walk it to
 *   enumerate devices; see [DSR API](dsr.md) for the record layout. The list
 *   lives in FC memory that stays mapped while your program runs.
 * - `currentDsr` / `currentPath` -- reflect the shell state at program launch
 *   (`cd`/`GOTO` effects included). `currentPath` is a NUL-terminated string that
 *   already ends with the device dot (e.g. `"TIPI.FILES."`).
 * - `vdp_io_buf` -- the VDP address FC's file I/O uses for staging (default
 *   `>2400`, capacity `>1100` bytes). Programs that draw over VDP must keep
 *   clear of it during file operations.
 * - `vdp_type` -- the detected VDP identity: `VDP_F18A`, `VDP_PICO9918`,
 *   `VDP_9938`, `VDP_9958`, or `VDP_9918`. PICO9918 reports its own type but is
 *   F18A-compatible; test for both. See
 *   [Graphics](constants.md).
 */
DECLARE_BANKED_VOID(sys_info, BANK(10), bk_sys_info, (struct SystemInformation* info), (info))


#endif

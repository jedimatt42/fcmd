#ifndef _LVL2_H
#define _LVL2_H 1

#include "dsrutil.h"

#define LVL2_OP_SECTOR 0x10
#define LVL2_OP_FORMAT 0x11
#define LVL2_OP_PROTECT 0x12
#define LVL2_OP_RENAME 0x13
#define LVL2_OP_INPUT 0x14
#define LVL2_OP_OUTPUT 0x15
#define LVL2_OP_SETDIR 0x17
#define LVL2_OP_MKDIR 0x18
#define LVL2_OP_DELDIR 0x19
#define LVL2_OP_RENDIR 0x1A

struct AddInfo {
  unsigned int buffer;
  unsigned int first_sector;
  unsigned char flags;
  unsigned char recs_per_sec;
  unsigned char eof_offset;
  unsigned char rec_length;
  unsigned int records; // swizzled
};

unsigned int path_to_iocode(const char* currentPath);

unsigned int lvl2_mkdir(int crubase, unsigned int iocode, char* dirname);
unsigned int lvl2_protect(int crubase, unsigned int iocode, char* filename, int protect);
unsigned int lvl2_rename(int crubase, unsigned int iocode, char* oldname, char* newname);
unsigned int lvl2_rendir(int crubase, unsigned int iocode, char* oldname, char* newname);
unsigned int lvl2_rmdir(int crubase, unsigned int iocode, char *dirname);
unsigned int lvl2_setdir(int crubase, unsigned int iocode, char *path);
unsigned int lvl2_input(int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr);
unsigned int lvl2_input_cpu(int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr);
unsigned int lvl2_output(int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr);
unsigned int lvl2_output_cpu(int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr);

unsigned int lvl2_sector_read(int crubase, unsigned int iocode, unsigned int sector, char* bufaddr);
unsigned int lvl2_sector_write(int crubase, unsigned int iocode, unsigned int sector, char* bufaddr);

unsigned int lvl2_format(int crubase, unsigned int iocode, unsigned int tracks, unsigned int density, unsigned int sides, unsigned int interleave);

unsigned char __attribute__((noinline)) base_lvl2(int crubase, unsigned int iocode, char operation, char* name1, char* name2, char param0);
unsigned char __attribute__((noinline)) direct_io(int crubase, unsigned int iocode, char operation, char* filename, unsigned char blockcount, struct AddInfo* addInfoPtr);
unsigned char __attribute__((noinline)) direct_io_cpu(int crubase, unsigned int iocode, char operation, char* filename, unsigned char blockcount, struct AddInfo* addInfoPtr);
void __attribute__((noinline)) call_lvl2(int crubase, unsigned char operation);
void call_basic_sub(int crubase, char* subroutine);

#include "banking.h"

/**
 * Converts a device path (up to the first dot, e.g. `"DSK3."`) into the 16-bit
 * **iocode** consumed by the [Level 2 API](lvl2.md).
 *
 * **Parameters:** `currentPath` device-qualified directory string.
 *
 * **Returns:** `(unit << 8) | operationSet` where the operation set identifies
 * the controller family:
 *
 * | Device | Op set | Notes |
 * | ------ | ------ | ----- |
 * | `DSKn` | `>10` | TI floppy family; bare `DSK.` and `TIPI` map to unit 0 |
 * | `WDSn`/`SCSn` | `>20` | Myarc HFDC / SCSI |
 * | `IDEn` | `>80` | IDE (Hexbus) controllers |
 * | `HDXn` | `>90` | TI-to-PC |
 * | `RD` | `>10` unit 7 | Horizon RAMDISK |
 *
 * ## See Also
 *
 * - [Level 2 I/O API](lvl2.md) -- raw sector access and directory operations.
 * - [System Information API](sys.md) -- enumerating all DSRs.
 * - [Data and Memory](../MemoryMap.md) -- VDP buffer ownership.
 */
DECLARE_BANKED(path_to_iocode, BANK(2), unsigned int, bk_path2iocode, (const char* currentPath), (currentPath))

/**
 * Creates a subdirectory in the currently selected directory.
 *
 * **Parameters:** `dirname` -- 10-char name, padded in place.
 *
 * **Returns:** status byte (expect `>0001`-style codes when the directory is
 * full, `>0002` when it exists).
 */
DECLARE_BANKED(lvl2_mkdir, BANK(2), unsigned int, bk_lvl2_mkdir, (int crubase, unsigned int iocode, char *dirname), (crubase, iocode, dirname))
/**
 * Selects the current directory for subsequent file-name operations on this
 * device/unit.
 *
 * **Parameters:** `path` -- a fully-qualified device directory string in
 * FC/BASIC style, dot separated and dot terminated: `"DSK1."`,
 * `"TIPI.GAMES.ADVENTURES."`. Maximum 39 characters (returns `0xFE` if longer).
 * The path is copied to VDP (or passed as a CPU length-prefixed string on
 * capable devices); your buffer is not modified.
 *
 * **Returns:** status byte. Affects only the device identified by
 * `crubase`/`iocode`.
 *
 * ## Worked Example Shape
 *
 * Copy a file with metadata fidelity:
 *
 * ```
 * dsr  = dsr_find("DSK1", 0);  ioc = path_to_iocode("DSK1.");
 * lvl2_setdir(dsr->crubase, ioc, "DSK1.SRC.");
 * ai = scratchpad AddInfo;  zero fields;
 * lvl2_input_cpu(dsr->crubase, ioc, name10, 0, ai);   // query size -> ai->first_sector
 * for each batch of <=17 blocks:
 *     ai->first_sector = n; ai->buffer = cpuBuf;
 *     lvl2_input_cpu(..., batch, ai);
 * lvl2_setdir(dsr->crubase, ioc2, "DSK1.DST.");
 * ai->first_sector = 0; lvl2_output_cpu(..., 0, ai);  // create with metadata
 * for each batch: ai->first_sector = n; lvl2_output_cpu(..., batch, ai);
 * ```
 *
 * ## See Also
 *
 * - [DSR API](dsr.md) -- `path_parse`, `path_to_iocode`, device discovery.
 * - [VDP API](vdp.md) -- draining the VDP staging buffer.
 */
DECLARE_BANKED(lvl2_setdir, BANK(2), unsigned int, bk_lvl2_setdir, (int crubase, unsigned int iocode, char* path), (crubase, iocode, path))
/**
 * Sets or clears a file's protected attribute.
 *
 * **Parameters:** `protect` non-zero protects, zero unprotects.
 *
 * **Returns:** status byte.
 */
DECLARE_BANKED(lvl2_protect, BANK(2), unsigned int, bk_lvl2_protect, (int crubase, unsigned int iocode, char *filename, int protect), (crubase, iocode, filename, protect))
/**
 * Renames a file in the current directory. Both names are 10-char, padded in
 * place. The device does **not** validate the new name.
 *
 * **Returns:** status byte.
 */
DECLARE_BANKED(lvl2_rename, BANK(2), unsigned int, bk_lvl2_rename, (int crubase, unsigned int iocode, char *oldname, char *newname), (crubase, iocode, oldname, newname))
/**
 * Renames a directory. Same conventions as `lvl2_rename`.
 */
DECLARE_BANKED(lvl2_rendir, BANK(2), unsigned int, bk_lvl2_rendir, (int crubase, unsigned int iocode, char *oldname, char *newname), (crubase, iocode, oldname, newname))
/**
 * Deletes a directory; fails (device-defined bit) when it is not empty.
 */
DECLARE_BANKED(lvl2_rmdir, BANK(2), unsigned int, bk_lvl2_rmdir, (int crubase, unsigned int iocode, char *dirname), (crubase, iocode, dirname))
/**
 * Reads blocks of a file into FC's VDP file buffer.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `crubase` | `int` | Target card CRU base. |
 * | `iocode` | `unsigned int` | Device/unit code from `path_to_iocode`. |
 * | `filename` | `char*` | 10-char name (padded in place). |
 * | `blockcount` | `int` | 256-byte blocks to read, starting at `addInfoPtr->first_sector`. **0 means "metadata query"**: no data is read; instead `first_sector` (total blocks), `flags`, `recs_per_sec`, `eof_offset`, `rec_length`, and `records` are filled from the file's directory record. |
 * | `addInfoPtr` | `struct AddInfo*` | Scratchpad-resident metadata block (in/out). |
 *
 * **Returns:** status byte.
 *
 * **Data lands at VDP `>2400`** (also written into `addInfoPtr->buffer`). Pull it
 * into RAM with the [VDP API](vdp.md). To stream a large file, loop: set
 * `first_sector` to the next block index, call again (<= 17 blocks per call).
 */
DECLARE_BANKED(lvl2_input, BANK(2), unsigned int, bk_lvl2_input, (int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr), (crubase, iocode, filename, blockcount, addInfoPtr))
/**
 * Same as `lvl2_input`, except the read data is delivered into the **CPU buffer
 * whose address you left in `addInfo->buffer`** (FC keeps it there on CPU-capable
 * devices, and copies VDP -> your buffer afterwards on classic devices).
 *
 * **Returns:** status byte. After the call `addInfo->buffer` again holds your CPU
 * address.
 */
DECLARE_BANKED(lvl2_input_cpu, BANK(2), unsigned int, bk_lvl2_input_cpu, (int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr), (crubase, iocode, filename, blockcount, addInfoPtr))
/**
 * Writes blocks to a file from FC's VDP file buffer.
 *
 * **Parameters:** as `lvl2_input`. Put your write data at VDP `>2400`
 * (`addInfo->buffer`) first. **`blockcount == 0` creates or truncates the file**,
 * using the AddInfo metadata (`flags`, `recs_per_sec`, `rec_length`) as the new
 * directory record.
 *
 * **Returns:** status byte (`>0002` = already exists on create).
 */
DECLARE_BANKED(lvl2_output, BANK(2), unsigned int, bk_lvl2_output, (int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr), (crubase, iocode, filename, blockcount, addInfoPtr))
/**
 * CPU-buffer counterpart: read the bytes to write from the CPU address in
 * `addInfo->buffer` (FC stages them into VDP first on classic devices).
 */
DECLARE_BANKED(lvl2_output_cpu, BANK(2), unsigned int, bk_lvl2_output_cpu, (int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr), (crubase, iocode, filename, blockcount, addInfoPtr))

/**
 * Reads one raw 256-byte sector (allocation unit) from the volume into a CPU
 * buffer.
 *
 * **Parameters:** `sector` absolute sector/AU number on the volume; `bufaddr`
 * 256-byte CPU destination.
 *
 * **Returns:** status byte. No filename or metadata involved -- this reads
 * whatever lives at that sector, including directory and VIB areas.
 */
DECLARE_BANKED(lvl2_sector_read, BANK(2), unsigned int, bk_lvl2_sector_read, (int crubase, unsigned int iocode, unsigned int sector, char* bufaddr), (crubase, iocode, sector, bufaddr))
/**
 * Writes one raw 256-byte sector from a CPU buffer. **Destructive**; returns the
 * status byte.
 */
DECLARE_BANKED(lvl2_sector_write, BANK(2), unsigned int, bk_lvl2_sector_write, (int crubase, unsigned int iocode, unsigned int sector, char*bufaddr), (crubase, iocode, sector, bufaddr))

/**
 * Formats (initializes) a volume.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `crubase` | `int` | Card CRU base. |
 * | `iocode` | `int` | Device/unit code from `path_to_iocode`. |
 * | `tracks` | `int` | Track count (35 or 40 typical). |
 * | `density` | `int` | Density level 0/1/2 (0 = single, 2 = double-density; bit 1 also feeds the DD flag). |
 * | `sides` | `int` | 1 or 2. |
 * | `interleave` | `int` | Sector interleave; 0 = device default. |
 *
 * **Returns:** **unique among this family** -- returns the sector-count word
 * written by the device (> ~280 for a real disk), **not** the error byte. Errors
 * leave the status in a scratchpad byte FC does not read back, so treat a
 * suspiciously small return as failure and re-probe the volume afterwards.
 *
 * **Warning:** this destroys data on the target volume.
 */
DECLARE_BANKED(lvl2_format, BANK(2), unsigned int, bk_lvl2_format, (int crubase, unsigned int iocode, unsigned int tracks, unsigned int density, unsigned int sides, unsigned int interleave), (crubase, iocode, tracks, density, sides, interleave))

DECLARE_BANKED_VOID(call_basic_sub, BANK(2), bk_call_basic_sub, (int crubase, char *subroutine), (crubase, subroutine))

#endif

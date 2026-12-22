#ifndef _DSR_H
#define _DSR_H 1

#include <files.h>

/* VDP workspace used by DSR and level-2 calls. */
extern unsigned int vdp_pab_buffer;
extern unsigned int vdp_filesystem_buffer;
extern unsigned int vdp_filesystem_file_buffer;
extern unsigned int vdp_filesystem_file_buffer_size;

#define VPAB vdp_pab_buffer

// Casting rom locations to the next 3 structs should ease
// reasoning about any code accessing the rom header and
// lists.

struct EntryLink {
  struct EntryLink* next;
  unsigned int* routine;
};

struct NameLink {
  struct NameLink* next;
  unsigned int routine; // Should this be an int* also? it's really a function pointer
  char name[8]; // length byte + [upto] 7 characters.
};

struct DeviceRomHeader {
  unsigned char flag;
  unsigned char version;
  unsigned int reserved1;
  struct EntryLink* powerlnk;
  struct NameLink* userlnk;
  struct NameLink* dsrlnk;
  struct NameLink* basiclnk;
  struct EntryLink* interruptlnk;
  unsigned int* gromsomething;
};

// fun with 'drives'
struct DeviceServiceRoutine {
  char name[8];
  int crubase;
  unsigned int addr;
  char unit;
  int cpuSup;
};

// A cache of dsr names and addresses.
extern struct DeviceServiceRoutine* dsrList;

struct DirEntry {
  char name[11];
  int type;
  int sectors;
  int reclen;
  char ts_hour;
  char ts_min;
  char ts_second;
  int ts_year;
  char ts_month;
  char ts_day;
};

struct VolInfo {
  char volname[11];
  int total;
  int available;
  char timestamps;
  struct DeviceServiceRoutine* dsr;
};

unsigned int dsr_open(struct DeviceServiceRoutine* dsr, struct PAB* pab, const char* fname, int flags, int reclen);
unsigned int dsr_close(struct DeviceServiceRoutine* dsr, struct PAB* pab);
unsigned int dsr_read(struct DeviceServiceRoutine* dsr, struct PAB* pab, int recordNumber);
unsigned int dsr_read_cpu(struct DeviceServiceRoutine* dsr, struct PAB* pab, int recordNumber, char* recordBuf);

unsigned int dsr_write(struct DeviceServiceRoutine* dsr, struct PAB* pab, char* record, int reclen);
unsigned int dsr_status(struct DeviceServiceRoutine* dsr, struct PAB* pab);
unsigned int dsr_delete(struct DeviceServiceRoutine* dsr, struct PAB* pab);
void dsr_ea5_load(struct DeviceServiceRoutine* dsr, const char* fname);
unsigned int dsr_reset(struct DeviceServiceRoutine* dsr, struct PAB* pab, int record);
unsigned int dsr_scratch(struct DeviceServiceRoutine* dsr, struct PAB* pab, int recordNumber);

unsigned int dsr_prg_load(struct DeviceServiceRoutine* dsr, struct PAB* pab, const char* fname, int vdpaddr, int maxsize);
unsigned int dsr_prg_save(struct DeviceServiceRoutine* dsr, struct PAB* pab, const char* fname, int vdpaddr, int count);

typedef void (*vol_entry_cb)(struct VolInfo*);
typedef void (*dir_entry_cb)(struct DirEntry*);

unsigned int dsr_catalog(struct DeviceServiceRoutine* dsr, const char* pathname, vol_entry_cb vol_cb, dir_entry_cb dir_cb);
unsigned int existsDir(struct DeviceServiceRoutine* dsr, const char* pathname);
unsigned int existsFile(struct DeviceServiceRoutine* dsr, const char* pathname);

void loadDriveDSRs();

void enableROM(int crubase);
void disableROM(int crubase);

struct DeviceServiceRoutine* dsr_find(char* devicename, int crubase);

void initPab(struct PAB* pab);
void dsr_set_vdp_buffers(unsigned int pab, unsigned int buffer,
                         unsigned int file_buffer,
                         unsigned int file_buffer_size);
void vdp_filesystem_memcpy(unsigned int address, const char* source, int count);
void vdp_filesystem_memread(unsigned int address, char* dest, int count);

#include "banking.h"

DECLARE_BANKED_VOID(loadDriveDSRs, BANK(2), bk_loadDriveDSRs, (), ())
DECLARE_BANKED_VOID(initPab, BANK(2), bk_initPab, (struct PAB* pab), (pab))
DECLARE_BANKED_VOID(dsr_set_vdp_buffers, BANK(2), bk_dsr_set_vdp_buffers, (unsigned int pab, unsigned int buffer, unsigned int file_buffer, unsigned int file_buffer_size), (pab, buffer, file_buffer, file_buffer_size))
DECLARE_BANKED_VOID(vdp_filesystem_memcpy, BANK(2), bk_vdp_filesystem_memcpy, (unsigned int address, const char* source, int count), (address, source, count))
DECLARE_BANKED_VOID(vdp_filesystem_memread, BANK(2), bk_vdp_filesystem_memread, (unsigned int address, char* dest, int count), (address, dest, count))
DECLARE_BANKED_VOID(enableROM, BANK(2), bk_enableROM, (int crubase), (crubase))
DECLARE_BANKED_VOID(disableROM, BANK(2), bk_disableROM, (int crubase), (crubase))

/**
 * Looks up a device in FC's DSR list.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `devicename` | `char*` | Exact NUL-terminated device prefix, e.g. `"DSK1"`, `"TIPI1"`, `"IDE0"`. Case-sensitive, not padded. |
 * | `crubase` | `int` | Restrict the search to this CRU base; pass `0` to match the name on any card. |
 *
 * **Returns:** pointer to the matching `DeviceServiceRoutine` entry inside FC's
 * list (do not free or modify), or `0` (NULL) when not found. With `crubase == 0`
 * the first (lowest CRU) match wins.
 */
DECLARE_BANKED(dsr_find, BANK(2), struct DeviceServiceRoutine*, bk_findDsr, (char* devicename, int crubase), (devicename, crubase))
DECLARE_BANKED(existsDir, BANK(2), unsigned int, bk_existsDir, (struct DeviceServiceRoutine* dsr, const char* pathname), (dsr, pathname))
DECLARE_BANKED(existsFile, BANK(2), unsigned int, bk_existsFile, (struct DeviceServiceRoutine* dsr, const char* pathname), (dsr, pathname))
/**
 * Deletes (scratches) a file by name. Set `pab->pName` first; no open is
 * required.
 *
 * **Returns:** 0 or an error code.
 */
DECLARE_BANKED(dsr_delete, BANK(2), unsigned int, bk_dsr_delete, (struct DeviceServiceRoutine* dsr, struct PAB* pab), (dsr, pab))
/**
 * Opens a file for record I/O.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `dsr` | `struct DeviceServiceRoutine*` | Target device. |
 * | `pab` | `struct PAB*` | Initialized for you: op code, mode, buffer defaults. |
 * | `fname` | `char*` | Device-qualified name, e.g. `"DSK1.DATA.TXT"`. Stored into `pab->pName`. |
 * | `flags` | `int` | PAB mode byte (below). `0` selects the default: display, variable, sequential **input** (`0x14`). |
 * | `reclen` | `int` | Record length to request; `0` lets the DSR autodetect (the actual length is written back to `pab->RecordLength`). |
 *
 * **Returns:** 0 or an error code.
 *
 * **Mode byte bits (`DSR_TYPE_*` constants from `fc_api.h`):**
 *
 * | Constant | Value | Meaning |
 * | -------- | ----- | ------- |
 * | `DSR_TYPE_RELATIVE` | 0x01 | relative records (else sequential) |
 * | `DSR_TYPE_OUTPUT` | 0x02 | output |
 * | `DSR_TYPE_INPUT` | 0x04 | input |
 * | `DSR_TYPE_APPEND` | 0x06 | append (input+output) |
 * | `DSR_TYPE_INTERNAL` | 0x08 | internal (binary) vs display |
 * | `DSR_TYPE_VARIABLE` | 0x10 | variable-length vs fixed records |
 *
 * Combining is by `|`: output display sequential = `DSR_TYPE_OUTPUT |
 * DSR_TYPE_VARIABLE` = `0x12`; input relative internal fixed (directory/catalog
 * style) = `0x05`.
 */
DECLARE_BANKED(dsr_open, BANK(2), unsigned int, bk_dsr_open, (struct DeviceServiceRoutine* dsr, struct PAB* pab, const char* fname, int flags, int reclen),(dsr, pab, fname, flags, reclen))
/**
 * Closes the file described by `pab`.
 *
 * **Parameters:** `dsr` device; `pab` the PAB used to open the file (its `pName`
 * must still be valid -- the name is re-transmitted).
 *
 * **Returns:** 0 or an error code (see Return values).
 */
DECLARE_BANKED(dsr_close, BANK(2), unsigned int, bk_dsr_close, (struct DeviceServiceRoutine* dsr, struct PAB* pab), (dsr, pab))
/**
 * Reads one record from an open file into FC's VDP staging buffer.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `dsr` / `pab` | | Device and open PAB. |
 * | `recordNumber` | `int` | Record to fetch for relative files; pass `0` on sequential files to let the controller auto-increment. |
 *
 * **Returns:** 0 or an error code. After success the data sits at the PAB's VDP
 * buffer address and the byte count is in `pab->CharCount`; use the
 * [VDP API](vdp.md) (`VDP_SET_ADDRESS` + `vdp_memread` from `ioports.h`) to pull it into CPU
 * memory, or use `dsr_read_cpu`.
 */
DECLARE_BANKED(dsr_read, BANK(2), unsigned int, bk_dsr_read, (struct DeviceServiceRoutine* dsr, struct PAB* pab, int recordNumber), (dsr, pab, recordNumber))
/**
 * Reads one record directly into a CPU buffer.
 *
 * **Parameters:** as `dsr_read`, plus `recordBuf` -- CPU destination, at least
 * the record length bytes.
 *
 * **Returns:** 0 or an error code. `pab->CharCount` is updated with the bytes
 * read (forced to the record length for fixed-length files).
 *
 * **Details:** when the device advertises `cpuSup`, the DSR writes straight into
 * your buffer (opcode `| 0x40`); otherwise the record lands in VDP and FC copies
 * it out for you.
 */
DECLARE_BANKED(dsr_read_cpu, BANK(2), unsigned int, bk_dsr_read_cpu, (struct DeviceServiceRoutine* dsr, struct PAB* pab, int recordNumber, char* recordBuf), (dsr, pab, recordNumber, recordBuf))
/**
 * Writes one record to an open file.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `dsr` | `struct DeviceServiceRoutine*` | Target device. |
 * | `pab` | `struct PAB*` | Open file PAB. |
 * | `record` | `char*` | CPU source bytes. |
 * | `reclen` | `int` | Number of bytes to write (into `pab->CharCount`). |
 *
 * **Returns:** 0 or an error code.
 *
 * **Details:** for CPU-capable devices the DSR reads your buffer directly; for
 * classic devices FC copies the record into the VDP staging buffer first. For
 * relative files set `pab->RecordNumber` before calling.
 */
DECLARE_BANKED(dsr_write, BANK(2), unsigned int, bk_dsr_write, (struct DeviceServiceRoutine* dsr, struct PAB* pab, char* record, int reclen), (dsr, pab, record, reclen))
/**
 * Rewinds an open sequential file to the first record (the classic REWIND op).
 *
 * **Parameters:** `record` is placed in the PAB record number field; callers pass
 * 0. **Returns:** 0 or an error code.
 */
DECLARE_BANKED(dsr_reset, BANK(2), unsigned int, bk_dsr_reset, (struct DeviceServiceRoutine* dsr, struct PAB* pab, int record), (dsr, pab, record))
/**
 * Queries the status of an open file (or probes for a file's existence when the
 * PAB carries only a name).
 *
 * **Parameters:** `dsr`, `pab` (with `pName` set).
 *
 * **Returns:**
 *
 * - On a **link-level error**: the error code shifted into the high byte
 *   (e.g. `0xE000`).
 * - On success: the raw **file status byte** -- interpret with the bit table in
 *   Core Concepts (EOF `0x01`, not-found `0x80`, ...). `existsFile`-style checks
 *   are simply `dsr_status(dsr, &pab) != 0x80`.
 *
 * Also refreshed: `pab->ScreenOffset` carries the same status byte.
 */
DECLARE_BANKED(dsr_status, BANK(2), unsigned int, bk_dsr_status, (struct DeviceServiceRoutine* dsr, struct PAB* pab), (dsr, pab))
/**
 * Issues the DSR SCRATCH function (byte-level scratch of a relative file region;
 * most classic DSRs do not implement it -- prefer `dsr_delete` to remove files).
 *
 * **Parameters / returns:** as `dsr_reset`.
 */
DECLARE_BANKED(dsr_scratch, BANK(2), unsigned int, bk_dsr_scratch, (struct DeviceServiceRoutine* dsr, struct PAB* pab, int record), (dsr, pab, record))

/**
 * Loads an EA5 (DSK-format executable) image and **runs it -- this call never
 * returns**.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `dsr` | `struct DeviceServiceRoutine*` | Device to load from. |
 * | `fname` | `char*` | Fully-qualified EA5 file name. |
 *
 * **Details:** FC resets SAMS banking, streams the file through VDP staging into
 * CPU memory at the header's load address, follows the EA5 segment/link headers to
 * the run address, and branches there under GPL conventions -- the caller's
 * process is replaced. On any load error the machine **reboots**. Treat this as a
 * one-way handoff.
 */
DECLARE_BANKED_VOID(dsr_ea5_load, BANK(9), bk_dsr_ea5load, (struct DeviceServiceRoutine * dsr, const char *fname), (dsr, fname))
/**
 * Reads the volume information and directory listing of a device, invoking your
 * callbacks once per record.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `dsr` | `struct DeviceServiceRoutine*` | Target device. |
 * | `pathname` | `char*` | Directory specification ending with a dot: `"DSK1."`, `"TIPI.GAMES."`, `"DSK1.SUB."`. |
 * | `vol_cb` | callback | Invoked exactly once, before any directory callback, with the volume record. May be 0 to skip. |
 * | `dir_cb` | callback | Invoked once per file entry. May be 0 to skip. |
 *
 * **Returns:** the result of the final close (normally 0). A failure to open the
 * directory returns the open error instead; mid-scan read errors simply end the
 * scan.
 *
 * **Callback structures (declared in `fc_api.h`):**
 *
 * ```c
 * struct VolInfo {
 *   char  volname[11];   // volume label, NUL-terminated (trimmed of BASIC padding)
 *   int   total;         // total sectors
 *   int   available;     // free sectors
 *   char  timestamps;    // 1 = device supports timestamps (extended catalog)
 *   struct DeviceServiceRoutine* dsr;  // NOTE: not populated -- read as garbage
 * };
 *
 * struct DirEntry {
 *   char name[11];       // NUL-terminated file name, up to 10 chars
 *   int  type;           // TI catalog attribute number (PROGRAM/DIS-VAR/... numeric code)
 *   int  sectors;        // sectors used
 *   int  reclen;         // record length
 *   char ts_hour, ts_min, ts_second;    // last-modified time (0 when unsupported)
 *   int  ts_year;
 *   char ts_month, ts_day;
 * };
 * ```
 *
 * **Details:** FC opens the directory as an internal relative file (trying the
 * 146-byte extended record format first, then classic 38-byte records), reads
 * each record, and decodes TI packed-floating fields into integers for you. An
 * entry whose name length is 0 marks end-of-directory and stops the scan.
 */
DECLARE_BANKED(dsr_catalog, BANK(9), unsigned int, bk_loadDir, (struct DeviceServiceRoutine* dsr, const char* pathname, vol_entry_cb vol_cb, dir_entry_cb dir_cb), (dsr, pathname, vol_cb, dir_cb))

/**
 * LOADs a PROGRAM-type file's contents into VDP memory.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `dsr` | `struct DeviceServiceRoutine*` | Device. |
 * | `pab` | `struct PAB*` | PAB to use (name is set from `fname`). |
 * | `fname` | `char*` | Program file name. |
 * | `vdpaddr` | `int` | Destination VDP address. |
 * | `maxsize` | `int` | Maximum bytes to load. |
 *
 * **Returns:** 0 or an error code; on success `pab->CharCount` holds the bytes
 * transferred.
 *
 * **Details:** uses the DSR LOAD op (0x05). Program files report available length
 * through `RecordNumber`; FC's auto-length convention applies when `maxsize` is
 * 0.
 */
DECLARE_BANKED(dsr_prg_load, BANK(2), unsigned int, bk_dsr_prg_load, (struct DeviceServiceRoutine* dsr, struct PAB* pab, const char* fname, int vdpaddr, int maxsize), (dsr, pab, fname, vdpaddr, maxsize))

/**
 * SAVEs VDP memory to a PROGRAM file.
 *
 * **Parameters:** as `dsr_prg_load`, with `count` = bytes to write from
 * `vdpaddr`.
 *
 * **Returns:** 0 or an error code.
 */
DECLARE_BANKED(dsr_prg_save, BANK(2), unsigned int, bk_dsr_prg_save, (struct DeviceServiceRoutine* dsr, struct PAB* pab, const char* fname, int vdpaddr, int count), (dsr, pab, fname, vdpaddr, count))

#endif

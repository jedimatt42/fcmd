This family drives the TI-99/4A Device Service Routine (DSR) layer: opening,
reading, writing, and managing files on any cartridge or disk controller Force
Command can see (floppy DSKx, TIPI, IDE, Myarc, RS232, etc.). The
`path_` functions parse device-qualified paths and feed the same machinery.

Force Command performs the classic DSRLNK sequence for you: it marshals your
`struct PAB` into VDP, extracts the device prefix from the file name, finds the
driver on the card at the requested CRU base, calls it with the GPL workspace
installed, and copies the results back into your PAB.

## Core Concepts

### The PAB (Peripheral Access Block)

All record-oriented calls operate through a `struct PAB` declared in
`fc_api.h`:

```c
struct PAB {
  char  OpCode;        // operation code (set by the API functions)
  char  Status;        // mode byte in; status/error byte out
  int   VDPBuffer;     // VDP address of the data buffer
  char  RecordLength;  // logical record length (0 = autodetect on open)
  char  CharCount;     // bytes read / bytes to write
  int   RecordNumber;  // record number (0 = auto-increment)
  char  ScreenOffset;  // file status result byte (STATUS op)
  char  NameLength;    // 0 = derive length from the C string
  char* pName;         // pointer to the file name (C string, incl. device prefix)
};
```

Fill in `pName` (and for some calls `RecordNumber`) and let the API functions
set the op code. After each call, check the return value and the refreshed
`Status`/`CharCount`/`RecordNumber` fields.

### Device lookup

Most calls need a `struct DeviceServiceRoutine*` -- the record FC
builds at boot by scanning every CRU card:

```c
struct DeviceServiceRoutine {
  char name[8];    // device prefix, e.g. "DSK1", "TIPI1", "IDE0"
  int  crubase;    // card CRU base (>1000..>1F00)
  int  addr;       // DSR entry point address (informational)
  char unit;       // sub-unit (not populated by FC)
  int  cpuSup;     // non-zero: DSR accepts the CPU-memory buffer extension
};
```

The `crubase` field is in `R12` address values, which is the CRU bit number shifted left 1 bit.

The following routines provide DeviceServiceRoutine data: `dsr_find`, `path_parse`, or `sys_info` (the full linked list).

### Return values

Most `dsr_*` calls return `0` on success. On failure they return the DSR error
class from the PAB status byte's top three bits:

| Constant | Value | Meaning |
| -------- | ----- | ------- |
| (none) | `0x20` | write protected |
| (none) | `0x40` | bad attribute/mode |
| (none) | `0x60` | illegal operation |
| (none) | `0x80` | memory/parse buffer full |
| (none) | `0xA0` | past end of file |
| (none) | `0xC0` | device error (not ready, seek, CRC) |
| (none) | `0xE0` | file error (not found, bad name) |
| (none) | `0xFF` | no DSR claimed the request (bad device name, or device skipped it -- name must be 1-7 chars, dot terminated) |

FC does not define named constants for these; compare against literals. The full
status byte (including the EOF indication) is copied back into `pab->Status`.

The file-status byte delivered on `dsr_status` (also visible in
`pab->ScreenOffset`) uses:

| Bit | Meaning |
| --- | ------- |
| `0x01` | at/past EOF |
| `0x02` | device out of space |
| `0x04` | variable-length record |
| `0x08` | PROGRAM file |
| `0x10` | internal (non-display) |
| `0x40` | protected |
| `0x80` | file not found |

### VDP buffer conventions

FC stages data through VDP addresses `>2300` (names/metadata) and `>2400`
(file data, 0x1100 bytes by default) -- both exposed as
`SystemInformation.vdp_io_buf` context and adjustable with FC's buffer setup.
DSRs that support it (TIPI, IDE, Myarc, Horizon RAMDISK) accept the **CPU
buffer extension**: opcode `| 0x40` with a CPU address in the PAB buffer field.
The `dsr_read_cpu`/`dsr_write` helpers use it automatically when
`dsr->cpuSup != 0`, and fall back to a VDP copy otherwise -- you rarely need
to care, except that a program's own VDP usage must avoid those staging
regions (see [Data and Memory](../MemoryMap.md)).

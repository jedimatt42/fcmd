#ifndef _FC_API_H
#define _FC_API_H 1

/*
 * Expected signature of main function 
 * non-zero return indicates error to ForceCommand.
 *   This may trigger additional environment restoration upon return.
 * command line parameters are passed as a single un-parsed buffer.
 */
int main(char* args);

/**
 * Terminate the program with the given status (alias for `fc_exit`).
 */
#define exit(x) fc_exit((x))

/**
 * Fixed low-memory API entry point pointer at `>2000`.
 */
#define FC_SYS *(int *)0x2000

/*
 * Fixed word used to pass the API index into FC_SYS. On the TI the C backend
 * uses r0 as a scratch register when setting up calls with 8 or more arguments,
 * so the index cannot reliably travel in r0. fc_api() reads this word before
 * overwriting it with its own trampoline data pointer.
 */
/**
 * Fixed low-memory API index word at `>2002`.
 */
#define FC_API_INDEX (*(volatile int *)0x2002)

/*
 * term_gets(var, limit, backspace): reads a line into var.
 * `limit` is the maximum content length and must be positive. var must have
 * room for limit + 1 bytes; initial text beyond limit is truncated.
 */

/**
 * Generate the inline client wrapper for one API function.
 */
#define DECL_FC_API_CALL(index, func, return_type, arg_sig, args)     \
    static inline return_type func arg_sig                            \
    {                                                                 \
        FC_API_INDEX = (index);                                       \
        return_type(*tramp) arg_sig = (return_type(*) arg_sig)FC_SYS; \
        return tramp args;                                            \
    }

/**
 * API index/trampoline data word at `>2002`.
 */
#define FC_SAMS_TRAMP_DATA *((int*)0x2002)
/**
 * Fixed low-memory SAMS bank trampoline pointer at `>2004`.
 */
#define FC_SAMS_TRAMP *(int *)0x2004

/*
 * Use FC_SAMS_BANKED to declare (prototype) a non-void function that can be called 
 * with SAMS bank switching.
 * 
 * Define the function in the module (.c) with FC_SAMS(function_name) 
 */
/**
 * Declare a banked function that uses SAMS switching and returns a value.
 */
#define FC_SAMS_BANKED(bank_id, return_type, function_name, param_signature, param_list)          \
    static inline return_type function_name param_signature                                       \
    {                                                                                             \
      return_type b##bank_id##_##function_name param_signature ;                                  \
      if (bank_id == SAMS_CURRENT_BANK) {                                                         \
        return b##bank_id##_##function_name param_list ;                                          \
      }                                                                                           \
      static const int fcsams_data_##function_name[] = {                                          \
        (int)bank_id,                                                                             \
        (int)SAMS_CURRENT_BANK,                                                                   \
        (int)b##bank_id##_##function_name                                                         \
      };                                                                                          \
      FC_SAMS_TRAMP_DATA = (int) fcsams_data_##function_name;                                     \
      return_type (*fcstramp) param_signature = (return_type (*) param_signature) FC_SAMS_TRAMP;  \
      return fcstramp param_list;                                                                 \
    }                                                                                             \

/*
 * Use FC_SAMS_VOIDBANKED to declare (prototype) a void function that can be called 
 * with SAMS bank switching.
 * 
 * Define the function in the module (.c) with FC_SAMS(function_name) 
 */
/**
 * Declare a banked function that uses SAMS switching and returns void.
 */
#define FC_SAMS_VOIDBANKED(bank_id, function_name, param_signature, param_list)          \
    static inline void function_name param_signature                                     \
    {                                                                                    \
      void b##bank_id##_##function_name param_signature ;                                \
      if (bank_id == SAMS_CURRENT_BANK) {                                                \
        b##bank_id##_##function_name param_list ;                                        \
        return;                                                                          \
      }                                                                                  \
      static const int fcsams_data_##function_name[] = {                                 \
        (int)bank_id,                                                                    \
        (int)SAMS_CURRENT_BANK,                                                          \
        (int)b##bank_id##_##function_name                                                \
      };                                                                                 \
      FC_SAMS_TRAMP_DATA = (int) fcsams_data_##function_name;                            \
      void (*fcstramp) param_signature = (void (*) param_signature) FC_SAMS_TRAMP;       \
      fcstramp param_list;                                                               \
    }                                                                                    \

/*
 * add bank identifier to function_name when defining for SAMS banking in module (.c)
 * files.
 */
/**
 * Build the definition name for a SAMS-banked function.
 */
#define FC_SAMS(bank_id, function_name) b##bank_id##_##function_name

/*
  Device Service Routine pre-loaded entry
*/
/**
 * A discovered device service routine and its device information.
 *
 * @field name Device name, NUL-padded, up to 8 characters.
 * @field crubase CRU base address of the device DSR.
 * @field addr DSR ROM entry address.
 * @field unit Unit number within the device.
 * @field cpuSup Nonzero when the DSR supports CPU-side PAB buffers.
 */
struct DeviceServiceRoutine {
    char name[8];
    int crubase;
    unsigned int addr;
    char unit;
    int cpuSup;
};

/*
  System information structure
*/
/**
 * System, DSR, display, and current-working-directory information returned by `sys_info`.
 *
 * @field dsrList Pointer to the array of discovered `DeviceServiceRoutine` entries; terminated by an entry with an empty name.
 * @field currentDsr DSR entry for the current working directory.
 * @field currentPath NUL-terminated current working directory path.
 * @field vdp_io_buf VDP address used by DSR routines for their I/O buffer.
 * @field vdp_type Detected VDP identifier (`VDP_F18A`, `VDP_PICO9918`, `VDP_9938`, `VDP_9958`, `VDP_9918`).
 */
struct SystemInformation {
  struct DeviceServiceRoutine* dsrList; // points to array of 20 dsrs
  struct DeviceServiceRoutine* currentDsr;
  const char* currentPath;
  unsigned int vdp_io_buf;
  int vdp_type; // VDP_F18A, VDP_PICO9918, etc.
};

// Values for vdp_type in GfxInformation
/**
 * VDP identifier for an F18A.
 */
#define VDP_F18A 0xF18A
/**
 * VDP identifier for a PICO9918.
 */
#define VDP_PICO9918 0xF198
/**
 * VDP identifier for a Yamaha V9938.
 */
#define VDP_9938 0x9938
/**
 * VDP identifier for a Yamaha V9958.
 */
#define VDP_9958 0x9958
/**
 * VDP identifier for a TMS9918A/TMS9929A family VDP.
 */
#define VDP_9918 0x9918

// PICO9918 reports its own type but is F18A-compatible.
/**
 * Evaluate true when the VDP identifier is F18A-compatible.
 */
#define VDP_IS_F18A(t) ((t) == VDP_F18A || (t) == VDP_PICO9918)

// Screen mode constants for vdp_screenmode
// GRAPHICS: 32x24, 2 colors per 8 chars, sprites.
//   SIT >0000(768B) | SprAttr >0300(128B) | Color >0380(32B)
//   Pattern >0800(2048B, shared with sprite patterns)
/**
 * Graphics 1 mode: 32x24 tiles, 2 colors per 8 characters, sprites.
 */
#define VDP_SCREENMODE_GRAPHICS    0

// TEXT: 40x24, 2 colors global, no sprites.
//   SIT >0000(960B) | Pattern >0800(2048B)
//   Color table unused, sprite tables unused
/**
 * 40x24 text mode with global colors and no sprites.
 */
#define VDP_SCREENMODE_TEXT        1

// TEXT80: 80x24, 2 colors global, no sprites. Requires V9938/V9958.
//   SIT >0000(1920B) | Pattern >1000(2048B)
/**
 * 80x24 text mode with global colors; requires V9938/V9958.
 */
#define VDP_SCREENMODE_TEXT80      2

// TEXT80X30: 80x30, per-char colors, sprites. F18A only.
//   SIT >0000(2400B) | SprAttr >0A00(128B) | Pattern >1000(2048B)
//   Color-attrib >1800(2400B, one byte per screen pos)
/**
 * 80x30 per-character-color text mode; F18A only.
 */
#define VDP_SCREENMODE_TEXT80X30   3

// TEXT80X48: 80x48, per-char colors, sprites. PICO9918 only.
//   SIT >0000(3840B) | SprAttr >0F00(128B) | Pattern >1000(2048B)
//   Color-attrib >1800(3840B, one byte per screen pos)
/**
 * 80x48 per-character-color text mode; PICO9918 only.
 */
#define VDP_SCREENMODE_TEXT80X48   4

// TEXT80X60: 80x60, per-char colors, sprites. PICO9918 only.
//   SIT >0000(4800B) | SprAttr >1300(128B)
//   Color-attrib >1380(4800B, one byte per screen pos) | Pattern >2800(2048B)
/**
 * 80x60 per-character-color text mode; PICO9918 only.
 */
#define VDP_SCREENMODE_TEXT80X60   5

// Color attribute values
/**
 * Transparent color.
 */
#define COLOR_TRANS 0x00
/**
 * Black.
 */
#define COLOR_BLACK 0x01
/**
 * Medium green.
 */
#define COLOR_MEDGREEN 0x02
/**
 * Light green.
 */
#define COLOR_LTGREEN 0x03
/**
 * Dark blue.
 */
#define COLOR_DKBLUE 0x04
/**
 * Light blue.
 */
#define COLOR_LTBLUE 0x05
/**
 * Dark red.
 */
#define COLOR_DKRED 0x06
/**
 * Cyan.
 */
#define COLOR_CYAN 0x07
/**
 * Medium red.
 */
#define COLOR_MEDRED 0x08
/**
 * Light red.
 */
#define COLOR_LTRED 0x09
/**
 * Dark yellow.
 */
#define COLOR_DKYELLOW 0x0A
/**
 * Light yellow.
 */
#define COLOR_LTYELLOW 0x0B
/**
 * Dark green.
 */
#define COLOR_DKGREEN 0x0C
/**
 * Magenta.
 */
#define COLOR_MAGENTA 0x0D
/**
 * Gray.
 */
#define COLOR_GRAY 0x0E
/**
 * White.
 */
#define COLOR_WHITE 0x0F

/* High-level graphics modes. */
/**
 * TMS9918A Graphics 1 tile mode.
 */
#define GFX_MODE_GRAPHICS1       0
/**
 * 40x24 text mode.
 */
#define GFX_MODE_TEXT40          1
/**
 * TMS9918A Graphics 2 bitmap mode.
 */
#define GFX_MODE_GRAPHICS2       2
/**
 * Alias for `GFX_MODE_GRAPHICS2`.
 */
#define GFX_MODE_BITMAP          GFX_MODE_GRAPHICS2
/**
 * TMS9918A multicolor mode.
 */
#define GFX_MODE_MULTICOLOR      3
/**
 * V9938/V9958 Graphics 3 bitmap mode.
 */
#define GFX_MODE_GRAPHICS3       4
/**
 * V9938/V9958 Graphics 4 bitmap mode.
 */
#define GFX_MODE_GRAPHICS4       5
/**
 * V9938/V9958 Graphics 5 wide bitmap mode.
 */
#define GFX_MODE_GRAPHICS5       6
/**
 * V9938/V9958 Graphics 6 wide bitmap mode.
 */
#define GFX_MODE_GRAPHICS6       7
/**
 * V9938/V9958 Graphics 7 256-color mode.
 */
#define GFX_MODE_GRAPHICS7       8
/**
 * Standard V9938/V9958 80x24 text mode without F18A ECM.
 */
#define GFX_MODE_TEXT80          9  /* Standard V9938/V9958 80x24, no F18A ECM. */
/**
 * V9958 YJK+YAE color mode.
 */
#define GFX_MODE_YJK_YAE         10
/**
 * V9958 YJK/RGB color mode.
 */
#define GFX_MODE_YJK_RGB         11
/**
 * V9958 YJK color mode.
 */
#define GFX_MODE_YJK             12
/**
 * F18A 80x30 attribute text layout using F18A ECM.
 */
#define GFX_MODE_F18A_TEXT80X30  13
/* F18A attribute text layouts, using F18A ECM. */
/**
 * F18A 80x24 attribute text layout using F18A ECM.
 */
#define GFX_MODE_F18A_TEXT80X24  14
/**
 * PICO9918 80x48 attribute text layout using F18A ECM.
 */
#define GFX_MODE_F18A_TEXT80X48  15
/**
 * PICO9918 80x60 attribute text layout using F18A ECM.
 */
#define GFX_MODE_F18A_TEXT80X60  16
/* Standard V9938/V9958 80x26 Text80, without F18A ECM. */
/**
 * Standard V9938/V9958 80x26 Text80 mode without F18A ECM.
 */
#define GFX_MODE_TEXT80X26       17

/**
 * Request interlaced display.
 */
#define GFX_SCREEN_INTERLACED    0x0001
/**
 * In Graphics 1, load the ROM font into the pattern table.
 */
#define GFX_SCREEN_LOAD_FONT     0x0002  /* GRAPHICS1: load the ROM font into the pattern table */
/**
 * 8x8 sprites, unmaginified.
 */
#define GFX_SPRITE_8X8           0x00
/**
 * 8x8 sprites, magnified.
 */
#define GFX_SPRITE_8X8_MAG       0x01
/**
 * 16x16 sprites, unmaginified.
 */
#define GFX_SPRITE_16X16         0x02
/**
 * 16x16 sprites, magnified.
 */
#define GFX_SPRITE_16X16_MAG     0x03

/**
 * Successful graphics operation.
 */
#define GFX_OK                   0
/**
 * Invalid graphics argument.
 */
#define GFX_ERR_INVALID          -1
/**
 * Operation or mode is not supported by the detected VDP.
 */
#define GFX_ERR_UNSUPPORTED      -2
/**
 * Operation is not valid in the current mode.
 */
#define GFX_ERR_WRONG_MODE       -3
/**
 * Coordinate, color, or range argument is out of range.
 */
#define GFX_ERR_RANGE            -4
/**
 * GPU or device did not complete in time.
 */
#define GFX_ERR_BUSY             -5
/**
 * Not enough VRAM for the requested operation.
 */
#define GFX_ERR_NO_VRAM          -6

/**
 * Capability: text mode support.
 */
#define GFX_CAP_TEXT             0x0001
/**
 * Capability: tile drawing support.
 */
#define GFX_CAP_TILES            0x0002
/**
 * Capability: pixel drawing support.
 */
#define GFX_CAP_PIXELS           0x0004
/**
 * Capability: line drawing support.
 */
#define GFX_CAP_LINES            0x0008
/**
 * Capability: circle/ellipse drawing support.
 */
#define GFX_CAP_CIRCLES          0x0010
/**
 * Capability: flood-fill paint support.
 */
#define GFX_CAP_PAINT            0x0020
/**
 * Capability: block copy support.
 */
#define GFX_CAP_COPY             0x0040
/**
 * Capability: multiple display pages.
 */
#define GFX_CAP_PAGES            0x0080
/**
 * Capability: programmable palette.
 */
#define GFX_CAP_PALETTE          0x0100
/**
 * Capability: sprites.
 */
#define GFX_CAP_SPRITES          0x0200
/**
 * Capability: sprite collision/overflow status.
 */
#define GFX_CAP_SPRITE_STATUS    0x0400
/**
 * Capability: V9958 YJK color modes.
 */
#define GFX_CAP_YJK              0x0800
/**
 * Capability: per-character color attributes.
 */
#define GFX_CAP_ATTRIBUTES       0x1000
/**
 * Capability: F18A/PICO9918 GPU support.
 */
#define GFX_CAP_F18A_GPU         0x2000  /* built-in GPU BLKCPY/catalog API */

/**
 * Indexed color model.
 */
#define GFX_COLOR_INDEXED        0
/**
 * Direct RGB color model.
 */
#define GFX_COLOR_DIRECT         1
/**
 * YJK color model.
 */
#define GFX_COLOR_YJK            2
/**
 * Per-character color attribute model.
 */
#define GFX_COLOR_ATTRIBUTES     3

/**
 * Drawing operator: set pixel.
 */
#define GFX_OP_PSET              0
/**
 * Drawing operator: clear pixel.
 */
#define GFX_OP_PRESET            1
/**
 * Drawing operator: AND with existing pixel.
 */
#define GFX_OP_AND               2
/**
 * Drawing operator: OR with existing pixel.
 */
#define GFX_OP_OR                3
/**
 * Drawing operator: XOR with existing pixel.
 */
#define GFX_OP_XOR               4
/**
 * Normal line drawing.
 */
#define GFX_LINE_NORMAL          0x00
/**
 * Line style: draw as box edges.
 */
#define GFX_LINE_BOX             0x01
/**
 * Line style: fill the enclosed area.
 */
#define GFX_LINE_FILL            0x02
/**
 * Sentinel value requesting the default color.
 */
#define GFX_COLOR_DEFAULT        -1

/**
 * Pack 4-bit red, green, and blue components into a 12-bit RGB value.
 */
#define GFX_RGB(r, g, b) \
    ((((r) & 0x0f) << 8) | (((g) & 0x0f) << 4) | ((b) & 0x0f))

/**
 * Current graphics mode and VDP table information returned by `gfx_get_info`.
 *
 * @field isPal Nonzero on a 50 Hz PAL system, zero on 60 Hz NTSC.
 * @field vdp_type Detected VDP identifier (`VDP_*`).
 * @field mode Active `GFX_MODE_*` mode, or -1 before the first mode setup.
 * @field width Logical screen width in pixels or text cells.
 * @field height Logical screen height in pixels or text cells.
 * @field physical_width Physical display width in pixels.
 * @field physical_height Physical display height in pixels.
 * @field colors Number of colors available in the active mode.
 * @field color_model Active `GFX_COLOR_*` color model.
 * @field sprite_count Number of hardware sprites available.
 * @field display_page Active displayed page number.
 * @field draw_page Active drawing page number.
 * @field page_count Number of available display pages.
 * @field capabilities Bitmask of `GFX_CAP_*` capability bits.
 * @field image_addr VRAM address of the Screen Image Table.
 * @field pattern_addr VRAM address of the pattern table.
 * @field color_addr VRAM address of the color/attribute table.
 * @field sprite_addr VRAM address of the sprite attribute table.
 * @field sprite_pattern_addr VRAM address of the sprite pattern table.
 */
struct GfxInformation {
    int isPal;
    int vdp_type;
    int mode;
    int width;
    int height;
    int physical_width;
    int physical_height;
    int colors;
    int color_model;
    int sprite_count;
    int display_page;
    int draw_page;
    int page_count;
    int capabilities;
    unsigned int image_addr;
    unsigned int pattern_addr;
    unsigned int color_addr;
    unsigned int sprite_addr;
    unsigned int sprite_pattern_addr;
};

/**
 * Sprite collision and overflow flags returned by `gfx_sprite_status`.
 *
 * @field collision Nonzero when a sprite collision was detected since the last status check.
 * @field fifth_sprite Index of the fifth sprite on a scanline, or 0.
 * @field overflow Nonzero when more than four sprites appear on a scanline.
 */
struct GfxSpriteStatus {
    int collision;
    int fifth_sprite;
    int overflow;
};

/*
 * Parameter block for gfx_copy. Passed by pointer so the call stays within the
 * seven register arguments the banked-call ABI supports.
 */
/**
 * Rectangle copy/page-copy parameter block passed to `gfx_copy`.
 *
 * @field source_page Source page number.
 * @field destination_page Destination page number.
 * @field x1 Source rectangle first x coordinate.
 * @field y1 Source rectangle first y coordinate.
 * @field x2 Source rectangle second x coordinate.
 * @field y2 Source rectangle second y coordinate.
 * @field destination_x Destination top-left x coordinate.
 * @field destination_y Destination top-left y coordinate.
 * @field op Drawing operator (`GFX_OP_*`).
 */
struct GfxCopy {
    int source_page;
    int destination_page;
    int x1;
    int y1;
    int x2;
    int y2;
    int destination_x;
    int destination_y;
    int op;
};

/*
 * ForceCommand GPU base information, returned by f18a_gpu_info().
 *
 * version is >FC01 (the base magic); free_addr is the first unused GPU GRAM
 * address; vector_table is the host BLKCPY entry; user_vector_table is the
 * current executable's app entry, or 0 if none is active.
 */
/**
 * ForceCommand GPU base information returned by `f18a_gpu_info`.
 *
 * @field version GPU base magic (`>FC01`).
 * @field free_addr First unused GPU GRAM address.
 * @field vector_table Host `BLKCPY` entry address.
 * @field user_vector_table Current executable's GPU app entry, or 0 when none is active.
 */
struct F18aGpuInfo {
    int version;
    unsigned int free_addr;
    unsigned int vector_table;
    unsigned int user_vector_table;
};

/* The only built-in GPU routine is BLKCPY. */
/**
 * Built-in GPU block copy/fill routine vector.
 */
#define F18A_GPU_BLKCPY          0

/*
 * Argument block for a compiled GPU routine. func is copied to >3F01;
 * arg[0..5] to >3F02-0D; result[0..5] is read from >3F20-2F. status is the
 * GPU status byte from >3F0F.
 */
/**
 * Argument and result block for a compiled GPU routine passed to `f18a_gpu_call`.
 *
 * @field func GPU function ID copied to `>3F01`.
 * @field status GPU status byte read from `>3F0F` (0 = OK).
 * @field arg Up to six 16-bit arguments copied to `>3F02`-`>3F0D`.
 * @field result Up to six 16-bit results read from `>3F20`-`>3F2F`.
 */
struct GpuCall {
    unsigned char func;
    unsigned char status;
    unsigned int arg[6];
    unsigned int result[6];
};

/**
 * SAMS allocator capacity returned by `sys_sams_info`.
 *
 * @field next_page Next SAMS page that would be allocated.
 * @field total_pages Total number of 4K SAMS pages installed.
 */
struct SamsInformation {
  int next_page;
  int total_pages;
};

/*
  Peripheral Access Block
*/
/**
 * Peripheral Access Block used by record-oriented DSR file calls.
 *
 * @field OpCode DSR operation code.
 * @field Status File type and error status bits (`DSR_TYPE_*`, DSR error codes).
 * @field VDPBuffer VDP address of the data buffer.
 * @field RecordLength Record length; 0 on open requests autodetection.
 * @field CharCount Number of bytes read or number of bytes to write.
 * @field RecordNumber Record number for normal files, or available byte count for PROGRAM files.
 * @field ScreenOffset BASIC screen bias; also receives file status on a status call.
 * @field NameLength Length of `pName` up to the terminator; 0 lets FC use the full C string.
 */
struct PAB {
    unsigned char OpCode;		// see DSR_xxx list above
    unsigned char Status;		// file type and error code (DSR_ERR_xxx and DSR_TYPE_xxx)
    unsigned int  VDPBuffer;		// address of the data buffer in VDP memory
    unsigned char RecordLength;		// size of records. Not used for PROGRAM type. >00 on open means autodetect
    unsigned char CharCount;		// number of bytes read or number of bytes to write
    unsigned int  RecordNumber;		// record number for normal files, available bytes (LOAD or SAVE) for PROGRAM type
    unsigned char ScreenOffset;		// Used in BASIC for screen BIAS. Also returns file status on Status call. (DSR_STATUS_xxx)
    unsigned char NameLength;		// for this implementation only, set to zero to read the length from the string
    char *pName;			// for this implementation only, must be a valid C String even if length is set
};

/*
  For direct input and direct file meta data is represented as AddInfo ( or additional information )
*/
/**
 * Additional information block used by direct Level-2 input/output calls.
 *
 * @field buffer VDP/CPU buffer address associated with the transfer.
 * @field first_sector First sector/block number; 0 selects the file metadata block.
 * @field flags File type and protection flags.
 * @field recs_per_sec Records per 256-byte sector.
 * @field eof_offset Byte offset of EOF within the last sector.
 * @field rec_length Record length.
 * @field records Record count in byte-swapped (swizzled) form.
 */
struct AddInfo {
  unsigned int buffer;
  unsigned int first_sector;
  unsigned char flags;
  unsigned char recs_per_sec;
  unsigned char eof_offset;
  unsigned char rec_length;
  unsigned int records; // swizzled
};

/*
  File open mode types, default DISPLAY, FIXED, UPDATE, SEQUENTIAL
*/
/**
 * DSR variable-length record mode.
 */
#define DSR_TYPE_VARIABLE	0x10
/**
 * DSR internal (binary) file mode.
 */
#define DSR_TYPE_INTERNAL	0x08
/**
 * DSR output mode.
 */
#define DSR_TYPE_OUTPUT		0x02
/**
 * DSR input mode.
 */
#define DSR_TYPE_INPUT		0x04
/**
 * DSR append mode (input and output).
 */
#define DSR_TYPE_APPEND		0x06
/**
 * DSR relative-record mode.
 */
#define DSR_TYPE_RELATIVE	0x01

/*
  catalog call back functions
*/
/**
 * A directory entry passed to a `dsr_catalog` directory callback.
 *
 * @field name File name, NUL-padded, up to 11 characters.
 * @field type TI file type descriptor.
 * @field sectors Allocated size in 256-byte sectors.
 * @field reclen Record length.
 * @field ts_hour Last-modified hour.
 * @field ts_min Last-modified minute.
 * @field ts_second Last-modified second.
 * @field ts_year Last-modified year.
 * @field ts_month Last-modified month.
 * @field ts_day Last-modified day.
 */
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

/**
 * Volume information passed to a `dsr_catalog` volume callback.
 *
 * @field volname Volume name, NUL-padded, up to 11 characters.
 * @field total Total sectors on the volume.
 * @field available Free sectors on the volume.
 * @field timestamps Nonzero when the device reports file timestamps.
 * @field dsr Reserved; not populated by the catalog callback.
 */
struct VolInfo {
  char volname[11];
  int total;
  int available;
  char timestamps;
  struct DeviceServiceRoutine* dsr;
};

/**
 * Callback invoked for the volume record during `dsr_catalog`.
 */
typedef void (*vol_entry_cb)(struct VolInfo*);
/**
 * Callback invoked for each directory entry during `dsr_catalog`.
 */
typedef void (*dir_entry_cb)(struct DirEntry*);

/*
  clock DateTime structure
*/
/**
 * Current date and time returned by `time_get`.
 *
 * @field year Full four-digit year (0 if the clock does not provide one).
 * @field month Month, 1..12.
 * @field day Day of month, 1..31.
 * @field hours Hour in 12-hour form, 1..12.
 * @field minutes Minute, 0..59.
 * @field seconds Second, 0..59.
 * @field pm 0 for AM, 1 for PM.
 * @field dayOfWeek Day of week, 0 = Sunday.
 */
struct DateTime {
  unsigned int year;
  unsigned char month;
  unsigned char day;
  unsigned char hours;
  unsigned char minutes;
  unsigned char seconds;
  unsigned char pm;
  unsigned char dayOfWeek;
};

/*
  fc_parse_path_param option constants
 */
/**
 * Path parsing: path is optional.
 */
#define PR_OPTIONAL 0x0000
/**
 * Path parsing: path is required.
 */
#define PR_REQUIRED 0x0001
/**
 * Path parsing: path may contain wildcards.
 */
#define PR_WILDCARD 0x0002

/*
  response hook for terminal CSI commands that
  transmit back to server. For use fc_set_identify_hook.
  If flag is 1, send ANSI identify code, if 52, send vt52 code
 */
/**
 * Terminal identify-response hook; `flag` is 1 for an ANSI DSR or 52 for a VT52 response.
 */
typedef void (*identify_callback)(int flag);

/*
  speech LPC code tracking cursor structure
 */
/**
 * Incremental TMS5220 LPC playback cursor used by `speech_start` and `speech_continue`.
 *
 * @field addr Pointer to the next LPC data byte to send.
 * @field remaining Number of LPC bytes not yet sent.
 */
struct LpcPlaybackCtx {
    char* addr;
    int remaining;
};

/*
  TIPI Mouse return data and butten masks
 */
/**
 * TIPI mouse delta, button, and pointer-position data used by the `mouse_*` API.
 *
 * @field mx Relative mouse x movement delta.
 * @field my Relative mouse y movement delta.
 * @field buttons Button bitmask (`MB_*`).
 * @field pointerx Current pointer x coordinate.
 * @field pointery Current pointer y coordinate.
 */
struct MouseData {
  char mx;
  char my;
  char buttons;
  int pointerx;
  int pointery;
};

/**
 * Mouse left button bit.
 */
#define MB_LEFT 0x01
/**
 * Mouse right button bit.
 */
#define MB_RIGHT 0x02
/**
 * Mouse middle button bit.
 */
#define MB_MID 0x04

/*
  Mouse pointer styles for mouse_set_pointer
 */
/**
 * Normal arrow pointer.
 */
#define MP_NORMAL       0
/**
 * Scroll-down pointer.
 */
#define MP_SCROLL_DOWN  2
/**
 * Scroll-up pointer.
 */
#define MP_SCROLL_UP    3
/**
 * Page-down pointer.
 */
#define MP_PAGE_DOWN    4
/**
 * Page-up pointer.
 */
#define MP_PAGE_UP      5
/**
 * Busy/hourglass pointer.
 */
#define MP_BUSY         6

/*
  State for reentrant bufferedio socket api
 */
/**
 * Reentrant buffered socket reader state used by the `sockbuf_*` API.
 *
 * @field socket_id TIPI socket handle byte.
 * @field buffer Internal receive buffer (256 bytes).
 * @field available Number of unread bytes in `buffer`.
 * @field lastline Backing storage for the line returned by `sockbuf_readline` (256 bytes).
 * @field loaded Internal flag: whether the buffer is currently loaded.
 * @field tls Transport type: `TCP` (0) or `TLS` (1).
 */
struct SocketBuffer {
  unsigned int socket_id;
  char buffer[256];
  int available;
  char lastline[256];
  int loaded;
  int tls;
};

/**
 * Use a TLS socket transport.
 */
#define TLS 1
/**
 * Use a plain TCP socket transport.
 */
#define TCP 0

/*
 * var_set() status codes. var_set() never prints; it returns one of these.
 * VAR_OK is 0 so callers can test it as a boolean.
 */
/**
 * Operation completed successfully.
 */
#define VAR_OK 0
/**
 * Variable name pointer is NULL.
 */
#define VAR_ERR_INVALID_NAME 1
/**
 * Variable name exceeds 11 characters.
 */
#define VAR_ERR_NAME_TOO_LONG 2
/**
 * Variable value exceeds 81 characters.
 */
#define VAR_ERR_VALUE_TOO_LONG 3
/**
 * Environment dictionary cannot grow.
 */
#define VAR_ERR_ENV_FULL 4

/*
 Linked List stack that shoves oldest items off to make room if necessary.
 Use with fc_list_ functions.
 */
/**
 * Fixed-buffer LIFO list control block used by the `list_*` API.
 *
 * @field addr Start of the newest entry / next write position.
 * @field end End of allocated list storage.
 * @field ceiling One past the last usable byte.
 */
struct List {
  char* addr;
  char* end;
  char* ceiling;
};
  
/**
 * Header preceding each variable-length payload stored in a `struct List`.
 *
 * @field length Payload size in bytes.
 * @field data Flexible payload byte array of `length` bytes.
 */
struct ListEntry {
  int length;
  char data[];
};



/*
  Rom address tables
*/

// memcpy is special, it is in all bank of the cartridge
extern void* memcpy(void* dest, const void* src, int count);

/*
  TUI widget types
*/
/**
 * TUI widget type tags stored in `tui_widget.type`.
 *
 * @value TUI_WIDGET_BUTTON Push-button widget.
 * @value TUI_WIDGET_LABEL Static text label.
 * @value TUI_WIDGET_LIST Scrollable selection list.
 * @value TUI_WIDGET_TEXTFIELD Single-line editable text field.
 * @value TUI_WIDGET_CHECKBOX Checkbox widget.
 * @value TUI_WIDGET_PROGRESSBAR Progress bar widget.
 */
enum tui_widget_type {
    TUI_WIDGET_BUTTON,
    TUI_WIDGET_LABEL,
    TUI_WIDGET_LIST,
    TUI_WIDGET_TEXTFIELD,
    TUI_WIDGET_CHECKBOX,
    TUI_WIDGET_PROGRESSBAR,
};

/*
  TUI event types
*/
/**
 * TUI event type tags stored in `tui_event.type`.
 *
 * @value TUI_EV_NONE No event.
 * @value TUI_EV_KEY Key press delivered to the application.
 * @value TUI_EV_MOUSE_CLICK Mouse click event.
 * @value TUI_EV_MOUSE_MOVE Mouse movement event.
 * @value TUI_EV_WIDGET_ACTIVATED Focused widget activated (SPACE on a button, checkbox, or list).
 */
enum tui_event_type {
    TUI_EV_NONE = 0,
    TUI_EV_KEY,
    TUI_EV_MOUSE_CLICK,
    TUI_EV_MOUSE_MOVE,
    TUI_EV_WIDGET_ACTIVATED,
};

/*
  TUI event structure
*/
/**
 * A TUI input or widget-activation event returned by `tui_get_event`.
 *
 * @field type Event type (`TUI_EV_*`).
 * @field widget Widget associated with the event, or NULL.
 * @field key Key code for `TUI_EV_KEY` events.
 * @field mx Mouse x coordinate for mouse events.
 * @field my Mouse y coordinate for mouse events.
 * @field buttons Mouse button bitmask for mouse events.
 */
struct tui_event {
    enum tui_event_type type;
    struct tui_widget* widget;
    int key;
    int mx;
    int my;
    int buttons;
};

/*
  TUI widget base structure
*/
/**
 * Common header for all TUI widgets.
 *
 * @field type Widget type (`TUI_WIDGET_*`).
 * @field x Position relative to the parent window's content area.
 * @field y Position relative to the parent window's content area.
 * @field w Widget width in cells.
 * @field h Widget height in cells.
 * @field flags Internal TUI widget state flags.
 * @field parent Owning window.
 * @field next Next widget in the owning window's list.
 */
struct tui_widget {
    enum tui_widget_type type;
    int x;
    int y;
    int w;
    int h;
    unsigned char flags;
    struct tui_window* parent;
    struct tui_widget* next;
};

/*
  TUI window structure
*/

/**
 * Draw the top window border and title area.
 */
#define TUI_BF_TOP    0x01
/**
 * Draw the bottom window border.
 */
#define TUI_BF_BOTTOM 0x02
/**
 * Draw the left and right window borders.
 */
#define TUI_BF_SIDES  0x04
/**
 * Draw all window borders.
 */
#define TUI_BF_ALL    0x07

/**
 * A TUI window, including its border, content area, title, and child lists.
 *
 * @field x Outer screen x position of the window.
 * @field y Outer screen y position of the window.
 * @field w Outer window width in cells.
 * @field h Outer window height in cells.
 * @field cx Content-area x origin.
 * @field cy Content-area y origin.
 * @field cw Content-area width in cells.
 * @field ch Content-area height in cells.
 * @field fg Window foreground color.
 * @field bg Window background color.
 * @field border_flags Border flag bits (`TUI_BF_*`).
 * @field title Window title buffer (up to 40 characters plus NUL).
 * @field children Linked list of child widgets.
 * @field focus Currently focused child widget, or NULL.
 * @field next Next window in the TUI window list.
 */
struct tui_window {
    int x;
    int y;
    int w;
    int h;
    int cx;
    int cy;
    int cw;
    int ch;
    int fg;
    int bg;
    unsigned char border_flags;
    char title[41];
    struct tui_widget* children;
    struct tui_widget* focus;
    struct tui_window* next;
};

/**
 * Alias for `struct tui_window`.
 */
typedef struct tui_window tui_win_t;
/**
 * Alias for `struct tui_widget`.
 */
typedef struct tui_widget tui_widget_t;
#define FC_AUDIO_BEEP 0x0
#define FC_AUDIO_HONK 0x1
#define FC_DSR_CATALOG 0x2
#define FC_DSR_CLOSE 0x3
#define FC_DSR_DELETE 0x4
#define FC_DSR_EA5_LOAD 0x5
#define FC_DSR_FIND 0x6
#define FC_DSR_OPEN 0x7
#define FC_DSR_PRG_LOAD 0x8
#define FC_DSR_PRG_SAVE 0x9
#define FC_DSR_READ 0xa
#define FC_DSR_READ_CPU 0xb
#define FC_DSR_RESET 0xc
#define FC_DSR_SCRATCH 0xd
#define FC_DSR_STATUS 0xe
#define FC_DSR_WRITE 0xf
#define FC_EXEC_CMD 0x10
#define FC_HEX_FROM_UINT 0x11
#define FC_HEX_TO_INT 0x12
#define FC_LIST_GET 0x13
#define FC_LIST_INIT 0x14
#define FC_LIST_POP 0x15
#define FC_LIST_PUSH 0x16
#define FC_LVL2_FORMAT 0x17
#define FC_LVL2_INPUT 0x18
#define FC_LVL2_INPUT_CPU 0x19
#define FC_LVL2_MKDIR 0x1a
#define FC_LVL2_OUTPUT 0x1b
#define FC_LVL2_OUTPUT_CPU 0x1c
#define FC_LVL2_PROTECT 0x1d
#define FC_LVL2_RENAME 0x1e
#define FC_LVL2_RENDIR 0x1f
#define FC_LVL2_RMDIR 0x20
#define FC_LVL2_SECTOR_READ 0x21
#define FC_LVL2_SECTOR_WRITE 0x22
#define FC_LVL2_SETDIR 0x23
#define FC_MOUSE_HIDE 0x24
#define FC_MOUSE_MOVE 0x25
#define FC_MOUSE_READ 0x26
#define FC_MOUSE_SET_POINTER 0x27
#define FC_MOUSE_SHOW 0x28
#define FC_PATH_PARSE 0x29
#define FC_PATH_TO_IOCODE 0x2a
#define FC_SAMS_ALLOC_PAGES 0x2b
#define FC_SAMS_FREE_PAGES 0x2c
#define FC_SAMS_MAP_PAGE 0x2d
#define FC_SAMS_READ_PAGE 0x2e
#define FC_SND_PLAY 0x2f
#define FC_SND_PLAYING 0x30
#define FC_SND_START 0x31
#define FC_SND_STOP 0x32
#define FC_SND_TICK 0x33
#define FC_SOCKBUF_INIT 0x34
#define FC_SOCKBUF_READLINE 0x35
#define FC_SOCKBUF_READSTREAM 0x36
#define FC_SPEECH_CONTINUE 0x37
#define FC_SPEECH_DETECT 0x38
#define FC_SPEECH_RESET 0x39
#define FC_SPEECH_SAY_DATA 0x3a
#define FC_SPEECH_SAY_VOCAB 0x3b
#define FC_SPEECH_START 0x3c
#define FC_SPEECH_WAIT 0x3d
#define FC_STR_CAT 0x3e
#define FC_STR_CMP 0x3f
#define FC_STR_CMP_ICASE 0x40
#define FC_STR_COPY 0x41
#define FC_STR_ENDSWITH 0x42
#define FC_STR_FROM_BASIC 0x43
#define FC_STR_FROM_FLOAT 0x44
#define FC_STR_FROM_UINT 0x45
#define FC_STR_INDEX_OF 0x46
#define FC_STR_LAST_INDEX_OF 0x47
#define FC_STR_LEN 0x48
#define FC_STR_NCOPY 0x49
#define FC_STR_SET 0x4a
#define FC_STR_STARTSWITH 0x4b
#define FC_STR_TO_INT 0x4c
#define FC_STR_TOKEN 0x4d
#define FC_STR_TOKEN_NEXT 0x4e
#define FC_STR_TOKEN_PEEK 0x4f
#define FC_SYS_INFO 0x50
#define FC_SYS_SAMS_INFO 0x51
#define FC_TCP_CLOSE 0x52
#define FC_TCP_CONNECT 0x53
#define FC_TCP_READ_SOCKET 0x54
#define FC_TCP_SEND_CHARS 0x55
#define FC_TERM_CLS 0x56
#define FC_TERM_DROP_DOWN 0x57
#define FC_TERM_GETS 0x58
#define FC_TERM_GOTOXY 0x59
#define FC_TERM_KSCAN 0x5a
#define FC_TERM_PUTC 0x5b
#define FC_TERM_PUTS 0x5c
#define FC_TERM_SET_BG_COLOR 0x5d
#define FC_TERM_SET_BORDER_COLOR 0x5e
#define FC_TERM_SET_IDENTIFY_HOOK 0x5f
#define FC_TERM_SET_TEXT_COLOR 0x60
#define FC_TIME_GET 0x61
#define FC_TIPI_LOG 0x62
#define FC_TIPI_OFF 0x63
#define FC_TIPI_ON 0x64
#define FC_TIPI_RECVMSG 0x65
#define FC_TIPI_SENDMSG 0x66
#define FC_TLS_CLOSE 0x67
#define FC_TLS_CONNECT 0x68
#define FC_TLS_READ_SOCKET 0x69
#define FC_TLS_SEND_CHARS 0x6a
#define FC_VAR_GET 0x6b
#define FC_VAR_SET 0x6c
#define FC_VDP_CURSOR_ADDR 0x6d
#define FC_VDP_SETCHAR 0x6e
#define FC_GFX_SCREEN 0x6f
#define FC_GFX_GET_INFO 0x70
#define FC_GFX_COLOR 0x71
#define FC_GFX_SET_PAGE 0x72
#define FC_GFX_SET_CURSOR 0x73
#define FC_GFX_GET_CURSOR 0x74
#define FC_GFX_CLEAR 0x75
#define FC_GFX_PSET 0x76
#define FC_GFX_PRESET 0x77
#define FC_GFX_POINT 0x78
#define FC_GFX_LINE 0x79
#define FC_GFX_CIRCLE 0x7a
#define FC_GFX_ELLIPSE 0x7b
#define FC_GFX_PAINT 0x7c
#define FC_GFX_DRAW 0x7d
#define FC_GFX_COPY 0x7e
#define FC_GFX_PATTERN_DEFINE 0x7f
#define FC_GFX_TILE 0x80
#define FC_GFX_SPRITE_PATTERN 0x81
#define FC_GFX_SPRITE 0x82
#define FC_GFX_SPRITE_LOC 0x83
#define FC_GFX_SPRITE_HIDE 0x84
#define FC_GFX_SPRITE_ENABLE 0x85
#define FC_GFX_SPRITE_STATUS 0x86
#define FC_GFX_PALETTE_SET 0x87
#define FC_TUI_BOX 0x88
#define FC_TUI_BOX_TITLE 0x89
#define FC_TUI_BUTTON_CREATE 0x8a
#define FC_TUI_BUTTON_SET_LABEL 0x8b
#define FC_TUI_CHECKBOX_CREATE 0x8c
#define FC_TUI_CHECKBOX_GET 0x8d
#define FC_TUI_CHECKBOX_SET 0x8e
#define FC_TUI_CONFIRM_BOX 0x8f
#define FC_TUI_DISPATCH_EVENT 0x90
#define FC_TUI_DONE 0x91
#define FC_TUI_FILL 0x92
#define FC_TUI_GET_EVENT 0x93
#define FC_TUI_GET_FOCUS 0x94
#define FC_TUI_GOTOXY 0x95
#define FC_TUI_HAS_COLOR 0x96
#define FC_TUI_HLINE 0x97
#define FC_TUI_INIT 0x98
#define FC_TUI_INPUT_BOX 0x99
#define FC_TUI_LABEL_CREATE 0x9a
#define FC_TUI_LABEL_SET_TEXT 0x9b
#define FC_TUI_LIST_ADD 0x9c
#define FC_TUI_LIST_CLEAR 0x9d
#define FC_TUI_LIST_COUNT 0x9e
#define FC_TUI_LIST_CREATE 0x9f
#define FC_TUI_LIST_GET_SELECTED 0xa0
#define FC_TUI_LIST_INSERT 0xa1
#define FC_TUI_LIST_REMOVE 0xa2
#define FC_TUI_LIST_SET_SELECTED 0xa3
#define FC_TUI_MENU_CREATE 0xa4
#define FC_TUI_MENU_DESTROY 0xa5
#define FC_TUI_MENU_GET_SELECTED 0xa6
#define FC_TUI_MESSAGE_BOX 0xa7
#define FC_TUI_PROGRESSBAR_CREATE 0xa8
#define FC_TUI_PROGRESSBAR_SET 0xa9
#define FC_TUI_PUTC 0xaa
#define FC_TUI_PUTS 0xab
#define FC_TUI_SCREEN_HEIGHT 0xac
#define FC_TUI_SCREEN_WIDTH 0xad
#define FC_TUI_SET_COLOR 0xae
#define FC_TUI_SET_FOCUS 0xaf
#define FC_TUI_TEXTFIELD_CREATE 0xb0
#define FC_TUI_TEXTFIELD_GET 0xb1
#define FC_TUI_TEXTFIELD_SET 0xb2
#define FC_TUI_TEXTFIELD_SET_CURSOR 0xb3
#define FC_TUI_VLINE 0xb4
#define FC_TUI_WIDGET_DESTROY 0xb5
#define FC_TUI_WIDGET_DISABLE 0xb6
#define FC_TUI_WIDGET_ENABLE 0xb7
#define FC_TUI_WIDGET_FOCUS 0xb8
#define FC_TUI_WIDGET_HIDE 0xb9
#define FC_TUI_WIDGET_SHOW 0xba
#define FC_TUI_WIN_CLOSE 0xbb
#define FC_TUI_WIN_GOTOXY 0xbc
#define FC_TUI_WIN_MOVE 0xbd
#define FC_TUI_WIN_OPEN 0xbe
#define FC_TUI_WIN_PRINTF 0xbf
#define FC_TUI_WIN_PUTC 0xc0
#define FC_TUI_WIN_PUTS 0xc1
#define FC_TUI_WIN_RESIZE 0xc2
#define FC_TUI_WIN_SCROLL 0xc3
#define FC_TUI_WIN_SET_COLORS 0xc4
#define FC_TUI_WIN_SET_TITLE 0xc5
#define FC_TUI_WIN_SET_BORDER 0xc6
#define FC_FC_EXIT 0xc7
#define FC_GFX_SPRITE_COLOR 0xc8
#define FC_GFX_SPRITE_PATTERN_INDEX 0xc9
#define FC_TUI_MOUSE_DISABLE 0xca
#define FC_TUI_MOUSE_ENABLE 0xcb
#define FC_F18A_GPU_COPY 0xcc
#define FC_F18A_GPU_EXEC 0xcd
#define FC_F18A_GPU_FILL 0xce
#define FC_F18A_GPU_INFO 0xcf
#define FC_F18A_GPU_CALL 0xd0
#define FC_TUI_SET_TAB_FOCUS 0xd1

/**
 * Plays the high system beep (~1398 Hz for ~10 video frames).
 *
 * **Parameters / returns:** none. Blocks until complete.
 */

// function: void audio_beep()
DECL_FC_API_CALL(FC_AUDIO_BEEP, audio_beep, void, (), ())

/**
 * Plays the low system honk (~218 Hz for ~10 video frames). Used by FC's own
 * line-editor overflow (`term_gets`) and general "error" feedback.
 *
 * **Parameters / returns:** none. Blocks until complete.
 *
 * ## See Also
 *
 * - [Soundlist API](snd.md) -- custom tones, chords, and non-blocking playback.
 * - [Speech API](speech.md) -- the TMS5220 speech synthesizer.
 */

// function: void audio_honk()
DECL_FC_API_CALL(FC_AUDIO_HONK, audio_honk, void, (), ())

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

// function: unsigned int dsr_catalog(struct DeviceServiceRoutine* dsr, const char* pathname, vol_entry_cb vol_cb, dir_entry_cb dir_cb)
DECL_FC_API_CALL(FC_DSR_CATALOG, dsr_catalog, unsigned int, (struct DeviceServiceRoutine* dsr, const char* pathname, vol_entry_cb vol_cb, dir_entry_cb dir_cb), (dsr, pathname, vol_cb, dir_cb))

/**
 * Closes the file described by `pab`.
 *
 * **Parameters:** `dsr` device; `pab` the PAB used to open the file (its `pName`
 * must still be valid -- the name is re-transmitted).
 *
 * **Returns:** 0 or an error code (see Return values).
 */

// function: unsigned int dsr_close(struct DeviceServiceRoutine* dsr, struct PAB* pab)
DECL_FC_API_CALL(FC_DSR_CLOSE, dsr_close, unsigned int, (struct DeviceServiceRoutine* dsr, struct PAB* pab), (dsr, pab))

/**
 * Deletes (scratches) a file by name. Set `pab->pName` first; no open is
 * required.
 *
 * **Returns:** 0 or an error code.
 */

// function: unsigned int dsr_delete(struct DeviceServiceRoutine* dsr, struct PAB* pab)
DECL_FC_API_CALL(FC_DSR_DELETE, dsr_delete, unsigned int, (struct DeviceServiceRoutine* dsr, struct PAB* pab), (dsr, pab))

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

// function: void dsr_ea5_load(struct DeviceServiceRoutine * dsr, const char *fname)
DECL_FC_API_CALL(FC_DSR_EA5_LOAD, dsr_ea5_load, void, (struct DeviceServiceRoutine * dsr, const char *fname), (dsr, fname))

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

// function: struct DeviceServiceRoutine* dsr_find(char* devicename, int crubase)
DECL_FC_API_CALL(FC_DSR_FIND, dsr_find, struct DeviceServiceRoutine*, (char* devicename, int crubase), (devicename, crubase))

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

// function: unsigned int dsr_open(struct DeviceServiceRoutine* dsr, struct PAB* pab, const char* fname, int flags, int reclen)
DECL_FC_API_CALL(FC_DSR_OPEN, dsr_open, unsigned int, (struct DeviceServiceRoutine* dsr, struct PAB* pab, const char* fname, int flags, int reclen), (dsr, pab, fname, flags, reclen))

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

// function: unsigned int dsr_prg_load(struct DeviceServiceRoutine* dsr, struct PAB* pab, const char* fname, int vdpaddr, int maxsize)
DECL_FC_API_CALL(FC_DSR_PRG_LOAD, dsr_prg_load, unsigned int, (struct DeviceServiceRoutine* dsr, struct PAB* pab, const char* fname, int vdpaddr, int maxsize), (dsr, pab, fname, vdpaddr, maxsize))

/**
 * SAVEs VDP memory to a PROGRAM file.
 *
 * **Parameters:** as `dsr_prg_load`, with `count` = bytes to write from
 * `vdpaddr`.
 *
 * **Returns:** 0 or an error code.
 */

// function: unsigned int dsr_prg_save(struct DeviceServiceRoutine* dsr, struct PAB* pab, const char* fname, int vdpaddr, int count)
DECL_FC_API_CALL(FC_DSR_PRG_SAVE, dsr_prg_save, unsigned int, (struct DeviceServiceRoutine* dsr, struct PAB* pab, const char* fname, int vdpaddr, int count), (dsr, pab, fname, vdpaddr, count))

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

// function: unsigned int dsr_read(struct DeviceServiceRoutine* dsr, struct PAB* pab, int recordNumber)
DECL_FC_API_CALL(FC_DSR_READ, dsr_read, unsigned int, (struct DeviceServiceRoutine* dsr, struct PAB* pab, int recordNumber), (dsr, pab, recordNumber))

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

// function: unsigned int dsr_read_cpu(struct DeviceServiceRoutine* dsr, struct PAB* pab, int recordNumber, char* recordBuf)
DECL_FC_API_CALL(FC_DSR_READ_CPU, dsr_read_cpu, unsigned int, (struct DeviceServiceRoutine* dsr, struct PAB* pab, int recordNumber, char* recordBuf), (dsr, pab, recordNumber, recordBuf))

/**
 * Rewinds an open sequential file to the first record (the classic REWIND op).
 *
 * **Parameters:** `record` is placed in the PAB record number field; callers pass
 * 0. **Returns:** 0 or an error code.
 */

// function: unsigned int dsr_reset(struct DeviceServiceRoutine* dsr, struct PAB* pab, int record)
DECL_FC_API_CALL(FC_DSR_RESET, dsr_reset, unsigned int, (struct DeviceServiceRoutine* dsr, struct PAB* pab, int record), (dsr, pab, record))

/**
 * Issues the DSR SCRATCH function (byte-level scratch of a relative file region;
 * most classic DSRs do not implement it -- prefer `dsr_delete` to remove files).
 *
 * **Parameters / returns:** as `dsr_reset`.
 */

// function: unsigned int dsr_scratch(struct DeviceServiceRoutine* dsr, struct PAB* pab, int record)
DECL_FC_API_CALL(FC_DSR_SCRATCH, dsr_scratch, unsigned int, (struct DeviceServiceRoutine* dsr, struct PAB* pab, int record), (dsr, pab, record))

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

// function: unsigned int dsr_status(struct DeviceServiceRoutine* dsr, struct PAB* pab)
DECL_FC_API_CALL(FC_DSR_STATUS, dsr_status, unsigned int, (struct DeviceServiceRoutine* dsr, struct PAB* pab), (dsr, pab))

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

// function: unsigned int dsr_write(struct DeviceServiceRoutine* dsr, struct PAB* pab, char* record, int reclen)
DECL_FC_API_CALL(FC_DSR_WRITE, dsr_write, unsigned int, (struct DeviceServiceRoutine* dsr, struct PAB* pab, char* record, int reclen), (dsr, pab, record, reclen))

/**
 * Runs one Force Command shell command line **synchronously** and returns its
 * error level.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `command` | `char*` | A full command line exactly as typed at the FC prompt: `"DIR DSK1."`, `"MYPROG arg1"`, `"X = 5"`, even `"IF ... THEN ..."`. `$VAR` substitution and shell preprocessing apply. Truncated to 255 characters. |
 *
 * **Returns:** the shell's result value for the command: `0` on success,
 * non-zero error level otherwise (a launched executable's own exit status flows
 * through). A non-zero result also makes the shell print `error result: N` --
 * suppress that by ending the child normally or accepting the banner.
 *
 * **Details:**
 *
 * - The command runs nested inside your process: built-in commands execute
 *   directly; executables are loaded into their own SAMS pages and run to
 *   completion before you resume.
 * - State changes made by the command (CD, variable assignments, PATH edits)
 *   persist in the shared shell environment after the call.
 * - Your code and data banks remain mapped; with SAMS present FC copies the
 *   command into a private buffer so upper memory can be safely repaged during
 *   the launch.
 * - ForceCommand's heap handle window cache is invalidated before returning,
 *   so SAMS heap handles remain valid across the launched command.
 */

// function: int exec_cmd(char* command)
DECL_FC_API_CALL(FC_EXEC_CMD, exec_cmd, int, (char* command), (command))

/**
 * Converts a 16-bit value to hexadecimal text.
 *
 * **Parameters:** `x` -- treated as unsigned 16-bit (e.g. `0xFFFF` ->
 * `"FFFF"` even though the `int` is negative).
 *
 * **Returns:** pointer to a static 5-byte buffer holding **exactly four uppercase
 * hex digits with leading zeros** and a NUL (`"0000"`..`"FFFF"`). No prefix.
 * Clobbered by the next call.
 */

// function: char * hex_from_uint(unsigned int x)
DECL_FC_API_CALL(FC_HEX_FROM_UINT, hex_from_uint, char *, (unsigned int x), (x))

/**
 * Parses a hexadecimal string.
 *
 * **Parameters:** `s` -- optional leading whitespace, optional single `+`/`-`
 * sign, then hex digits. **Only `0-9` and uppercase `A-F` are recognized** --
 * lowercase letters stop the parse (`"1f"` yields 1, `"ff"` yields 0). No `0x`
 * support (a leading `"0x"` stops at the `x` and yields 0).
 *
 * **Returns:** the value (a 16-bit pattern; `"FFFF"` arrives as -1 in a signed
 * `int`), or `0` on empty input or when the magnitude exceeds 16 bits.
 */

// function: int hex_to_int(char* s)
DECL_FC_API_CALL(FC_HEX_TO_INT, hex_to_int, int, (char* s), (s))

/**
 * Peeks at an entry without removing it.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `list` | `struct List*` | The list. |
 * | `index` | `int` | `0` = newest, `1` = next-oldest, and so on. |
 *
 * **Returns:** pointer **into the list's buffer** to the entry header (use
 * `entry->length`, then `entry + 1` bytes of data), or `0` when the index runs
 * off the end or the list is empty.
 *
 * **Details:** the pointer is invalidated by any subsequent `list_push`/
 * `list_pop` (entries shift in memory). Copy what you need.
 */

// function: struct ListEntry* list_get(struct List* list, int index)
DECL_FC_API_CALL(FC_LIST_GET, list_get, struct ListEntry*, (struct List* list, int index), (list, index))

/**
 * Binds a list to a flat buffer spanning `[buffer, ceiling)`.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `list` | `struct List*` | Control block to initialize. |
 * | `addr` | `void*` | CPU address of the storage. |
 * | `ceiling` | `void*` | One past the last usable byte (pass `buffer + size`). |
 *
 * **Returns:** nothing. The buffer starts empty; its contents are untouched.
 */

// function: void list_init(struct List* list, void* addr, void* ceiling)
DECL_FC_API_CALL(FC_LIST_INIT, list_init, void, (struct List* list, void* addr, void* ceiling), (list, addr, ceiling))

/**
 * Removes the **newest** entry and copies it out.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `list` | `struct List*` | List to pop from. |
 * | `buffer` | `char*` | Destination for the payload. |
 * | `limit` | `int` | Maximum bytes to copy. |
 *
 * **Returns:** nothing.
 *
 * **Details:** no-ops on an empty list. If `limit` is smaller than the entry,
 * the copy is **truncated with no indication** and no NUL is appended -- fetch
 * the true size first with `list_get(list, 0)->length` when that matters.
 */

// function: void list_pop(struct List* list, char* buffer, int limit)
DECL_FC_API_CALL(FC_LIST_POP, list_pop, void, (struct List* list, char* buffer, int limit), (list, buffer, limit))

/**
 * Adds a new entry at the head, copying `length` bytes from `buffer`.
 *
 * **Parameters:** as pop, but `length` is exact.
 *
 * **Returns:** nothing.
 *
 * **Details:**
 *
 * - Each entry costs `2 + length` bytes (16-bit length word + payload).
 * - When the buffer is full, entries are **dropped from the oldest end** until
 *   the new one fits. Pushing more bytes than the whole buffer can hold never
 *   succeeds (the trim walks to an empty list); keep pushes clearly smaller
 *   than the allocation.
 * - Every push memshifts the existing contents toward the tail -- O(n). This is
 *   a small-record structure, not a fast path for bulk data.
 *
 * ## Example
 *
 * ```c
 * struct List recent;
 * char recentBuf[256];
 * char line[40];
 *
 * void remember() {
 *   list_push(&recent, line, str_len(line));
 * }
 *
 * int main() {
 *   list_init(&recent, recentBuf, recentBuf + 256);
 *   ...
 *   str_copy(line, "DSK1.NOTES.TXT");
 *   remember();
 *   ...
 *   // peek newest: entry->length is the byte count, payload follows the
 *   // 2-byte length word in the list's buffer
 *   struct ListEntry* e = list_get(&recent, 0);
 *   if (e != 0) {
 *     int n = e->length;
 *     ...
 *   }
 *   list_pop(&recent, line, 39);   // remove newest into line (bounded copy)
 *   return 0;
 * }
 * ```
 *
 * `struct ListEntry` provides a flexible `char data[]` member; index it as
 * `entry->data[i]` for `i` less than `entry->length`. `list_pop` copies the
 * payload out for you when a bounded copy is more convenient.
 *
 * ## See Also
 *
 * - [String API](str.md) -- payload string handling.
 * - [SAMS API](sams.md) -- for growable/unbounded storage needs.
 */

// function: void list_push(struct List* list, char* buffer, int length)
DECL_FC_API_CALL(FC_LIST_PUSH, list_push, void, (struct List* list, char* buffer, int length), (list, buffer, length))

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

// function: unsigned int lvl2_format(int crubase, unsigned int iocode, unsigned int tracks, unsigned int density, unsigned int sides, unsigned int interleave)
DECL_FC_API_CALL(FC_LVL2_FORMAT, lvl2_format, unsigned int, (int crubase, unsigned int iocode, unsigned int tracks, unsigned int density, unsigned int sides, unsigned int interleave), (crubase, iocode, tracks, density, sides, interleave))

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

// function: unsigned int lvl2_input(int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr)
DECL_FC_API_CALL(FC_LVL2_INPUT, lvl2_input, unsigned int, (int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr), (crubase, iocode, filename, blockcount, addInfoPtr))

/**
 * Same as `lvl2_input`, except the read data is delivered into the **CPU buffer
 * whose address you left in `addInfo->buffer`** (FC keeps it there on CPU-capable
 * devices, and copies VDP -> your buffer afterwards on classic devices).
 *
 * **Returns:** status byte. After the call `addInfo->buffer` again holds your CPU
 * address.
 */

// function: unsigned int lvl2_input_cpu(int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr)
DECL_FC_API_CALL(FC_LVL2_INPUT_CPU, lvl2_input_cpu, unsigned int, (int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr), (crubase, iocode, filename, blockcount, addInfoPtr))

/**
 * Creates a subdirectory in the currently selected directory.
 *
 * **Parameters:** `dirname` -- 10-char name, padded in place.
 *
 * **Returns:** status byte (expect `>0001`-style codes when the directory is
 * full, `>0002` when it exists).
 */

// function: unsigned int lvl2_mkdir(int crubase, unsigned int iocode, char *dirname)
DECL_FC_API_CALL(FC_LVL2_MKDIR, lvl2_mkdir, unsigned int, (int crubase, unsigned int iocode, char *dirname), (crubase, iocode, dirname))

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

// function: unsigned int lvl2_output(int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr)
DECL_FC_API_CALL(FC_LVL2_OUTPUT, lvl2_output, unsigned int, (int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr), (crubase, iocode, filename, blockcount, addInfoPtr))

/**
 * CPU-buffer counterpart: read the bytes to write from the CPU address in
 * `addInfo->buffer` (FC stages them into VDP first on classic devices).
 */

// function: unsigned int lvl2_output_cpu(int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr)
DECL_FC_API_CALL(FC_LVL2_OUTPUT_CPU, lvl2_output_cpu, unsigned int, (int crubase, unsigned int iocode, char *filename, unsigned int blockcount, struct AddInfo *addInfoPtr), (crubase, iocode, filename, blockcount, addInfoPtr))

/**
 * Sets or clears a file's protected attribute.
 *
 * **Parameters:** `protect` non-zero protects, zero unprotects.
 *
 * **Returns:** status byte.
 */

// function: unsigned int lvl2_protect(int crubase, unsigned int iocode, char *filename, int protect)
DECL_FC_API_CALL(FC_LVL2_PROTECT, lvl2_protect, unsigned int, (int crubase, unsigned int iocode, char *filename, int protect), (crubase, iocode, filename, protect))

/**
 * Renames a file in the current directory. Both names are 10-char, padded in
 * place. The device does **not** validate the new name.
 *
 * **Returns:** status byte.
 */

// function: unsigned int lvl2_rename(int crubase, unsigned int iocode, char *oldname, char *newname)
DECL_FC_API_CALL(FC_LVL2_RENAME, lvl2_rename, unsigned int, (int crubase, unsigned int iocode, char *oldname, char *newname), (crubase, iocode, oldname, newname))

/**
 * Renames a directory. Same conventions as `lvl2_rename`.
 */

// function: unsigned int lvl2_rendir(int crubase, unsigned int iocode, char *oldname, char *newname)
DECL_FC_API_CALL(FC_LVL2_RENDIR, lvl2_rendir, unsigned int, (int crubase, unsigned int iocode, char *oldname, char *newname), (crubase, iocode, oldname, newname))

/**
 * Deletes a directory; fails (device-defined bit) when it is not empty.
 */

// function: unsigned int lvl2_rmdir(int crubase, unsigned int iocode, char *dirname)
DECL_FC_API_CALL(FC_LVL2_RMDIR, lvl2_rmdir, unsigned int, (int crubase, unsigned int iocode, char *dirname), (crubase, iocode, dirname))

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

// function: unsigned int lvl2_sector_read(int crubase, unsigned int iocode, unsigned int sector, char* bufaddr)
DECL_FC_API_CALL(FC_LVL2_SECTOR_READ, lvl2_sector_read, unsigned int, (int crubase, unsigned int iocode, unsigned int sector, char* bufaddr), (crubase, iocode, sector, bufaddr))

/**
 * Writes one raw 256-byte sector from a CPU buffer. **Destructive**; returns the
 * status byte.
 */

// function: unsigned int lvl2_sector_write(int crubase, unsigned int iocode, unsigned int sector, char*bufaddr)
DECL_FC_API_CALL(FC_LVL2_SECTOR_WRITE, lvl2_sector_write, unsigned int, (int crubase, unsigned int iocode, unsigned int sector, char*bufaddr), (crubase, iocode, sector, bufaddr))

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

// function: unsigned int lvl2_setdir(int crubase, unsigned int iocode, char* path)
DECL_FC_API_CALL(FC_LVL2_SETDIR, lvl2_setdir, unsigned int, (int crubase, unsigned int iocode, char* path), (crubase, iocode, path))

/**
 * Removes the pointer sprites from the display. No-op on non-F18A/PICO9918 and
 * outside the supported text modes. **Parameters / returns:** none.
 */

// function: void mouse_hide()
DECL_FC_API_CALL(FC_MOUSE_HIDE, mouse_hide, void, (), ())

/**
 * Polls the hardware and repositions the rendered pointer.
 *
 * **Parameters:** `mouseData` a `MouseData` record (used for output; its fields are
 * updated).
 *
 * **Returns:** nothing.
 *
 * **Details:** performs a `mouse_read`, accumulates `mx`/`my` into
 * `pointerx`/`pointery`, clamps to X 8..247 and Y 0..238, and writes the new
 * position to both cursor sprites.
 *
 * Usage pattern (once per frame):
 *
 * ```c
 * mouse_move(&md);
 * // md.pointerx / md.pointery now hold the absolute position; map to cells:
 * int col = (md.pointerx - 8) / 8;
 * int row = md.pointery / 8;
 * ```
 */

// function: void mouse_move(struct MouseData* mouseData)
DECL_FC_API_CALL(FC_MOUSE_MOVE, mouse_move, void, (struct MouseData* mouseData), (mouseData))

/**
 * Fetches one mouse report from the TIPI mouse service (message `0x20`;
 * response is exactly 3 bytes).
 *
 * **Parameters:** `mouseData` destination record. **Only `mx`, `my`, `buttons` are
 * written.** Do nothing (struct untouched) when TIPI is unavailable.
 *
 * **Returns:** nothing.
 *
 * **Details:** deltas accumulate between reads -- poll at least once per frame
 * or fast motion is lost. `buttons` is the instantaneous held mask.
 */

// function: void mouse_read(struct MouseData* mouseData)
DECL_FC_API_CALL(FC_MOUSE_READ, mouse_read, void, (struct MouseData* mouseData), (mouseData))

/**
 * Selects the cursor art (see the shape table). Uploads the 16x16 black/white
 * pattern pair to the sprite pattern table (shared region at VRAM `>300`+).
 *
 * **Parameters:** `p` -- `MP_NORMAL`, `MP_SCROLL_DOWN`/`MP_SCROLL_UP`,
 * `MP_PAGE_DOWN`/`MP_PAGE_UP`, or `MP_BUSY`; unknown values fall back to the
 * arrow.
 *
 * **Returns:** nothing; no-op for rendering outside F18A/PICO9918 text modes.
 * Call before or
 * after `mouse_show`; the change takes effect on the next frame.
 */

// function: void mouse_set_pointer(int p)
DECL_FC_API_CALL(FC_MOUSE_SET_POINTER, mouse_set_pointer, void, (int p), (p))

/**
 * Enables pointer rendering: loads the normal arrow art, positions the two
 * cursor sprites (black outline + white fill) at `x = 128` and the vertical
 * center of the active text mode (`y = 96` in 24/48-row modes, `y = 120`
 * otherwise), and switches the F18A sprite extension on.
 *
 * **Parameters:** `mouseData` the record whose `pointerx`/`pointery` should be used as
 * the starting position (they are overwritten with the centered values).
 *
 * **Returns:** nothing.
 *
 * ## See Also
 *
 * - [TIPI API](tipi.md) -- the transport.
 * - [Graphics API](gfx.md) -- sprites 0 and 1 are consumed by the pointer.
 */

// function: void mouse_show(struct MouseData* mouseData)
DECL_FC_API_CALL(FC_MOUSE_SHOW, mouse_show, void, (struct MouseData* mouseData), (mouseData))

/**
 * Parses a device-qualified path (the way Force Command shell commands do) into a
 * DSR reference plus a cleaned path string.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `str_in` | `char*` | Raw input; may contain trailing arguments -- the first space-delimited token is the path. **Modified in place** (must be writable RAM). |
 * | `dsr` | `struct DeviceServiceRoutine**` | Out: receives the found device, or 0 on failure. Defaults to the current DSR first. |
 * | `buffer` | `char*` | Out: device-qualified path (at least 256 bytes), e.g. `"DSK1.SUB.MYFILE.TXT"`. |
 * | `requirements` | `int` | Bit flags (`PR_*` constants), below. |
 *
 * **Returns:** nothing -- check `*dsr == 0` for failure.
 *
 * **Predefined constants:**
 *
 * | Constant | Value | Meaning |
 * | -------- | ----- | ------- |
 * | `PR_OPTIONAL` | 0 | No path given is fine: resolve to the current DSR and current path. |
 * | `PR_REQUIRED` | 1 | A path must be present; missing input yields `*dsr = 0`. |
 * | `PR_WILDCARD` | 2 | Split a trailing `.*`/`.EXT` glob off into FC's global filter (for DIR-style filtering). |
 *
 * **Details:** recognizes an optional 4-hex-digit CRU base prefix
 * (`"1100.DSK1.FILE"`), the special relative name `".."` (parent directory), and
 * falls back to treating the token as relative to the current path. No colon
 * syntax -- nested directories are expressed with dots (`"TIPI.GAMES.SAVE."`).
 */

// function: void path_parse(char* str_in, struct DeviceServiceRoutine** dsr, char* buffer, int requirements)
DECL_FC_API_CALL(FC_PATH_PARSE, path_parse, void, (char* str_in, struct DeviceServiceRoutine** dsr, char* buffer, int requirements), (str_in, dsr, buffer, requirements))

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

// function: unsigned int path_to_iocode(const char* currentPath)
DECL_FC_API_CALL(FC_PATH_TO_IOCODE, path_to_iocode, unsigned int, (const char* currentPath), (currentPath))

/**
 * Reserves `count` contiguous SAMS pages from FC's global page allocator.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `count` | `int` | Number of 4K pages to take. |
 *
 * **Returns:** the **first page number** of the reserved block. The allocator is
 * a pure bump pointer -- it **does not fail and never returns -1**: if you ask
 * for pages past the end of installed memory you get page numbers that map
 * nothing. Check capacity yourself with `sys_sams_info` (`next_page + count
 * <= total_pages`) before allocating.
 *
 * **Details:** `sams_free_pages` only unwinds the most recent allocation, so
 * treat this as stack discipline. FC's own allocations (process code/data banks)
 * share the same counter -- everything you allocate is reclaimed when your
 * process exits.
 */

// function: int sams_alloc_pages(int count)
DECL_FC_API_CALL(FC_SAMS_ALLOC_PAGES, sams_alloc_pages, int, (int count), (count))

/**
 * Releases the `count` most recently allocated pages.
 *
 * **Parameters:** `count` pages to unwind.
 *
 * **Returns:** the new first-free page number (i.e. the updated allocator
 * position). There is no underflow check and no validation that you allocated
 * `count` -- freeing fewer pages than you took leaves the earlier pages claimed.
 */

// function: int sams_free_pages(int count)
DECL_FC_API_CALL(FC_SAMS_FREE_PAGES, sams_free_pages, int, (int count), (count))

/**
 * Maps a physical SAMS page into a 4K CPU slot.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `page` | `int` | Physical page number, `0` to `sys_sams_info().total_pages - 1`. Bits the card does not have are dropped; the page is not checked. |
 * | `addr` | `int` | Any address in the target 4K block -- only the top four bits matter (`addr >> 12`). `0xE800` behaves as `0xE000`. |
 *
 * **Returns:** nothing; there is no error path. Any 4K block (`>0000`..`>F000`)
 * can be remapped, but mapping below `>A000` will almost certainly break your
 * running code and stack, and mapping at `>2000`/`>3000` disturbs FC's API
 * tables.
 *
 * **Details:**
 *
 * - Implemented as the hardware CRU sequence: enable map writes (SBO 0), write
 *   the page byte to the map register for that block, disable (SBZ 0). Because
 *   map registers are word-addressed, the write touches the neighboring slot's
 *   byte too -- map multi-block ranges in **ascending order** so each neighbor is
 *   rewritten correctly immediately after.
 * - FC's heap windowing and banked-call trampoline manipulate `>E000`/`>F000`
 *   and `>A000`/`>B000` behind your back. Do not `sams_map_page` into those
 *   slots while handles are live, or save/restore them around your own use (see
 *   [Memory Map](../MemoryMap.md#sams-page-assignment)).
 */

// function: void sams_map_page(int page, int addr)
DECL_FC_API_CALL(FC_SAMS_MAP_PAGE, sams_map_page, void, (int page, int addr), (page, addr))

/**
 * Reads back the page currently mapped into a CPU slot. FC decodes the SAMS mapper register on every call, so the answer reflects the hardware, including mappings made directly by other code.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `slot` | `int` | Slot address: one of `0xA000`, `0xB000`, `0xC000`, `0xD000`, `0xE000`, `0xF000` (values inside the range behave as the containing 4K block). |
 *
 * **Returns:** the page id mapped there, or **-1** if `slot` is outside
 * `0xA000..0xF000`.
 *
 * **Details:** the value is read from the hardware on each call, not from a cache, so it stays correct after FC's bank trampoline, `resetSams`, or the heap windowing code. Pages above 255 are returned in full on cards that have them.
 *
 * ## Usage Notes
 *
 * - Save the existing mapping (`sams_read_page`) before remapping a slot, and
 *   restore it afterwards -- other code assumes the default layout: code in
 *   `>A000`/`>B000`, data `>C000`+, heap windows `>E000`/`>F000`.
 * - `sams_alloc_pages` + manual mapping is the right tool for big flat buffers
 *   (screen captures, data logs): allocate N contiguous pages, map one on
 *   demand, index within the 4K window.
 * - The heap handles are the right tool for many small variable-lifetime
 *   objects.
 *
 * ## See Also
 *
 * - [System Information API](sys.md) -- `sys_sams_info` for capacity checks.
 * - [Memory Map](../MemoryMap.md) -- the CPU, VDP, and SAMS layout.
 */

// function: int sams_read_page(int slot)
DECL_FC_API_CALL(FC_SAMS_READ_PAGE, sams_read_page, int, (int slot), (slot))

/**
 * Plays a soundlist to completion, **blocking the program**.
 *
 * **Parameters:** `list` -- CPU address of the encoded list (a `char[]`
 * array works).
 *
 * **Returns:** nothing; returns after the terminating 0 delay and a final mute +
 * frame. Every note's bytes are re-strobed once at completion so the chip ends
 * muted (`>9F >BF >DF >FF`).
 */

// function: void snd_play(const unsigned char *list)
DECL_FC_API_CALL(FC_SND_PLAY, snd_play, void, (const unsigned char *list), (list))

/**
 * **Returns:** non-zero while a soundlist is active, 0 when idle.
 */

// function: int snd_playing()
DECL_FC_API_CALL(FC_SND_PLAYING, snd_playing, int, (), ())

/**
 * Arms and starts a soundlist **without blocking** -- it advances only as you
 * call `snd_tick`.
 *
 * **Parameters:** as `snd_play`.
 *
 * **Returns:** nothing. The first commands execute on the first tick. Starting a
 * new list while one plays replaces it.
 */

// function: void snd_start(const unsigned char *list)
DECL_FC_API_CALL(FC_SND_START, snd_start, void, (const unsigned char *list), (list))

/**
 * Aborts the current soundlist immediately and mutes all four generators.
 *
 * **Parameters / returns:** none.
 */

// function: void snd_stop()
DECL_FC_API_CALL(FC_SND_STOP, snd_stop, void, (), ())

/**
 * Advances playback by exactly one tick (one frame's worth of time).
 *
 * **Parameters / returns:** none. No-op when nothing is playing. Call once per
 * video frame in your main loop, or from a v-blank service.
 *
 * ## Example
 *
 * ```c
 * char riff[] = {
 *   0x03, 0x81, 0xB4, 0x90, 0x08,   // 440 Hz tone, full volume, hold 8 ticks
 *   0x03, 0x82, 0x58, 0x90, 0x08,   // 587 Hz,  hold 8
 *   0x01, 0x9F, 0x00                // mute, delay 0 = end
 * };
 *
 * int main() {
 *   snd_start(riff);
 *   while (snd_playing()) {
 *     // ... game loop ...
 *     // call snd_tick() once per frame
 *   }
 *   return 0;
 * }
 * ```
 *
 * ## See Also
 *
 * - [Audio API](audio.md) -- chip register encoding, one-shot beeps.
 * - [Speech API](speech.md) -- continuous LPC speech, separately.
 */

// function: void snd_tick()
DECL_FC_API_CALL(FC_SND_TICK, snd_tick, void, (), ())

/**
 * Resets a buffer record and binds it to a socket.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `socket_buf` | `struct SocketBuffer*` | Record to initialize. |
 * | `tls` | `int` | `TLS` (1) to read via the tls_ family, `TCP` (0) for plain. Any non-zero value means TLS. |
 * | `socketId` | `int` | The socket handle byte already used with `tcp_connect`/`tls_connect`. |
 *
 * **Returns:** nothing.
 *
 * **Details:** zeroes both buffers and the read/available cursors. **Does not
 * open the socket** -- connect before or after init; data simply will not arrive
 * until the connection exists.
 */

// function: void sockbuf_init(struct SocketBuffer* socket_buf, int tls, unsigned int socketId)
DECL_FC_API_CALL(FC_SOCKBUF_INIT, sockbuf_init, void, (struct SocketBuffer* socket_buf, int tls, unsigned int socketId), (socket_buf, tls, socketId))

/**
 * Assembles one line of text from the socket.
 *
 * **Parameters:** `socket_buf` an initialized buffer bound to a connected socket.
 *
 * **Returns:** a pointer to `sb->lastline` (a NUL-terminated C string) or **`0`
 * (NULL)** when nothing complete could be read.
 *
 * **Details:**
 *
 * - A line terminates at **LF** (10). A CR (13) consumes itself plus an
 *   optional following LF, but a bare CR does not end the line.
 * - **The terminator bytes are kept**: the returned string still ends with
 *   `\r\n` or `\n`. Strip them before comparing:
 *   `int n = str_len(line); while (n > 0 && (line[n-1] == 10 || line[n-1] == 13)) line[n-1] = 0;`
 * - Lines longer than 255 characters cannot be returned (NULL).
 * - NULL is ambiguous: it means "no line right now" -- the reader retried its
 *   refill five times and gave up. It is not a reliable closed-connection
 *   signal; retry or track protocol state yourself.
 * - The pointer aliases `sb->lastline`, which is **cleared at the start of every
 *   call** -- copy anything you need to keep before reading the next line.
 */

// function: char* sockbuf_readline(struct SocketBuffer* socket_buf)
DECL_FC_API_CALL(FC_SOCKBUF_READLINE, sockbuf_readline, char*, (struct SocketBuffer* socket_buf), (socket_buf))

/**
 * Fills a CPU block with raw stream bytes.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `socket_buf` | `struct SocketBuffer*` | Initialized buffer bound to a connected socket. |
 * | `block` | `char*` | Destination, CPU memory. |
 * | `limit` | `int` | Bytes wanted. |
 *
 * **Returns:** the number of bytes actually placed (0..`limit`). 0 means the
 * socket produced nothing across the retry window.
 *
 * **Details:** consumes from the internal 256-byte buffer first, refilling from
 * the socket as needed (always in 256-byte pulls). When a refill comes back
 * empty it retries after a short delay, up to **5 consecutive empty reads**,
 * then returns whatever partial data it has -- so treat a short count as
 * "keep calling" rather than "error". No NUL termination is added.
 *
 * ## See Also
 *
 * - [Networking API](net.md) -- connect/send/close.
 * - [String API](str.md) -- working with the returned lines.
 */

// function: int sockbuf_readstream(struct SocketBuffer* socket_buf, char* block, int limit)
DECL_FC_API_CALL(FC_SOCKBUF_READSTREAM, sockbuf_readstream, int, (struct SocketBuffer* socket_buf, char* block, int limit), (socket_buf, block, limit))

/**
 * Feeds the next chunk of an in-progress speak-external stream.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `ctx` | `struct LpcPlaybackCtx*` | The same context passed to `speech_start` (declared in `fc_api.h`): `char* addr` (cursor, updated), `int remaining` (bytes left, decremented). |
 *
 * **Returns:** nothing.
 *
 * **Details:** reads the chip status first; only when the FIFO signals LOW does
 * it push **up to 8 more bytes**. Call once per frame after `speech_start` until
 * `ctx->remaining == 0`. The context carries all state, so multiple streams
 * could interleave (only one chip, though).
 */

// function: void speech_continue(struct LpcPlaybackCtx* ctx)
DECL_FC_API_CALL(FC_SPEECH_CONTINUE, speech_continue, void, (struct LpcPlaybackCtx* ctx), (ctx))

/**
 * Probes for a connected speech synthesizer.
 *
 * **Returns:** `1` if present, `0` if not.
 *
 * **Details:** resets the chip, issues a read command at PHROM address 0, and
 * checks for the `>AA` status pattern the 5220 emits on its data line.
 */

// function: int speech_detect()
DECL_FC_API_CALL(FC_SPEECH_DETECT, speech_detect, int, (), ())

/**
 * Resets the speech chip (command `>70` plus the ROM-mandated status read) and
 * prepares the safe-read machinery.
 *
 * **Parameters / returns:** none. Call it before first use if you have taken
 * over the chip by other means.
 */

// function: void speech_reset()
DECL_FC_API_CALL(FC_SPEECH_RESET, speech_reset, void, (), ())

/**
 * Speaks a raw TMS5220 **speak-external** byte stream from CPU memory.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `addr` | `char*` | The encoded LPC frames (12 bytes per frame; produced by a 5220 assembler/encoder). |
 * | `len` | `int` | Byte count. |
 *
 * **Returns:** nothing **when the data has been fed**, not when speech ends --
 * the FIFO may still be draining. Follow with `speech_wait()` to synchronize.
 *
 * **Details:** internally builds a temporary context and drives
 * `speech_start`/`speech_continue` from the v-blank, so this call itself blocks
 * for the feeding duration (roughly `len` bytes at the chip's rate).
 */

// function: void speech_say_data(const char* addr, int len)
DECL_FC_API_CALL(FC_SPEECH_SAY_DATA, speech_say_data, void, (const char* addr, int len), (addr, len))

/**
 * Speaks a phrase from the speech ROM's built-in vocabulary.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `phrase_addr` | `int` | A **byte address inside the TMS5220 64K PHROM space** identifying the phrase. Use the `VOCAB_*` constants from `vocab.h` -- e.g. `VOCAB_HELLO` (0x351A), `VOCAB_YES` (0x7D58), `VOCAB_NO` (0x3C4F). |
 *
 * **Returns:** nothing; returns as soon as the command is issued (speech
 * continues asynchronously). Use `speech_wait()` to block.
 *
 * **Details:** the 16-bit address is latched into the chip nibble-by-nibble
 * (LSB first) followed by the speak-vocabulary command. The complete set of
 * phrase constants (numbers, letters, words, and the `ZERO`..`NINE`/`DOLLARS`
 * series) is documented in [Speech Vocabulary](vocab.md).
 */

// function: void speech_say_vocab(int phrase_addr)
DECL_FC_API_CALL(FC_SPEECH_SAY_VOCAB, speech_say_vocab, void, (int phrase_addr), (phrase_addr))

/**
 * Begins a speak-external stream from a caller-owned context.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `ctx` | `struct LpcPlaybackCtx*` | Pre-fill `addr` with the buffer start and `remaining` with the byte count; both fields are then maintained by the API. |
 *
 * **Returns:** nothing.
 *
 * **Details:** issues the speak-external command (12-bit LPC, slowest speak
 * rate setting, speak-while-loading off) and pushes **up to the first 16 bytes**
 * into the chip FIFO. Then call `speech_continue(ctx)` once per frame.
 */

// function: void speech_start(struct LpcPlaybackCtx* ctx)
DECL_FC_API_CALL(FC_SPEECH_START, speech_start, void, (struct LpcPlaybackCtx* ctx), (ctx))

/**
 * Busy-waits until the speech synthesizer finishes talking.
 *
 * **Parameters / returns:** none. Polls the chip status until the TALK bit
 * clears. Pair it with `speech_say_vocab` / `speech_say_data` when you need
 * sequential phrases:
 *
 * ```c
 * speech_say_vocab(VOCAB_HELLO);
 * speech_wait();
 * speech_say_vocab(VOCAB_GOODBYE);
 * speech_wait();
 * ```
 *
 * ## See Also
 *
 * - [Speech Vocabulary](vocab.md) -- the full `VOCAB_*` phrase
 *   table.
 * - [Soundlist API](snd.md) -- tones on the shared sound subsystem.
 */

// function: void speech_wait()
DECL_FC_API_CALL(FC_SPEECH_WAIT, speech_wait, void, (), ())

/**
 * Appends `add` to the end of `dst`.
 *
 * **Returns:** `dst`. No bounds checking -- `dst` must have room for both plus a
 * NUL.
 */

// function: char * str_cat(char *dst, const char *add)
DECL_FC_API_CALL(FC_STR_CAT, str_cat, char *, (char *dst, const char *add), (dst, add))

/**
 * Byte-wise string comparison.
 *
 * **Returns:** negative if `a < b`, `0` if equal, positive if `a > b` -- the
 * magnitude is the difference of the first differing bytes. A strict prefix sorts
 * before the longer string.
 */

// function: int str_cmp(const char *a, const char *b)
DECL_FC_API_CALL(FC_STR_CMP, str_cmp, int, (const char *a, const char *b), (a, b))

/**
 * Case-insensitive comparison. ASCII `A-Z` folds to lowercase; bytes >= 0x80
 * compare by unsigned value. Sign convention as `str_cmp`.
 */

// function: int str_cmp_icase(const char *a, const char *b)
DECL_FC_API_CALL(FC_STR_CMP_ICASE, str_cmp_icase, int, (const char *a, const char *b), (a, b))

/**
 * Copies `s` including its NUL into `d`.
 *
 * **Returns:** `d`. No bounds checking (unlike `str_ncopy`). Code-space/literal
 * `s` is fine; `d` must be writable.
 */

// function: char * str_copy(char *d, const char *s)
DECL_FC_API_CALL(FC_STR_COPY, str_copy, char *, (char *d, const char *s), (d, s))

/**
 * **Returns:** 1 if `str` ends with `suffix`, 0 otherwise. An empty suffix
 * matches everything. Case-sensitive, byte-wise.
 */

// function: int str_endswith(const char *str, const char *suffix)
DECL_FC_API_CALL(FC_STR_ENDSWITH, str_endswith, int, (const char *str, const char *suffix), (str, suffix))

/**
 * Converts a **TI BASIC length-prefixed string** (one length byte, then that
 * many characters, no NUL -- the format used by disk catalogs and `CALL LOAD`
 * data) into a C string.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `str` | `char*` | Points at the length byte. |
 * | `buf` | `char*` | Destination; needs `length + 1` bytes. |
 *
 * **Returns:** the number of characters copied (the length byte's value).
 */

// function: int str_from_basic(const char *str, char *buf)
DECL_FC_API_CALL(FC_STR_FROM_BASIC, str_from_basic, int, (const char *str, char *buf), (str, buf))

/**
 * Formats a `double` (the TI 8-byte radix-100 float) as text.
 *
 * **Returns:** pointer to a static 80-byte buffer, clobbered by the next call.
 *
 * **Format rules (no rounding is performed -- up to 14 significant digits are
 * emitted):**
 *
 * - Zero prints as `"0"`.
 * - Negative values print with a leading `-`.
 * - Ordinary magnitudes print fixed-point with as many fractional digits as the
 *   mantissa holds, padding small whole numbers with trailing zeros.
 * - Values below `0.000001` (but not zero) print as `0.000...digits`.
 * - Very large or very small magnitudes print scientific notation:
 *   `d.dddde[NN]` or with a negative exponent `d.dddde-NN` (lowercase `e`).
 */

// function: char* str_from_float(double a)
DECL_FC_API_CALL(FC_STR_FROM_FLOAT, str_from_float, char*, (double a), (a))

/**
 * Converts a 16-bit value to decimal text, interpreted **unsigned**.
 *
 * **Returns:** pointer to a static 8-byte buffer (`"0"` .. `"65535"`, plus NUL).
 * A negative `int` prints its unsigned magnitude (`-1` -> `"65535"`); there is no
 * signed formatting anywhere in this family. Clobbered by the next call.
 */

// function: char * str_from_uint(unsigned int x)
DECL_FC_API_CALL(FC_STR_FROM_UINT, str_from_uint, char *, (unsigned int x), (x))

/**
 * Finds the first occurrence of byte value `c`.
 *
 * **Parameters:** `c` is compared byte-wise; pass values 0..255. The NUL
 * terminator itself is never matched.
 *
 * **Returns:** the 0-based index, or **-1** when absent.
 */

// function: int str_index_of(const char *str, int c)
DECL_FC_API_CALL(FC_STR_INDEX_OF, str_index_of, int, (const char *str, int c), (str, c))

/**
 * Searches **backwards** for byte `c`, starting at the explicit index `start`
 * (inclusive) and walking toward index 0.
 *
 * **Parameters:** `start` must be a valid in-range index (conventionally
 * `str_len(str) - 1`). It is **not** clamped to the string length, and passing
 * -1 returns -1 immediately. Searching from beyond the NUL can match garbage
 * bytes after the terminator.
 *
 * **Returns:** the found index, or -1.
 */

// function: int str_last_index_of(const char *str, int c, int start)
DECL_FC_API_CALL(FC_STR_LAST_INDEX_OF, str_last_index_of, int, (const char *str, int c, int start), (str, c, start))

/**
 * Counts bytes up to the first NUL. No bounds protection.
 */

// function: int str_len(const char *s)
DECL_FC_API_CALL(FC_STR_LEN, str_len, int, (const char *s), (s))

/**
 * Copies at most `limit` bytes of `src`, **always NUL-terminating** at the stop
 * point.
 *
 * **Returns:** `dest`.
 *
 * **Differences from C `strncpy`:** no NUL padding of the remainder -- bytes
 * past the copy point keep whatever was in `dest`. Safe truncation: `dest` needs
 * `min(limit, strlen(src)) + 1` bytes. Use this for anything coming from
 * untrusted lengths.
 */

// function: char * str_ncopy(char *dest, char *src, int limit)
DECL_FC_API_CALL(FC_STR_NCOPY, str_ncopy, char *, (char *dest, char *src, int limit), (dest, src, limit))

/**
 * **Fills** `limit` bytes of `buffer` with the low byte of `value` (this is a
 * `memset`, not "set character at index").
 *
 * **Parameters:** `value` is truncated to 8 bits; `limit` is the byte count and
 * is never checked against the real size of `buffer`. No NUL termination is
 * added -- `str_set(buf, 0, sizeof buf)` is the idiom for a cleared, terminated
 * buffer.
 *
 * **Returns:** nothing.
 */

// function: void str_set(char *buffer, int value, int limit)
DECL_FC_API_CALL(FC_STR_SET, str_set, void, (char *buffer, int value, int limit), (buffer, value, limit))

/**
 * **Returns:** 1 if `str` begins with `prefix`, else 0. Empty prefix matches.
 * Null-safe on `str` (returns 0).
 */

// function: int str_startswith(const char *str, const char *prefix)
DECL_FC_API_CALL(FC_STR_STARTSWITH, str_startswith, int, (const char *str, const char *prefix), (str, prefix))

/**
 * Parses a decimal integer.
 *
 * **Behavior:** skips leading whitespace (any byte <= 32); accepts an optional
 * sign (`-` then also an optional `+`); consumes `0-9` until any other
 * character, which ends the parse silently.
 *
 * **Returns:** the value; `0` for empty/no-digits input, and `0` on overflow --
 * the 16-bit accumulator that wraps returns 0 rather than clamping, so values
 * outside `0..32767` magnitude come back as 0.
 */

// function: int str_to_int(char *s)
DECL_FC_API_CALL(FC_STR_TO_INT, str_to_int, int, (char *s), (s))

/**
 * Destructive tokenizer with classic `strtok` semantics and a single global
 * cursor.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `str` | `char*` | The string to tokenize on the **first** call; pass `0` (NULL) on subsequent calls to resume where the last token ended. Must be writable RAM -- delimiters are overwritten with NUL. |
 * | `delim` | `int` | A single delimiter byte value. |
 *
 * **Returns:** pointer **into `str`** at the next token (leading delimiters
 * skipped, so no empty tokens), or `0` when exhausted.
 *
 * **Details:** because state is one global cursor, two strings cannot be
 * tokenized with this function simultaneously -- use `str_token_next` for that,
 * or finish one loop before starting another. The next call from FC's own
 * `str_token(0, ...)` convention resumes from the cursor; nothing resets it
 * except starting a new tokenization with a non-null `str`.
 */

// function: char * str_token(char *str, int delim)
DECL_FC_API_CALL(FC_STR_TOKEN, str_token, char *, (char *str, int delim), (str, delim))

/**
 * Stateless, non-destructive token extraction -- the cursor travels through the
 * caller's variables instead of a global.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `dst` | `char*` | Receives the token, NUL-terminated. No size limit -- size it yourself for the longest expected token. |
 * | `str` | `char*` | The remaining string, or the cursor returned by the previous call. Pass `0` to signal end-of-iteration (writes an empty `dst`, returns `0`). |
 * | `delim` | `int` | Delimiter byte value. |
 *
 * **Returns:** a pointer **into `str` past the delimiter** -- the cursor for the
 * next call -- or `0` when there is nothing after the delimiter.
 *
 * **Details:** unlike `str_token`, **empty tokens are preserved** (`"a;;b"`
 * yields `"a"`, `""`, `"b"`), and the input is never modified. The idiomatic
 * loop:
 *
 * ```c
 * char* cursor = path;
 * while (str_token_next(entry, cursor, ';') != 0) {
 *   if (entry[0] == 0) continue;   // skip empties if you want strtok-style
 *   ...
 * }
 * ```
 */

// function: char* str_token_next(char* dst, char* str, int delim)
DECL_FC_API_CALL(FC_STR_TOKEN_NEXT, str_token_next, char*, (char* dst, char* str, int delim), (dst, str, delim))

/**
 * Returns the **next token without consuming it**.
 *
 * **Parameters:** same convention as `str_token`: pass the string on first use,
 * `0` to peek relative to the global cursor position.
 *
 * **Returns:** pointer to a shared static 256-byte buffer holding the copy, or
 * `0` when exhausted. Each call overwrites the previous peek. Tokens longer than
 * 255 bytes overflow that buffer.
 *
 * **Details:** does not mutate the input and does not advance the `str_token`
 * cursor, so the standard pattern is peek-to-inspect, then `str_token(0, delim)`
 * to actually advance.
 *
 * ## Summary Tables
 *
 * ### Not-found / false conventions
 *
 * | Function | Failure indicator |
 * | -------- | ----------------- |
 * | `str_index_of`, `str_last_index_of` | -1 |
 * | `str_token`, `str_token_peek`, `str_token_next` | `0` (NULL) |
 * | `str_cmp`, `str_cmp_icase` | sign of result |
 * | `str_startswith`, `str_endswith` | 0 |
 * | `str_to_int`, `hex_to_int` | 0 (also a legitimate value) |
 *
 * ### Buffer ownership
 *
 * | Function | Buffer | Size | Reuse behavior |
 * | -------- | -------- | ---- | -------------- |
 * | `str_from_uint` | private static | 8 | clobbered by next call |
 * | `hex_from_uint` | private static | 5 | clobbered by next call |
 * | `str_from_float` | private static | 80 | clobbered by next call |
 * | `str_token_peek` | shared static `peekbuf` | 256 | clobbered by next call |
 * | others | caller-owned | -- | -- |
 *
 * ## See Also
 *
 * - [TIPI API](tipi.md) and [Socket Buffer API](sockbuf.md) -- network strings.
 * - [Terminal API](terminal.md) -- printing the results.
 */

// function: char * str_token_peek(char *str, int delim)
DECL_FC_API_CALL(FC_STR_TOKEN_PEEK, str_token_peek, char *, (char *str, int delim), (str, delim))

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

// function: void sys_info(struct SystemInformation* info)
DECL_FC_API_CALL(FC_SYS_INFO, sys_info, void, (struct SystemInformation* info), (info))

/**
 * Reports the state of FC's SAMS page allocator.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `info` | `struct SamsInformation*` | Destination (declared in `fc_api.h`). |
 *
 * **Returns:** nothing.
 *
 * ```c
 * struct SamsInformation {
 *   int next_page;    // next unallocated physical page (bump pointer)
 *   int total_pages;  // pages detected in the expansion (0 = no SAMS)
 * };
 * ```
 *
 * **Details:** pages 0 and 1 are reserved (FC's `>2000`/`>3000` tables), and FC
 * has already carved out its own banks and this process's code/data pages below
 * `next_page`. Free capacity for your program is therefore
 * `total_pages - next_page` pages; check before `sams_alloc_pages` (which never
 * fails on its own). See [SAMS API](sams.md).
 *
 * ## See Also
 *
 * - [SAMS Memory API](sams.md) -- allocation and mapping.
 * - [DSR API](dsr.md) -- device records and file I/O.
 */

// function: void sys_sams_info(struct SamsInformation* info)
DECL_FC_API_CALL(FC_SYS_SAMS_INFO, sys_sams_info, void, (struct SamsInformation* info), (info))

/**
 * Closes a TCP socket (sub-op `0x02`).
 *
 * **Parameters:** `socketId` 0..255.
 *
 * **Returns:** the server status byte -- 255 (even for an ID that was not open).
 */

// function: unsigned int tcp_close(unsigned int socketId)
DECL_FC_API_CALL(FC_TCP_CLOSE, tcp_close, unsigned int, (unsigned int socketId), (socketId))

/**
 * Opens an outgoing TCP connection (sub-op `0x01`).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `socketId` | `int` | Handle byte your program assigns, 0..255. |
 * | `hostname` | `char*` | Host name or dotted-IP literal, e.g. `"fuzzy.ridgeway.org"`. |
 * | `port` | `char*` | **Decimal string**, e.g. `"23"`, `"8080"` -- build with `str_from_uint`. |
 *
 * **Returns:** `255` on success, `0` on failure (name lookup, connect refused, no
 * TIPI). Blocks until the TCP connection completes or errors.
 */

// function: unsigned int tcp_connect(unsigned int socketId, char* hostname, char* port)
DECL_FC_API_CALL(FC_TCP_CONNECT, tcp_connect, unsigned int, (unsigned int socketId, char* hostname, char* port), (socketId, hostname, port))

/**
 * Polls the socket for data (sub-op `0x04`).
 *
 * **Parameters:** `buf` destination (CPU), `bufsize` maximum bytes.
 *
 * **Returns:** the number of bytes placed in `buf` -- **0 when nothing is
 * buffered**. A closed peer eventually reads as permanently empty; there is no
 * distinct EOF code. Bytes land raw (no NUL).
 */

// function: int tcp_read_socket(unsigned int socketId, char* buf, int bufsize)
DECL_FC_API_CALL(FC_TCP_READ_SOCKET, tcp_read_socket, int, (unsigned int socketId, char* buf, int bufsize), (socketId, buf, bufsize))

/**
 * Sends bytes (sub-op `0x03`).
 *
 * **Parameters:** `size` bytes from `buf`; **silently truncated to 256**.
 *
 * **Returns:** `255` when the server accepted and sent everything; `0` on
 * failure (the server also tears the socket down on failure). Blocks until the
 * write completes.
 */

// function: int tcp_send_chars(unsigned int socketId, char* buf, int size)
DECL_FC_API_CALL(FC_TCP_SEND_CHARS, tcp_send_chars, int, (unsigned int socketId, char* buf, int size), (socketId, buf, size))

/**
 * Clears the scrolling text area of the screen and moves the cursor to the first
 * text row.
 *
 * **Parameters:** none.
 *
 * **Returns:** nothing.
 *
 * **Details:**
 *
 * - Fills the text area (from the top text row through the last row of the
 *   screen) with spaces (`0x20`). Rows outside the text area -- such as a title
 *   bar -- are not disturbed.
 * - In modes that have a per-cell color attribute table (F18A 80x30 color text),
 *   the attribute cells are also repainted with the current foreground/background
 *   color pair.
 * - After clearing, the cursor is positioned at column 1 of the first text row
 *   (row 1 of the *text* area, which is below the title line when one is shown).
 * - The current text/background/border colors are preserved.
 */

// function: void term_cls()
DECL_FC_API_CALL(FC_TERM_CLS, term_cls, void, (), ())

/**
 * Draws a framed "drop-down" panel across the top of the screen: `linecount`
 * blank rows bordered on the left and right, closed by a horizontal bar row.
 *
 * **Parameters:**
 *
 * | Parameter   | Type  | Description                                                                                       |
 * | ----------- | ----- | ------------------------------------------------------------------------------------------------- |
 * | `linecount` | `int` | Number of blank framed rows above the bottom border. The panel occupies screen rows `0 .. linecount` (total `linecount + 1` rows). |
 *
 * **Returns:** nothing.
 *
 * **Details:**
 *
 * - Written directly to the Screen Image Table using TI native character-set
 *   line-drawing glyphs: `>B3` (`│`) for the left/right borders, `>CD` (`═`) for
 *   the bottom bar with `>D4`/`>BE` tee joints at its ends.
 * - The panel always spans the full screen width and is drawn at *absolute*
 *   screen rows starting at 0 -- it covers the title bar if one is present.
 * - Only character cells are written; the color attribute table is **not**
 *   updated, so in attribute modes the panel inherits whatever colors were
 *   already in place.
 * - Side effect: the text cursor position (`term_gotoxy` coordinates) is moved as
 *   a byproduct of drawing; call `term_gotoxy` again before writing text.
 *
 * Typical use is drawing a prompt box over the top of the screen before
 * collecting input with `term_gets`.
 */

// function: void term_drop_down(int linecount)
DECL_FC_API_CALL(FC_TERM_DROP_DOWN, term_drop_down, void, (int linecount), (linecount))

/**
 * Displays an interactive, TI-BASIC-style line editor at the current cursor
 * position and collects one line of text into `var`.
 *
 * **Parameters:**
 *
 * | Parameter   | Type    | Description                                                                                                                                                             |
 * | ----------- | ------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
 * | `var`       | `char*` | In/out CPU buffer. Must contain a valid **NUL-terminated string** on entry -- its current contents are displayed and become editable. The edited text is written back in place. |
 * | `limit`    | `int`   | Maximum content length; must be positive. `var` must have room for `maxlen + 1` bytes. The cursor is clamped and the program honks if you push past the end.             |
 * | `backspace` | `int`   | Non-zero: LEFT arrow *deletes* the character to the left of the cursor (backspace behavior). Zero: LEFT arrow only moves the cursor. Only meaningful in insert mode.      |
 *
 * **Returns:** nothing; the result is in `var`.
 *
 * **Details (key handling):**
 *
 * | Key | Code | Action |
 * | --- | ---- | ------ |
 * | printable | 32..126 | Inserted at cursor (insert mode shifts the tail right); echoed. |
 * | ENTER | 13 | Accept the line and return. |
 * | FCTN-1 (DELETE) | 3 | Delete the character at the cursor. |
 * | FCTN-2 (INSERT) | 4 | Toggle insert/overwrite mode; cursor glyph changes from `>DB` (block) to `>5F` (underscore). |
 * | FCTN-3 (ERASE) | 7 | Clear the whole line: `limit` bytes of `var` are zeroed and the screen line erased. |
 * | FCTN-4 (BREAK/CLEAR) | 2 | Return an **empty string** immediately (`buf[0] = 0`). |
 * | FCTN-S (LEFT) | 8 | Move left (and delete, if `backspace` is non-zero). |
 * | FCTN-D (RIGHT) | 9 | Move right; spaces are inserted to fill gaps beyond the end of the string. |
 *
 * Important behaviors:
 *
 * - The existing contents of `var` are echoed starting at the current cursor
 *   position; editing resumes at the **end** of the existing text, clamped to
 *   `maxlen - 1`. Initial text beyond `limit` is truncated.
 * - `buf[maxlen]` is set to NUL on entry, so the buffer must have room for
 *   `maxlen + 1` bytes.
 * - A non-positive `limit` returns immediately without reading input.
 * - Only characters in the range 32..126 are accepted; anything else is ignored.
 * - `term_gets` does **not** write a new trailing NUL on the ENTER-exit path; it
 *   relies on the terminator already present in the buffer. Initialize `var`
 *   before calling (e.g. `str_set(buf, 0, size)` or a pre-terminated string).
 * - No newline is echoed after ENTER -- the caller normally emits its own
 *   `term_putc('\n')`.
 * - No command history or up-arrow recall is provided.
 * - While waiting for keys the editor blinks the cursor and runs the FC clock
 *   hook; auto-repeat kicks in after a held-key delay.
 */

// function: void term_gets(char* var, int limit, int backspace)
DECL_FC_API_CALL(FC_TERM_GETS, term_gets, void, (char* var, int limit, int backspace), (var, limit, backspace))

/**
 * Positions the text cursor.
 *
 * **Parameters:**
 *
 * | Parameter | Type  | Description                                              |
 * | --------- | ----- | -------------------------------------------------------- |
 * | `x`       | `int` | 1-based column. Valid `1 .. screen width`.               |
 * | `y`       | `int` | 1-based row. Valid `1 .. screen height`.                 |
 *
 * **Returns:** nothing.
 *
 * **Details:**
 *
 * - Coordinates are clamped, not rejected: values `< 1` become 1, values beyond
 *   the screen size are clamped to the last column/row.
 * - `x`/`y` are **absolute screen** coordinates -- `(1,1)` is the physical
 *   top-left cell, which may be under the title bar. (By contrast, `term_cls`
 *   parks the cursor on the first *text-area* row.)
 * - Only the internal cursor position is updated; nothing is written to the
 *   screen.
 */

// function: void term_gotoxy(int x, int y)
DECL_FC_API_CALL(FC_TERM_GOTOXY, term_gotoxy, void, (int x, int y), (x, y))

/**
 * Scans the keyboard (and a joystick, for the left/right modes) through the
 * console ROM KSCAN routine and returns the resulting key code.
 *
 * **Parameters:**
 *
 * | Parameter | Type  | Description                                                                                       |
 * | --------- | ----- | ------------------------------------------------------------------------------------------------- |
 * | `mode`    | `int` | KSCAN mode, one of the `KSCAN_MODE_*` constants below. Passed verbatim to the console routine.    |
 *
 * **Returns:** the key code byte (0..255). `255` (`0xFF`) means **no key is
 * pressed**. In joystick modes 1 and 2 the fire button returns key code `18`.
 *
 * **Predefined constants -- `KSCAN_MODE`:**
 *
 * | Constant          | Value | Description                          |
 * | ----------------- | ----- | ------------------------------------ |
 * | `KSCAN_MODE_LAST` | 0     | Re-scan using the last mode used.    |
 * | `KSCAN_MODE_LEFT` | 1     | Left keyboard half and joystick 1.   |
 * | `KSCAN_MODE_RIGHT`| 2     | Right keyboard half and joystick 2.  |
 * | `KSCAN_MODE_994`  | 3     | Upper-case only, 99/4 compatible.    |
 * | `KSCAN_MODE_PASCAL` | 4   | PASCAL mapping (different control keys). |
 * | `KSCAN_MODE_BASIC` | 5    | Normal TI-99/4A BASIC mode -- the mode the terminal itself uses. |
 *
 * In `KSCAN_MODE_BASIC` the return value is an ASCII code for `0-9`, `A-Z`,
 * `a-z` and printable symbols; function/control keys return special codes (see
 * the `KEY_*` constants from `kscan.h`: arrows, edit keys, `KEY_CTRL_*`,
 * `KEY_FCTN_*`, etc. documented in [SDK Constants and Macros](constants.md)).
 *
 * **Details / gotchas:**
 *
 * - Each call triggers a fresh scan; held keys **auto-repeat** according to the
 *   console's debounce logic. If you need "new press vs held" detection, the
 *   console tracks it in a status byte that this API does not expose -- poll at a
 *   fixed cadence (e.g. once per frame) instead.
 * - In joystick modes, the axis deflections are reported through joystick-only
 *   key codes; `JOY_LEFT`/`JOY_RIGHT`/`JOY_UP`/`JOY_DOWN` constants (0xFC/0x04)
 *   match the raw axis bytes the console stores -- C code that only calls
 *   `term_kscan` sees the fire button and the direction-related codes returned by
 *   the ROM scan.
 * - Requires the console ROM and GROM (always present on a real 4A; in emulators
 *   with console emulation on).
 */

// function: unsigned int term_kscan(unsigned int mode)
DECL_FC_API_CALL(FC_TERM_KSCAN, term_kscan, unsigned int, (unsigned int mode), (mode))

/**
 * Writes one character (byte value) to the text screen at the cursor, advancing
 * the cursor, with full control-code and ANSI/VT52 escape-sequence processing.
 *
 * **Parameters:**
 *
 * | Parameter | Type  | Description                                                                       |
 * | --------- | ----- | --------------------------------------------------------------------------------- |
 * | `c`       | `int` | Character byte value to write. Values are TI native character-set codes; ASCII 32..126 render as expected. |
 *
 * **Returns:** nothing.
 *
 * **Control characters interpreted directly:**
 *
 * | Code | Effect |
 * | ---- | ------ |
 * | `\b` (8) | Cursor left one cell (wraps to end of previous line). Does **not** erase -- write a space to erase. |
 * | `\f` (12) | Clear the screen (like `term_cls` but keeps position semantics of `clrscr`). |
 * | `\n` (10) | Next row, column 0 (scrolls if at the bottom). |
 * | `\r` (13) | Return to column 0 of the same row. |
 * | `\t` (9) | Advance to the next tab stop (every 4 columns). |
 * | `\v` (11) | Next row, same column (scrolls if needed). |
 *
 * Printable bytes are written to the Screen Image Table verbatim; when the cursor
 * passes the end of a row it wraps to the next, and writing past the bottom row
 * **scrolls the screen** up one line.
 *
 * **Escape sequences:** feeding `27` (ESC) starts escape interpretation.
 *
 * - VT52: `ESC 7` / `ESC 8` save/restore cursor; `ESC Y row col` direct cursor
 *   addressing (values are offset by 32); `ESC Z` terminal identify (see
 *   `term_set_identify_hook`).
 * - ANSI CSI (`ESC [` ... final byte):
 *
 * | Final byte | Parameters | Action |
 * | ---------- | ---------- | ------ |
 * | `A`/`B`/`C`/`D` | count (default 1) | cursor up / down / right / left |
 * | `E`/`F` | count | cursor down/up + column 0 |
 * | `G` | column | set column |
 * | `H`/`f` | row;column | set position (1-based, absolute) |
 * | `J` | 0/1/2 | erase to end of screen / to start / whole screen |
 * | `K` | 0/1/2 | erase to EOL / to BOL / whole line |
 * | `S` | count | scroll screen up |
 * | `m` | SGR list | set colors -- **only honored on an F18A in 80-column attribute mode**; parsed and ignored elsewhere (see below) |
 * | `n` | `6` | cursor position report -- invokes the identify hook (see `term_set_identify_hook`) |
 * | `s`/`u` | -- | save / restore cursor |
 * | `c` | -- | device attributes / terminal identify -- invokes the identify hook |
 *
 * The SGR subset on F18A 80-column: `0` reset, `1` bold, `30-37`/`40-47` standard
 * foreground/background, `90-97`/`100-107` bright foreground/background. ANSI
 * color numbers are mapped to TI colors through a fixed 16-entry table
 * (0=black, 1=med red, 2=med green, 3=dk yellow, 4=dk blue, 5=magenta, 6=cyan,
 * 7=gray, 8=gray, 9=lt red, 10=lt green, 11=lt yellow, 12=lt blue, 13=dk red,
 * 14=cyan, 15=white).
 *
 * **Side effects:** scrolling runs the console keyboard poll, so CTRL-C or
 * FCTN-4 pressed during output can raise the shell's break flag.
 */

// function: void term_putc(int c)
DECL_FC_API_CALL(FC_TERM_PUTC, term_putc, void, (int c), (c))

/**
 * Writes a NUL-terminated string to the screen at the cursor.
 *
 * **Parameters:**
 *
 * | Parameter | Type    | Description                                        |
 * | --------- | ------- | -------------------------------------------------- |
 * | `str`     | `char*` | NUL-terminated string. Bytes are TI character-set codes. |
 *
 * **Returns:** nothing.
 *
 * **Details:** calls `term_putc` for every byte up to the first NUL, so it
 * inherits all control-code handling, wrapping, scrolling, and ANSI/VT52 escape
 * interpretation described for `term_putc`. There is no length return value and
 * no formatting -- compose strings with the [string API](str.md) first.
 */

// function: void term_puts(const char* str)
DECL_FC_API_CALL(FC_TERM_PUTS, term_puts, void, (const char* str), (str))

/**
 * Sets the background (text paper) color of the terminal.
 *
 * **Parameters:**
 *
 * | Parameter | Type  | Description                                          |
 * | --------- | ----- | ---------------------------------------------------- |
 * | `color`   | `int` | TI color, 0..15 (masked to 4 bits). See the `COLOR_*` constants in the [Graphics API](constants.md). |
 *
 * **Returns:** the previous background color (0..15).
 *
 * **Details:**
 *
 * - The color pair is cached internally as `(text << 4) | background`.
 * - In modes **without** per-cell attributes (standard 40/80-column text,
 *   graphics modes) the new value is written immediately to VDP register 7, so
 *   the whole screen recolors at once.
 * - In per-cell attribute modes (F18A color text) only the cached value changes;
 *   it is applied to characters as they are written and to the attribute table on
 *   clear/scroll.
 */

// function: unsigned int term_set_bg_color(unsigned int color)
DECL_FC_API_CALL(FC_TERM_SET_BG_COLOR, term_set_bg_color, unsigned int, (unsigned int color), (color))

/**
 * Sets the VDP border color.
 *
 * **Parameters:**
 *
 * | Parameter | Type  | Description                          |
 * | --------- | ----- | ------------------------------------ |
 * | `x`       | `int` | TI color, 0..15 (masked to 4 bits).  |
 *
 * **Returns:** always `0` -- unlike its siblings, the previous color is **not**
 * reported.
 *
 * **Details:** writes VDP register 7's low nibble directly. On classic
 * TMS9918/9929 hardware the low nibble of register 7 is *both* the border and the
 * global background, so in text/graphics modes this also changes the apparent
 * background -- but it does **not** update the cached text color pair used for
 * subsequent attribute writes.
 */

// function: unsigned int term_set_border_color(unsigned int x)
DECL_FC_API_CALL(FC_TERM_SET_BORDER_COLOR, term_set_border_color, unsigned int, (unsigned int x), (x))

/**
 * Registers a callback that Force Command invokes when the host terminal sends an
 * in-band identify or position report query.
 *
 * **Parameters:**
 *
 * | Parameter | Type                     | Description                                                                 |
 * | --------- | ------------------------ | --------------------------------------------------------------------------- |
 * | `cb`      | `identify_callback` | Callback taking one `int` flag, or `0`/`NULL` to disable. Stored globally.   |
 *
 * **Returns:** nothing.
 *
 * **Callback argument values:**
 *
 * | Flag | Trigger | Expected response (reference telnet client behavior) |
 * | ---- | ------- | ----------------------------------------------------- |
 * | `52` | `ESC Z` (VT52 identify) | Emit `ESC / Z`. |
 * | `0` | `ESC [ c` (ANSI device attributes) | Emit an ANSI terminal identify sequence. |
 * | `0x8000 \| (x << 8) \| y` | `ESC [ 6 n` (cursor position report) | High bit set marks a position report; x is the column (bits 8-14), y the absolute row (bits 0-7). Emit `ESC [ y ; x R`. |
 *
 * **Details:** the hook fires only while `term_putc`/`term_puts` process the
 * query bytes, and only if a hook is installed. This is the mechanism a
 * terminal-server style program (e.g. a telnet bridge) uses to answer its
 * client. Force Command saves and restores the hook around launched executables,
 * so a program's hook does not leak back into the shell.
 */

// function: void term_set_identify_hook(identify_callback cb)
DECL_FC_API_CALL(FC_TERM_SET_IDENTIFY_HOOK, term_set_identify_hook, void, (identify_callback cb), (cb))

/**
 * Sets the text (foreground) color.
 *
 * **Parameters:**
 *
 * | Parameter | Type  | Description                                          |
 * | --------- | ----- | ---------------------------------------------------- |
 * | `color`   | `int` | TI color, 0..15 (masked to 4 bits).                   |
 *
 * **Returns:** the previous text color (0..15).
 *
 * **Details:** counterpart of `term_set_bg_color` -- updates the cached color
 * pair's high nibble and, in non-attribute modes, immediately writes VDP register
 * 7 (recoloring the entire screen in classic TEXT mode).
 *
 * ## See Also
 *
 * - [Graphics API](gfx.md) -- `gfx_screen` for changing screen modes.
 * - [Video / VDP API](vdp.md) -- raw cursor address and direct screen writes.
 */

// function: unsigned int term_set_text_color(unsigned int color)
DECL_FC_API_CALL(FC_TERM_SET_TEXT_COLOR, term_set_text_color, unsigned int, (unsigned int color), (color))

/**
 * Fills the caller's `DateTime` with the current date and time.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `dt` | `struct DateTime*` | Destination (declared in `fc_api.h`, 10 bytes). |
 *
 * **Returns:** nothing; results are in `*dt`.
 *
 * ```c
 * struct DateTime {
 *   int  year;        // 4-digit year (0 if unknown/not set)
 *   char month;       // 1..12
 *   char day;         // 1..31
 *   char hours;       // 1..12 -- 12-hour clock (see pm)
 *   char minutes;     // 0..59
 *   char seconds;     // 0..59
 *   char pm;          // 0 = AM, 1 = PM
 *   char dayOfWeek;   // 0-based (TIPI/CorComp convention)
 * };
 * ```
 *
 * **Details:**
 *
 * - Hours are converted to **12-hour** form: 00:00 becomes 12 AM, 13:05 becomes
 *   1:05 PM. The 24-hour value is not preserved anywhere in the struct.
 * - `year` is normalized to a full four-digit year (TIPI/CorComp send a
 *   2-digit year that FC adds 2000 to). The Myarc MBP clock has no year, so
 *   `year` reads 0 on that path.
 * - `dayOfWeek` follows the source: TIPI/CorComp report 0-based, the IDE card's
 *   BASIC `DAYOFWEEK$` (1-7) is decremented to 0-based. Treat 0 = Sunday.
 *
 * **Behavior with no clock present:** the struct is zeroed first and the
 * 12-hour conversion still runs, so a machine with no detectable clock gets
 * `year=0, month=0, day=0, dayOfWeek=0, hours=12, minutes=0, seconds=0, pm=0`.
 * A `month == 0` is the reliable "no clock" sentinel.
 *
 * ## See Also
 *
 * - [TIPI API](tipi.md) -- the transport behind `PI.CLOCK`.
 * - [DSR API](dsr.md) -- reading the clock pseudo-file manually.
 */

// function: void time_get(struct DateTime* dt)
DECL_FC_API_CALL(FC_TIME_GET, time_get, void, (struct DateTime* dt), (dt))

/**
 * Writes a text line to the TIPI server's user log (service `0x25`).
 *
 * **Parameters:** `msg` NUL-terminated text; at most ~255 bytes (the payload
 * buffer is 256 including the service byte).
 *
 * **Returns:** nothing. Silently does nothing when no TIPI card is present. The
 * server's single acknowledgment byte is read and discarded, honoring the
 * service contract.
 */

// function: void tipi_log(char* msg)
DECL_FC_API_CALL(FC_TIPI_LOG, tipi_log, void, (char* msg), (msg))

/**
 * Disables the TIPI card's ROM/shared-RAM window (CRU bit 0 clear on the card's
 * base). The Pi-side state (open sockets, etc.) is unaffected; call `tipi_on`
 * again before further access.
 *
 * **Parameters / returns:** none.
 */

// function: void tipi_off()
DECL_FC_API_CALL(FC_TIPI_OFF, tipi_off, void, (), ())

/**
 * Ensures the TIPI card is present and enables its window.
 *
 * **Returns:** `1` when the card was found and is now enabled, `0` when no TIPI
 * is present.
 *
 * **Details:** the first call scans CRU bases `>1000`..`>1F00` for a card whose
 * DSR list leads with the device name `"TIPI"` and caches its base; later calls
 * just toggle the enable bit. FC's higher services (network, mouse, time) call
 * this internally.
 */

// function: int tipi_on()
DECL_FC_API_CALL(FC_TIPI_ON, tipi_on, int, (), ())

/**
 * Receives one TIPI response message.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `len` | `int*` | In: normally ignored (the mailbox protocol self-describes length). **Out: number of bytes actually placed in `buf`.** |
 * | `buf` | `char*` | Destination; must be able to hold a full TIPI message (up to ~32KB, practically: size it for the service's contract). |
 *
 * **Returns:** nothing (result in `*len`). Blocks until the Pi answers the
 * outstanding request.
 *
 * **Details:** must follow a `tipi_on()` and a matching `tipi_sendmsg()` — the
 * TIPI transaction is a strict request/response pair; skipping the recv leaves
 * the mailbox state inconsistent for the next sender.
 */

// function: void tipi_recvmsg(unsigned int* len, char* buf)
DECL_FC_API_CALL(FC_TIPI_RECVMSG, tipi_recvmsg, void, (unsigned int* len, char* buf), (len, buf))

/**
 * Sends one TIPI request message.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `len` | `int` | Exact byte count to send (a NUL terminator is usually *not* included). |
 * | `buf` | `char*` | Source bytes; `buf[0]` is the service code. |
 *
 * **Returns:** nothing. Requires `tipi_on()` to have succeeded.
 *
 * **Manual request/response example:**
 *
 * ```c
 * char req[16];
 * int  respLen;
 * char resp[8];
 * req[0] = 0x25;                // user-log service
 * str_copy(req + 1, "hello from fcmd");
 * tipi_on();
 * tipi_sendmsg(1 + str_len(req + 1), req);
 * tipi_recvmsg(&respLen, resp); // drain the GOOD byte
 * tipi_off();
 * ```
 *
 * ## See Also
 *
 * - [Networking API](net.md) -- TCP/TLS services built on this transport.
 * - [Mouse API](mouse.md) -- the `0x20` mouse service.
 * - [Time API](time.md) -- clock resolution via TIPI's `PI.CLOCK` pseudo-file.
 */

// function: void tipi_sendmsg(unsigned int len, const char* buf)
DECL_FC_API_CALL(FC_TIPI_SENDMSG, tipi_sendmsg, void, (unsigned int len, const char* buf), (len, buf))

/**
 * TLS variant of `tcp_close`. Same parameters and returns.
 */

// function: unsigned int tls_close(unsigned int socketId)
DECL_FC_API_CALL(FC_TLS_CLOSE, tls_close, unsigned int, (unsigned int socketId), (socketId))

/**
 * TLS variant of `tcp_connect`: the TIPI server wraps the socket in TLS
 * handshaking (no certificate verification). Same parameters and returns; the
 * handshake makes failures slower to reject than plain TCP.
 */

// function: unsigned int tls_connect(unsigned int socketId, char* hostname, char* port)
DECL_FC_API_CALL(FC_TLS_CONNECT, tls_connect, unsigned int, (unsigned int socketId, char* hostname, char* port), (socketId, hostname, port))

/**
 * TLS variant of `tcp_read_socket`. Decrypted bytes are delivered to `buf`;
 * returns the count or 0 when none are available.
 */

// function: int tls_read_socket(unsigned int socketId, char* buf, int bufsize)
DECL_FC_API_CALL(FC_TLS_READ_SOCKET, tls_read_socket, int, (unsigned int socketId, char* buf, int bufsize), (socketId, buf, bufsize))

/**
 * TLS variant of `tcp_send_chars` (256-byte chunking applies to the plaintext
 * fed per call).
 *
 * ## Typical Loop Shape
 *
 * ```c
 * if (tcp_connect(0, host, "80") != 0) {
 *   tcp_send_chars(0, request, str_len(request));
 *   // poll for a response
 *   int n = tcp_read_socket(0, buf, 256);
 *   while (n == 0) { n = tcp_read_socket(0, buf, 256); }
 *   tcp_close(0);
 * }
 * ```
 *
 * For HTTP-like protocols with CRLF-terminated lines, layer
 * [`sockbuf_readline`](sockbuf.md) on top instead of raw polling.
 *
 * ## See Also
 *
 * - [Socket Buffer API](sockbuf.md) -- buffered line/stream reads.
 * - [TIPI API](tipi.md) -- the underlying transport.
 * - [String API](str.md) -- building port strings and payloads.
 */

// function: int tls_send_chars(unsigned int socketId, char* buf, int size)
DECL_FC_API_CALL(FC_TLS_SEND_CHARS, tls_send_chars, int, (unsigned int socketId, char* buf, int size), (socketId, buf, size))

/**
 * Looks up an environment variable and copies its value into the caller's
 * buffer.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `name` | `char*` | Variable name. **Case-insensitive**; the caller's buffer is not modified. Maximum length 11 characters. |
 * | `buf` | `char*` | Destination buffer for the NUL-terminated value. |
 * | `limit` | `int` | Capacity of `buf` in bytes, including the terminator. |
 *
 * **Returns:** `1` when the variable was found and copied, `0` when it is not
 * set (or the name/buffer/limit is invalid). Test it explicitly:
 *
 * ```c
 * if (var_get("PATH", buf, 128)) { term_puts(buf); }
 * ```
 *
 * **Details:**
 *
 * - The value is copied into your buffer; it remains valid independently of
 *   later `var_set`/dictionary changes.
 * - If the value is longer than `limit - 1`, it is truncated to fit.
 * - `buf[0]` is set to NUL before the lookup, so an unset variable leaves an
 *   empty string.
 */

// function: int var_get(const char* name, char* buf, int limit)
DECL_FC_API_CALL(FC_VAR_GET, var_get, int, (const char* name, char* buf, int limit), (name, buf, limit))

/**
 * Creates or updates an environment variable.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `name` | `char*` | Variable name, 1..11 characters. Case is normalized to upper internally; the caller's buffer is not modified. |
 * | `value` | `char*` | New value, up to 81 characters. **`NULL` or an empty string deletes the variable.** |
 *
 * **Returns:** one of the `VAR_*` status codes:
 *
 * | Status | Value | Meaning |
 * | ------ | ----- | ------- |
 * | `VAR_OK` | `0` | The variable was set or removed. |
 * | `VAR_ERR_INVALID_NAME` | `1` | `name` is `NULL`. |
 * | `VAR_ERR_NAME_TOO_LONG` | `2` | The name exceeds 11 characters. |
 * | `VAR_ERR_VALUE_TOO_LONG` | `3` | The value exceeds 81 characters. |
 * | `VAR_ERR_ENV_FULL` | `4` | The environment dictionary cannot grow. |
 *
 * Test the result explicitly and report your own error:
 *
 * ```c
 * if (var_set("PATH", new_path) != VAR_OK) {
 *     term_puts("unable to update PATH\n");
 * }
 * ```
 *
 * **Details:**
 *
 * - `var_set` is quiet: it never prints to the terminal. The shell's `NAME=value`
 *   path prints the user-facing error messages.
 * - A rejected name or value makes **no change**; the previous value is kept.
 * - The store is **RAM-only**: assignments do not persist to TIPI or any config
 *   file and are lost on reboot.
 * - Setting persists into the shell environment after your program exits, so a
 *   program can leave variables behind for later commands (use deletion to clean
 *   up).
 * - `var_set("NAME", "value")` is equivalent to the shell line `NAME=value`.
 *
 * ## Common Variables
 *
 * | Name | Meaning |
 * | ---- | ------- |
 * | `PATH` | Semicolon-separated search path for executables (`;`-delimited -- parse with `str_token_next`). |
 * | `CLOCK` | Which clock device `time_get` uses (set at boot). |
 * | `WIDTH` | Console width override. |
 *
 * ## See Also
 *
 * - [Execution API](exec.md) -- commands see the same environment.
 * - [String API](str.md) -- parsing multi-value variables.
 */

// function: int var_set(const char* name, const char* value)
DECL_FC_API_CALL(FC_VAR_SET, var_set, int, (const char* name, const char* value), (name, value))

/**
 * Returns the VRAM address of the current text cursor cell.
 *
 * **Parameters:** none.
 *
 * **Returns:** the Screen Image Table address computed from the terminal's
 * software cursor position and the active mode's row width (40 or 80 column
 * stride) plus the image-table base. Use it to write directly under the cursor
 * with `vdp_memcpy` or the `ioports.h` VDP helpers, or as the target for
 * `vdp_setchar`.
 *
 * **Details:** reflects the *terminal* cursor (moved by `term_gotoxy`,
 * `tui_gotoxy`, text output), not the separate graphics cursor.
 */

// function: unsigned int vdp_cursor_addr()
DECL_FC_API_CALL(FC_VDP_CURSOR_ADDR, vdp_cursor_addr, unsigned int, (), ())

/**
 * Writes one character byte to a specific VRAM address.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `pAddr` | `int` | Target VRAM address. |
 * | `ch` | `int` | Byte value (TI character-set code) to write. |
 *
 * **Returns:** nothing. This sets the write address itself, so it does not
 * disturb (or depend on) any auto-increment address sequence.
 */

// function: void vdp_setchar(int pAddr, int ch)
DECL_FC_API_CALL(FC_VDP_SETCHAR, vdp_setchar, void, (int pAddr, int ch), (pAddr, ch))

/**
 * Selects a display mode, reprogramming the VDP and relocating FC's internal VDP
 * buffers.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `mode` | `int` | A `GFX_MODE_*` constant. |
 * | `sprite_mode` | `int` | One of `GFX_SPRITE_*` (0..3) -- required even in modes without sprites. |
 * | `flags` | `int` | `GFX_SCREEN_*` bits or 0. Any non-zero flag currently fails with `GFX_ERR_UNSUPPORTED` (interlaced is not implemented). |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_INVALID` (bad `sprite_mode`), or
 * `GFX_ERR_UNSUPPORTED` (mode not available on the detected VDP;
 * `GFX_MODE_F18A_TEXT80X24/30/48/60` without 16x16 sprites; any flags set).
 *
 * **Details:**
 *
 * - Runs with interrupts masked; clears the screen, resets the graphics cursor to
 *   (0,0), and updates what `gfx_get_info` reports.
 * - On an F18A/PICO9918, ordinary Text80 modes use 9938-compatible mode without
 *   F18A ECM; `GFX_MODE_F18A_TEXT80X24/30` select the F18A ECM attribute modes.
 *   `GFX_CAP_PALETTE` is advertised in every mode when an F18A-compatible device
 *   is present. `GFX_CAP_F18A_GPU` is also advertised in every supported text
 *   and TMS9918A-compatible graphics mode on F18A/PICO9918 hardware; the mode
 *   setup installs the GPU base and keeps its VRAM workspace clear.
 * - `GFX_MODE_TEXT80` selects standard 80x24 Text80; `GFX_MODE_TEXT80X26`
 *   selects standard 80x26 Text80. Neither uses F18A ECM.
 * - `GFX_MODE_F18A_TEXT80X24` directly selects F18A ECM 80x24. On a PICO9918,
 *   `gfx_screen` also accepts `GFX_MODE_F18A_TEXT80X48` and
 *   `GFX_MODE_F18A_TEXT80X60`; all F18A ECM text modes require
 *   `GFX_SPRITE_16X16`.
 * - Mode/VDP support matrix: see the mode table above.
 * - Switching modes changes all VDP table addresses and the location of the
 *   file-system VDP staging buffers -- re-query `gfx_get_info` and avoid caching
 *   raw VDP addresses across a mode switch.
 */

// function: int gfx_screen(int mode, int sprite_mode, int flags)
DECL_FC_API_CALL(FC_GFX_SCREEN, gfx_screen, int, (int mode, int sprite_mode, int flags), (mode, sprite_mode, flags))

/**
 * Fills the caller's structure with the current display state.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `info` | `struct GfxInformation*` | Destination record (see the layout above). |
 *
 * **Returns:** `GFX_OK` or `GFX_ERR_INVALID` (null pointer).
 *
 * **Details:** valid immediately after boot -- before any `gfx_screen` call FC
 * synthesizes a record for the active text mode. Field semantics are documented
 * with the struct above; `colors` is 0 in YJK modes (the legal color space there
 * is the full 12-bit RGB range).
 */

// function: int gfx_get_info(struct GfxInformation* info)
DECL_FC_API_CALL(FC_GFX_GET_INFO, gfx_get_info, int, (struct GfxInformation* info), (info))

/**
 * Sets the drawing colors used as defaults by the other graphics calls.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `foreground` | `int` | New foreground; `GFX_COLOR_DEFAULT` (-1) keeps the current value. Range checked against the mode's color model (YJK: 0..0x0FFF). |
 * | `background` | `int` | New background; -1 keeps the current value. |
 * | `border` | `int` | New border color; must be 0..15 (**-1 not accepted here**). |
 *
 * **Returns:** `GFX_OK` or `GFX_ERR_RANGE` (out-of-range color).
 *
 * **Details:** side effects depend on mode -- text modes also update the terminal
 * colors (`term_set_text_color`/`term_set_bg_color`); GRAPHICS1/TEXT40/GRAPHICS2/
 * MULTICOLOR push `(fg << 4) | bg` to VDP register 7, where the high nibble
 * doubles as the border on classic hardware; GRAPHICS3..7 write only the border
 * into register 7. YJK modes keep fg/bg as drawing defaults only -- the border
 * setting is ignored there.
 */

// function: int gfx_color(int foreground, int background, int border)
DECL_FC_API_CALL(FC_GFX_COLOR, gfx_color, int, (int foreground, int background, int border), (foreground, background, border))

/**
 * Selects which VRAM page is displayed and which is drawn to.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `display_page`, `draw_page` | `int` | Page numbers, `0 .. page_count-1`. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_UNSUPPORTED` (mode is not paged, or the two
 * arguments differ), `GFX_ERR_RANGE` (page number out of range).
 *
 * **Details:** only GRAPHICS4 and GRAPHICS5 have two pages, and the current
 * implementation requires `display_page == draw_page` -- there is no
 * draw-offscreen/flip capability yet. Changing pages changes
 * `GfxInformation.image_addr`; all drawing (and `gfx_copy` base addressing)
 * follows the new draw page.
 */

// function: int gfx_set_page(int display_page, int draw_page)
DECL_FC_API_CALL(FC_GFX_SET_PAGE, gfx_set_page, int, (int display_page, int draw_page), (display_page, draw_page))

/**
 * Sets the graphics cursor (the `gfx_draw` pen position).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int` | Logical coordinates. |
 *
 * **Returns:** `GFX_OK` or `GFX_ERR_RANGE` (outside the active page).
 */

// function: int gfx_set_cursor(int x, int y)
DECL_FC_API_CALL(FC_GFX_SET_CURSOR, gfx_set_cursor, int, (int x, int y), (x, y))

/**
 * Reads the current graphics cursor (the `gfx_draw` pen position).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int*` | Out pointers receiving the logical cursor position. **Both must be non-NULL**; if either is NULL the call returns `GFX_ERR_INVALID`. |
 *
 * **Returns:** `GFX_OK` or `GFX_ERR_INVALID`.
 *
 * **Details:** the graphics cursor is independent of the text cursor;
 * `gfx_pset`, `gfx_preset`, and other plotting calls move it to their last
 * plotted position, and `gfx_screen`/mode changes reset it to (0,0).
 */

// function: int gfx_get_cursor(int* x, int* y)
DECL_FC_API_CALL(FC_GFX_GET_CURSOR, gfx_get_cursor, int, (int* x, int* y), (x, y))

/**
 * Clears the active drawing page.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `color` | `int` | Fill color; `GFX_COLOR_DEFAULT` (-1) uses the current background. Validated against the active color model. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_INVALID` (null-ish state), `GFX_ERR_RANGE`
 * (invalid color), `GFX_ERR_WRONG_MODE`, or `GFX_ERR_UNSUPPORTED` (YJK modes do
 * not support clear).
 *
 * **Details:**
 *
 * - Text modes: behaves like `term_cls`.
 * - GRAPHICS1: resets name table, color table, and hides sprites.
 * - Bitmap modes (GRAPHICS2/3): clears patterns, names, and color table; hides
 *   sprites if a sprite table is configured.
 * - MULTICOLOR: refills the shared pattern with the background nibble.
 * - GRAPHICS4..7: fills the active page's image with the packed representation of
 *   `color` (nibble-duplicated for 4bpp modes, doubled-bit for 2bpp GRAPHICS5,
 *   full byte for GRAPHICS7).
 * - **Sets the current background color to `color` as a side effect.**
 */

// function: int gfx_clear(int color)
DECL_FC_API_CALL(FC_GFX_CLEAR, gfx_clear, int, (int color), (color))

/**
 * Plots one pixel (or color cell).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int` | Logical coordinates, `0 .. width-1` / `0 .. height-1` from `gfx_get_info`. |
 * | `color` | `int` | Color in the active model; -1 selects the current foreground. |
 * | `op` | `int` | `GFX_OP_*` combining new color with existing pixel color. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_RANGE` (bad coordinate, color, or a result of
 * the op that the mode cannot represent), `GFX_ERR_WRONG_MODE` (no
 * `GFX_CAP_PIXELS`), `GFX_ERR_INVALID` (unknown op), `GFX_ERR_UNSUPPORTED`
 * (AND/OR/XOR in YJK).
 *
 * **Details:** on success the graphics cursor moves to (`x`,`y`). In GRAPHICS2/3,
 * setting a pixel stores the color into the **upper nibble** of that 8-pixel
 * group's color byte -- all set pixels in the group share it (classic bitmap
 * constraint). MULTICOLOR addresses 2x2-pixel cells. Writes always go to the
 * visible page.
 */

// function: int gfx_pset(int x, int y, int color, int op)
DECL_FC_API_CALL(FC_GFX_PSET, gfx_pset, int, (int x, int y, int color, int op), (x, y, color, op))

/**
 * Plots a pixel, conventionally to "erase" it.
 *
 * **Parameters:** identical to [`gfx_pset`](#gfx_pset).
 *
 * **Difference:** `color == -1` defaults to the **background** color (instead of
 * the foreground). Everything else -- coordinate checks, `op` behavior, cursor
 * side effect -- is identical to `gfx_pset`. In named-bitmap modes an explicit
 * color equal to the current background is what actually clears the pixel bit,
 * so `gfx_preset(x, y, GFX_COLOR_DEFAULT, GFX_OP_PSET)` is the idiomatic erase.
 */

// function: int gfx_preset(int x, int y, int color, int op)
DECL_FC_API_CALL(FC_GFX_PRESET, gfx_preset, int, (int x, int y, int color, int op), (x, y, color, op))

/**
 * Reads the logical color of one pixel (or color cell).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int` | Logical coordinates. |
 * | `color` | `int*` | Out pointer receiving the color. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_INVALID` (null out pointer),
 * `GFX_ERR_WRONG_MODE` (mode lacks `GFX_CAP_PIXELS`), `GFX_ERR_RANGE` (out of
 * bounds).
 *
 * **Details:** the value is decoded to the mode's color model: palette index in
 * indexed modes (in GRAPHICS2/3 the color-table nibble for the pixel's 8-pixel
 * group), 0..255 raw byte in GRAPHICS7, and a `GFX_RGB`-packed 12-bit value in
 * YJK modes (decoded from the shared 4-pixel chroma group, so it reflects
 * neighbor-induced color bleed).
 */

// function: int gfx_point(int x, int y, int* color)
DECL_FC_API_CALL(FC_GFX_POINT, gfx_point, int, (int x, int y, int* color), (x, y, color))

/**
 * Draws a line, rectangle outline, or filled rectangle.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x1`, `y1`, `x2`, `y2` | `int` | Endpoints (or opposite corners for BOX/FILL styles) in logical coordinates. |
 * | `color` | `int` | Draw color; -1 selects the foreground. |
 * | `style` | `int` | `GFX_LINE_NORMAL`, `GFX_LINE_BOX`, `GFX_LINE_FILL`, or `GFX_LINE_BOX \| GFX_LINE_FILL`. Any other bits -> `GFX_ERR_INVALID`. |
 * | `op` | `int` | `GFX_OP_*` applied per pixel. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no `GFX_CAP_LINES`),
 * `GFX_ERR_INVALID` (bad style bits), `GFX_ERR_RANGE` (endpoint or color out of
 * bounds -- no clipping).
 *
 * **Details:** NORMAL is a Bresenham line; FILL fills the inclusive rectangle
 * (corners are normalized); BOX draws the four edges; the per-pixel plotter is
 * the public `gfx_pset`, so the graphics cursor ends wherever the last pixel was
 * written and a mid-draw error (e.g. an op producing an invalid color) aborts
 * with a partially drawn figure.
 */

// function: int gfx_line(int x1, int y1, int x2, int y2, int color, int style, int op)
DECL_FC_API_CALL(FC_GFX_LINE, gfx_line, int, (int x1, int y1, int x2, int y2, int color, int style, int op), (x1, y1, x2, y2, color, style, op))

/**
 * Draws a circle outline centered at (`center_x`, `center_y`).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `center_x`, `center_y` | `int` | Center in logical coordinates. |
 * | `radius` | `int` | Radius in pixels; must be > 0. In the 512-wide modes the horizontal radius is doubled internally so the shape stays round on screen. |
 * | `color` | `int` | Outline color; `GFX_COLOR_DEFAULT` (-1) selects the current foreground. |
 * | `op` | `int` | `GFX_OP_*` applied per pixel. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no `GFX_CAP_CIRCLES`),
 * `GFX_ERR_INVALID` (non-positive radius), or `GFX_ERR_RANGE` (color invalid, or
 * the circle would extend outside the drawing page).
 *
 * **Details:** midpoint circle algorithm with 8-way symmetry; every point is
 * plotted through the pixel layer, so `op` applies per pixel. The whole circle
 * must fit inside the drawing area -- there is no clipping.
 */

// function: int gfx_circle(int center_x, int center_y, int radius, int color, int op)
DECL_FC_API_CALL(FC_GFX_CIRCLE, gfx_circle, int, (int center_x, int center_y, int radius, int color, int op), (center_x, center_y, radius, color, op))

/**
 * Draws an axis-aligned ellipse outline centered at (`center_x`, `center_y`).
 *
 * **Parameters:** `radius_x`/`radius_y` are the horizontal and vertical radii in
 * pixels and must both be > 0; `color` and `op` are as for
 * [`gfx_circle`](#gfx_circle). `GFX_COLOR_DEFAULT` selects the current
 * foreground.
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE`, `GFX_ERR_INVALID` (non-positive
 * radius), or `GFX_ERR_RANGE` (invalid color, or the bounding box extends outside
 * the drawing page).
 *
 * **Details:** the midpoint circle algorithm with the vertical component scaled
 * by `radius_y / radius_x`. The whole ellipse must fit inside the drawing area;
 * there is no clipping.
 */

// function: int gfx_ellipse(int center_x, int center_y, int radius_x, int radius_y, int color, int op)
DECL_FC_API_CALL(FC_GFX_ELLIPSE, gfx_ellipse, int, (int center_x, int center_y, int radius_x, int radius_y, int color, int op), (center_x, center_y, radius_x, radius_y, color, op))

/**
 * Flood-fills the contiguous region of the color at (`x`,`y`).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int` | Seed position, logical coordinates. |
 * | `color` | `int` | Fill color; -1 selects the foreground. |
 * | `border_color` | `int` | Color that stops the fill; **-1 also selects the foreground** (a known quirk -- pass the border color explicitly). |
 * | `op` | `int` | `GFX_OP_*` applied per pixel. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no `GFX_CAP_PAINT`),
 * `GFX_ERR_RANGE` (out-of-bounds seed or bad color), `GFX_ERR_BUSY` when the
 * 256-entry scan stack overflows on a very large open region.
 *
 * **Details:** 4-connected software flood fill. If the target area's current
 * color already equals the fill or border color, returns `GFX_OK` and paints
 * nothing.
 */

// function: int gfx_paint(int x, int y, int color, int border_color, int op)
DECL_FC_API_CALL(FC_GFX_PAINT, gfx_paint, int, (int x, int y, int color, int border_color, int op), (x, y, color, border_color, op))

/**
 * Executes a vector drawing command string from the current graphics cursor.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `commands` | `char*` | Null-terminated command string (grammar below). |
 * | `color` | `int` | Pen color; -1 selects the foreground. |
 * | `op` | `int` | `GFX_OP_*` applied to every plotted pixel. |
 *
 * **Returns:** `GFX_OK`; otherwise the first error encountered
 * (`GFX_ERR_INVALID` for unparsable numbers or unknown letters,
 * `GFX_ERR_RANGE` when a move exits the page).
 *
 * **Command grammar** (case-insensitive; spaces, tabs, and commas ignored):
 *
 * | Command | Effect |
 * | ------- | ------ |
 * | `M x y` | Move the graphics cursor to absolute logical position (`x`,`y`). |
 * | `U d` / `D d` / `L d` / `R d` | Draw up / down / left / right by `d` pixels (default 1). |
 * | `E d` / `F d` / `G d` / `H d` | Draw diagonals: E = up-right, F = down-right, G = down-left, H = up-left, at slope ±1. |
 * | `B` prefix | Any movement letter may be preceded by `B` to move the cursor **without** drawing (`BU 5`, `BR10`, ...). |
 *
 * Signed distances are accepted (`L-5` moves right by 5 -- sign flips the axis).
 * Each drawing movement is rendered with `gfx_line(..., GFX_LINE_NORMAL, op)`,
 * so the pixel capabilities of the active mode apply. Example:
 * `"R40 D20 L40 U20"` strokes a rectangle.
 */

// function: int gfx_draw(const char* commands, int color, int op)
DECL_FC_API_CALL(FC_GFX_DRAW, gfx_draw, int, (const char* commands, int color, int op), (commands, color, op))

/**
 * Copies a rectangle of pixels, within or between VRAM pages. The parameters are
 * passed in a `struct GfxCopy` because the banked-call ABI allows only seven
 * register arguments.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `args` | `struct GfxCopy*` | Source/destination geometry and operation (see below). |
 *
 * ```c
 * struct GfxCopy {
 *   int source_page;
 *   int destination_page;
 *   int x1;
 *   int y1;
 *   int x2;
 *   int y2;
 *   int destination_x;
 *   int destination_y;
 *   int op;
 * };
 * ```
 *
 * The source rectangle is inclusive (`x2 >= x1`, `y2 >= y1`) and must lie fully
 * inside the source page. The destination's top-left is (`destination_x`,
 * `destination_y`); the whole target rectangle must fit inside the page. Page
 * numbers must be less than `page_count` (0 for non-paged modes). `op` is a
 * `GFX_OP_*` applied per destination pixel.
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_INVALID` (null `args`), `GFX_ERR_UNSUPPORTED`
 * (mode lacks `GFX_CAP_COPY` -- available in GRAPHICS4..7 and YJK),
 * `GFX_ERR_RANGE` (page or rectangle out of bounds).
 *
 * **Details:** per-pixel software copy (the VDP command engine is not used). Row
 * and column iteration order automatically reverses when the destination
 * overlaps later source positions, so self-copy (scrolling a region) is safe.
 */

// function: int gfx_copy(const struct GfxCopy* args)
DECL_FC_API_CALL(FC_GFX_COPY, gfx_copy, int, (const struct GfxCopy* args), (args))

/**
 * Uploads an 8-byte character pattern (tile bitmap).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `pattern` | `int` | Pattern index 0..255. |
 * | `data` | `char*` | CPU pointer to the 8 pattern rows (1 byte per row, bit 7 = leftmost pixel). |
 * | `bytes` | `int` | Must be **exactly 8**. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no `GFX_CAP_TILES`),
 * `GFX_ERR_INVALID` (null data or `bytes != 8`), `GFX_ERR_RANGE`.
 *
 * **Details:** writes to `pattern_addr + pattern * 8`. Available in GRAPHICS1 and
 * F18A_TEXT80X30, where the pattern table is the character ROM mirror -- in
 * TEXT80X30 the font occupies it by default, so defining patterns replaces
 * glyphs.
 *
 * ## Gotchas
 *
 * - Named-bitmap color sharing (GRAPHICS2/3): setting two pixels of the same
 *   8-pixel group to different colors makes them both the last color written.
 * - YJK writing re-encodes a 4-pixel group, altering the low bits of neighboring
 *   pixels' luma -- expect color bleed when plotting single YJK pixels.
 * - `gfx_screen` interlace is declared in the API surface but currently returns
 *   `GFX_ERR_UNSUPPORTED`. Use `gfx_ellipse` for non-circular shapes; partial
 *   arcs are not available.
 * - Sprite coordinates bypass the logical coordinate space: in 212-line modes you
 *   typically want `y = 255 - (212 - row)`-style conversions or restrict to the
 *   visible window; experiment per hardware.
 *
 * ## See Also
 *
 * - [Terminal API](terminal.md) for text output in text modes.
 * - [Video / VDP API](vdp.md) for register-level access outside the abstraction.
 * - [F18A GPU API](f18a-gpu.md) for the built-in GPU block copy/fill routines
 *   advertised by `GFX_CAP_F18A_GPU`.
 * - [Mouse API](mouse.md) -- the F18A mouse pointer uses sprites 0 and 1.
 */

// function: int gfx_pattern_define(int pattern, const unsigned char* data, int bytes)
DECL_FC_API_CALL(FC_GFX_PATTERN_DEFINE, gfx_pattern_define, int, (int pattern, const unsigned char* data, int bytes), (pattern, data, bytes))

/**
 * Places a character/tile cell.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int` | Tile coordinates (GRAPHICS1: 0..31 / 0..23; TEXT80X30: 0..79 / 0..29). |
 * | `pattern` | `int` | Pattern index 0..255. |
 * | `color` | `int` | Color for the cell (see mode notes). |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (mode is not GRAPHICS1 or
 * F18A_TEXT80X30, or lacks `GFX_CAP_TILES`), `GFX_ERR_RANGE`.
 *
 * **Details:**
 *
 * - GRAPHICS1: writes the name byte and sets the color byte of the containing
 *   8-pattern group to `(color << 4) | background` -- all set pixels of the
 *   group share this color (classic G1 constraint).
 * - F18A_TEXT80X30: writes a per-cell attribute byte at
 *   `color_addr + y * 80 + x`; pass a full attribute value (`(fg << 4) | bg`)
 *   in the 0..15-checked range for meaningful results.
 */

// function: int gfx_tile(int x, int y, int pattern, int color)
DECL_FC_API_CALL(FC_GFX_TILE, gfx_tile, int, (int x, int y, int pattern, int color), (x, y, pattern, color))

/**
 * Uploads one sprite's pattern bitmap.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `pattern` | `int` | Pattern index: 0..255 (8x8 modes) or 0..63 (16x16 modes). |
 * | `data` | `char*` | CPU pointer to the pattern bytes. |
 * | `bytes` | `int` | Must be **exactly 8** for 8x8/magnified 8x8, **exactly 32** for 16x16/magnified 16x16, matching the active `gfx_screen` sprite mode. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no `GFX_CAP_SPRITES`),
 * `GFX_ERR_INVALID` (null data or size mismatch), `GFX_ERR_RANGE` (pattern index).
 *
 * **Details:** copies to `sprite_pattern_addr + pattern * bytes` in VRAM. Sprite
 * pattern space is shared with the character patterns in classic modes
 * (GRAPHICS1/2/MULTICOLOR), so character glyphs at the same indexes will be
 * overwritten -- keep fonts and sprite art disjoint.
 */

// function: int gfx_sprite_pattern(int pattern, const unsigned char* data, int bytes)
DECL_FC_API_CALL(FC_GFX_SPRITE_PATTERN, gfx_sprite_pattern, int, (int pattern, const unsigned char* data, int bytes), (pattern, data, bytes))

/**
 * Positions and displays one hardware sprite.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `number` | `int` | Sprite index 0..31. |
 * | `pattern` | `int` | Sprite pattern index: 0..255 in 8x8 modes, 0..63 in 16x16 modes. |
 * | `color` | `int` | Sprite color 0..15 (`COLOR_*`; 0 = transparent). |
 * | `x`, `y` | `int` | **Raw VDP sprite coordinates**, each 0..255 -- not the logical drawing space. X=0 is the left edge; Y is offset by the classic 32-row encoding where 255 is the first visible row and 208 hides the sprite. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no `GFX_CAP_SPRITES`),
 * `GFX_ERR_RANGE` (any parameter out of range).
 *
 * **Details:** writes the 4-byte attribute tuple `[Y, X, PATTERN, COLOR]` into
 * the sprite attribute table. Magnification and 8x8-vs-16x16 come from the
 * `sprite_mode` passed to `gfx_screen`, not this call. For partial updates use
 * [`gfx_sprite_loc`](#gfx_sprite_loc), [`gfx_sprite_color`](#gfx_sprite_color),
 * or [`gfx_sprite_pattern_index`](#gfx_sprite_pattern_index).
 */

// function: int gfx_sprite(int number, int pattern, int color, int x, int y)
DECL_FC_API_CALL(FC_GFX_SPRITE, gfx_sprite, int, (int number, int pattern, int color, int x, int y), (number, pattern, color, x, y))

/**
 * Moves an already-visible sprite.
 *
 * **Parameters / returns:** as [`gfx_sprite`](#gfx_sprite), but pattern and color
 * are left as-is. `x`, `y` are again raw VDP sprite coordinates 0..255.
 */

// function: int gfx_sprite_loc(int number, int x, int y)
DECL_FC_API_CALL(FC_GFX_SPRITE_LOC, gfx_sprite_loc, int, (int number, int x, int y), (number, x, y))

/**
 * Hides one sprite.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `number` | `int` | Sprite index 0..31. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE`, or `GFX_ERR_RANGE`.
 *
 * **Details:** writes Y = 208 into the attribute entry -- the classic TI hide
 * technique, which on 9918-class hardware also ends display of higher-numbered
 * sprites for the current frame. Pattern and color are untouched.
 */

// function: int gfx_sprite_hide(int number)
DECL_FC_API_CALL(FC_GFX_SPRITE_HIDE, gfx_sprite_hide, int, (int number), (number))

/**
 * Globally enables or disables sprites.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `enabled` | `int` | Non-zero enables, zero disables. |
 *
 * **Returns:** `GFX_OK` or `GFX_ERR_WRONG_MODE` (no `GFX_CAP_SPRITES`).
 *
 * **Details:** on disable all 32 sprites are hidden. In classic TMS modes the
 * flag is tracked but the hardware keeps sprites alive whenever enabled; the
 * effective global switch is the F18A extended sprite register write used in
 * TEXT80X30 mode.
 */

// function: int gfx_sprite_enable(int enabled)
DECL_FC_API_CALL(FC_GFX_SPRITE_ENABLE, gfx_sprite_enable, int, (int enabled), (enabled))

/**
 * Reads the hardware sprite status flags.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `status` | `struct GfxSpriteStatus*` | Out record: `collision`, `fifth_sprite`, `overflow`. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_INVALID` (null), `GFX_ERR_WRONG_MODE` (no
 * `GFX_CAP_SPRITE_STATUS`).
 *
 * **Details:** selects VDP status register 0 and reads it, so this **clears the
 * VDP interrupt latch** as a side effect and consumes the latched flags -- poll it
 * once per frame. `fifth_sprite` is the sprite index (0x1F when none).
 */

// function: int gfx_sprite_status(struct GfxSpriteStatus* status)
DECL_FC_API_CALL(FC_GFX_SPRITE_STATUS, gfx_sprite_status, int, (struct GfxSpriteStatus* status), (status))

/**
 * Programs one entry of the VDP palette. **F18A only.**
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `index` | `int` | Palette entry 0..63 (F18A banked palettes; 0..15 address the classic set). |
 * | `red`, `green`, `blue` | `int` | Intensity components, each 0..15. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_RANGE` (index or component out of bounds),
 * `GFX_ERR_UNSUPPORTED` (no F18A present).
 *
 * **Details:** FC maintains a 4-bank x 16-entry CPU-side shadow palette
 * initialized to the TI defaults; this call updates the shadow and rewrites the
 * whole 32-byte bank to the F18A (reg 47 select). On TMS9918/9938/9958 hardware
 * the palette is fixed and every call fails.
 */

// function: int gfx_palette_set(int index, int red, int green, int blue)
DECL_FC_API_CALL(FC_GFX_PALETTE_SET, gfx_palette_set, int, (int index, int red, int green, int blue), (index, red, green, blue))

/**
 * Draws a bordered rectangle in full-screen coordinates and **blanks its
 * interior** with spaces.
 *
 * **Parameters:** `x`, `y` top-left cell; `w`, `h` size in cells. Does nothing
 * when `w < 2` or `h < 2`.
 *
 * **Returns:** nothing.
 *
 * **Details:** uses OEM box glyphs (corners `>DA`/`>BF`/`>C0`/`>D9`, edges
 * `>C4`/`>B3`) and the current color pair set by `tui_set_color`; in per-cell
 * attribute modes the border cells are colored. No clipping -- keep rectangles on
 * screen.
 */

// function: void tui_box(int x, int y, int w, int h)
DECL_FC_API_CALL(FC_TUI_BOX, tui_box, void, (int x, int y, int w, int h), (x, y, w, h))

/**
 * Draws a `tui_box` and centers `title` on its top border.
 *
 * **Parameters:** as `tui_box`, plus `title` -- null-terminated string, at most
 * `w - 2` characters are shown.
 *
 * **Returns:** nothing.
 *
 * **Details:** a shorter replacement title does **not** erase the remnants of a
 * longer one previously drawn on that border -- redraw the box first.
 */

// function: void tui_box_title(int x, int y, int w, int h, const char* title)
DECL_FC_API_CALL(FC_TUI_BOX_TITLE, tui_box_title, void, (int x, int y, int w, int h, const char* title), (x, y, w, h, title))

/**
 * Creates a push-button widget in window `win`.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `win` | `tui_win_t*` | Owning window (from `tui_win_open` or `tui_menu_create`). |
 * | `x`, `y` | `int` | Position relative to the window's client area. |
 * | `w` | `int` | Total width including the two bracket cells; usable label width is `w - 2`. |
 * | `label` | `const char*` | Button text, stored up to 40 characters. **Not drawn at all** if longer than `w - 2` -- pad it (e.g. `"  OK  "`) to taste. |
 *
 * **Returns:** a widget pointer, or `0` if the pool is exhausted.
 *
 * **Details:** height is 1 row. The brackets indicate state: `[ ]` normal,
 * `< >` focused, `( )` disabled (and dimmed). Activates on Space (32), producing
 * `TUI_EV_WIDGET_ACTIVATED`. Enter (13) is not a button key; it is passed to the
 * application as `TUI_EV_KEY`.
 */

// function: tui_widget_t* tui_button_create(tui_win_t* win, int x, int y, int w, const char* label)
DECL_FC_API_CALL(FC_TUI_BUTTON_CREATE, tui_button_create, tui_widget_t*, (tui_win_t* win, int x, int y, int w, const char* label), (win, x, y, w, label))

/**
 * Changes a button's label (truncated to 40 chars) and re-renders it.
 *
 * **Parameters:** `btn` must be a widget pointer returned by `tui_button_create`;
 * `label` null-terminated text.
 *
 * **Returns:** nothing.
 */

// function: void tui_button_set_label(tui_widget_t* btn, const char* label)
DECL_FC_API_CALL(FC_TUI_BUTTON_SET_LABEL, tui_button_set_label, void, (tui_widget_t* btn, const char* label), (btn, label))

/**
 * Creates a toggleable checkbox.
 *
 * **Parameters:** `win` window pointer; `x`, `y` client-relative; `label` text
 * up to 40 chars. Width is automatic: `4 + strlen(label)`.
 *
 * **Returns:** widget pointer or `0` on pool exhaustion.
 *
 * **Details:** renders `[ ]` / `[*]` (or `<*>` focused, `( )` disabled) followed
 * by a space and the label. Space toggles the state and activates the widget;
 * Enter is passed through to the application.
 */

// function: tui_widget_t* tui_checkbox_create(tui_win_t* win, int x, int y, const char* label)
DECL_FC_API_CALL(FC_TUI_CHECKBOX_CREATE, tui_checkbox_create, tui_widget_t*, (tui_win_t* win, int x, int y, const char* label), (win, x, y, label))

/**
 * **Parameters:** `cb` widget pointer.
 *
 * **Returns:** 1 if checked, 0 if unchecked (also 0 for a null/wrong-type
 * pointer).
 */

// function: int tui_checkbox_get(tui_widget_t* cb)
DECL_FC_API_CALL(FC_TUI_CHECKBOX_GET, tui_checkbox_get, int, (tui_widget_t* cb), (cb))

/**
 * Sets the checked state and re-renders.
 *
 * **Parameters:** `state` is normalized -- 0 unchecked, any other value checked.
 *
 * **Returns:** nothing.
 */

// function: void tui_checkbox_set(tui_widget_t* cb, int state)
DECL_FC_API_CALL(FC_TUI_CHECKBOX_SET, tui_checkbox_set, void, (tui_widget_t* cb, int state), (cb, state))

/**
 * Displays a modal Yes/No confirmation dialog and blocks until answered.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `title` | `char*` | Window title (may be NULL -> no title). |
 * | `msg` | `char*` | Message text, single line (truncated visually to 80 chars, no wrapping). |
 *
 * **Returns:** `1` if **Yes** was chosen (Enter or the Yes button); `0` if No
 * was chosen (Space on the focused No button or a mouse click), if the dialog
 * was cancelled with BACK/ESC (code 15), or if window creation failed.
 *
 * **Details:** the dialog is 7 rows tall, centered on screen, with Yes and No
 * buttons. Yes is focused first; `KEY_PROCD` and `KEY_REDO` move focus between
 * the buttons, and Space activates the focused button. Enter always chooses Yes
 * and BACK always cancels with No, regardless of which button has focus. BREAK
 * is ignored. The dialog consumes keys while open.
 */

// function: int tui_confirm_box(const char* title, const char* msg)
DECL_FC_API_CALL(FC_TUI_CONFIRM_BOX, tui_confirm_box, int, (const char* title, const char* msg), (title, msg))

/**
 * Classifies an event record obtained from `tui_get_event`.
 *
 * **Parameters:** `ev` pointer to a `tui_event` record filled by
 * `tui_get_event`.
 *
 * **Returns:** `1` if the event pointer is valid and its `type` is not
 * `TUI_EV_NONE`; otherwise `0`.
 *
 * **Details:** all widget routing already happened inside `tui_get_event`, so
 * this call is a convenience predicate, not a router.
 */

// function: int tui_dispatch_event(struct tui_event* ev)
DECL_FC_API_CALL(FC_TUI_DISPATCH_EVENT, tui_dispatch_event, int, (struct tui_event* ev), (ev))

/**
 * Shuts the TUI down.
 *
 * **Parameters / returns:** none.
 *
 * **Details:** simply discards the context. After calling it, every window and
 * widget pointer is invalid and only `tui_init` may be called next. It does not
 * erase anything from the screen.
 */

// function: void tui_done()
DECL_FC_API_CALL(FC_TUI_DONE, tui_done, void, (), ())

/**
 * Fills a screen rectangle with a character.
 *
 * **Parameters:** `x`, `y`, `w`, `h` full-screen cell coordinates; `ch` the byte
 * value to write into every cell (e.g. `' '` for blank).
 *
 * **Returns:** nothing.
 *
 * **Details:** each cell gets `ch` plus the current color attribute (in
 * attribute modes). No clipping.
 */

// function: void tui_fill(int x, int y, int w, int h, int ch)
DECL_FC_API_CALL(FC_TUI_FILL, tui_fill, void, (int x, int y, int w, int h, int ch), (x, y, w, h, ch))

/**
 * Polls the keyboard once and fills the event record.
 *
 * **Parameters:** `ev` -- pointer to an event record to fill.
 *
 * **Returns:** `1` if an event was produced, `0` if no fresh keypress (the event
 * is still zeroed, with `type = TUI_EV_NONE`).
 *
 * **Details:**
 *
 * - Non-blocking, single keyboard scan. Held keys are suppressed until released
 *   (no auto-repeat).
 * - `KEY_PROCD` (12) moves focus to the next visible, enabled focusable widget;
 *   `KEY_REDO` (6) moves focus to the previous one. Both wrap within the focused
 *   window and are reported as `TUI_EV_KEY` after the focus changes.
 * - `KEY_BREAK` (2) has no built-in behavior. It is delivered as `TUI_EV_KEY` and
 *   never closes a window or cancels a dialog.
 * - A focused button, checkbox, or list activates only on `KEY_SPACE` (32). That
 *   produces `TUI_EV_WIDGET_ACTIVATED` with `widget` set. `KEY_ENTER` (13), `KEY_BACK`
 *   (15), and other keys keep `TUI_EV_KEY` and put the key code in `ev.key`;
 *   dialogs use ENTER to apply and BACK to cancel.
 * - List navigation (up/down, CTRL-E/CTRL-X paging, CTRL-S/CTRL-D first/last) and
 *   text-field editing change the widget but still report `TUI_EV_KEY`.
 * - The mouse fields are filled for mouse events; when mouse support is disabled,
 *   mouse events are not produced.
 */

// function: int tui_get_event(struct tui_event* ev)
DECL_FC_API_CALL(FC_TUI_GET_EVENT, tui_get_event, int, (struct tui_event* ev), (ev))

/**
 * **Returns:** the pointer to the currently focused widget, or `0` if none.
 */

// function: tui_widget_t* tui_get_focus()
DECL_FC_API_CALL(FC_TUI_GET_FOCUS, tui_get_focus, tui_widget_t*, (), ())

/**
 * Moves the shared text cursor to full-screen cell (`x`, `y`) (0-based) for
 * subsequent `tui_putc`/`tui_puts`.
 *
 * **Parameters:** `x`, `y` screen cells. **Returns:** nothing.
 */

// function: void tui_gotoxy(int x, int y)
DECL_FC_API_CALL(FC_TUI_GOTOXY, tui_gotoxy, void, (int x, int y), (x, y))

/**
 * **Returns:** 1 if the current screen mode has a per-cell color attribute table
 * (F18A/PICO9918 80-column color text), 0 if colors are global (VDP register 7).
 *
 * **Details:** when 0, the attribute writes of `tui_box`/`tui_fill`/`tui_puts`
 * degrade gracefully to character-only updates; the global register-7 pair still
 * applies.
 */

// function: int tui_has_color()
DECL_FC_API_CALL(FC_TUI_HAS_COLOR, tui_has_color, int, (), ())

/**
 * Draws a horizontal line of `w` cells using the OEM horizontal glyph (`>C4`) in
 * the current color.
 *
 * **Parameters:** `x`, `y` start cell; `w` length. **Returns:** nothing.
 */

// function: void tui_hline(int x, int y, int w)
DECL_FC_API_CALL(FC_TUI_HLINE, tui_hline, void, (int x, int y, int w), (x, y, w))

/**
 * Initializes the TUI over a caller-provided memory pool. Must be called before
 * any other `tui_` function.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `pool` | `void*` | Address of the memory block the TUI allocates from (a 2-byte-aligned `char` buffer, or a SAMS heap handle; see [SAMS API](sams.md)). |
 * | `size` | `int` | Pool size in bytes. 4096 is a practical minimum for demos; budget ~64 bytes per window, 20-96 per widget, 44 per list item. |
 *
 * **Returns:** `0` on success, `-1` if the pool is too small to hold the TUI
 * state.
 *
 * **Details:** allocation is bump-only; running out returns `0`/`-1` from create
 * calls. Call `tui_done` (or re-`tui_init` with a fresh pool) to release
 * everything.
 */

// function: int tui_init(void* pool, int size)
DECL_FC_API_CALL(FC_TUI_INIT, tui_init, int, (void* pool, int size), (pool, size))

/**
 * Displays a modal single-line text entry dialog and blocks for input.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `title` | `char*` | Window title (NULL allowed). |
 * | `prompt` | `char*` | Label shown above the field. |
 * | `buf` | `char*` | In/out buffer: pre-loaded into the field (as current text), and on accept receives the edited text. |
 * | `len` | `int` | Size of `buf`; at most `len - 1` characters plus NUL are copied out. |
 *
 * **Returns:** `1` if accepted (Enter pressed or the OK button activated with
 * Space or the mouse), `0` if cancelled with BACK/ESC (code 15) or on allocation
 * failure (leaving `buf` untouched).
 *
 * **Details:** the field edits up to 80 characters regardless of `len`; the
 * dialog tries to widen itself to fit. Editing supports LEFT (cursor left, or
 * delete the character before the cursor when ForceCommand's `BACKSPACE` setting
 * is true), RIGHT (cursor right), DELETE (delete character at cursor), ERASE
 * (clear the field), CTRL-S/CTRL-D (start/end), and printable insertion at the
 * cursor. BACK is not consumed by the field, so the dialog cancels on it. BREAK
 * is ignored.
 */

// function: int tui_input_box(const char* title, const char* prompt, char* buf, int len)
DECL_FC_API_CALL(FC_TUI_INPUT_BOX, tui_input_box, int, (const char* title, const char* prompt, char* buf, int len), (title, prompt, buf, len))

/**
 * Creates a static text label.
 *
 * **Parameters:** `win` window pointer; `x`, `y` client-relative; `text` up to
 * 80 characters (NULL gives an empty label).
 *
 * **Returns:** widget pointer or `0`.
 *
 * **Details:** height 1, width = string length. Labels are visible but **not**
 * focusable or interactive (skipped by PROCD/REDO focus movement). Replacing text with a shorter
 * string leaves the tail of the old text on screen -- clear the row first (e.g.
 * with `tui_fill` or `tui_win_puts` of spaces).
 */

// function: tui_widget_t* tui_label_create(tui_win_t* win, int x, int y, const char* text)
DECL_FC_API_CALL(FC_TUI_LABEL_CREATE, tui_label_create, tui_widget_t*, (tui_win_t* win, int x, int y, const char* text), (win, x, y, text))

/**
 * Updates a label's text (cap 80) and recomputes its width; re-renders.
 * **Returns:** nothing.
 */

// function: void tui_label_set_text(tui_widget_t* lbl, const char* text)
DECL_FC_API_CALL(FC_TUI_LABEL_SET_TEXT, tui_label_set_text, void, (tui_widget_t* lbl, const char* text), (lbl, text))

/**
 * Appends an item to the end of a list widget.
 *
 * **Parameters:** `list` widget pointer; `item` text -- stored truncated to 39
 * characters.
 *
 * **Returns:** the new item's 0-based index, or `-1` on pool exhaustion or wrong
 * widget type. Re-renders the list (a scrollbar appears when `count > h`).
 */

// function: int tui_list_add(tui_widget_t* list, const char* item)
DECL_FC_API_CALL(FC_TUI_LIST_ADD, tui_list_add, int, (tui_widget_t* list, const char* item), (list, item))

/**
 * Removes all items, resets the selection and scroll offset.
 * **Returns:** nothing. Item memory is **not** reclaimed.
 */

// function: void tui_list_clear(tui_widget_t* list)
DECL_FC_API_CALL(FC_TUI_LIST_CLEAR, tui_list_clear, void, (tui_widget_t* list), (list))

/**
 * **Returns:** the number of items (0 if the pointer is not a list).
 */

// function: int tui_list_count(tui_widget_t* list)
DECL_FC_API_CALL(FC_TUI_LIST_COUNT, tui_list_count, int, (tui_widget_t* list), (list))

/**
 * Creates a scrollable selection list.
 *
 * **Parameters:** `win` window pointer; `x`, `y` client-relative; `w` width in
 * cells (the 1-cell scrollbar column is taken from this width when items
 * overflow); `h` visible rows.
 *
 * **Returns:** widget pointer or `0`.
 *
 * **Details:** initially empty with selection -1. Keys while focused: Up (11) /
 * Down (10), or `e`/`E` and `x`/`X`, move the selection one item; CTRL-E (133)
 * and CTRL-X (152) page up and down; CTRL-S (147) and CTRL-D (132) jump to the
 * first and last item. Space **activates** the selected item
 * (`TUI_EV_WIDGET_ACTIVATED`, only when an item is selected). Enter is not
 * consumed by the list; it is reported as `TUI_EV_KEY` for the application or
 * dialog. The selected row shows a `>10` marker cell when the list is focused;
 * the scroll bar uses a `>DB` thumb on a `>B0` track.
 */

// function: tui_widget_t* tui_list_create(tui_win_t* win, int x, int y, int w, int h)
DECL_FC_API_CALL(FC_TUI_LIST_CREATE, tui_list_create, tui_widget_t*, (tui_win_t* win, int x, int y, int w, int h), (win, x, y, w, h))

/**
 * **Returns:** the selected index, or `-1` when nothing is selected (or wrong
 * type).
 */

// function: int tui_list_get_selected(tui_widget_t* list)
DECL_FC_API_CALL(FC_TUI_LIST_GET_SELECTED, tui_list_get_selected, int, (tui_widget_t* list), (list))

/**
 * Inserts `item` so it becomes index `idx`.
 *
 * **Parameters:** `idx` in `0 .. count` (count = append). The current selection
 * at or after `idx` shifts down automatically.
 *
 * **Returns:** `idx` on success, `-1` on invalid index, wrong type, or pool
 * exhaustion.
 */

// function: int tui_list_insert(tui_widget_t* list, int idx, const char* item)
DECL_FC_API_CALL(FC_TUI_LIST_INSERT, tui_list_insert, int, (tui_widget_t* list, int idx, const char* item), (list, idx, item))

/**
 * Removes the item at `idx` (no-op if out of range). Selection is cleared to
 * -1 when the selected item is removed; the scroll window adjusts.
 * **Returns:** nothing. Memory is not reclaimed.
 */

// function: void tui_list_remove(tui_widget_t* list, int idx)
DECL_FC_API_CALL(FC_TUI_LIST_REMOVE, tui_list_remove, void, (tui_widget_t* list, int idx), (list, idx))

/**
 * Selects an item programmatically and scrolls it into view; re-renders.
 *
 * **Parameters:** `idx` in `-1 .. count-1`; **-1 clears the selection**.
 * Out-of-range values are ignored. **Returns:** nothing.
 */

// function: void tui_list_set_selected(tui_widget_t* list, int idx)
DECL_FC_API_CALL(FC_TUI_LIST_SET_SELECTED, tui_list_set_selected, void, (tui_widget_t* list, int idx), (list, idx))

/**
 * Opens a popup menu: a borderless-looking small window containing a single list
 * of `items`.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int` | Screen cell for the menu's top-left corner. |
 * | `items` | `char**` | Array of `count` null-terminated item strings. |
 * | `count` | `int` | Number of items; must be > 0. |
 *
 * **Returns:** a window pointer (the menu **is** a window), or `0` on bad
 * parameters or pool exhaustion.
 *
 * **Details:** width = longest item + 4, height = count + 2 (clamped to screen).
 * Item 0 is pre-selected and the embedded list has focus. The menu is **not**
 * modal: your event loop drives it. Up/Down (or `e`/`x`) move the selection;
 * CTRL-E/CTRL-X page and CTRL-S/CTRL-D jump to the first/last item. Space
 * produces `TUI_EV_WIDGET_ACTIVATED` with `widget` = the menu's list. Enter and
 * BACK are delivered as plain keys, and the menu has no built-in OK or cancel;
 * the caller decides what they mean. You must call `tui_menu_destroy` when done.
 */

// function: tui_win_t* tui_menu_create(int x, int y, const char** items, int count)
DECL_FC_API_CALL(FC_TUI_MENU_CREATE, tui_menu_create, tui_win_t*, (int x, int y, const char** items, int count), (x, y, items, count))

/**
 * Closes a menu window (equivalent to `tui_win_close`), repainting what was
 * underneath. Null-safe. **Returns:** nothing.
 */

// function: void tui_menu_destroy(tui_win_t* menu)
DECL_FC_API_CALL(FC_TUI_MENU_DESTROY, tui_menu_destroy, void, (tui_win_t* menu), (menu))

/**
 * **Returns:** the current selection index of the menu's list (0-based), or `-1`
 * if the menu has no selection or no list. Call it after an activation event (or
 * while the menu is open).
 */

// function: int tui_menu_get_selected(tui_win_t* menu)
DECL_FC_API_CALL(FC_TUI_MENU_GET_SELECTED, tui_menu_get_selected, int, (tui_win_t* menu), (menu))

/**
 * Displays a modal message dialog with a single OK button; blocks until
 * dismissed.
 *
 * **Parameters:** `title` (NULL -> "Message"); `msg` -- one line, visually
 * truncated to 80 characters (no wrapping).
 *
 * **Returns:** `0` always (including allocation failure). It does not report a
 * dismiss reason -- use `tui_confirm_box` when you need the user's choice.
 *
 * **Details:** the OK button has focus. Enter or BACK closes the dialog, Space
 * activates the focused OK button, and BREAK is ignored.
 */

// function: int tui_message_box(const char* title, const char* msg)
DECL_FC_API_CALL(FC_TUI_MESSAGE_BOX, tui_message_box, int, (const char* title, const char* msg), (title, msg))

/**
 * Creates a progress indicator: `[#####----]` with `>DB` fill cells.
 *
 * **Parameters:** `win`, `x`, `y` as other widgets; `w` total width including
 * brackets (minimum usable fill is 1).
 *
 * **Returns:** widget pointer or `0`. Height 1. Progress bars are display-only
 * (not focusable).
 */

// function: tui_widget_t* tui_progressbar_create(tui_win_t* win, int x, int y, int w)
DECL_FC_API_CALL(FC_TUI_PROGRESSBAR_CREATE, tui_progressbar_create, tui_widget_t*, (tui_win_t* win, int x, int y, int w), (win, x, y, w))

/**
 * Sets the fill percentage and re-renders.
 *
 * **Parameters:** `value` is clamped to 0..100. **Returns:** nothing.
 */

// function: void tui_progressbar_set(tui_widget_t* pb, int value)
DECL_FC_API_CALL(FC_TUI_PROGRESSBAR_SET, tui_progressbar_set, void, (tui_widget_t* pb, int value), (pb, value))

/**
 * Writes one character at the shared text cursor (set by `tui_gotoxy` or window
 * positioning calls).
 *
 * **Parameters:** `c` byte value in the TI character set. Control characters are
 * **not** interpreted (unlike `term_putc`); the value goes straight to the screen
 * cell.
 *
 * **Returns:** nothing. The cursor advances and wraps at the right edge, clamped
 * to the bottom row (no scrolling).
 */

// function: void tui_putc(int c)
DECL_FC_API_CALL(FC_TUI_PUTC, tui_putc, void, (int c), (c))

/**
 * Writes a null-terminated string at the cursor, raw, with the same
 * advance/wrap/no-control-code behavior as `tui_putc`.
 */

// function: void tui_puts(const char* s)
DECL_FC_API_CALL(FC_TUI_PUTS, tui_puts, void, (const char* s), (s))

/**
 * **Returns:** the current screen height in cells (a runtime value: 24, 26, or 30
 * depending on the active display mode).
 */

// function: int tui_screen_height()
DECL_FC_API_CALL(FC_TUI_SCREEN_HEIGHT, tui_screen_height, int, (), ())

/**
 * **Returns:** the current screen width in cells (typically 40 or 80; 32 in
 * graphics tile modes).
 */

// function: int tui_screen_width()
DECL_FC_API_CALL(FC_TUI_SCREEN_WIDTH, tui_screen_width, int, (), ())

/**
 * Sets the global drawing color pair used by subsequent `tui_*` output.
 *
 * **Parameters:** `fg`, `bg` TI colors 0..15. The background is
 * masked to 4 bits; the foreground is not masked, so pass clean values.
 * **Returns:** nothing.
 */

// function: void tui_set_color(int fg, int bg)
DECL_FC_API_CALL(FC_TUI_SET_COLOR, tui_set_color, void, (int fg, int bg), (fg, bg))

/**
 * Moves keyboard focus to `w` (alias of `tui_widget_focus`).
 *
 * **Parameters:** a widget pointer (visible or not; focus silently moves when the
 * widget is enabled). **Returns:** nothing.
 */

// function: void tui_set_focus(tui_widget_t* w)
DECL_FC_API_CALL(FC_TUI_SET_FOCUS, tui_set_focus, void, (tui_widget_t* w), (w))

/**
 * Creates a single-line editable text field.
 *
 * **Parameters:** `win`, `x`, `y` as other widgets; `w` **visible width**
 * only. Storage is fixed at 80 characters regardless of `w`; when the cursor
 * passes the visible window the content scrolls horizontally.
 *
 * **Returns:** widget pointer or `0`.
 *
 * **Details:** editing keys: LEFT (8) moves the cursor left, or deletes the
 * character before the cursor when ForceCommand's `BACKSPACE` setting is true;
 * RIGHT (9) moves the cursor right; DELETE (3) deletes the character at the
 * cursor; ERASE (7) clears the field; CTRL-S (147) and CTRL-D (132) jump to the
 * start and end; printables 32..126 insert at the cursor. BACK (15) is
 * deliberately **not** consumed, so dialogs see it as cancel/close. Enter is also
 * not consumed. The field never "activates".
 */

// function: tui_widget_t* tui_textfield_create(tui_win_t* win, int x, int y, int w)
DECL_FC_API_CALL(FC_TUI_TEXTFIELD_CREATE, tui_textfield_create, tui_widget_t*, (tui_win_t* win, int x, int y, int w), (win, x, y, w))

/**
 * **Returns:** a pointer to the field's internal NUL-terminated buffer (empty
 * string for a wrong pointer). The pointer stays valid while the widget exists --
 * copy the text out before `tui_done()` if you need it later.
 */

// function: const char* tui_textfield_get(tui_widget_t* tf)
DECL_FC_API_CALL(FC_TUI_TEXTFIELD_GET, tui_textfield_get, const char*, (tui_widget_t* tf), (tf))

/**
 * Replaces the field contents (truncated to 80 chars) and moves the cursor to
 * the end; re-renders. **Returns:** nothing.
 */

// function: void tui_textfield_set(tui_widget_t* tf, const char* text)
DECL_FC_API_CALL(FC_TUI_TEXTFIELD_SET, tui_textfield_set, void, (tui_widget_t* tf, const char* text), (tf, text))

/**
 * Places the edit cursor. **Parameters:** `pos` clamped to `0 .. length`.
 * **Returns:** nothing.
 */

// function: void tui_textfield_set_cursor(tui_widget_t* tf, int pos)
DECL_FC_API_CALL(FC_TUI_TEXTFIELD_SET_CURSOR, tui_textfield_set_cursor, void, (tui_widget_t* tf, int pos), (tf, pos))

/**
 * Draws a vertical line of `h` cells with the OEM vertical glyph (`>B3`).
 *
 * **Parameters:** `x`, `y` start cell; `h` height. **Returns:** nothing.
 */

// function: void tui_vline(int x, int y, int h)
DECL_FC_API_CALL(FC_TUI_VLINE, tui_vline, void, (int x, int y, int h), (x, y, h))

/**
 * Removes a widget from its window's child list and clears focus if it was
 * focused. **Returns:** nothing.
 *
 * **Details:** pool memory is **not** reclaimed and the widget's pixels are not
 * erased -- redraw/fill the area if it matters.
 */

// function: void tui_widget_destroy(tui_widget_t* w)
DECL_FC_API_CALL(FC_TUI_WIDGET_DESTROY, tui_widget_destroy, void, (tui_widget_t* w), (w))

/**
 * Clears the enabled flag: the widget stops receiving keys, is skipped by
 * PROCD/REDO focus movement, renders dimmed (buttons/checkboxes), and loses focus
 * if it had it.
 * **Returns:** nothing.
 */

// function: void tui_widget_disable(tui_widget_t* w)
DECL_FC_API_CALL(FC_TUI_WIDGET_DISABLE, tui_widget_disable, void, (tui_widget_t* w), (w))

/**
 * Re-enables a disabled widget and re-renders. **Returns:** nothing.
 */

// function: void tui_widget_enable(tui_widget_t* w)
DECL_FC_API_CALL(FC_TUI_WIDGET_ENABLE, tui_widget_enable, void, (tui_widget_t* w), (w))

/**
 * Focuses the widget (no-op if it is disabled). Updates the focused widget's
 * rendering (buttons/checkboxes switch to angle brackets). **Returns:** nothing.
 */

// function: void tui_widget_focus(tui_widget_t* w)
DECL_FC_API_CALL(FC_TUI_WIDGET_FOCUS, tui_widget_focus, void, (tui_widget_t* w), (w))

/**
 * Hides a widget and **blanks its screen cells**. Focus is not transferred; the
 * hidden widget is skipped by PROCD/REDO focus movement and key handling until
 * shown again.
 * **Returns:** nothing.
 */

// function: void tui_widget_hide(tui_widget_t* w)
DECL_FC_API_CALL(FC_TUI_WIDGET_HIDE, tui_widget_hide, void, (tui_widget_t* w), (w))

/**
 * Shows a hidden widget and re-renders it. **Returns:** nothing.
 */

// function: void tui_widget_show(tui_widget_t* w)
DECL_FC_API_CALL(FC_TUI_WIDGET_SHOW, tui_widget_show, void, (tui_widget_t* w), (w))

/**
 * Closes a window, removes it from the stack, blanks its rectangle, and repaints
 * all remaining windows bottom-to-top. If the closed window held the focus, focus
 * is restored to the topmost remaining window's last-focused enabled child.
 * Null-safe. **Returns:** nothing.
 *
 * **Details:** the repaint walks at most 10 stacked windows; deeper overlaps may
 * leave stale pixels.
 */

// function: void tui_win_close(tui_win_t* win)
DECL_FC_API_CALL(FC_TUI_WIN_CLOSE, tui_win_close, void, (tui_win_t* win), (win))

/**
 * Positions the shared text cursor at (`window's client origin` + `x`, `y`) --
 * i.e. client-relative coordinates for the following `tui_win_putc`/`puts`.
 * **Returns:** nothing.
 */

// function: void tui_win_gotoxy(tui_win_t* win, int x, int y)
DECL_FC_API_CALL(FC_TUI_WIN_GOTOXY, tui_win_gotoxy, void, (tui_win_t* win, int x, int y), (win, x, y))

/**
 * Moves a window to a new top-left screen cell, blanking the old area and
 * redrawing the border and children. **Returns:** nothing.
 */

// function: void tui_win_move(tui_win_t* win, int x, int y)
DECL_FC_API_CALL(FC_TUI_WIN_MOVE, tui_win_move, void, (tui_win_t* win, int x, int y), (win, x, y))

/**
 * Opens a new bordered window on top of the stack.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int` | Top-left cell of the window frame, screen coordinates (0-based). |
 * | `w`, `h` | `int` | Full size including borders, in cells. |
 *
 * **Returns:** window pointer, or `0` on pool exhaustion.
 *
 * **Details:** the window starts with all borders (`TUI_BF_ALL`), white-on-black
 * text, an empty title, a client area inset by one cell on each side, and the
 * screen area blanked. Coordinates within the window for widgets and window text
 * start at the client area `(x+1, y+1)`.
 */

// function: tui_win_t* tui_win_open(int x, int y, int w, int h)
DECL_FC_API_CALL(FC_TUI_WIN_OPEN, tui_win_open, tui_win_t*, (int x, int y, int w, int h), (x, y, w, h))

/**
 * Formatted output into a window at the current cursor. The call is not
 * variadic: pass the format, the number of integer arguments, and a pointer to
 * an array containing those arguments.
 *
 * **Parameters:** `win` target; `fmt` string; `count` number of entries in
 * `args`; `args` pointer to an array of `int` values. The format recognizes
 * `%s`, `%d`, `%u`, and `%%` (no widths, flags, or other specifiers; `%s` with a
 * null argument prints `(null)`).
 *
 * **Returns:** nothing.
 *
 * **Details:** output uses the cursor-advancing window print path (control
 * characters **are** interpreted, and printing past the last line scrolls the
 * whole screen, not just the window) -- see `tui_win_puts`.
 */

// function: void tui_win_printf(tui_win_t* win, const char* fmt, int count, const int* args)
DECL_FC_API_CALL(FC_TUI_WIN_PRINTF, tui_win_printf, void, (tui_win_t* win, const char* fmt, int count, const int* args), (win, fmt, count, args))

/**
 * Writes one character at the window-scoped cursor position.
 *
 * **Details:** `win` is used only for the cursor bookkeeping; the actual write
 * goes through the console character path, so `\b \f \n \r \t \v` behave as in
 * `term_putc`, including the possibility of scrolling the entire screen. Prefer
 * `tui_putc`/`tui_fill` for confined drawing.
 */

// function: void tui_win_putc(tui_win_t* win, int c)
DECL_FC_API_CALL(FC_TUI_WIN_PUTC, tui_win_putc, void, (tui_win_t* win, int c), (win, c))

/**
 * Writes a string at the window-scoped cursor, with the control-code and
 * scrolling semantics of `tui_win_putc`. **Returns:** nothing.
 */

// function: void tui_win_puts(tui_win_t* win, const char* s)
DECL_FC_API_CALL(FC_TUI_WIN_PUTS, tui_win_puts, void, (tui_win_t* win, const char* s), (win, s))

/**
 * Changes a window's total size (borders included), blanking the old rectangle,
 * redrawing the frame, and re-rendering all children. **Returns:** nothing.
 */

// function: void tui_win_resize(tui_win_t* win, int w, int h)
DECL_FC_API_CALL(FC_TUI_WIN_RESIZE, tui_win_resize, void, (tui_win_t* win, int w, int h), (win, w, h))

/**
 * Scrolls only the window's client area.
 *
 * **Parameters:** `lines` > 0 moves content **up** (blank rows appear at the
 * bottom); < 0 moves content **down** (blank at the top); 0 does nothing.
 *
 * **Returns:** nothing.
 *
 * **Details:** keep `|lines|` smaller than the client height -- there is no
 * clamping. In attribute modes the color table scrolls with the text.
 */

// function: void tui_win_scroll(tui_win_t* win, int lines)
DECL_FC_API_CALL(FC_TUI_WIN_SCROLL, tui_win_scroll, void, (tui_win_t* win, int lines), (win, lines))

/**
 * Sets the window's color pair. **Returns:** nothing.
 *
 * **Details:** stores the colors and repaints the border; content already drawn
 * is not recolored until it is redrawn.
 */

// function: void tui_win_set_colors(tui_win_t* win, int fg, int bg)
DECL_FC_API_CALL(FC_TUI_WIN_SET_COLORS, tui_win_set_colors, void, (tui_win_t* win, int fg, int bg), (win, fg, bg))

/**
 * Sets the window title (truncated to 40 characters) and redraws the top border
 * centered. **Returns:** nothing.
 *
 * ## Gotchas
 *
 * - No memory is reclaimed until `tui_done`/`tui_init` -- long-running programs
 *   that add/remove many list items need a generous pool.
 * - PROCD/REDO traverse focusable children in creation order and wrap at the ends.
 * - `tui_win_putc/puts/printf` share the console cursor and can scroll the whole
 *   screen; window drawing does not clip to the window.
 * - `tui_message_box` and cancel paths return `0`; there is no -1 "quit" signal.
 * - Mouse event types exist in the enum but nothing produces them.
 *
 * ## See Also
 *
 * - [Terminal API](terminal.md) for raw text I/O.
 * - [Mouse API](mouse.md) for hardware pointer data.
 * - [SAMS API](sams.md) for allocating the TUI memory pool.
 */

// function: void tui_win_set_title(tui_win_t* win, const char* title)
DECL_FC_API_CALL(FC_TUI_WIN_SET_TITLE, tui_win_set_title, void, (tui_win_t* win, const char* title), (win, title))

/**
 * Sets which edges draw a border and recomputes the client area from the flags.
 *
 * **Parameters:** `flags` a combination of `TUI_BF_TOP`, `TUI_BF_BOTTOM`,
 * `TUI_BF_SIDES` (`TUI_BF_ALL` for a full box). **Returns:** nothing.
 */

// function: void tui_win_set_border(tui_win_t* win, int flags)
DECL_FC_API_CALL(FC_TUI_WIN_SET_BORDER, tui_win_set_border, void, (tui_win_t* win, int flags), (win, flags))

/**
 * Terminates your program and returns to Force Command.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `status` | `int` | Exit code reported to the shell. `0` = success; non-zero triggers the shell's `error result: N` message and may prompt extra environment restoration. |
 *
 * **Returns:** never.
 *
 * **Details:**
 *
 * - `fc_exit` is a **non-local exit**: it restores the stack pointer saved when
 *   the loader entered your program and jumps directly to the shell's resume
 *   point with `status` in the result register. Your `main` never "returns"
 *   through normal frames, and **no cleanup code after call sites runs** --
 *   release handles, close files, and restore mappings *before* calling it.
 * - Falling off the end of `main` is equivalent to `fc_exit` with your `return`
 *   value; use `fc_exit` for early exits from deep in the call stack.
 * - Calling `fc_exit` outside a program context (no executable launched) stops
 *   the machine in a spin loop -- it only works where FC's loader expected a
 *   return.
 *
 * ## See Also
 *
 * - [Variables API](var.md) -- sharing values with launched commands.
 * - [SAMS API](sams.md) -- what process teardown reclaims.
 */

// function: void fc_exit(int status)
DECL_FC_API_CALL(FC_FC_EXIT, fc_exit, void, (int status), (status))

/**
 * Changes an existing sprite's color without touching its position or pattern.
 *
 * **Parameters:** `number` sprite index 0..31; `color` TI color 0..15.
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no sprites), or `GFX_ERR_RANGE`
 * (index or color out of range).
 */

// function: int gfx_sprite_color(int number, int color)
DECL_FC_API_CALL(FC_GFX_SPRITE_COLOR, gfx_sprite_color, int, (int number, int color), (number, color))

/**
 * Changes which pattern an existing sprite displays, leaving its position and
 * color alone.
 *
 * **Parameters:** `number` sprite index 0..31; `pattern` 0..255 in 8x8 modes or
 * 0..63 in 16x16 modes.
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no sprites), or `GFX_ERR_RANGE`
 * (index or pattern out of range for the active sprite mode).
 */

// function: int gfx_sprite_pattern_index(int number, int pattern)
DECL_FC_API_CALL(FC_GFX_SPRITE_PATTERN_INDEX, gfx_sprite_pattern_index, int, (int number, int pattern), (number, pattern))

/**
 * Disables mouse event generation. Call it before returning control to Force
 * Command.
 */

// function: void tui_mouse_disable()
DECL_FC_API_CALL(FC_TUI_MOUSE_DISABLE, tui_mouse_disable, void, (), ())

/**
 * Enables TIPI-mouse event generation for an application-owned event loop.
 * Dialog helpers call this automatically; call it explicitly when you pump
 * `tui_get_event` yourself.
 *
 * **Returns:** non-zero on success, or `0` when no mouse is available.
 */

// function: int tui_mouse_enable()
DECL_FC_API_CALL(FC_TUI_MOUSE_ENABLE, tui_mouse_enable, int, (), ())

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

// function: int f18a_gpu_copy(unsigned int src, unsigned int dst, unsigned int len)
DECL_FC_API_CALL(FC_F18A_GPU_COPY, f18a_gpu_copy, int, (unsigned int src, unsigned int dst, unsigned int len), (src, dst, len))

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

// function: int f18a_gpu_exec(int vector, int flags, unsigned int src, unsigned int dst, unsigned int len)
DECL_FC_API_CALL(FC_F18A_GPU_EXEC, f18a_gpu_exec, int, (int vector, int flags, unsigned int src, unsigned int dst, unsigned int len), (vector, flags, src, dst, len))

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

// function: int f18a_gpu_fill(unsigned int dst, int value, unsigned int len)
DECL_FC_API_CALL(FC_F18A_GPU_FILL, f18a_gpu_fill, int, (unsigned int dst, int value, unsigned int len), (dst, value, len))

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

// function: int f18a_gpu_info(struct F18aGpuInfo* info)
DECL_FC_API_CALL(FC_F18A_GPU_INFO, f18a_gpu_info, int, (struct F18aGpuInfo* info), (info))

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

// function: int f18a_gpu_call(struct GpuCall* call)
DECL_FC_API_CALL(FC_F18A_GPU_CALL, f18a_gpu_call, int, (struct GpuCall* call), (call))

/**
 * Deprecated no-op, kept so existing binaries and the API table stay valid.
 * `KEY_PROCD` (12) always moves focus to the next widget and `KEY_REDO` (6)
 * always moves to the previous widget; there is no toggle to disable focus
 * movement.
 *
 * **Parameters:** `enable` ignored. **Returns:** nothing.
 */

// function: void tui_set_tab_focus(int enable)
DECL_FC_API_CALL(FC_TUI_SET_TAB_FOCUS, tui_set_tab_focus, void, (int enable), (enable))

#endif

#ifndef _terminal_h
#define _terminal_h 1

#include "banking.h"
#include "strutil.h"

unsigned int term_kscan(unsigned int mode); // from term_kscan
void gplvdp(int vect, int adr, int cnt); // from vdp_gplvdp
void vdp_setchar(int pAddr, int ch); // write a char to screen address
unsigned int vdp_cursor_addr(); // returns VDP address of cursor
void raw_cputc(int k); // set character without advancing or term code 

typedef void (*identify_callback)(int flag);

void initTerminal();
void term_set_identify_hook(identify_callback cb);
identify_callback get_identify_hook();
void term_putc(int c);
void term_puts(const char* str);
void term_gotoxy(int x, int y);
void term_cls();
unsigned int term_set_text_color(unsigned int color);
unsigned int term_set_bg_color(unsigned int color);
unsigned int term_set_border_color(unsigned int x);

DECLARE_BANKED_VOID(initTerminal, BANK(8), bk_initTerminal, (), ())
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
DECLARE_BANKED_VOID(term_set_identify_hook, BANK(8), bk_set_identify_hook, (identify_callback cb), (cb))
DECLARE_BANKED(get_identify_hook, BANK(8), identify_callback, bk_get_identify_hook, (), ())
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
DECLARE_BANKED_VOID(term_putc, BANK(8), bk_tputc, (int c), (c))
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
DECLARE_BANKED_VOID(term_puts, BANK(8), bk_tputs_ram, (const char* str), (str))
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
DECLARE_BANKED_VOID(term_cls, BANK(8), bk_term_cls, (), ())
DECLARE_BANKED_VOID(gplvdp, BANK(8), bk_gplvdp, (int vect, int adr, int cnt), (vect, adr, cnt))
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
DECLARE_BANKED_VOID(term_gotoxy, BANK(8), bk_cursorGoto, (int x, int y), (x, y))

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
DECLARE_BANKED(term_set_text_color, BANK(8), unsigned int, bk_term_set_text_color, (unsigned int color), (color))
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
DECLARE_BANKED(term_set_bg_color, BANK(8), unsigned int, bk_term_set_bg_color, (unsigned int color), (color))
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
DECLARE_BANKED(term_set_border_color, BANK(8), unsigned int, bk_term_set_border_color, (unsigned int x), (x))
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
DECLARE_BANKED(term_kscan, BANK(8), unsigned int, bk_kscan, (unsigned int mode), (mode))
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
DECLARE_BANKED_VOID(vdp_setchar, BANK(8), bk_vdp_setchar, (int pAddr, int ch), (pAddr, ch))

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
DECLARE_BANKED(vdp_cursor_addr, BANK(8), unsigned int, bk_conio_getvram, (), ())
DECLARE_BANKED_VOID(raw_cputc, BANK(8), bk_raw_cputc, (int ch), (ch))

int vdp_screenmode(int mode);
DECLARE_BANKED(vdp_screenmode, BANK(17), int, bk_vdp_screenmode, (int mode), (mode))

#define tputs_rom(x) bk_tputs_ram(str2ram(x))

#endif

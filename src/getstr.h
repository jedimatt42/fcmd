#ifndef _GETSTR_H
#define _GETSTR_H 1

#include "banking.h"

extern int history_on;

// limit is the maximum content length and must be positive. var must hold at
// least limit + 1 bytes; initial text beyond limit is truncated.
void term_gets(char* var, int limit, int backspace);

unsigned int cgetc(unsigned int cursor);
#define CUR_OVERWRITE 0x5F
#define CUR_INSERT 0xDB

void history_mode(int enable);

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
DECLARE_BANKED_VOID(term_gets, BANK(8), bk_getstr, (char* var, int limit, int backspace), (var, limit, backspace))
DECLARE_BANKED(cgetc, BANK(8), unsigned int, bk_cgetc, (unsigned int cursor), (cursor))

#endif

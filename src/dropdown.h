#ifndef _DROPDOWN_H
#define _DROPDOWN_H 1

#include "banking.h"

void term_drop_down(int linecount);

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
DECLARE_BANKED_VOID(term_drop_down, BANK(13), bk_dropDown, (int linecount), (linecount))

#endif

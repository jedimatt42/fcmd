#ifndef _tipi_mouse
#define _tipi_mouse 1

#include "banking.h"

struct MouseData {
  char mx;
  char my;
  char buttons;
  int pointerx;
  int pointery;
};

#define MB_LEFT 0x01
#define MB_RIGHT 0x02
#define MB_MID 0x04

#define MP_NORMAL       0
#define MP_SCROLL_DOWN  2
#define MP_SCROLL_UP    3
#define MP_PAGE_DOWN    4
#define MP_PAGE_UP      5
#define MP_BUSY         6

void mouse_read(struct MouseData* mouseData);
void mouse_move(struct MouseData* mouseData);
void mouse_show(struct MouseData* mouseData);
void mouse_hide();
void mouse_set_pointer(int p);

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
DECLARE_BANKED_VOID(mouse_read, BANK(7), bk_tipi_mouse, (struct MouseData* mouseData), (mouseData))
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
DECLARE_BANKED_VOID(mouse_move, BANK(7), bk_updatePointer, (struct MouseData* mouseData), (mouseData))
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
DECLARE_BANKED_VOID(mouse_show, BANK(7), bk_enablePointer, (struct MouseData* mouseData), (mouseData))
/**
 * Removes the pointer sprites from the display. No-op on non-F18A/PICO9918 and
 * outside the supported text modes. **Parameters / returns:** none.
 */
DECLARE_BANKED_VOID(mouse_hide, BANK(7), bk_disablePointer, (), ())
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
DECLARE_BANKED_VOID(mouse_set_pointer, BANK(7), bk_setPointer, (int p), (p))

#endif


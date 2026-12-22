Support for the TIPI-attached USB mouse. Position arrives as **relative pixel
deltas**; Force Command (and your program) maintain the **absolute pointer
position**, and on F18A/PICO9918 hardware in a supported text mode FC renders
the pointer as two hardware sprites.

Reading works wherever TIPI is present. Rendering is available **only** on an
F18A/PICO9918 in a 40- or 80-column text mode -- elsewhere
`mouse_show`/`hide`/`move`/`set_pointer` are no-ops while `mouse_read` still
delivers data.

## Predefined Constants

Button mask bits (`buttons` field):

| Constant | Value |
| -------- | ----- |
| `MB_LEFT` | 0x01 |
| `MB_RIGHT` | 0x02 |
| `MB_MID` | 0x04 |

Pointer shapes for `mouse_set_pointer`:

| Name | Value | Shape |
| ---- | ----- | ----- |
| `MP_NORMAL` | 0 | arrow (any unrecognized value also selects it) |
| `MP_SCROLL_DOWN` | 2 | scroll down chevron |
| `MP_SCROLL_UP` | 3 | scroll up chevron |
| `MP_PAGE_DOWN` | 4 | page down double chevron |
| `MP_PAGE_UP` | 5 | page up double chevron |
| `MP_BUSY` | 6 | arrow + hourglass (busy) |

## Structure

```c
struct MouseData {
  char mx;        // signed X movement delta in pixels since the last read
  char my;        // signed Y movement delta (positive = down)
  char buttons;   // MB_* bitmask of currently held buttons
  int  pointerx;  // absolute X maintained by FC/user (sprite space)
  int  pointery;  // absolute Y
};
```

`mx`/`my`/`buttons` come from the wire; `pointerx`/`pointery` are pure
bookkeeping -- `mouse_read` leaves them alone, `mouse_move` updates them.

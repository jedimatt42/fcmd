The TUI API is a small windowed widget toolkit that draws into the standard
Force Command text screen. It provides overlapping bordered windows,
interactive widgets (buttons, lists, text fields, checkboxes, progress bars,
labels), modal dialogs, pop-up menus, and a keyboard event queue.

Everything is drawn with the console's character grid; coordinates throughout
are **screen character cells, 0-based**. Widget positions are relative to their
parent window's client area (the interior inside the border).

## Model Overview

**Memory pool.** The TUI is a bump allocator over one caller-provided buffer.
Call `tui_init(pool, size)` before anything else; the pool must be large enough
for the state block plus every window (~64 bytes), widget (20-96 bytes by
type), and list item (~44 bytes) you will create. There is no garbage
collection: destroying widgets and closing windows unlinks them but never
reclaims bytes; `tui_done()` resets the whole system. The demo default of 4096
bytes is a starting point. The pool address is a generic `void*`, so you can
pass a `char` buffer; it must be 2-byte aligned because
the TUI overlays structs containing 16-bit fields. Widgets and windows are
referenced through `struct tui_widget*` and `struct tui_window*`.

**Windows.** `tui_win_open` pushes a new window on top of the window stack.
Each window owns a title (up to 40 chars), colors, and border flags. Closing a
window repaints the windows beneath (only up to 10 stacked windows repaint
correctly).

**Widgets.** Widgets attach to a window at creation time. A focused widget
receives key events first. `KEY_PROCD` (12) moves focus to the next
visible+enabled focusable widget and `KEY_REDO` (6) moves to the previous one.
Focus moves within the focused window in creation order and wraps at the ends.
Labels and progress bars are skipped.

**Events.** The program pumps `tui_get_event` in its own loop. It is
non-blocking; a held key does not auto-repeat (only fresh presses are
reported). Widget activation (Space on a focused button, checkbox, or list
item) is converted into a `TUI_EV_WIDGET_ACTIVATED` event inside
`tui_get_event`. Enter is not a widget key; it is delivered as `TUI_EV_KEY` so
applications and dialogs can use it. With mouse input enabled
(`tui_mouse_enable`), the queue also reports mouse movement and clicks;
clicking an interactive widget produces `TUI_EV_WIDGET_ACTIVATED` directly.

**Colors.** Foreground/background arguments are TI 4-bit colors 0..15 (see the
`COLOR_*` constants in the [Graphics API](constants.md)).
Unlike the graphics API, TUI color setters do **not** accept -1 for
"unchanged" -- always pass a valid color.

**Key codes.** Keys come from the console keyboard scan in BASIC mode:
printable ASCII 32..126 plus `KEY_*` constants from `kscan.h`. The TUI uses:

| Key | Code | TUI action |
| --- | ---: | --- |
| `KEY_PROCD` | 12 | Focus next widget |
| `KEY_REDO` | 6 | Focus previous widget |
| `KEY_SPACE` | 32 | Activate focused button; toggle checkbox; activate selected list item; insert a space in a text field |
| `KEY_UP` / `KEY_DOWN` | 11 / 10 | List selection up / down (letter aliases `e`/`E` and `x`/`X` in lists) |
| `KEY_CTRL_E` / `KEY_CTRL_X` | 133 / 152 | List page up / down |
| `KEY_CTRL_S` / `KEY_CTRL_D` | 147 / 132 | First list item / start of text field; last list item / end of text field |
| `KEY_LEFT` / `KEY_RIGHT` | 8 / 9 | Text cursor left (backspace when ForceCommand's `BACKSPACE` setting is true) / right |
| `KEY_DELETE` | 3 | Delete character at cursor |
| `KEY_ERASE` | 7 | Clear the text field |
| `KEY_ENTER` | 13 | Apply dialog (OK / Yes); otherwise delivered as `TUI_EV_KEY` |
| `KEY_BACK` (`KEY_ESC`) | 15 | Cancel dialog (No / cancel); otherwise delivered as `TUI_EV_KEY` |
| `KEY_BREAK` | 2 | Not handled by the TUI; delivered as `TUI_EV_KEY` |
| `KEY_AID` | 1 | Not handled by the TUI; delivered as `TUI_EV_KEY` |

There is no END key on the TI-99/4A keyboard; `KEY_CTRL_S` and `KEY_CTRL_D`
serve as BEGIN and END.

#ifndef _TUI_H
#define _TUI_H 1

#define TUI_EVENT_KEY_NONE 255

enum tui_widget_type {
    TUI_WIDGET_BUTTON,
    TUI_WIDGET_LABEL,
    TUI_WIDGET_LIST,
    TUI_WIDGET_TEXTFIELD,
    TUI_WIDGET_CHECKBOX,
    TUI_WIDGET_PROGRESSBAR,
};

enum tui_event_type {
    TUI_EV_NONE = 0,
    TUI_EV_KEY,
    TUI_EV_MOUSE_CLICK,
    TUI_EV_MOUSE_MOVE,
    TUI_EV_WIDGET_ACTIVATED,
};

struct tui_event {
    enum tui_event_type type;
    struct tui_widget* widget;
    int key;
    int mx;
    int my;
    int buttons;
};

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

#define TUI_BF_TOP    0x01
#define TUI_BF_BOTTOM 0x02
#define TUI_BF_SIDES  0x04
#define TUI_BF_ALL    0x07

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

typedef struct tui_window tui_win_t;
typedef struct tui_widget tui_widget_t;

#ifdef MYBANK

#include "banking.h"

int tui_init(void* pool, int size);
void tui_done(void);
int tui_screen_width(void);
int tui_screen_height(void);
int tui_has_color(void);
void tui_gotoxy(int x, int y);
void tui_putc(int c);
void tui_puts(const char* s);
void tui_set_color(int fg, int bg);
void tui_vdpchar(int pAddr, int ch);
void tui_hline(int x, int y, int w);
void tui_vline(int x, int y, int h);
void tui_box(int x, int y, int w, int h);
void tui_box_title(int x, int y, int w, int h, const char* title);
void tui_fill(int x, int y, int w, int h, int ch);
tui_win_t* tui_win_open(int x, int y, int w, int h);
void tui_win_close(tui_win_t* win);
void tui_win_set_title(tui_win_t* win, const char* title);
void tui_win_move(tui_win_t* win, int x, int y);
void tui_win_resize(tui_win_t* win, int w, int h);
void tui_win_set_border(tui_win_t* win, int flags);
void tui_win_set_colors(tui_win_t* win, int fg, int bg);
void tui_win_gotoxy(tui_win_t* win, int x, int y);
void tui_win_putc(tui_win_t* win, int c);
void tui_win_puts(tui_win_t* win, const char* s);
void tui_win_printf(tui_win_t* win, const char* fmt, int count, const int* args);
void tui_win_scroll(tui_win_t* win, int lines);
void tui_widget_destroy(tui_widget_t* w);
void tui_widget_show(tui_widget_t* w);
void tui_widget_hide(tui_widget_t* w);
void tui_widget_focus(tui_widget_t* w);
void tui_widget_enable(tui_widget_t* w);
void tui_widget_disable(tui_widget_t* w);
void tui_set_focus(tui_widget_t* w);
void tui_set_tab_focus(int enable);
tui_widget_t* tui_get_focus(void);
int tui_mouse_enable(void);
void tui_mouse_disable(void);
int tui_get_event(struct tui_event* ev);
int tui_dispatch_event(struct tui_event* ev);
tui_widget_t* tui_button_create(tui_win_t* win, int x, int y, int w, const char* label);
void tui_button_set_label(tui_widget_t* btn, const char* label);
tui_widget_t* tui_label_create(tui_win_t* win, int x, int y, const char* text);
void tui_label_set_text(tui_widget_t* lbl, const char* text);
tui_widget_t* tui_list_create(tui_win_t* win, int x, int y, int w, int h);
int tui_list_add(tui_widget_t* list, const char* item);
int tui_list_insert(tui_widget_t* list, int idx, const char* item);
void tui_list_remove(tui_widget_t* list, int idx);
void tui_list_clear(tui_widget_t* list);
int tui_list_count(tui_widget_t* list);
int tui_list_get_selected(tui_widget_t* list);
void tui_list_set_selected(tui_widget_t* list, int idx);
tui_widget_t* tui_textfield_create(tui_win_t* win, int x, int y, int w);
void tui_textfield_set(tui_widget_t* tf, const char* text);
const char* tui_textfield_get(tui_widget_t* tf);
void tui_textfield_set_cursor(tui_widget_t* tf, int pos);
tui_widget_t* tui_checkbox_create(tui_win_t* win, int x, int y, const char* label);
void tui_checkbox_set(tui_widget_t* cb, int state);
int tui_checkbox_get(tui_widget_t* cb);
tui_widget_t* tui_progressbar_create(tui_win_t* win, int x, int y, int w);
void tui_progressbar_set(tui_widget_t* pb, int value);
int tui_message_box(const char* title, const char* msg);
int tui_confirm_box(const char* title, const char* msg);
int tui_input_box(const char* title, const char* prompt, char* buf, int len);
tui_win_t* tui_menu_create(int x, int y, const char** items, int count);
void tui_menu_destroy(tui_win_t* menu);
int tui_menu_get_selected(tui_win_t* menu);
void tui_button_render(tui_widget_t* w);
int tui_button_handle_key(tui_widget_t* w, int key);
void tui_label_render(tui_widget_t* w);
void tui_list_render(tui_widget_t* w);
int tui_list_handle_key(tui_widget_t* w, int key);
void tui_textfield_render(tui_widget_t* w);
int tui_textfield_handle_key(tui_widget_t* w, int key);
void tui_checkbox_render(tui_widget_t* w);
int tui_checkbox_handle_key(tui_widget_t* w, int key);
void tui_progressbar_render(tui_widget_t* w);
void tui_render_widget(tui_widget_t* w);
void tui_menu_render(tui_win_t* menu);
int tui_menu_handle_key(tui_win_t* menu, int key);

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
DECLARE_BANKED(tui_init, BANK(11), int, bk_tui_init, (void* pool, int size), (pool, size))
/**
 * Shuts the TUI down.
 *
 * **Parameters / returns:** none.
 *
 * **Details:** simply discards the context. After calling it, every window and
 * widget pointer is invalid and only `tui_init` may be called next. It does not
 * erase anything from the screen.
 */
DECLARE_BANKED_VOID(tui_done, BANK(11), bk_tui_done, (), ())
/**
 * **Returns:** the current screen width in cells (typically 40 or 80; 32 in
 * graphics tile modes).
 */
DECLARE_BANKED(tui_screen_width, BANK(11), int, bk_tui_screen_width, (), ())
/**
 * **Returns:** the current screen height in cells (a runtime value: 24, 26, or 30
 * depending on the active display mode).
 */
DECLARE_BANKED(tui_screen_height, BANK(11), int, bk_tui_screen_height, (), ())
/**
 * **Returns:** 1 if the current screen mode has a per-cell color attribute table
 * (F18A/PICO9918 80-column color text), 0 if colors are global (VDP register 7).
 *
 * **Details:** when 0, the attribute writes of `tui_box`/`tui_fill`/`tui_puts`
 * degrade gracefully to character-only updates; the global register-7 pair still
 * applies.
 */
DECLARE_BANKED(tui_has_color, BANK(11), int, bk_tui_has_color, (), ())
/**
 * Moves the shared text cursor to full-screen cell (`x`, `y`) (0-based) for
 * subsequent `tui_putc`/`tui_puts`.
 *
 * **Parameters:** `x`, `y` screen cells. **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_gotoxy, BANK(11), bk_tui_gotoxy, (int x, int y), (x, y))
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
DECLARE_BANKED_VOID(tui_putc, BANK(11), bk_tui_putc, (int c), (c))
/**
 * Writes a null-terminated string at the cursor, raw, with the same
 * advance/wrap/no-control-code behavior as `tui_putc`.
 */
DECLARE_BANKED_VOID(tui_puts, BANK(11), bk_tui_puts, (const char* s), (s))
/**
 * Sets the global drawing color pair used by subsequent `tui_*` output.
 *
 * **Parameters:** `fg`, `bg` TI colors 0..15. The background is
 * masked to 4 bits; the foreground is not masked, so pass clean values.
 * **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_set_color, BANK(11), bk_tui_set_color, (int fg, int bg), (fg, bg))
DECLARE_BANKED_VOID(tui_vdpchar, BANK(11), bk_tui_vdpchar, (int pAddr, int ch), (pAddr, ch))
/**
 * Draws a horizontal line of `w` cells using the OEM horizontal glyph (`>C4`) in
 * the current color.
 *
 * **Parameters:** `x`, `y` start cell; `w` length. **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_hline, BANK(11), bk_tui_hline, (int x, int y, int w), (x, y, w))
/**
 * Draws a vertical line of `h` cells with the OEM vertical glyph (`>B3`).
 *
 * **Parameters:** `x`, `y` start cell; `h` height. **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_vline, BANK(11), bk_tui_vline, (int x, int y, int h), (x, y, h))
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
DECLARE_BANKED_VOID(tui_box, BANK(11), bk_tui_box, (int x, int y, int w, int h), (x, y, w, h))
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
DECLARE_BANKED_VOID(tui_box_title, BANK(11), bk_tui_box_title, (int x, int y, int w, int h, const char* title), (x, y, w, h, title))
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
DECLARE_BANKED_VOID(tui_fill, BANK(11), bk_tui_fill, (int x, int y, int w, int h, int ch), (x, y, w, h, ch))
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
DECLARE_BANKED(tui_win_open, BANK(11), tui_win_t*, bk_tui_win_open, (int x, int y, int w, int h), (x, y, w, h))
/**
 * Closes a window, removes it from the stack, blanks its rectangle, and repaints
 * all remaining windows bottom-to-top. If the closed window held the focus, focus
 * is restored to the topmost remaining window's last-focused enabled child.
 * Null-safe. **Returns:** nothing.
 *
 * **Details:** the repaint walks at most 10 stacked windows; deeper overlaps may
 * leave stale pixels.
 */
DECLARE_BANKED_VOID(tui_win_close, BANK(11), bk_tui_win_close, (tui_win_t* win), (win))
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
DECLARE_BANKED_VOID(tui_win_set_title, BANK(11), bk_tui_win_set_title, (tui_win_t* win, const char* title), (win, title))
/**
 * Moves a window to a new top-left screen cell, blanking the old area and
 * redrawing the border and children. **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_win_move, BANK(11), bk_tui_win_move, (tui_win_t* win, int x, int y), (win, x, y))
/**
 * Changes a window's total size (borders included), blanking the old rectangle,
 * redrawing the frame, and re-rendering all children. **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_win_resize, BANK(11), bk_tui_win_resize, (tui_win_t* win, int w, int h), (win, w, h))
/**
 * Sets which edges draw a border and recomputes the client area from the flags.
 *
 * **Parameters:** `flags` a combination of `TUI_BF_TOP`, `TUI_BF_BOTTOM`,
 * `TUI_BF_SIDES` (`TUI_BF_ALL` for a full box). **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_win_set_border, BANK(11), bk_tui_win_set_border, (tui_win_t* win, int flags), (win, flags))
/**
 * Sets the window's color pair. **Returns:** nothing.
 *
 * **Details:** stores the colors and repaints the border; content already drawn
 * is not recolored until it is redrawn.
 */
DECLARE_BANKED_VOID(tui_win_set_colors, BANK(11), bk_tui_win_set_colors, (tui_win_t* win, int fg, int bg), (win, fg, bg))
/**
 * Positions the shared text cursor at (`window's client origin` + `x`, `y`) --
 * i.e. client-relative coordinates for the following `tui_win_putc`/`puts`.
 * **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_win_gotoxy, BANK(11), bk_tui_win_gotoxy, (tui_win_t* win, int x, int y), (win, x, y))
/**
 * Writes one character at the window-scoped cursor position.
 *
 * **Details:** `win` is used only for the cursor bookkeeping; the actual write
 * goes through the console character path, so `\b \f \n \r \t \v` behave as in
 * `term_putc`, including the possibility of scrolling the entire screen. Prefer
 * `tui_putc`/`tui_fill` for confined drawing.
 */
DECLARE_BANKED_VOID(tui_win_putc, BANK(11), bk_tui_win_putc, (tui_win_t* win, int c), (win, c))
/**
 * Writes a string at the window-scoped cursor, with the control-code and
 * scrolling semantics of `tui_win_putc`. **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_win_puts, BANK(11), bk_tui_win_puts, (tui_win_t* win, const char* s), (win, s))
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
DECLARE_BANKED_VOID(tui_win_printf, BANK(11), bk_tui_win_printf, (tui_win_t* win, const char* fmt, int count, const int* args), (win, fmt, count, args))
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
DECLARE_BANKED_VOID(tui_win_scroll, BANK(11), bk_tui_win_scroll, (tui_win_t* win, int lines), (win, lines))
/**
 * Removes a widget from its window's child list and clears focus if it was
 * focused. **Returns:** nothing.
 *
 * **Details:** pool memory is **not** reclaimed and the widget's pixels are not
 * erased -- redraw/fill the area if it matters.
 */
DECLARE_BANKED_VOID(tui_widget_destroy, BANK(11), bk_tui_widget_destroy, (tui_widget_t* w), (w))
/**
 * Shows a hidden widget and re-renders it. **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_widget_show, BANK(11), bk_tui_widget_show, (tui_widget_t* w), (w))
/**
 * Hides a widget and **blanks its screen cells**. Focus is not transferred; the
 * hidden widget is skipped by PROCD/REDO focus movement and key handling until
 * shown again.
 * **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_widget_hide, BANK(11), bk_tui_widget_hide, (tui_widget_t* w), (w))
/**
 * Focuses the widget (no-op if it is disabled). Updates the focused widget's
 * rendering (buttons/checkboxes switch to angle brackets). **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_widget_focus, BANK(11), bk_tui_widget_focus, (tui_widget_t* w), (w))
/**
 * Re-enables a disabled widget and re-renders. **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_widget_enable, BANK(11), bk_tui_widget_enable, (tui_widget_t* w), (w))
/**
 * Clears the enabled flag: the widget stops receiving keys, is skipped by
 * PROCD/REDO focus movement, renders dimmed (buttons/checkboxes), and loses focus
 * if it had it.
 * **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_widget_disable, BANK(11), bk_tui_widget_disable, (tui_widget_t* w), (w))
/**
 * Moves keyboard focus to `w` (alias of `tui_widget_focus`).
 *
 * **Parameters:** a widget pointer (visible or not; focus silently moves when the
 * widget is enabled). **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_set_focus, BANK(11), bk_tui_set_focus, (tui_widget_t* w), (w))
/**
 * Deprecated no-op, kept so existing binaries and the API table stay valid.
 * `KEY_PROCD` (12) always moves focus to the next widget and `KEY_REDO` (6)
 * always moves to the previous widget; there is no toggle to disable focus
 * movement.
 *
 * **Parameters:** `enable` ignored. **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_set_tab_focus, BANK(3), bk_tui_set_tab_focus, (int enable), (enable))
/**
 * **Returns:** the pointer to the currently focused widget, or `0` if none.
 */
DECLARE_BANKED(tui_get_focus, BANK(11), tui_widget_t*, bk_tui_get_focus, (), ())
/**
 * Enables TIPI-mouse event generation for an application-owned event loop.
 * Dialog helpers call this automatically; call it explicitly when you pump
 * `tui_get_event` yourself.
 *
 * **Returns:** non-zero on success, or `0` when no mouse is available.
 */
DECLARE_BANKED(tui_mouse_enable, BANK(11), int, bk_tui_mouse_enable, (), ())
/**
 * Disables mouse event generation. Call it before returning control to Force
 * Command.
 */
DECLARE_BANKED_VOID(tui_mouse_disable, BANK(11), bk_tui_mouse_disable, (), ())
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
DECLARE_BANKED(tui_get_event, BANK(11), int, bk_tui_get_event, (struct tui_event* ev), (ev))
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
DECLARE_BANKED(tui_dispatch_event, BANK(11), int, bk_tui_dispatch_event, (struct tui_event* ev), (ev))
DECLARE_BANKED_VOID(tui_render_widget, BANK(11), bk_tui_render_widget, (tui_widget_t* w), (w))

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
DECLARE_BANKED(tui_button_create, BANK(12), tui_widget_t*, bk_tui_button_create, (tui_win_t* win, int x, int y, int w, const char* label), (win, x, y, w, label))
/**
 * Changes a button's label (truncated to 40 chars) and re-renders it.
 *
 * **Parameters:** `btn` must be a widget pointer returned by `tui_button_create`;
 * `label` null-terminated text.
 *
 * **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_button_set_label, BANK(12), bk_tui_button_set_label, (tui_widget_t* btn, const char* label), (btn, label))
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
DECLARE_BANKED(tui_label_create, BANK(12), tui_widget_t*, bk_tui_label_create, (tui_win_t* win, int x, int y, const char* text), (win, x, y, text))
/**
 * Updates a label's text (cap 80) and recomputes its width; re-renders.
 * **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_label_set_text, BANK(12), bk_tui_label_set_text, (tui_widget_t* lbl, const char* text), (lbl, text))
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
DECLARE_BANKED(tui_list_create, BANK(12), tui_widget_t*, bk_tui_list_create, (tui_win_t* win, int x, int y, int w, int h), (win, x, y, w, h))
/**
 * Appends an item to the end of a list widget.
 *
 * **Parameters:** `list` widget pointer; `item` text -- stored truncated to 39
 * characters.
 *
 * **Returns:** the new item's 0-based index, or `-1` on pool exhaustion or wrong
 * widget type. Re-renders the list (a scrollbar appears when `count > h`).
 */
DECLARE_BANKED(tui_list_add, BANK(12), int, bk_tui_list_add, (tui_widget_t* list, const char* item), (list, item))
/**
 * Inserts `item` so it becomes index `idx`.
 *
 * **Parameters:** `idx` in `0 .. count` (count = append). The current selection
 * at or after `idx` shifts down automatically.
 *
 * **Returns:** `idx` on success, `-1` on invalid index, wrong type, or pool
 * exhaustion.
 */
DECLARE_BANKED(tui_list_insert, BANK(12), int, bk_tui_list_insert, (tui_widget_t* list, int idx, const char* item), (list, idx, item))
/**
 * Removes the item at `idx` (no-op if out of range). Selection is cleared to
 * -1 when the selected item is removed; the scroll window adjusts.
 * **Returns:** nothing. Memory is not reclaimed.
 */
DECLARE_BANKED_VOID(tui_list_remove, BANK(12), bk_tui_list_remove, (tui_widget_t* list, int idx), (list, idx))
/**
 * Removes all items, resets the selection and scroll offset.
 * **Returns:** nothing. Item memory is **not** reclaimed.
 */
DECLARE_BANKED_VOID(tui_list_clear, BANK(12), bk_tui_list_clear, (tui_widget_t* list), (list))
/**
 * **Returns:** the number of items (0 if the pointer is not a list).
 */
DECLARE_BANKED(tui_list_count, BANK(12), int, bk_tui_list_count, (tui_widget_t* list), (list))
/**
 * **Returns:** the selected index, or `-1` when nothing is selected (or wrong
 * type).
 */
DECLARE_BANKED(tui_list_get_selected, BANK(12), int, bk_tui_list_get_selected, (tui_widget_t* list), (list))
/**
 * Selects an item programmatically and scrolls it into view; re-renders.
 *
 * **Parameters:** `idx` in `-1 .. count-1`; **-1 clears the selection**.
 * Out-of-range values are ignored. **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_list_set_selected, BANK(12), bk_tui_list_set_selected, (tui_widget_t* list, int idx), (list, idx))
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
DECLARE_BANKED(tui_textfield_create, BANK(21), tui_widget_t*, bk_tui_textfield_create, (tui_win_t* win, int x, int y, int w), (win, x, y, w))
/**
 * Replaces the field contents (truncated to 80 chars) and moves the cursor to
 * the end; re-renders. **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_textfield_set, BANK(21), bk_tui_textfield_set, (tui_widget_t* tf, const char* text), (tf, text))
/**
 * **Returns:** a pointer to the field's internal NUL-terminated buffer (empty
 * string for a wrong pointer). The pointer stays valid while the widget exists --
 * copy the text out before `tui_done()` if you need it later.
 */
DECLARE_BANKED(tui_textfield_get, BANK(21), const char*, bk_tui_textfield_get, (tui_widget_t* tf), (tf))
/**
 * Places the edit cursor. **Parameters:** `pos` clamped to `0 .. length`.
 * **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_textfield_set_cursor, BANK(21), bk_tui_textfield_set_cursor, (tui_widget_t* tf, int pos), (tf, pos))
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
DECLARE_BANKED(tui_checkbox_create, BANK(12), tui_widget_t*, bk_tui_checkbox_create, (tui_win_t* win, int x, int y, const char* label), (win, x, y, label))
/**
 * Sets the checked state and re-renders.
 *
 * **Parameters:** `state` is normalized -- 0 unchecked, any other value checked.
 *
 * **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_checkbox_set, BANK(12), bk_tui_checkbox_set, (tui_widget_t* cb, int state), (cb, state))
/**
 * **Parameters:** `cb` widget pointer.
 *
 * **Returns:** 1 if checked, 0 if unchecked (also 0 for a null/wrong-type
 * pointer).
 */
DECLARE_BANKED(tui_checkbox_get, BANK(12), int, bk_tui_checkbox_get, (tui_widget_t* cb), (cb))
/**
 * Creates a progress indicator: `[#####----]` with `>DB` fill cells.
 *
 * **Parameters:** `win`, `x`, `y` as other widgets; `w` total width including
 * brackets (minimum usable fill is 1).
 *
 * **Returns:** widget pointer or `0`. Height 1. Progress bars are display-only
 * (not focusable).
 */
DECLARE_BANKED(tui_progressbar_create, BANK(12), tui_widget_t*, bk_tui_progressbar_create, (tui_win_t* win, int x, int y, int w), (win, x, y, w))
/**
 * Sets the fill percentage and re-renders.
 *
 * **Parameters:** `value` is clamped to 0..100. **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_progressbar_set, BANK(12), bk_tui_progressbar_set, (tui_widget_t* pb, int value), (pb, value))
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
DECLARE_BANKED(tui_message_box, BANK(12), int, bk_tui_message_box, (const char* title, const char* msg), (title, msg))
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
DECLARE_BANKED(tui_confirm_box, BANK(12), int, bk_tui_confirm_box, (const char* title, const char* msg), (title, msg))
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
DECLARE_BANKED(tui_input_box, BANK(12), int, bk_tui_input_box, (const char* title, const char* prompt, char* buf, int len), (title, prompt, buf, len))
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
DECLARE_BANKED(tui_menu_create, BANK(12), tui_win_t*, bk_tui_menu_create, (int x, int y, const char** items, int count), (x, y, items, count))
/**
 * Closes a menu window (equivalent to `tui_win_close`), repainting what was
 * underneath. Null-safe. **Returns:** nothing.
 */
DECLARE_BANKED_VOID(tui_menu_destroy, BANK(12), bk_tui_menu_destroy, (tui_win_t* menu), (menu))
/**
 * **Returns:** the current selection index of the menu's list (0-based), or `-1`
 * if the menu has no selection or no list. Call it after an activation event (or
 * while the menu is open).
 */
DECLARE_BANKED(tui_menu_get_selected, BANK(12), int, bk_tui_menu_get_selected, (tui_win_t* menu), (menu))

DECLARE_BANKED_VOID(tui_button_render, BANK(12), bk_tui_button_render, (tui_widget_t* w), (w))
DECLARE_BANKED(tui_button_handle_key, BANK(12), int, bk_tui_button_handle_key, (tui_widget_t* w, int key), (w, key))
DECLARE_BANKED_VOID(tui_label_render, BANK(12), bk_tui_label_render, (tui_widget_t* w), (w))
DECLARE_BANKED_VOID(tui_list_render, BANK(12), bk_tui_list_render, (tui_widget_t* w), (w))
DECLARE_BANKED(tui_list_handle_key, BANK(12), int, bk_tui_list_handle_key, (tui_widget_t* w, int key), (w, key))
DECLARE_BANKED_VOID(tui_textfield_render, BANK(21), bk_tui_textfield_render, (tui_widget_t* w), (w))
DECLARE_BANKED(tui_textfield_handle_key, BANK(21), int, bk_tui_textfield_handle_key, (tui_widget_t* w, int key), (w, key))
DECLARE_BANKED_VOID(tui_checkbox_render, BANK(12), bk_tui_checkbox_render, (tui_widget_t* w), (w))
DECLARE_BANKED(tui_checkbox_handle_key, BANK(12), int, bk_tui_checkbox_handle_key, (tui_widget_t* w, int key), (w, key))
DECLARE_BANKED_VOID(tui_progressbar_render, BANK(12), bk_tui_progressbar_render, (tui_widget_t* w), (w))
DECLARE_BANKED_VOID(tui_menu_render, BANK(12), bk_tui_menu_render, (tui_win_t* menu), (menu))
DECLARE_BANKED(tui_menu_handle_key, BANK(12), int, bk_tui_menu_handle_key, (tui_win_t* menu, int key), (menu, key))

#endif
#endif

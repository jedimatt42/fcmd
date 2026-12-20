# Text UI (TUI) API

The TUI library is a small widget toolkit for ForceCommand executables. It
provides windows, drawing primitives, focus navigation, an event loop, modal
dialogs, menus, and six widget types:

* button
* label
* list
* text field
* checkbox
* progress bar

The TUI is designed for ForceCommand text modes: 40x24, V9938/V9958 80x24 and
80x26, and F18A/PICO9918 80x24, 80x30, 80x48, and 80x60. It is not a bitmap
graphics toolkit; use the [graphics API](APIGuide.md#api-areas) for graphics
modes.

Include `fc_api.h`; it contains the TUI declarations, structures, enums, and
border flags:

```c
#include <fc_api.h>
```

## Memory pool

The application owns the TUI memory pool. `tui_init` stores the pool and resets
the TUI state; widgets and strings are allocated with a bump allocator from the
remainder of the pool.

```c
static char pool[4096];

if (tui_init(pool, sizeof(pool)) != 0) {
    /* pool is too small for the TUI state */
}
```

The pool must remain valid for the lifetime of the TUI session. Individual
widgets are never freed. Closing or destroying a widget unlinks it and redraws
what is underneath, but its pool space is reclaimed only by calling `tui_init`
again. A 2 KB pool is enough for a window with several widgets and a list of
about 20 items; 4 KB is generous.

`tui_done()` releases the TUI context (and disables the mouse if the TUI still
owns it). It does not free the caller's pool.

## Screen information

```c
int tui_screen_width(void);    /* normally 40 or 80 */
int tui_screen_height(void);   /* 24, 26, 30, 48, or 60 */
int tui_has_color(void);       /* 1 for per-character attribute modes */
```

`tui_has_color()` returns 1 in the F18A/PICO9918 attribute text modes
(80x24/30/48/60). It returns 0 in 40x24 and standard V9938/V9958 80x24/26 text,
where colors are global.

`tui_set_color(fg, bg)` sets the color used by subsequent TUI output. It has a
visible per-character effect only on attribute modes. On other text modes the
value is stored, but the display keeps its global text colors.

## Drawing primitives

Drawing primitives use absolute screen coordinates, with `(0,0)` at the
top-left.

```c
void tui_gotoxy(int x, int y);
void tui_putc(int c);
void tui_puts(const char* s);
void tui_set_color(int fg, int bg);
void tui_hline(int x, int y, int w);
void tui_vline(int x, int y, int h);
void tui_box(int x, int y, int w, int h);
void tui_box_title(int x, int y, int w, int h, const char* title);
void tui_fill(int x, int y, int w, int h, int ch);
```

`tui_box` and `tui_box_title` draw a single-line border. `tui_box_title`
centers the title on the top border.

## Windows

```c
tui_win_t* tui_win_open(int x, int y, int w, int h);
void       tui_win_close(tui_win_t* win);
void       tui_win_set_title(tui_win_t* win, const char* title);
void       tui_win_set_border(tui_win_t* win, int flags);
void       tui_win_move(tui_win_t* win, int x, int y);
void       tui_win_resize(tui_win_t* win, int w, int h);
void       tui_win_set_colors(tui_win_t* win, int fg, int bg);
void       tui_win_gotoxy(tui_win_t* win, int x, int y);
void       tui_win_putc(tui_win_t* win, int c);
void       tui_win_puts(tui_win_t* win, const char* s);
void       tui_win_printf(tui_win_t* win, const char* fmt, int count,
                          const int* args);
void       tui_win_scroll(tui_win_t* win, int lines);
```

`tui_win_open` returns `NULL` if the pool cannot hold the window. Windows are
bordered by default. Border flags are:

| Flag | Value | Meaning |
| --- | ---: | --- |
| `TUI_BF_TOP` | `0x01` | Top border and title area |
| `TUI_BF_BOTTOM` | `0x02` | Bottom border |
| `TUI_BF_SIDES` | `0x04` | Left and right borders |
| `TUI_BF_ALL` | `0x07` | All borders (default) |

The window's content origin and size are derived from the enabled borders.
Widget coordinates are relative to that content origin, not the screen.

`tui_win_set_border` changes the flags and redraws the border. `tui_win_set_colors`
changes the colors used when the window is redrawn; it does not repaint by
itself. `tui_win_gotoxy`, `tui_win_putc`, and `tui_win_puts` operate inside the
window's content area and wrap at its right and bottom edges.

`tui_win_scroll(win, n)` scrolls up for positive `n` and down for negative `n`.
`tui_win_printf` is fixed-arity because variadic arguments cannot cross the
banked API call. Pass the number of arguments and an `int` array; `%s` arguments
are cast to `int`.

```c
int args[2];
args[0] = (int)name;   /* %s */
args[1] = count;       /* %d */
tui_win_printf(win, "%s: %d", 2, args);
```

Supported conversions are `%s`, `%d`, `%u`, and `%%`.

`tui_win_close` removes the window and redraws the windows underneath. Closing a
window discards its child widgets; their pool space is not individually freed.

## Widgets

Common widget operations:

```c
void tui_widget_destroy(tui_widget_t* w);
void tui_widget_show(tui_widget_t* w);
void tui_widget_hide(tui_widget_t* w);
void tui_widget_focus(tui_widget_t* w);
void tui_widget_enable(tui_widget_t* w);
void tui_widget_disable(tui_widget_t* w);
void tui_set_focus(tui_widget_t* w);
tui_widget_t* tui_get_focus(void);
```

Hiding a widget redraws the space it occupied. Destroying a widget unlinks it
and clears focus if it was focused. Disabling a widget also clears focus.
Hiding does not clear focus, but hidden widgets are skipped by focus navigation.

### Button

```c
tui_widget_t* tui_button_create(tui_win_t* win, int x, int y, int w,
                                const char* label);
void          tui_button_set_label(tui_widget_t* btn, const char* label);
```

A focused button appears as `< Label >`, an unfocused button as `[ Label ]`, and
a disabled button as `( Label )`. SPACE activates the focused button and
produces `TUI_EV_WIDGET_ACTIVATED`. ENTER is not a widget key; it reaches the
application (or a dialog) as `TUI_EV_KEY`.

### Label

```c
tui_widget_t* tui_label_create(tui_win_t* win, int x, int y, const char* text);
void          tui_label_set_text(tui_widget_t* lbl, const char* text);
```

Labels display static text. They do not take focus and do not handle keys.

### List

```c
tui_widget_t* tui_list_create(tui_win_t* win, int x, int y, int w, int h);
int           tui_list_add(tui_widget_t* list, const char* item);
int           tui_list_insert(tui_widget_t* list, int idx, const char* item);
void          tui_list_remove(tui_widget_t* list, int idx);
void          tui_list_clear(tui_widget_t* list);
int           tui_list_count(tui_widget_t* list);
int           tui_list_get_selected(tui_widget_t* list);
void          tui_list_set_selected(tui_widget_t* list, int idx);
```

Item text is limited to 39 characters. A scrollbar appears when the list is
longer than the visible height. UP/DOWN move the selection one item (FCTN-E and
FCTN-X, or `e`/`E` and `x`/`X`). CTRL-E and CTRL-X page up and down, and
CTRL-S and CTRL-D jump to the first and last item. SPACE activates the selected
item.

`tui_list_add` and `tui_list_insert` return the item index, or `-1` on failure.
`tui_list_get_selected` returns `-1` when nothing is selected.

### Text field

```c
tui_widget_t* tui_textfield_create(tui_win_t* win, int x, int y, int w);
void          tui_textfield_set(tui_widget_t* tf, const char* text);
const char*   tui_textfield_get(tui_widget_t* tf);
void          tui_textfield_set_cursor(tui_widget_t* tf, int pos);
```

A single-line field holding at most 80 characters. The content scrolls
horizontally to keep the cursor visible. A focused field draws the cursor as
reverse video in attribute text modes, or as a block glyph (`0xDB`) where
per-character attributes are unavailable. RIGHT moves the cursor right. LEFT
moves it left, or, when the ForceCommand `BACKSPACE` setting is true, deletes the
character before the cursor. DELETE removes the character at the cursor, ERASE
clears the field, CTRL-S and CTRL-D jump to the start and end, and printable
characters are inserted. BACK is not a text key; it reaches the application as
a cancel or close key.

### Checkbox

```c
tui_widget_t* tui_checkbox_create(tui_win_t* win, int x, int y,
                                  const char* label);
void          tui_checkbox_set(tui_widget_t* cb, int state);
int           tui_checkbox_get(tui_widget_t* cb);
```

Rendering is `<*> label` when focused, `[*] label` when not focused, and
`( ) label` when disabled (or `( * ) label` when checked). SPACE toggles the
state. `tui_checkbox_set` treats any nonzero value as checked;
`tui_checkbox_get` returns 0 or 1.

### Progress bar

```c
tui_widget_t* tui_progressbar_create(tui_win_t* win, int x, int y, int w);
void          tui_progressbar_set(tui_widget_t* pb, int value);
```

The value is clamped to 0–100 and drawn with filled and empty blocks.

## Events and focus

```c
struct tui_event {
    enum tui_event_type type;
    struct tui_widget* widget;
    int key;
    int mx;
    int my;
    int buttons;
};

int  tui_get_event(struct tui_event* ev);
int  tui_dispatch_event(struct tui_event* ev);
int  tui_mouse_enable(void);
void tui_mouse_disable(void);
```

Event types are `TUI_EV_NONE`, `TUI_EV_KEY`, `TUI_EV_MOUSE_CLICK`,
`TUI_EV_MOUSE_MOVE`, and `TUI_EV_WIDGET_ACTIVATED`.

`tui_get_event` is non-blocking. It polls the keyboard and returns 0 when no
event is available. It performs the built-in focus and widget key handling:

* PROCD moves focus to the next visible, enabled focusable widget.
* REDO moves focus to the previous one.
* A focused button, checkbox, or list activates on SPACE.
* A focused text field inserts printable characters and handles its editing
  keys.

Focus moves within the window that holds the focus, wrapping at the ends. The
order is creation order. Labels and progress bars are skipped.

When the focused widget is activated, `ev.type` becomes
`TUI_EV_WIDGET_ACTIVATED` and `ev.widget` identifies it. Other key events keep
`TUI_EV_KEY` and put the key code in `ev.key`. PROCD and REDO are reported as
`TUI_EV_KEY` after focus has moved, so an application can follow the focus.
BREAK and BACK are never handled by the library outside of dialogs; they are
reported as `TUI_EV_KEY`.

`tui_dispatch_event` is a compatibility helper; the current implementation
returns whether the event is non-empty. Programs normally switch on `ev.type`
after `tui_get_event`.

`tui_set_focus` and `tui_widget_focus` move focus directly. `tui_get_focus`
returns the current widget or 0. `tui_set_tab_focus` is deprecated and does
nothing; PROCD and REDO always move focus.

## Keyboard codes

ForceCommand's own sources take the named constants from `src/keys.h`.
Applications get the same names from the SDK's `kscan.h`.

| Key | Code | Constant | TUI action |
| --- | ---: | --- | --- |
| PROCD (FCTN-6) | 12 | `KEY_PROCD` | Focus next widget |
| REDO (FCTN-8) | 6 | `KEY_REDO` | Focus previous widget |
| UP (FCTN-E) | 11 | `KEY_UP` | List selection up |
| DOWN (FCTN-X) | 10 | `KEY_DOWN` | List selection down |
| LEFT (FCTN-S) | 8 | `KEY_LEFT` | Text cursor left, or backspace when `BACKSPACE` is true |
| RIGHT (FCTN-D) | 9 | `KEY_RIGHT` | Text cursor right |
| CTRL-E | 133 | `KEY_CTRL_E` | List page up |
| CTRL-X | 152 | `KEY_CTRL_X` | List page down |
| CTRL-S | 147 | `KEY_CTRL_S` | Begin: first list item / start of text field |
| CTRL-D | 132 | `KEY_CTRL_D` | End: last list item / end of text field |
| DELETE (FCTN-1) | 3 | `KEY_DELETE` | Delete character at the cursor |
| ERASE (FCTN-3) | 7 | `KEY_ERASE` | Clear the text field |
| SPACE | 32 | `KEY_SPACE` | Activate focused button; toggle checkbox; activate selected list item; insert a space in a text field |
| ENTER | 13 | `KEY_ENTER` | Not a widget key. Dialogs apply on ENTER; otherwise delivered as `TUI_EV_KEY` |
| BACK (FCTN-9) | 15 | `KEY_BACK` (`KEY_ESC`) | Not a widget key. Dialogs cancel on BACK; otherwise delivered as `TUI_EV_KEY` |
| BREAK (FCTN-4) | 2 | `KEY_BREAK` | Not handled. Delivered as `TUI_EV_KEY` |
| AID (FCTN-7) | 1 | `KEY_AID` | Not handled. Delivered as `TUI_EV_KEY` |

Letter aliases in list widgets: `e`/`E` move up, `x`/`X` move down.

## Mouse

The TUI uses the ForceCommand mouse API. Mouse support is optional and must be
enabled:

```c
if (tui_mouse_enable()) {
    /* mouse events are reported by tui_get_event */
}
...
tui_mouse_disable();
```

`tui_mouse_enable` activates the mouse but does not show the pointer. The
pointer stays hidden until the mouse is moved or a button is pressed for the
first time; while hidden, the TIPI is polled without touching the VDP. The
click that first brings the pointer up is consumed and not reported, so a
button press cannot activate the widget under the centre of the screen. The
pointer then appears at the centre of the screen, because TIPI reports
relative movement only.

Enable/disable calls nest, so a dialog can enable the mouse without hiding a
pointer that the application already turned on. Mouse support is available on
F18A/PICO9918 text modes and is not available in graphics modes or on other
VDPs.

When enabled, pointer movement to a new character cell produces
`TUI_EV_MOUSE_MOVE`. A left-button click does one of the following:

* Activates a button, checkbox, or list item and reports
  `TUI_EV_WIDGET_ACTIVATED`.
* Focuses a text field and places the cursor at the clicked column, reported as
  `TUI_EV_MOUSE_CLICK`.
* Reports `TUI_EV_MOUSE_CLICK` for a window border, empty area, or a
  non-activating button.

Other mouse buttons produce `TUI_EV_MOUSE_CLICK` only. Activation is
edge-triggered, so holding a button does not repeat it.

The dialog helpers enable the mouse for their own modal loops and restore the
previous state when they return. Applications that run their own event loop
must call `tui_mouse_enable` and `tui_mouse_disable` themselves.

## Dialogs

```c
int tui_message_box(const char* title, const char* msg);     /* always 0 */
int tui_confirm_box(const char* title, const char* msg);     /* 1 = Yes, 0 = No */
int tui_input_box(const char* title, const char* prompt,
                  char* buf, int len);                       /* 1 = OK, 0 = cancel */
```

Each dialog creates a centered window, runs its own modal event loop, cleans up,
and returns the result. The keys are the same in all three:

* ENTER applies the dialog: OK for a message box, Yes for a confirm box, and
  accept for an input box.
* BACK cancels the dialog without applying: No for a confirm box, and cancel
  for an input box. A message box closes on BACK too.
* SPACE activates the focused button, and PROCD and REDO move focus.
* BREAK is ignored.

`tui_input_box` copies the entered text into `buf`, limited to `len` bytes, and
returns 1 when accepted.

Dialogs still allocate from the same TUI pool, so leave enough room for the
window and its widgets.

## Menus

```c
tui_win_t* tui_menu_create(int x, int y, const char** items, int count);
void       tui_menu_destroy(tui_win_t* menu);
int        tui_menu_get_selected(tui_win_t* menu);
```

`tui_menu_create` returns `NULL` when `items` is null, `count <= 0`, or the pool
is exhausted. It creates a popup window containing a list and focuses the list.
The caller runs the event loop and reads the highlighted index with
`tui_menu_get_selected`, which returns `-1` when no item is selected. SPACE
selects the highlighted item and produces `TUI_EV_WIDGET_ACTIVATED`. The menu
has no OK or cancel of its own, so the caller decides what ENTER and BACK do.

Destroy the menu with `tui_menu_destroy` when finished.

## Example

```c
#include <fc_api.h>
#include <kscan.h>

static char pool[4096];

int main(char* args) {
    (void)args;

    if (tui_init(pool, sizeof(pool)) != 0) return 1;

    int sw = tui_screen_width();
    tui_win_t* win = tui_win_open(1, 1, sw - 2, 12);
    if (!win) {
        tui_done();
        return 1;
    }
    tui_win_set_title(win, " Example ");

    tui_widget_t* list = tui_list_create(win, 1, 1, 24, 6);
    tui_list_add(list, "Apples");
    tui_list_add(list, "Bananas");
    tui_list_add(list, "Cherries");
    tui_list_set_selected(list, 0);

    tui_widget_t* ok = tui_button_create(win, 1, 8, 8, "OK");
    tui_widget_focus(list);

    struct tui_event ev;
    int running = 1;
    while (running) {
        if (!tui_get_event(&ev)) continue;

        if (ev.type == TUI_EV_WIDGET_ACTIVATED && ev.widget == ok) {
            running = 0;
        } else if (ev.type == TUI_EV_KEY && ev.key == KEY_BACK) {
            running = 0;
        }
    }

    tui_win_close(win);
    tui_done();
    return 0;
}
```

See `example/gcc/tuidemo`, `tuiwin`, `tuiwidgets`, `tuievents`, `tuidraw`, and
`tuidialogs` for complete programs.

## Glyphs used

TUI draws these codepage-437 glyphs. If you replace the character set, keep
these code points defined:

| Hex | Glyph | Use |
| --- | --- | --- |
| `0x10` | ► | List selection cursor |
| `0xB0` | ░ | Scrollbar track |
| `0xB3` | │ | Vertical border |
| `0xC0` | └ | Bottom-left corner |
| `0xC4` | ─ | Horizontal border |
| `0xDA` | ┌ | Top-left corner |
| `0xBF` | ┐ | Top-right corner |
| `0xD9` | ┘ | Bottom-right corner |
| `0xDB` | █ | Progress fill / scrollbar thumb / text field cursor |
| `0x2D` | - | Progress empty |

Buttons and checkboxes use `[ ]`, `< >`, `( )`, and `*`.

# TUIDIALOGS - API test I37

Interactive test for the TUI dialogs and menus.

## Type

`AUTO` for menu creation/selection/destroy and dialog return codes;
`OBSERVE` for the modal dialogs.

## Flow

1. **Menu (automatic + interactive):**
   - `tui_menu_create` with null items or zero count returns 0;
   - a 3-item menu opens with the first item selected;
   - `tui_menu_get_selected(0)` returns -1;
   - UP/DOWN move the menu selection (via the focused list and
     `tui_get_event`); **Q** continues. The final selection must be 0–2;
   - `tui_menu_destroy` (and a null destroy) close it.

   On an F18A with a TIPI mouse, menu rows can also be clicked to select
   them. The same applies to the dialog buttons and the input field below:
   dialogs enable the mouse for their modal loop automatically.

2. **Message box:** ENTER or BACK closes it (or SPACE on OK). Always returns 0.
3. **Confirm box:** ENTER returns 1 (Yes); BACK returns 0 (No). PROCD/REDO move
   focus between Yes and No, and SPACE activates the focused button, so moving
   to No and pressing SPACE also returns 0.
4. **Input box:** prefilled with `hello`; edit then ENTER returns 1 and copies
   the field. BACK returns 0 without copying. BREAK is ignored. The resulting
   buffer is printed.
5. Prints the checks, `tui_done`, summary, keypress wait.

The TUI pool is reinitialized before each dialog because widget allocation has
no free.

## Expected result

The final line is `pass=N fail=N skip=N` with `fail=0`. Failed checks are listed
just before the summary.

## Build and run

```
make -C example/gcc/tuidialogs
```

Copy `TUIDIALOGS` to a ForceCommand-visible device and run `TUIDIALOGS`.

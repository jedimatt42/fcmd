# TUIEVENTS - API test I36

Interactive test for TUI events, focus, and widget visibility/lifecycle.

## Type

`AUTO` for the dispatch/argument checks and focus transitions; `OBSERVE` for the
focus ring and widget activation.

## Flow

1. TEXT40: `tui_dispatch_event(0)` and a `TUI_EV_NONE` event return 0; a
   `TUI_EV_KEY` event returns 1; `tui_get_event(0)` returns 0.
2. A window with widgets is opened (two buttons and a checkbox).
3. Focus / lifecycle checks:
   - `tui_set_focus` moves focus between two buttons (`tui_get_focus`);
   - `tui_widget_disable` clears focus; `enable` restores usability;
   - `hide`/`show` do not clear focus;
   - `tui_widget_destroy` removes a widget and clears focus if it was focused.
4. Interactive event loop:
   - **PROCD** (FCTN-6) moves focus to the next visible, enabled widget;
   - **REDO** (FCTN-8) moves focus to the previous one; both wrap around;
   - **SPACE** activates the focused button or toggles the checkbox;
   - **ENTER** and **BREAK** do nothing in the event loop;
   - **Q** ends the loop.
5. The window is closed, `tui_done`, summary, keypress wait.

## Expected result

The final line is `pass=N fail=N skip=N` with `fail=0`. Failed checks are listed
just before the summary.

## Build and run

```
make -C example/gcc/tuievents
```

Copy `TUIEVENTS` to a ForceCommand-visible device and run `TUIEVENTS`.

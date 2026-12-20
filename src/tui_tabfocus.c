#include "banks.h"
#define MYBANK BANK(3)

#include "tui_internal.h"

/* Deprecated and ignored. KEY_PROCD and KEY_REDO always move focus; this
   entry is kept so the public API table keeps its numbering. */
void tui_set_tab_focus(int enable) {
    (void)enable;
}

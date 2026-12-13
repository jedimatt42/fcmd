#include "banks.h"
#define MYBANK BANK(3)

#include "tui_internal.h"

void tui_set_tab_focus(int enable) {
    if (tui_ctx) {
        tui_ctx->tab_focus = enable ? 1 : 0;
    }
}

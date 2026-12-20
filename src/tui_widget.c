#include "banks.h"
#define MYBANK BANK(11)

#include "tui_internal.h"
#include "conio.h"

void tui_widget_destroy(tui_widget_t* w) {
    if (!w || !w->parent) return;
    tui_widget_t** prev = &w->parent->children;
    while (*prev && *prev != w) {
        prev = &(*prev)->next;
    }
    if (*prev) {
        *prev = w->next;
    }
    if (w->parent->focus == w) {
        w->parent->focus = 0;
    }
    if (tui_ctx->focus == w) {
        tui_ctx->focus = 0;
    }
}

void tui_widget_show(tui_widget_t* w) {
    if (!w) return;
    w->flags |= TUI_WF_VISIBLE;
    tui_render_widget(w);
}

void tui_widget_hide(tui_widget_t* w) {
    if (!w) return;
    w->flags &= ~TUI_WF_VISIBLE;
    if (w->parent) {
        tui_fill(w->parent->cx + w->x, w->parent->cy + w->y, w->w, w->h, ' ');
    }
}

/* A widget in a window below another window must not repaint over it. */
static int tui_widget_hidden(tui_widget_t* w) {
    tui_win_t* win;
    int x, y;
    if (!w || !w->parent) return 1;
    x = w->parent->cx + w->x;
    y = w->parent->cy + w->y;
    win = tui_ctx->windows;
    while (win && win != w->parent) {
        if (x >= win->x && x < win->x + win->w &&
            y >= win->y && y < win->y + win->h) {
            return 1;
        }
        win = win->next;
    }
    return 0;
}

void tui_widget_focus(tui_widget_t* w) {
    if (!w) return;
    if (!(w->flags & TUI_WF_ENABLED)) return;
    if (tui_ctx->focus && tui_ctx->focus != w) {
        tui_widget_t* old = tui_ctx->focus;
        old->flags &= ~TUI_WF_FOCUSED;
        if (!tui_widget_hidden(old)) {
            tui_render_widget(old);
        }
    }
    w->flags |= TUI_WF_FOCUSED;
    tui_ctx->focus = w;
    if (w->parent) {
        w->parent->focus = w;
    }
    tui_render_widget(w);
}

void tui_widget_enable(tui_widget_t* w) {
    if (!w) return;
    w->flags |= TUI_WF_ENABLED;
    tui_render_widget(w);
}

void tui_widget_disable(tui_widget_t* w) {
    if (!w) return;
    w->flags &= ~TUI_WF_ENABLED;
    w->flags &= ~TUI_WF_FOCUSED;
    if (tui_ctx->focus == w) {
        tui_ctx->focus = 0;
    }
    tui_render_widget(w);
}

void tui_set_focus(tui_widget_t* w) {
    tui_widget_focus(w);
}

tui_widget_t* tui_get_focus() {
    return tui_ctx->focus;
}

#define TUI_FOCUS_MAX 32

static int tui_focusable(tui_widget_t* w) {
    if (!(w->flags & TUI_WF_VISIBLE) || !(w->flags & TUI_WF_ENABLED)) return 0;
    return w->type == TUI_WIDGET_BUTTON || w->type == TUI_WIDGET_LIST ||
           w->type == TUI_WIDGET_TEXTFIELD || w->type == TUI_WIDGET_CHECKBOX;
}

/* The focus ring is the focusable widgets of the window that holds the focus
   (the topmost window when nothing has focus), in creation order. A window's
   child list is newest first, so it is reversed. */
static int tui_focus_ring(tui_widget_t** ring) {
    tui_win_t* win = tui_ctx->focus ? tui_ctx->focus->parent : tui_ctx->windows;
    tui_widget_t* w;
    int n = 0;
    int i;
    if (!win) return 0;
    for (w = win->children; w && n < TUI_FOCUS_MAX; w = w->next) {
        if (tui_focusable(w)) ring[n++] = w;
    }
    for (i = 0; i < n / 2; i++) {
        tui_widget_t* t = ring[i];
        ring[i] = ring[n - 1 - i];
        ring[n - 1 - i] = t;
    }
    return n;
}

static tui_widget_t* tui_focus_step(int dir) {
    tui_widget_t* ring[TUI_FOCUS_MAX];
    int n = tui_focus_ring(ring);
    int cur = -1;
    int i;
    if (n == 0) return 0;
    for (i = 0; i < n; i++) {
        if (ring[i] == tui_ctx->focus) cur = i;
    }
    if (cur < 0) {
        i = dir > 0 ? 0 : n - 1;
    } else {
        i = (cur + dir + n) % n;
    }
    tui_widget_focus(ring[i]);
    return ring[i];
}

tui_widget_t* tui_focus_next() {
    return tui_focus_step(1);
}

tui_widget_t* tui_focus_prev() {
    return tui_focus_step(-1);
}

void tui_render_widget(tui_widget_t* w) {
    if (!w || !(w->flags & TUI_WF_VISIBLE)) return;
    switch (w->type) {
        case TUI_WIDGET_BUTTON:
            bk_tui_button_render(w);
            break;
        case TUI_WIDGET_LABEL:
            bk_tui_label_render(w);
            break;
        case TUI_WIDGET_LIST:
            bk_tui_list_render(w);
            break;
        case TUI_WIDGET_TEXTFIELD:
            bk_tui_textfield_render(w);
            break;
        case TUI_WIDGET_CHECKBOX:
            bk_tui_checkbox_render(w);
            break;
        case TUI_WIDGET_PROGRESSBAR:
            bk_tui_progressbar_render(w);
            break;
    }
}

int tui_handle_widget_key(tui_widget_t* w, int key) {
    if (!w || !(w->flags & TUI_WF_VISIBLE) || !(w->flags & TUI_WF_ENABLED)) return 0;
    switch (w->type) {
        case TUI_WIDGET_BUTTON:
            return bk_tui_button_handle_key(w, key);
        case TUI_WIDGET_LABEL:
            return 0;
        case TUI_WIDGET_LIST:
            return bk_tui_list_handle_key(w, key);
        case TUI_WIDGET_TEXTFIELD:
            return bk_tui_textfield_handle_key(w, key);
        case TUI_WIDGET_CHECKBOX:
            return bk_tui_checkbox_handle_key(w, key);
        case TUI_WIDGET_PROGRESSBAR:
            return 0;
    }
    return 0;
}

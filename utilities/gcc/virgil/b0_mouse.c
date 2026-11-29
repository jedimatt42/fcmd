#include <fc_api.h>
#include <ioports.h>
#include "mouse.h"
#include "page.h"
#include "gemini.h"
#include "link.h"
#include "screen.h"
#include "keyboard.h"
#include "history.h"
#include "bookmarks.h"

struct MouseData md;

int mouse_active;

void on_menu();

void FC_SAMS(0,init_mouse()) {
  str_set((char*)&md, 0, sizeof(struct MouseData));
  mouse_show(&md); // prep for reading
  mouse_set_pointer(MP_NORMAL);
  mouse_active = 0;
}

static int mouse_line() {
  /* The PICO9918 halves sprite Y in the 48/60-row modes, so one text row is
     four sprite units there; a normal 24/30-row text row is eight. */
  int rh = (state.screen_height == 48 || state.screen_height == 60) ? 4 : 8;
  return (md.pointery / rh) + 1;
}

static int mouse_column() {
  int cw = 240 / state.screen_width;
  return ((md.pointerx - 8) / cw) + 1;
}

static int mouse_zone1() {
  return 2 + state.content_rows / 4;
}

static int mouse_zone2() {
  return 2 + (state.content_rows * 2) / 4;
}

static int mouse_zone3() {
  return 2 + (state.content_rows * 3) / 4;
}

int FC_SAMS(0,update_mouse()) {
  md.buttons = 0;
  int oldy = md.pointery;
  mouse_move(&md);
  if (oldy != md.pointery) {
    // mouse moved, so let's set the active flag
    // this can be a hint to other stages to allow
    // more time for ui.
    mouse_active = 3;
  }

  int line = mouse_line();
  if (line > 1 && mouse_column() > state.screen_width - 10) {
    if (line < mouse_zone1()) {
      mouse_set_pointer(MP_PAGE_UP);
    } else if (line < mouse_zone2()) {
      mouse_set_pointer(MP_SCROLL_UP);
    } else if (line < mouse_zone3()) {
      mouse_set_pointer(MP_SCROLL_DOWN);
    } else {
      mouse_set_pointer(MP_PAGE_DOWN);
    }
  } else {
    mouse_set_pointer(state.cmd == CMD_IDLE ? MP_NORMAL : MP_BUSY);
  }
  return md.buttons;
}

void FC_SAMS(0,handle_mouse_click()) {
  while(MB_LEFT & update_mouse()) {
    // only handle click after mouse-button-up
  }
  int line = mouse_line();
  int col = mouse_column();
  if (line == 1) {
    if (col >= state.xquit && col < (state.xquit + 6)) { // quit button
      state.cmd = CMD_QUIT;
      return;
    } else if (col >= state.xstop && col < state.xstop + 6) {
      if (state.cmd == CMD_READPAGE) {
	// stop button
	state.cmd = CMD_STOP;
      } else {
	// back button
	on_back();
      }
      return;
    } else if (col >= state.xmenu && col < state.xmenu + 5) {
      if (!state.menu_open) {
        on_menu();
        return;
      }
    }
  } else {
    if (state.menu_open) {  
      if (col >= state.xmenu && col <= state.xmenu + 11 && line <= 6) {
	screen_redraw();
	if (line == 2) {
	  on_address();
	} else {
          state.cmd = CMD_RELOAD;
	  if (line == 3) {
	    str_copy(state.newurl, "bookmarks:");
	  } else if (line == 4) {
	    state.cmd = CMD_IDLE;
	    bookmarks_add_link(state.lasturl);
	  } else if (line == 5) {
	    str_copy(state.newurl, "history:");
	  } else if (line == 6) {
	    str_copy(state.newurl, "about:");
	  }
	}
	state.menu_open = 0;
	return;
      }
    } else {
      int redraw = 0;
      if (col > state.screen_width - 10) {
	if (line < mouse_zone1()) {
	  redraw = on_page_up();
	} else if (line < mouse_zone2()) {
	  redraw = on_key_up();
	} else if (line < mouse_zone3()) {
	  redraw = on_key_down();
	} else {
	  redraw = on_page_down();
	}
	if (redraw) {
	  screen_redraw();
	}
	return;
      }
    }
  } 

  if (line >= state.screen_height) {
    return;
  }

  // page is draw one line down, so decrement for that.
  int line_id = line - 1 + state.line_offset;
  struct Line* page_line = page_get_line(line_id);
  if (page_line->type == LINE_TYPE_LINK || page_line->type == LINE_TYPE_LINK_CONT) {
    link_set_url(state.newurl, line_id);
    state.cmd = CMD_RELOAD;
  } else if (state.menu_open) {
    state.menu_open = 0;
    screen_redraw();
  }
  
  return;
}

void on_menu() {
  state.cmd = CMD_IDLE;
  screen_menu();
  state.menu_open = 1;
}



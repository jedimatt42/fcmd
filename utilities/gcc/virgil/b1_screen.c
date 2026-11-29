#include <fc_api.h>
#include <ioports.h>
#include "screen.h"
#include "page.h"
#include "gemini.h"
#include "version.h"
#include "link.h"
#include "mouse.h"
#include "debug.h"

#define CBLACK_ON_GREEN (COLOR_BLACK << 4 | COLOR_MEDGREEN)
#define BLACK_ON_GRAY (COLOR_BLACK << 4 | COLOR_GRAY)
#define GREEN_ON_BLACK (COLOR_LTGREEN << 4 | COLOR_BLACK)
#define GRAY_ON_BLACK (COLOR_GRAY << 4 | COLOR_BLACK)
#define WHITE_ON_BLACK (COLOR_WHITE << 4 | COLOR_BLACK)
#define CYAN_ON_BLACK (COLOR_CYAN << 4 | COLOR_BLACK)
#define YELLOW_ON_BLACK (COLOR_LTYELLOW << 4 | COLOR_BLACK)
#define BROWN_ON_BLACK (COLOR_DKYELLOW << 4 | COLOR_BLACK)

#define XYOFF(x, y) ((x-1) + ((y-1)*state.screen_width))

// Screen Coordinates are 1 based like ANSI

int imageAddr;
int colorAddr;

void FC_SAMS(1,init_screen()) {
  // use CLS after setting color to force border and all 
  // attributes.
  exec_cmd("COLOR 14 1");
  exec_cmd("CLS");

  state.screen_width = tui_screen_width();
  state.screen_height = tui_screen_height();
  state.content_rows = state.screen_height - 2;
  state.has_color = tui_has_color();
  state.xquit = state.screen_width - 5;
  state.xstop = state.screen_width - 12;
  state.xmenu = state.screen_width - 20;

  struct GfxInformation dinfo;
  gfx_get_info(&dinfo);
  imageAddr = dinfo.image_addr;
  colorAddr = dinfo.color_addr;
	  
  screen_status();
}

// these are forced to functions to make stepping through the debugger easier
//  not for any other technical reason

int __attribute__((noinline)) write_string(int offset, char* str, int limit) {
  VDP_SET_ADDRESS_WRITE(imageAddr + offset);
  int i = 0;
  while((str[i] != 0) && (i < limit)) {
    VDPWD = str[i++];
  }
  return i;
}

void __attribute__((noinline)) set_line_color(int offset, int color) {
  if (state.has_color) {
    vdp_memset(colorAddr + offset, color, state.screen_width);
  }
}

void __attribute__((noinline)) set_line_text(int offset, char* text) {
  vdp_memcpy(imageAddr + offset, text, state.screen_width);
}

void FC_SAMS(1,screen_title()) {
  struct SamsInformation samsInfo;
  sys_sams_info(&samsInfo);

  term_gotoxy(1, 1);
  char tmp[80];
  str_set(tmp, BS, state.screen_width);
  tmp[1] = BL;
  tmp[2] = ' ';
  if (state.screen_width >= 80) {
    str_copy(tmp + 3, VERSION);
  } else {
    str_ncopy(tmp + 3, VERSION, 8);
  }
  int i = str_len(tmp);
  tmp[i++] = ' ';
  tmp[i++] = BR;

  // The memory counters do not fit beside the buttons on a 40-column screen.
  if (state.screen_width >= 80) {
    i+=2;
    tmp[i++] = BL;
    str_copy(tmp + i, str_from_uint(samsInfo.next_page * 4));
    i += str_len(tmp + i);
    tmp[i++] = 'K';
    tmp[i++] = '/';
    str_copy(tmp + i, str_from_uint(samsInfo.total_pages * 4));
    i += str_len(tmp + i);
    tmp[i++] = 'K';
    tmp[i++] = BR;
  }

  i = state.xmenu - 1;
  tmp[i++] = BL;
  tmp[i++] = 0x19; // down arrow
  str_copy(tmp + i, "MENU");
  i += 4;
  tmp[i++] = BR;

  i = state.xstop - 1;
  tmp[i++] = BL;
  if (state.cmd == CMD_READPAGE) {
    str_copy(tmp + i, "STOP");
  } else {
    str_copy(tmp + i, "BACK");
  }
  i += 4;
  tmp[i++] = BR;

  i = state.xquit - 1;
  tmp[i++] = BL;
  str_copy(tmp + i, "QUIT");
  i += 4;
  tmp[i] = BR;

  set_line_text(0, tmp);

  set_line_color(0, CBLACK_ON_GREEN);
} 

void FC_SAMS(1,screen_status()) {
  screen_title();
  set_line_color(XYOFF(1,state.screen_height), CBLACK_ON_GREEN);
  int offset = XYOFF(1,state.screen_height);
  vdp_memset(offset, ' ', state.screen_width);
  if (state.error[0] != 0 && state.error_ticks > 0) {
    write_string(offset, state.error, state.screen_width);
    return;
  }
  if (state.cmd == CMD_READPAGE) {
    offset += write_string(offset, "Loading ", 8);
  } else {
    offset += write_string(offset, "Line: ", 6);
    int lineno = state.line_offset + 1;
    char* intstr = str_from_uint(lineno);
    offset += write_string(offset, intstr, 5);
    offset += write_string(offset, "-", 1);
    lineno += state.content_rows - 1;
    if (lineno > state.line_count) { lineno = state.line_count; }
    intstr = str_from_uint(lineno);
    offset += write_string(offset, intstr, 5);
    offset += write_string(offset, " of ", 4);
  }
  char* intstr = str_from_uint(state.line_count);
  write_string(offset, intstr, 5);
}

void FC_SAMS(1,screen_scroll_to(int lineno)) {
  if (lineno < state.line_count) {
    state.line_offset = lineno;
  }
}

void FC_SAMS(1,screen_redraw()) {
  int width = state.screen_width;
  int limit = state.line_count - state.line_offset;
  limit = limit < state.content_rows ? limit : state.content_rows;
  int i = 0;
  int vdp_line_offset = width;
  unsigned char color = GRAY_ON_BLACK;
  while(i < limit) {
    struct Line* line = page_get_line(i + state.line_offset + 1);
    if (line->type == LINE_TYPE_LINK_CONT) {
      // use same color as previous link line
      int len = line->length;
      if (len > width) len = width;
      vdp_memcpy(imageAddr + vdp_line_offset, line->data, len);
      vdp_memset(imageAddr + vdp_line_offset + len, ' ', width - len);
      if (state.has_color) vdp_memset(colorAddr + vdp_line_offset, color, width);
    } else if (line->type == LINE_TYPE_LINK) {
      int len = 0;
      char* url = link_url_scheme(line->data, &len);
      color = GREEN_ON_BLACK;
      if (str_startswith(url, "http")) {
	if (url[4] == 's' || (url[4] == 0)) {
	  color = YELLOW_ON_BLACK;
	}
      } else if (str_startswith(url, "gopher:")) {
	color = BROWN_ON_BLACK;
      }
      char* label = link_label(line->data, &len);
      if (len > width) len = width;
      vdp_memcpy(imageAddr + vdp_line_offset, label, len);
      vdp_memset(imageAddr + vdp_line_offset + len, ' ', width - len);
      if (state.has_color) vdp_memset(colorAddr + vdp_line_offset, color, width);
    } else {
      color = GRAY_ON_BLACK;
      if (line->type == LINE_TYPE_HEADING) {
	color = CYAN_ON_BLACK;
      } else if (line->type == LINE_TYPE_LITERAL) {
	color = WHITE_ON_BLACK;
      }
      int len = line->length;
      if (len > width) len = width;
      vdp_memcpy(imageAddr + vdp_line_offset, line->data, len);
      vdp_memset(imageAddr + vdp_line_offset + len, ' ', width - len);
      if (state.has_color) vdp_memset(colorAddr + vdp_line_offset, color, width);
    }
    i++;
    vdp_line_offset += width;
  }

  // blank remaining lines.
  for(int row = limit; row < state.content_rows; row++) {
    vdp_memset(imageAddr + ((row+1) * width), ' ', width);
    if (state.has_color) {
      vdp_memset(colorAddr + ((row+1) * width), GRAY_ON_BLACK, width);
    }
  }
}

void FC_SAMS(1,screen_prompt(char* dst, char* prompt)) {
  mouse_hide();
  term_gotoxy(1, 2);
  vdp_memset(imageAddr + state.screen_width, ' ', state.screen_width * 3);
  if (state.has_color) {
    vdp_memset(colorAddr + state.screen_width, CBLACK_ON_GREEN,
               state.screen_width * 3);
  }
  write_string(state.screen_width, prompt, state.screen_width);
  term_gotoxy(1,3);
  term_set_bg_color(COLOR_MEDGREEN);
  term_set_text_color(COLOR_BLACK);
  term_gets(dst, state.screen_width - 1, 1);
  screen_redraw();
  mouse_show(&md);
}

void FC_SAMS(1,screen_menu()) {
  int width = state.screen_width;
  for(int i=1; i < 6; i++) {
    vdp_memset(imageAddr + (i*width) + state.xmenu, ' ', 11);
    if (state.has_color) {
      vdp_memset(colorAddr + (i*width) + state.xmenu, CBLACK_ON_GREEN, 11);
    }
  }
  int mAddr = imageAddr + width + state.xmenu + 1;
  vdp_memcpy(mAddr, "Address", 7);
  vdp_memcpy(mAddr + (1*width), "Bookmarks", 9);
  vdp_memcpy(mAddr + (2*width), "+Bookmark", 9);
  vdp_memcpy(mAddr + (3*width), "History", 7);
  vdp_memcpy(mAddr + (4*width), "About", 5);
}

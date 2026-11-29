#include "banks.h"
#define MYBANK BANK(7)

#include "tipi_mouse.h"
#include "tipi_msg.h"
#include <vdp.h>
#include <kscan.h>
#include "globals.h"
#include "detect_vdp.h"
#include "terminal.h"

#define SUPPORT_MOUSE (VDP_IS_F18A(vdp_type) && \
                       (nTextFlags & (TEXT_WIDTH_40 | TEXT_WIDTH_80)))

/* Sprite Y coordinate range used for the pointer bounds. */
#define MOUSE_MAX_Y ((displayHeight == 24 || displayHeight == 48) ? 190 : 238)
#define MOUSE_CENTER_Y ((displayHeight == 24 || displayHeight == 48) ? 96 : 120)

/* Text modes without a separate sprite pattern table share the font patterns.
   Use control-character patterns that are not used for blank padding, tabs, or
   visible text; character 0 is used as blank padding and 0x09 is tab. */
static int mouse_pattern_base(void) {
  return (gSpritePat == gPattern) ? 0x10 : 0x60;
}

static void mouse_set_text_tables(void) {
  if (nTextFlags & TEXT_FLAG_HAS_ATTRIBUTES) {
    return;
  }
  if (nTextFlags & TEXT_WIDTH_40) {
    gSprite = 0x1000;
  } else {
    gSprite = 0x0A00;
  }
  gSpritePat = 0x1800;
  VDP_SET_REGISTER(VDP_REG_SAL, gSprite >> 7);
  VDP_SET_REGISTER(VDP_REG_SDT, gSpritePat >> 11);
}

extern char gfx_ptr_normal_black[32];
extern char gfx_ptr_normal_white[32];
extern char gfx_ptr_busy_black[32];
extern char gfx_ptr_busy_white[32];
extern char gfx_ptr_scroll_up_black[32];
extern char gfx_ptr_scroll_up_white[32];
extern char gfx_ptr_scroll_down_black[32];
extern char gfx_ptr_scroll_down_white[32];
extern char gfx_ptr_page_up_black[32];
extern char gfx_ptr_page_up_white[32];
extern char gfx_ptr_page_down_black[32];
extern char gfx_ptr_page_down_white[32];

void mouse_read(struct MouseData* mouseData) {
  char mousecode = 0x20;
  unsigned int readcount = 0;
  if (tipi_on()) {
    tipi_sendmsg(1, &mousecode);
    // contract with TIPI is that this will always read 3 bytes.
    tipi_recvmsg(&readcount, (char*)mouseData);
    tipi_off();
    // TIPI forwards the raw /dev/input/mice PS/2 packet. Its first byte holds
    // the buttons plus an always-set bit and the dx/dy sign and overflow bits.
    // Only the defined button bits belong in the public buttons field.
    mouseData->buttons = mouseData->buttons & (MB_LEFT | MB_RIGHT | MB_MID);
  }
}

void mouse_set_pointer(int p) {
  if (!SUPPORT_MOUSE) return;
  const char* black;
  const char* white;
  switch (p) {
    case MP_BUSY:
      black = gfx_ptr_busy_black;
      white = gfx_ptr_busy_white;
      break;
    case MP_SCROLL_UP:
      black = gfx_ptr_scroll_up_black;
      white = gfx_ptr_scroll_up_white;
      break;
    case MP_SCROLL_DOWN:
      black = gfx_ptr_scroll_down_black;
      white = gfx_ptr_scroll_down_white;
      break;
    case MP_PAGE_UP:
      black = gfx_ptr_page_up_black;
      white = gfx_ptr_page_up_white;
      break;
    case MP_PAGE_DOWN:
      black = gfx_ptr_page_down_black;
      white = gfx_ptr_page_down_white;
      break;
    default:
      black = gfx_ptr_normal_black;
      white = gfx_ptr_normal_white;
      break;
  }
  int base = mouse_pattern_base();
  vdpmemcpy(gSpritePat + (8*base), black, 32);
  vdpmemcpy(gSpritePat + 32 + (8*base), white, 32);
}

void mouse_show(struct MouseData* mouseData) {
  if (SUPPORT_MOUSE) {
    mouse_set_text_tables();
    mouseData->pointerx = 256/2;
    mouseData->pointery = MOUSE_CENTER_Y;

    mouse_set_pointer(MP_NORMAL);

    int base = mouse_pattern_base();
    sprite(0, base, COLOR_BLACK, mouseData->pointery, mouseData->pointerx);
    sprite(1, base + 4, COLOR_WHITE, mouseData->pointery, mouseData->pointerx);
    VDP_SET_REGISTER(0x33, 2);
  }
}

void mouse_hide() {
  if (SUPPORT_MOUSE) {
    VDP_SET_REGISTER(0x33, 0);
  }
}

void mouse_move(struct MouseData* mouseData) {
  if (SUPPORT_MOUSE) {
    mouse_read(mouseData);
    mouseData->pointerx += mouseData->mx;
    mouseData->pointery += mouseData->my;
    if (mouseData->pointerx < 8) {
      mouseData->pointerx = 8;
    } else if (mouseData->pointerx > 247) {
      mouseData->pointerx = 247;
    }
    if (mouseData->pointery < 0) {
      mouseData->pointery = 0;
    } else if (mouseData->pointery > MOUSE_MAX_Y) {
      mouseData->pointery = MOUSE_MAX_Y;
    }
    sprite_loc(0, mouseData->pointery, mouseData->pointerx);
    sprite_loc(1, mouseData->pointery, mouseData->pointerx);
  }
}

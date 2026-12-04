#include "banks.h"
#define MYBANK BANK(3)

#include "commands.h"
#include "globals.h"
#include "strutil.h"
#include "terminal.h"
#include "detect_vdp.h"
#include <conio.h>
#include <string.h>

int handleColor() {
  char* fore = bk_strtok(0, ' ');
  char* back = bk_strtok(0, ' ');
  int fc = bk_atoi(fore);
  int foreground = FOREGROUND;
  int oldfc = foreground;
  int background = BACKGROUND;
  if (fore && fc >= 0 && fc <= 15) {
    foreground = fc;
  } else {
    tputs_rom("must specify a foreground color 0-15\n");
  return 0;
  }
  if (back) {
    int bg = bk_atoi(back);
    if (back && bg >= 0 && bg <= 15) {
      background = bg;
    } else {
      tputs_rom("background must be between 0-15 if specified\n");
      foreground = oldfc;
  return 0;
    }
  }

  // conio_scrnCol is the canonical color state. Keep it current in every text
  // mode so a later width/height/f18a screen rebuild keeps these colors.
  bk_term_set_bg_color(background);
  bk_term_set_text_color(foreground);
  if (displayWidth == 80 && vdp_type == VDP_F18A) {
    // In attribute mode R7 is the border color; the text colors are stored per
    // character in conio_scrnCol.
    VDP_SET_REGISTER(VDP_REG_COL, background);
  }
  return 0;
}

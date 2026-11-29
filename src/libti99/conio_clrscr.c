#include <banks.h>

#define MYBANK BANK(9)

#include "conio.h"
#include <globals.h>

extern unsigned int conio_scrnCol; // conio_bgcolor.c

void clrscr() {
  // use the conio functions for text modes
  gotoxy(0, nTitleLine);
  int line = nTextEnd - nTextRow + 1;
  int limit = nTextEnd + 1;
  if (displayHeight == 26) {
    limit += displayWidth;
  } else {
    limit -= nTitleLine * line;
  }
  vdpmemset(bk_vdp_cursor_addr(), ' ', limit);
  if (nTextFlags & TEXT_FLAG_HAS_ATTRIBUTES) {
    // Clear the attributes for the same rows as the text. The title row is
    // redrawn by the bar, so leaving its attributes alone is harmless and
    // avoids running past the end of the attribute table in taller modes.
    vdpmemset(gColor + (nTitleLine * line), conio_scrnCol, limit);
  }
}

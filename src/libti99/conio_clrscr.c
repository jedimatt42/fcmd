#include <banks.h>

#define MYBANK BANK(9)

#include "conio.h"
#include <globals.h>
#include "f18a_gpu.h"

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
  {
    unsigned int addr = bk_vdp_cursor_addr();
    if (!(limit >= 24 && bk_vdp_fill_fast(addr, ' ', limit))) {
      vdpmemset(addr, ' ', limit);
    }
  }
  if (nTextFlags & TEXT_FLAG_HAS_ATTRIBUTES) {
    // Clear the attributes for the same rows as the text. The title row is
    // redrawn by the bar, so leaving its attributes alone is harmless and
    // avoids running past the end of the attribute table in taller modes.
    {
      unsigned int addr = gColor + (nTitleLine * line);
      if (!(limit >= 24 && bk_vdp_fill_fast(addr, conio_scrnCol, limit))) {
        vdpmemset(addr, conio_scrnCol, limit);
      }
    }
  }
}

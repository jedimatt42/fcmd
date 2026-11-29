#include "banks.h"
#define MYBANK BANK(7)

#include "commands.h"
#include "globals.h"
#include "strutil.h"
#include "terminal.h"
#include "detect_vdp.h"
#include "palette.h"
#include <string.h>


int handlePalette() {
  if (vdp_type != VDP_F18A) {
      tputs_rom("only supported on F18A VDP\n");
  return 0;
  }

  char* tok = bk_strtokpeek(0, ' ');
  if (!bk_strcmpi(str2ram("/r"), tok)) {
      bk_strtok(0, ' '); // consume optional token
      bk_set_palette(0, 0);
  return 0;
  }

  // otherwise, parse integers from command line from hex
  unsigned int user_pal[16];
  for(int i=0; i<16; i++) {
      user_pal[i] = 0;
  }

  int idx = 0;
  tok = bk_strtok(0, ' ');
  while(tok && idx < 16) {
      user_pal[idx++] = bk_htoi(tok);
      tok = bk_strtok(0, ' ');
  }
  if (idx < 16) {
      tputs_rom("error: 16 palette entries required\n");
  return 0;
  }
  bk_set_palette(0, (char*) user_pal);
  return 0;
}

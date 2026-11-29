#include "banks.h"
#define MYBANK BANK(4)

#include "commands.h"
#include "detect_vdp.h"
#include "globals.h"
#include "setupScreen.h"
#include "strutil.h"
#include "terminal.h"

int handleHeight() {
  char* tok = bk_strtok(0, ' ');
  int height = tok ? bk_atoi(tok) : 0;
  int width = displayWidth;
  int supported = 0;

  if (height == 24) {
    supported = 1;
  } else if (height == 26 &&
             (vdp_type == VDP_9938 || vdp_type == VDP_9958)) {
    supported = 1;
  } else if (height == 30 && vdp_type == VDP_F18A) {
    supported = 1;
  } else if ((height == 48 || height == 60) &&
             displayWidth == 80 && vdp_type == VDP_F18A && vdp_pico9918) {
    supported = 1;
    width = 80;
  }

  if (!supported) {
    tputs_rom("no supported height specified\n");
    return 0;
  }

  bk_setupScreenEx(width, height);
  return 0;
}

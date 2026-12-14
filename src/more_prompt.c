#include "banks.h"
#define MYBANK BANK(1)

#include "more_prompt.h"
#include "globals.h"
#include "terminal.h"
#include "getstr.h"
#include <conio.h>
#include <vdp.h>

#define KEY_BREAK 2
#define KEY_BREAK_ALT 131

void more_clear_prompt_line() {
  bk_cursorGoto(1, (int) displayHeight);
  for (int i = 1; i < (int) displayWidth; i++) {
    bk_tputc(' ');
  }
}

/*
 * Wait at the bottom of the screen. Any key except Q continues; Q, FCTN-4, or
 * CTRL-C stops paging. Returns 1 when the user wants to stop.
 */
int more_prompt() {
  bk_cursorGoto(1, (int) displayHeight);
  tputs_rom("-- More --");

  unsigned int key = bk_cgetc(CUR_INSERT);
  if (key == KEY_BREAK || key == KEY_BREAK_ALT) {
    request_break = 1;
    more_clear_prompt_line();
    return 1;
  }
  if (key == 'q' || key == 'Q') {
    more_clear_prompt_line();
    return 1;
  }

  return 0;
}

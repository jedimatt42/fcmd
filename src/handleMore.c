#include "banks.h"
#define MYBANK BANK(2)

#include "commands.h"
#include "globals.h"
#include "strutil.h"
#include "terminal.h"
#include "dsrutil.h"
#include "parsing.h"
#include "variables.h"
#include "getstr.h"
#include "redirect.h"
#include <conio.h>
#include <vdp.h>
#include "more_prompt.h"

int handleMore() {
  struct DeviceServiceRoutine* dsr;
  char namebuf[256];
  int view = 0;

  char* peek = bk_strtokpeek(0, ' ');
  if (peek && bk_strcmpi(str2ram("/v"), peek) == 0) {
    view = 1;
    bk_strtok(0, ' '); // consume the option
    peek = bk_strtokpeek(0, ' ');
  }
  if (peek == 0) {
    /* No explicit path: consume the previous pipeline stage, if any. */
    char pipein[MAX_VAR_VAL + 1];
    if (!bk_vars_get(str2ram("PIPEIN"), pipein, sizeof(pipein)) || pipein[0] == 0) {
      tputs_rom("error, no file specified and PIPEIN is empty\n");
      return 1;
    }
    bk_parsePathParam(pipein, &dsr, namebuf, PR_REQUIRED);
  } else {
    bk_parsePathParam(0, &dsr, namebuf, PR_REQUIRED);
  }

  if (dsr == 0) {
    tputs_rom("error, no file specified\n");
    return 1;
  }

  struct PAB pab;
  int flags = DSR_TYPE_INPUT | DSR_TYPE_DISPLAY | DSR_TYPE_SEQUENTIAL | DSR_TYPE_VARIABLE;
  int err = bk_dsr_open(dsr, &pab, namebuf, flags, 0);
  if (err) {
    tputs_rom("could not open ");
    bk_tputs_ram(namebuf);
    bk_tputc('\n');
    return 1;
  }

  /*
   * While redirected, paging prompts would be captured along with the text.
   * Act like 'type' instead so the final pipeline stage or > target gets the
   * complete contents.
   */
  int paging = !redirect_state.active;
  int page_rows = (int) displayHeight - nTitleLine - 1;
  if (page_rows < 1) {
    page_rows = 1;
  }

  int rows_left = (int) displayHeight - 1 - (int) conio_y;
  if (paging && (view || rows_left < 1)) {
    bk_term_cls();
    rows_left = page_rows;
  }

  int failed = 0;
  int rec = 0;
  char linebuf[256];

  while (!request_break) {
    err = bk_dsr_read_cpu(dsr, &pab, rec++, linebuf);
    if (err) {
      if (err != DSR_ERR_PASTEOF) {
        failed = 1;
      }
      break;
    }

    int len = pab.CharCount;
    int rows = (len / (int) displayWidth) + 1;

    /* Read ahead first, so a file ending exactly at the page boundary does
       not prompt for an empty next page. */
    if (paging && rows_left < rows) {
      if (bk_more_prompt()) {
        break;
      }
      bk_term_cls();
      rows_left = page_rows;
    }

    for (int i = 0; i < len; i++) {
      bk_tputc(linebuf[i]);
    }
    if (len != 80) {
      bk_tputc('\n');
    }

    if (paging) {
      rows_left -= rows;
    }
  }

  bk_dsr_close(dsr, &pab);

  /* /v keeps the last page on screen until the user dismisses it, even when
     the file fits in one screen or ends exactly at a page boundary. */
  if (paging && view && !request_break) {
    bk_more_prompt();
    bk_more_clear_prompt_line();
  }
  return failed;
}

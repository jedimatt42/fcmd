#include "banks.h"
#define MYBANK BANK(13)

#include "globals.h"
#include "parsing.h"
#include "sams.h"
#include "dsrutil.h"
#include "strutil.h"
#include "terminal.h"
#include "getstr.h"
#include "honk.h"
#include "vdp.h"
#include "conio.h"
#include "history.h"
#include "editor.h"
#include "handleExecutable.h"


int commandLineEd(char* cmdline, int limit) {
  // command line editor using same code as full screen editor - mostly
  if (sams_next_page + 1 > sams_total_pages) {
    cmdline[0] = 0;
    return 0;
  }
  int previous = bk_read_page(0xA000);
  int pagebase = bk_alloc_pages(1);
  bk_map_page(pagebase, 0xA000);

  EDIT_BUFFER->justRendered = 0;
  EDIT_BUFFER->ed_mode = ED_LINE;
  EDIT_BUFFER->max_lines = 1;
  EDIT_BUFFER->lineCount = 1;
  EDIT_BUFFER->screen_x = conio_x;
  EDIT_BUFFER->screen_y = conio_y;
  EDIT_BUFFER->offset_x = 0;
  EDIT_BUFFER->offset_y = 0;
  EDIT_BUFFER->insert_mode = 1;
  EDIT_BUFFER->name[0] = 0;

  ed_clearBuffer();

  ed_renderLines();

  conio_x = EDIT_BUFFER->screen_x;
  conio_y = EDIT_BUFFER->screen_y;

  int quit = ed_edit_loop(0); // null devpath as save is disabled.

  if (quit == 1) {
    bk_strncpy(cmdline, EDIT_BUFFER->lines[0].data, limit);
  }

  bk_free_pages(1);
  if (previous >= 0) {
    bk_map_page(previous, 0xA000);
  }

  return 0; // cmdline is left empty on ctrl-c|break
}

int handleEd() {
  struct DeviceServiceRoutine* dsr = 0;
  char devpath[520];
  char* path = devpath + 5;
  bk_parsePathParam(0, &dsr, path, PR_REQUIRED);
  if (dsr == 0) {
    tputs_rom("no file specified\n");
  return 0;
  }

  if (sams_next_page + 6 > sams_total_pages) {
    tputs_rom("not enough SAMS pages for editor\n");
    return 0;
  }

  int samsSnapshot[6];
  bk_snapshotSAMS(samsSnapshot);

  int pagebase = bk_alloc_pages(6);
  for(int i=pagebase; i<pagebase+6; i++) {
    bk_map_page(i, 0xA000 + ((i-pagebase) * 0x1000));
  }

  // A tiny DV80 editor
  EDIT_BUFFER->justRendered = 0;
  EDIT_BUFFER->ed_mode = ED_FULL;
  EDIT_BUFFER->max_lines = MAX_LINES;
  EDIT_BUFFER->lineCount = 1;
  EDIT_BUFFER->screen_x = 0;
  EDIT_BUFFER->screen_y = 0;
  EDIT_BUFFER->offset_x = 0;
  EDIT_BUFFER->offset_y = 0;
  EDIT_BUFFER->insert_mode = 1;

  char* dsr_cruhex = bk_uint2hex(dsr->crubase);
  bk_strncpy(devpath, dsr_cruhex, 4);
  devpath[4] = '.';
  bk_strncpy(EDIT_BUFFER->name, devpath, 80);

  int err = 0;

  int existing = bk_existsFile(dsr, path);

  if (existing) {
    err = ed_loadFile(dsr, path);
  } else {
    ed_clearBuffer();
    EDIT_BUFFER->lineCount = 1;
  }

  if (!err) {
    int backup_nTitleline = nTitleLine;
    nTitleLine = 0;
    char cls[] = { 27, '[', '2', 'J', 0 };
    bk_tputs_ram(cls);
    ed_renderLines(0, 0);

    conio_x = 0;
    conio_y = 0;

    ed_edit_loop(devpath);
    nTitleLine = backup_nTitleline;

    conio_x = 0;
    conio_y = displayHeight - 1;
  }

  bk_free_pages(6);
  bk_restoreSAMS(samsSnapshot);
  return 0;
}


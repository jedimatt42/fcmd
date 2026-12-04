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
#include "dropdown.h"
#include "f18a_gpu.h"
#include "graphics.h"

// ED_FULL reserves the bottom screen row for the status line.
static int ed_viewportHeight() {
  if (EDIT_BUFFER->ed_mode == ED_FULL && displayHeight > 1) {
    return (int)displayHeight - 1;
  }
  return 1;
}

static void ed_renderViewportLine(int screenRow) {
  int y = EDIT_BUFFER->offset_y + screenRow;
  if (y < EDIT_BUFFER->lineCount) {
    vdpmemcpy(gImage + (displayWidth * screenRow),
              EDIT_BUFFER->lines[y].data + EDIT_BUFFER->offset_x,
              displayWidth);
  } else {
    vdpmemset(gImage + (displayWidth * screenRow), 0, displayWidth);
  }
}

static int ed_gpuScrollReady() {
  // Only the 80-column attribute modes are known to have the GPU base
  // installed and enough VRAM reserved for it.
  if (!(nTextFlags & TEXT_FLAG_HAS_ATTRIBUTES)) {
    return 0;
  }
  return bk_f18a_gpu_init() == GFX_OK;
}

// Move the edit viewport's text up one row (used when offset_y increments).
static void ed_scrollViewportUp() {
  int line = (int)displayWidth;
  int h = ed_viewportHeight();
  if (ed_gpuScrollReady()) {
    bk_f18a_gpu_blkcpy(gImage + line, gImage, (h - 1) * line);
    bk_f18a_gpu_blkfill(gImage + (h - 1) * line, ' ', line);
    if (nTextFlags & TEXT_FLAG_HAS_ATTRIBUTES) {
      bk_f18a_gpu_blkcpy(gColor + line, gColor, (h - 1) * line);
      bk_f18a_gpu_blkfill(gColor + (h - 1) * line, (int)conio_scrnCol, line);
    }
    return;
  }
  char buf[80];
  for (int r = 1; r < h; r++) {
    vdpmemread(gImage + (r * line), buf, line);
    vdpmemcpy(gImage + ((r - 1) * line), buf, line);
    if (nTextFlags & TEXT_FLAG_HAS_ATTRIBUTES) {
      vdpmemread(gColor + (r * line), buf, line);
      vdpmemcpy(gColor + ((r - 1) * line), buf, line);
    }
  }
  vdpmemset(gImage + ((h - 1) * line), ' ', line);
  if (nTextFlags & TEXT_FLAG_HAS_ATTRIBUTES) {
    vdpmemset(gColor + ((h - 1) * line), conio_scrnCol, line);
  }
}

// Move the edit viewport's text down one row (used when offset_y decrements).
static void ed_scrollViewportDown() {
  int line = (int)displayWidth;
  int h = ed_viewportHeight();
  if (ed_gpuScrollReady()) {
    // BLKCPY moves forward, so copy one row at a time from the bottom up.
    for (int r = h - 2; r >= 0; r--) {
      bk_f18a_gpu_blkcpy(gImage + (r * line), gImage + ((r + 1) * line), line);
      if (nTextFlags & TEXT_FLAG_HAS_ATTRIBUTES) {
        bk_f18a_gpu_blkcpy(gColor + (r * line), gColor + ((r + 1) * line), line);
      }
    }
    bk_f18a_gpu_blkfill(gImage, ' ', line);
    if (nTextFlags & TEXT_FLAG_HAS_ATTRIBUTES) {
      bk_f18a_gpu_blkfill(gColor, (int)conio_scrnCol, line);
    }
    return;
  }
  char buf[80];
  for (int r = h - 2; r >= 0; r--) {
    vdpmemread(gImage + (r * line), buf, line);
    vdpmemcpy(gImage + ((r + 1) * line), buf, line);
    if (nTextFlags & TEXT_FLAG_HAS_ATTRIBUTES) {
      vdpmemread(gColor + (r * line), buf, line);
      vdpmemcpy(gColor + ((r + 1) * line), buf, line);
    }
  }
  vdpmemset(gImage, ' ', line);
  if (nTextFlags & TEXT_FLAG_HAS_ATTRIBUTES) {
    vdpmemset(gColor, conio_scrnCol, line);
  }
}

static void ed_renderCurrentLine() {
  if (EDIT_BUFFER->ed_mode == ED_FULL) {
    ed_renderViewportLine(conio_y);
  } else {
    EDIT_BUFFER->justRendered = 0;
    ed_renderLines();
  }
}

static int ed_appendUint(char* buf, int pos, unsigned int value, int width) {
  char digits[6];
  int n = 0;
  do {
    digits[n++] = (char)('0' + (value % 10));
    value /= 10;
  } while (value != 0);
  for (int i = n; i < width; i++) {
    buf[pos++] = ' ';
  }
  while (n > 0) {
    buf[pos++] = digits[--n];
  }
  return pos;
}

static void ed_renderStatus() {
  if (EDIT_BUFFER->ed_mode != ED_FULL) {
    return;
  }
  char buf[81];
  char right[24];
  int width = (int)displayWidth;
  int lineNo = EDIT_BUFFER->offset_y + conio_y + 1;
  int colNo = EDIT_BUFFER->offset_x + (conio_x - EDIT_BUFFER->screen_x) + 1;
  if (lineNo < 1) {
    lineNo = 1;
  }
  if (colNo < 1) {
    colNo = 1;
  }

  int rp = 0;
  right[rp++] = 'L';
  right[rp++] = 'n';
  rp = ed_appendUint(right, rp, (unsigned int)lineNo, 0);
  right[rp++] = '/';
  rp = ed_appendUint(right, rp, (unsigned int)EDIT_BUFFER->lineCount, 0);
  right[rp++] = ' ';
  right[rp++] = 'C';
  rp = ed_appendUint(right, rp, (unsigned int)colNo, 2);
  right[rp++] = ' ';
  if (EDIT_BUFFER->insert_mode) {
    right[rp++] = 'I';
    right[rp++] = 'n';
    right[rp++] = 's';
  } else {
    right[rp++] = 'O';
    right[rp++] = 'v';
    right[rp++] = 'r';
  }

  int left = width - rp - 1;
  if (left < 0) {
    left = 0;
  }
  int pos = 0;
  for (int i = 0; i < 80 && EDIT_BUFFER->name[i] && pos < left; i++) {
    buf[pos++] = EDIT_BUFFER->name[i];
  }
  while (pos < width - rp) {
    buf[pos++] = ' ';
  }
  for (int i = 0; i < rp && pos < width; i++) {
    buf[pos++] = right[i];
  }
  while (pos < width) {
    buf[pos++] = ' ';
  }
  vdpmemcpy(gImage + (displayWidth * (displayHeight - 1)), buf, width);
}

static void ed_clampViewport() {
  if (EDIT_BUFFER->ed_mode != ED_FULL) {
    return;
  }
  int h = ed_viewportHeight();
  if (EDIT_BUFFER->offset_y < 0) {
    EDIT_BUFFER->offset_y = 0;
  }
  if (conio_y < 0) {
    conio_y = 0;
  } else if (conio_y >= h) {
    conio_y = h - 1;
  }
  if (EDIT_BUFFER->offset_y + conio_y >= EDIT_BUFFER->lineCount) {
    // Put the cursor on the last line and scroll just enough to show it.
    if (EDIT_BUFFER->lineCount > h) {
      EDIT_BUFFER->offset_y = EDIT_BUFFER->lineCount - h;
      conio_y = h - 1;
    } else {
      EDIT_BUFFER->offset_y = 0;
      conio_y = EDIT_BUFFER->lineCount - 1;
    }
  }
}


void ed_clearBuffer() {
  // zero out the allocated memory buffer space, including every Line's length
  // field and terminating NUL.
  bk_strset((char*)(EDIT_BUFFER->lines), 0, sizeof(struct Line) * EDIT_BUFFER->max_lines);
}

int ed_loadFile(struct DeviceServiceRoutine* dsr, char* path) {
  EDIT_BUFFER->lineCount = 0;
  ed_clearBuffer();

  struct PAB pab;
  int err = bk_dsr_open(dsr, &pab, path, DSR_TYPE_DISPLAY | DSR_TYPE_VARIABLE | DSR_TYPE_SEQUENTIAL | DSR_TYPE_INPUT, 80);
  if (err) {
    EDIT_BUFFER->lineCount = 0;
    return 1;
  }

  char scratch[81];
  while(!err) {
    struct Line* line = 0;
    char* dest = scratch;
    if (EDIT_BUFFER->lineCount < EDIT_BUFFER->max_lines) {
      line = &(EDIT_BUFFER->lines[EDIT_BUFFER->lineCount]);
      dest = line->data;
    }
    err = bk_dsr_read_cpu(dsr, &pab, 0, dest);
    if (!err) {
      if (line == 0) {
        // One more record than the buffer can hold. Detect it with a scratch
        // read so a file of exactly max_lines is still accepted.
        tputs_rom("Error, file exceeds line limit\n");
        err = -2;
      } else {
        line->length = pab.CharCount;
        EDIT_BUFFER->lineCount++;
      }
    }
  }
  bk_dsr_close(dsr, &pab);
  if (err != DSR_ERR_NONE && err != DSR_ERR_PASTEOF && err != -2) {
    // A real read error must not leave a partial buffer that the user could
    // save back over the original file.
    tputs_rom("Error reading file\n");
    return 1;
  }
  if (EDIT_BUFFER->lineCount == 0) {
    // A zero-length DV80 file loads successfully but has no records. Keep one
    // blank line so the editor always has something to render and edit.
    EDIT_BUFFER->lineCount = 1;
  }
  return err == -2;
}

void ed_renderLines() {
  if (!EDIT_BUFFER->justRendered) {
    EDIT_BUFFER->justRendered = 1;
    if (EDIT_BUFFER->ed_mode == ED_FULL) {
      int h = ed_viewportHeight();
      for (int i = 0; i < h; i++) {
        // show all the lines available.
        ed_renderViewportLine(i);
      }
    } else {
      vdpmemcpy(gImage + (displayWidth * EDIT_BUFFER->screen_y) + EDIT_BUFFER->screen_x, EDIT_BUFFER->lines[0].data + EDIT_BUFFER->offset_x, displayWidth - EDIT_BUFFER->screen_x); 
    }
  }
}

void ed_left() {
  if (conio_x - EDIT_BUFFER->screen_x) {
    conio_x--;
  } else {
    if (EDIT_BUFFER->offset_x) {
      EDIT_BUFFER->offset_x--;
      ed_renderLines();
    }
  }
}

void ed_right() {
  int lineLimit = EDIT_BUFFER->lines[(conio_y - EDIT_BUFFER->screen_y) + EDIT_BUFFER->offset_y].length;
  if (conio_x < (displayWidth-1) && (conio_x - EDIT_BUFFER->screen_x) < lineLimit) {
    conio_x++;
  } else {
    int line_x = EDIT_BUFFER->offset_x + (conio_x - EDIT_BUFFER->screen_x);
    if (line_x < 79 && line_x < lineLimit) {
      EDIT_BUFFER->offset_x++;
      ed_renderLines();
    }
  }
}

// Join two lines, keeping the cursor and viewport on a real line.
void ed_joinLines(int lineone, int linetwo) {
  if (linetwo == 0 || linetwo >= EDIT_BUFFER->lineCount ) {
    audio_honk();
    return;
  }

  struct Line* first = EDIT_BUFFER->lines + lineone;
  struct Line* second = EDIT_BUFFER->lines + linetwo;
  if (first->length + second->length <= 80) {
    // capture previous end of line.
    int prevlen = first->length;
    // copy lineno to end of lineno-1
    bk_strncpy(first->data + prevlen, second->data, second->length);
    first->length += second->length;
    // delete lineno
    conio_y = linetwo - EDIT_BUFFER->offset_y;
    EDIT_BUFFER->justRendered = 1;
    ed_eraseLine(); // may have moved up if was previous last line
    // move cursor to previous end of line
    EDIT_BUFFER->offset_x = prevlen > displayWidth ? displayWidth : 0;
    conio_x = prevlen - EDIT_BUFFER->offset_x;
    if (conio_x >= (int)displayWidth) {
      conio_x = (int)displayWidth - 1;
    }
    // Keep the joined line inside the viewport. Joining at the top of a
    // scrolled view would otherwise leave conio_y negative.
    if (lineone < EDIT_BUFFER->offset_y) {
      EDIT_BUFFER->offset_y = lineone;
    }
    ed_clampViewport();
    conio_y = lineone - EDIT_BUFFER->offset_y;
    if (conio_y < 0) {
      EDIT_BUFFER->offset_y = lineone;
      conio_y = 0;
    }
    // renderlines
    EDIT_BUFFER->justRendered = 0;
    ed_renderLines();
  } else {
    audio_honk();
  }
}

void ed_joinToNext() {
  int lineone = (conio_y - EDIT_BUFFER->screen_y) + EDIT_BUFFER->offset_y;
  ed_joinLines(lineone, lineone + 1);
}

void ed_joinToPrevious() {
  int linetwo = (conio_y - EDIT_BUFFER->screen_y) + EDIT_BUFFER->offset_y;
  ed_joinLines(linetwo - 1, linetwo);
}

void ed_overwrite(int k) {
  // place the character on screen
  bk_raw_cputc(k);

  // store in the record
  int line_idx = conio_x + EDIT_BUFFER->offset_x - EDIT_BUFFER->screen_x;
  struct Line* line = &(EDIT_BUFFER->lines[EDIT_BUFFER->offset_y + (conio_y - EDIT_BUFFER->screen_y)]);
  line->data[line_idx] = k;
  if ((conio_x - EDIT_BUFFER->screen_x) + EDIT_BUFFER->offset_x == 79) {
    audio_honk();
  } else {
    if (line->length < 80) {
      if (line_idx == line->length) {
        line->length++;
      }
    }
  }
  ed_right();
  ed_renderCurrentLine();
}

void ed_insert(int k) {
  // insert into current line
  struct Line* line = &(EDIT_BUFFER->lines[EDIT_BUFFER->offset_y + (conio_y - EDIT_BUFFER->screen_y)]);
  if (line->length < 80) {
    // place the character on screen
    bk_raw_cputc(k);

    int imin = conio_x + EDIT_BUFFER->offset_x - EDIT_BUFFER->screen_x;
    for(int i = line->length-1; i >= imin; i--) {
      line->data[i+1] = line->data[i];
    }
    line->length++;
    line->data[imin] = k;
    ed_right();
    ed_renderCurrentLine();
  } else {
    audio_honk();
  }
}

void ed_erase() {
  struct Line* line = &(EDIT_BUFFER->lines[EDIT_BUFFER->offset_y + (conio_y - EDIT_BUFFER->screen_y)]);
  // shift all the characters in the line one left
  int x = (conio_x - EDIT_BUFFER->screen_x) + EDIT_BUFFER->offset_x;
  if (x > 0) {
    x--;
    while (x < line->length) {
      line->data[x] = line->data[x + 1];
      x++;
    }
    line->length = x - 1;
    while (x < (int)sizeof(line->data)) {
      line->data[x++] = 0;
    }
    // move current location one left
    ed_left();
    // force screen update
    ed_renderCurrentLine();
  } else {
    ed_joinToPrevious();
  }
}

void ed_deleteChar() {
  struct Line* line = &(EDIT_BUFFER->lines[EDIT_BUFFER->offset_y + (conio_y - EDIT_BUFFER->screen_y)]);
  int x = (conio_x - EDIT_BUFFER->screen_x) + EDIT_BUFFER->offset_x;
  if (x == line->length) {
    audio_honk();
    return;
  }

  for(int i=x; i<line->length; i++) {
    line->data[i] = line->data[i+1];
  }
  line->length--;
  ed_renderCurrentLine();
}

void ed_jumpEOLonYchange() {
  int oldOffsetX = EDIT_BUFFER->offset_x;
  int wasRendered = EDIT_BUFFER->justRendered;
  int lineLimit = EDIT_BUFFER->lines[(conio_y - EDIT_BUFFER->screen_y) + EDIT_BUFFER->offset_y].length;
  while(EDIT_BUFFER->offset_x + (conio_x - EDIT_BUFFER->screen_x) > lineLimit) {
    EDIT_BUFFER->justRendered = 1;
    ed_left();
  }
  EDIT_BUFFER->justRendered = wasRendered;
  if (!wasRendered && EDIT_BUFFER->offset_x != oldOffsetX) {
    ed_renderLines();
  }
}

void ed_gotoEndOfLine() {
  int lineLimit = EDIT_BUFFER->lines[(conio_y - EDIT_BUFFER->screen_y) + EDIT_BUFFER->offset_y].length;
  conio_x = displayWidth - 1;
  if (displayWidth == 40 && lineLimit > 40) {
    EDIT_BUFFER->offset_x = (lineLimit - 40) + EDIT_BUFFER->screen_x;
  }
  ed_jumpEOLonYchange();
}

void ed_gotoBeginningOfLine() {
  conio_x = EDIT_BUFFER->screen_x;
  if (EDIT_BUFFER->ed_mode == ED_LINE) {
    EDIT_BUFFER->offset_x = 0;
    EDIT_BUFFER->justRendered = 0;
    ed_renderLines();
    return;
  }
  if (EDIT_BUFFER->offset_x) {
    EDIT_BUFFER->offset_x = 0;
    EDIT_BUFFER->justRendered = 0;
    ed_renderLines();
  }
}

void ed_clearLine(struct Line* line) {
  line->length = 0;
  for(int i=0; i<(int)sizeof(line->data); i++) {
    line->data[i] = 0;
  }
}

void ed_down() {
  int h = ed_viewportHeight();
  int cursorLine = conio_y + EDIT_BUFFER->offset_y;
  if (conio_y < (h - 1) && cursorLine < (EDIT_BUFFER->lineCount - 1)) {
    conio_y++;
  } else if (cursorLine < (EDIT_BUFFER->lineCount - 1)) {
    EDIT_BUFFER->offset_y++;
    if (!EDIT_BUFFER->justRendered) {
      ed_scrollViewportUp();
      ed_renderViewportLine(h - 1);
    }
  }
  ed_jumpEOLonYchange();
}

void ed_up() {
  if (conio_y) {
    conio_y--;
  } else if (EDIT_BUFFER->offset_y) {
    EDIT_BUFFER->offset_y--;
    if (!EDIT_BUFFER->justRendered) {
      ed_scrollViewportDown();
      ed_renderViewportLine(0);
    }
  }
  ed_jumpEOLonYchange();
}

void ed_historyDown() {
  if (history_on) {
    struct Line* line = EDIT_BUFFER->lines; // always line 0 when history at play
    ed_clearLine(line);
    bk_history_redo(line->data, (int)sizeof(line->data) - 1, HIST_GET_DEC);
    line->length = bk_strlen(line->data);
    ed_gotoBeginningOfLine();
  }
}

void ed_historyUp() {
  if (history_on) {
    struct Line* line = EDIT_BUFFER->lines; // always line 0 when history at play
    ed_clearLine(line);
    bk_history_redo(line->data, (int)sizeof(line->data) - 1, HIST_GET);
    line->length = bk_strlen(line->data);
    ed_gotoBeginningOfLine();
  }
}

void ed_historyPush() {
  if (history_on) {
    struct Line* line = EDIT_BUFFER->lines;
    bk_history_redo(line->data, line->length, HIST_STORE);
  }
}

// Handle a !n history reference in line-edit mode. Returns non-zero when the
// line was a reference and the editor should stay open.
int ed_historyRecall() {
  struct Line* line = EDIT_BUFFER->lines;
  if (line->data[0] != '!') {
    return 0;
  }
  int hist_ref = bk_atoi(line->data + 1);
  if (hist_ref <= 0) {
    return 0;
  }
  ed_clearLine(line);
  bk_history_indexed(line->data, (int)sizeof(line->data) - 1, hist_ref);
  line->length = bk_strlen(line->data);
  ed_gotoBeginningOfLine();
  return 1;
}

void ed_enter() {
  if (conio_y + EDIT_BUFFER->offset_y == EDIT_BUFFER->lineCount - 1) {
    if (EDIT_BUFFER->lineCount >= EDIT_BUFFER->max_lines) {
      audio_honk();
      return;
    }
    EDIT_BUFFER->lineCount++;
    ed_clearLine(&(EDIT_BUFFER->lines[EDIT_BUFFER->lineCount-1]));
  }
  ed_down();
}

void ed_eraseLine() {
  // remove current line. - requires compacting buffer
  // if no more lines, erase to end of line. keep 1 empty line.
  // else if last line in buffer, move up.

  if (EDIT_BUFFER->lineCount == 1) {
    // delete contents of line, but leave single line.
    struct Line* line = &(EDIT_BUFFER->lines[0]);
    ed_clearLine(line);
  } else {
    int szline = sizeof(struct Line);
    int startLine = conio_y + EDIT_BUFFER->offset_y;
    char* dst = (char*) &(EDIT_BUFFER->lines[startLine]);
    char* src = dst + szline;
    char* end = ((char*) &(EDIT_BUFFER->lines[EDIT_BUFFER->lineCount - 1])) + szline;
    while(src < end) {
      *dst++ = *src++;
    }
    EDIT_BUFFER->lineCount--;
    // Keep the vacated slot zeroed so a stale line can never be rendered or
    // measured if the viewport is later moved onto it.
    ed_clearLine(&(EDIT_BUFFER->lines[EDIT_BUFFER->lineCount]));
    if ((conio_y - EDIT_BUFFER->screen_y) + EDIT_BUFFER->offset_y == EDIT_BUFFER->lineCount) {
      ed_up();
    }
    ed_clampViewport();
  }
  ed_jumpEOLonYchange();
  ed_renderLines();
}

void ed_breakLine() {
  // text to the right of the cursor is moved to a new line inserted after the current line.

  // if there is no more room, audio_honk...
  if (EDIT_BUFFER->lineCount >= EDIT_BUFFER->max_lines) {
    audio_honk();
    return;
  }
  // start by inserting a line...
  int szline = sizeof(struct Line);
  struct Line* line = &(EDIT_BUFFER->lines[conio_y + EDIT_BUFFER->offset_y]);
  char* dst = ((char*) &(EDIT_BUFFER->lines[EDIT_BUFFER->lineCount])) + szline;
  char* src = dst - szline;
  char* end = ((char*) line) + szline;
  while(src > end) {
    *--dst = *--src;
  }
  EDIT_BUFFER->lineCount++;
  struct Line* newline = line + 1;
  ed_clearLine(newline);

  // now copy from cursor to end of current line to beginning of new line.
  for(int x = conio_x + EDIT_BUFFER->offset_x; x < line->length; x++) {
    newline->data[newline->length++] = line->data[x];
  }

  // then truncate the old line.
  for(int x = conio_x + EDIT_BUFFER->offset_x; x < line->length; x++) {
    line->data[x] = 0;
  }
  line->length = conio_x + EDIT_BUFFER->offset_x;

  // move down and to the left most column.
  conio_x = 0;
  EDIT_BUFFER->offset_x = 0;
  ed_down();
  ed_renderLines();
}

void ed_removeTrailingSpaces() {
  for(int i=0; i<EDIT_BUFFER->lineCount; i++) {
    // all records can be upto 80 characters... they are padded with zeros to the right.
    struct Line* line = &(EDIT_BUFFER->lines[i]);
    int c = 79;
    while(c >= 0 && (line->data[c] == ' ' || line->data[c] == 0)) {
      line->data[c] = 0;
      c--;
    }
    line->length = c + 1;
  }
}

void ed_save(char* devpath) {
  int o_x = conio_x;
  int o_y = conio_y;

  term_drop_down(4);
  conio_x = 2;
  conio_y = 1;
  tputs_rom("Write File: ");
  conio_x = 2;
  conio_y = 2;
  char filename[80];
  bk_strset(filename, 0, sizeof(filename));
  bk_strncpy(filename, devpath, displayWidth-4);
  bk_getstr(filename, displayWidth-4, backspace);

  if (filename[0]) {
    struct DeviceServiceRoutine* dsr;
    char path[520];
    bk_parsePathParam(filename, &dsr, path, PR_REQUIRED);
    if (dsr) {
      struct PAB pab;
      int err = bk_dsr_open(dsr, &pab, path, DSR_TYPE_OUTPUT | DSR_TYPE_VARIABLE | DSR_TYPE_DISPLAY | DSR_TYPE_SEQUENTIAL, 80);

      // save will remove trailing spaces.
      ed_removeTrailingSpaces();

      int lno = 0;
      while (!err && lno < EDIT_BUFFER->lineCount) {
        struct Line* line = &(EDIT_BUFFER->lines[lno]);
        err = bk_dsr_write(dsr, &pab, line->data, line->length);
        lno++;
      }
      bk_dsr_close(dsr, &pab);
      if (!err) {
        bk_strncpy(EDIT_BUFFER->name, filename, 80);
      } else {
        conio_x = 2;
        conio_y = 3;
        tputs_rom("Error writing file\n");
        bk_cgetc(0);
      }
    }
  }

  conio_x = o_x;
  conio_y = o_y;
  ed_renderLines();
}

void ed_showHelp() {
  int o_x = conio_x;
  int o_y = conio_y;

  term_drop_down(12);

  conio_x = 2;
  conio_y = 1;
  tputs_rom("^-W : Write File");
  conio_x = 2;
  conio_y++;
  tputs_rom("^-Q : Quit");
  conio_x = 2;
  conio_y++;
  tputs_rom("F-1 : Delete Char");
  conio_x = 2;
  conio_y++;
  tputs_rom("F-2 : Toggle Insert");
  conio_x = 2;
  conio_y++;
  tputs_rom("F-3 : Delete Line");
  conio_x = 2;
  conio_y++;
  tputs_rom("^-S : Jump to Beginning of Line");
  conio_x = 2;
  conio_y++;
  tputs_rom("^-D : Jump to End of Line");
  conio_x = 2;
  conio_y++;
  tputs_rom("^-J : Join Next Line");
  conio_x = 2;
  conio_y++;
  tputs_rom("F-7 : Show Help");
  conio_x = 2;
  conio_y++;
  tputs_rom("Any Key : Exit Help");
  bk_cgetc(0);

  conio_x = o_x;
  conio_y = o_y;
  ed_renderLines();
}

int ed_edit_loop(char* devpath) {
  int insert_mode = 1;
  int cursor = CUR_INSERT;
  EDIT_BUFFER->insert_mode = insert_mode;

  while(1) {
    EDIT_BUFFER->justRendered = 0;
    ed_renderStatus();
    unsigned int k = bk_cgetc(cursor);

    if (k >= KEY_SPACE && k <= KEY_TILDE) {
      if (insert_mode) {
        ed_insert(k);
      } else {
        ed_overwrite(k);
      }
    } else {
      int quit = ed_handleKeys(devpath, &insert_mode, &cursor, k);
      EDIT_BUFFER->insert_mode = insert_mode;
      if (quit != 0) {
	return quit;
      }
    }
  }
}


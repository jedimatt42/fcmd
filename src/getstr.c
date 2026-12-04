#include "banks.h"
#define MYBANK BANK(8)

#include "getstr.h"
#include <conio.h>
#include <string.h>
#include <kscan.h>
#include "strutil.h"
#include "clock.h"
#include "globals.h"
#include "honk.h"

#define KEY_SPACE 32
#define KEY_TILDE 126

// Requirements:
//  Act like TI BASIC keyboard input as much as logical
//
//  FCTN-1 DEL - Delete a character from input line
//  FCTN-2 INS - Characters are inserted until next FCTN key
//  FCTN-3 ERASE - Erases the entire line
//  FCTN-4 CLEAR - return empty string.
//  FCTN-4 REDO  - restore redo_buffer. (up arrow also)
//  FCTN-D RIGHT - move forward, inserting spaces if necessary.
//  FCTN-S LEFT  - if backspace is set, then delete a character to the left.
//                 else, move cursor to the left.
// limit is the maximum content length and must be positive. var must hold at
// least limit + 1 bytes; initial text beyond limit is truncated.
void term_gets(char* var, int limit, int backspace) {
  int insertMode = 1;
  unsigned int cursor = CUR_INSERT;
  if (limit <= 0) {
    return;
  }

  int x = conio_x;
  int y = conio_y;
  var[limit] = 0;
  cputs(var);

  unsigned char key = 0;
  int idx = bk_strlen(var);
  if (idx >= limit) {
    idx = limit - 1;
  }
  while(key != 13) {
    gotoxy(x+idx,y);
    key = cgetc(cursor);

    switch(key) {
      case 3: // F1 - delete
          bk_strcpy(var+idx, var+idx+1);
          gotoxy(x+idx,y);
          cputs(var+idx);
          cputc(' ');
        break;
      case 4: // F2 - insert
          if (insertMode) {
            insertMode = 0;
            cursor = CUR_OVERWRITE;
          } else {
            insertMode = 1;
            cursor = CUR_INSERT;
          }
        break;
      case 7: // F3 - erase line
        idx = bk_strlen(var);
        bk_strset(var, 0, limit);
        cclearxy(x, y, idx);
        gotoxy(x,y);
        idx = 0;
        break;
      case 2: // F4 - clear
        var[0] = 0;
        key = 13; // get out.
        break;
      case 8: // left arrow
        if (idx != 0) {
          idx--;
          if (backspace && insertMode) {
            bk_strcpy(var+idx, var+idx+1);
            gotoxy(x+idx,y);
            cputs(var+idx);
            if (conio_x < displayWidth - 1) {
              cputc(' ');
            }
          }
        }
        break;
      case 9: // right arrow
        if (idx < limit) {
          if (var[idx] == 0) {
            cputc(' ');
            var[idx] = ' ';
          }
          idx++;
        }
        break;
      case 13: // return
        break;
      default: // alpha numeric
        if (key >= KEY_SPACE && key <= KEY_TILDE) {
          if (insertMode) {
            int end = bk_strlen(var);
            if (end != limit) {
              for(int i=end; i>idx; i--) {
                var[i] = var[i-1];
              }
              cputs(var+idx);
            }
          }
          gotoxy(x+idx,y);
          cputc(key);
          var[idx++] = key;
        }
        break;
    }
    if (idx >= limit) {
      idx = limit - 1;
      bk_honk();
    }
  }
}

extern unsigned char last_conio_key;
#define BLINK_DELAY 230

static int delayMode = 0;

unsigned int cgetc(unsigned int cursor) {
    unsigned char k = -1;

    unsigned int blinkCounter = BLINK_DELAY;
    unsigned int vdpaddr = vdp_cursor_addr();
    unsigned char screenChar = vdpreadchar(vdpaddr);

    if (last_conio_key != 255) {
        k = last_conio_key;
        last_conio_key = 255;
        return k;
    }

    int repeating = 1;
    int repeatDelay = delayMode ? 40 : 500;
    do {
        k = term_kscan(5);

        blinkCounter--;
        if (blinkCounter == 0) {
          blinkCounter = BLINK_DELAY;
          if (vdpreadchar(vdpaddr) == cursor) {
            vdpchar(vdpaddr, screenChar);
          } else {
            vdpchar(vdpaddr, cursor);
          }
        }

        repeating = (KSCAN_STATUS & KSCAN_MASK) == 0;
        if (k != 255 && repeating) {
          repeatDelay--;
          if (repeatDelay == 0) {
            // we are now in quick repeat mode
            repeating = 0;
            delayMode = 1;
          }
        } else {
          delayMode = 0;
        }
        // force a cursor visible while in quick repeat mode
        if (repeating && delayMode) {
          vdpchar(vdpaddr, cursor);
        }

        bk_clock_hook();
    } while ((k == 255) || repeating);

    // restore display incase we put a cursor on it.
    vdpchar(vdpaddr, screenChar);

    return k;
}

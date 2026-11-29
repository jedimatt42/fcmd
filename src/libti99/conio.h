// quick and dirty implementation of functions from cc65's conio.h
// note that datatypes may be slightly different, ints are more reliable
// This code and library released into the Public Domain
// You can copy this file and use it at will ;)
// this code assumes 40 columns but much of it will probably work in 32 or 80.
// this code maintains its own cursor position and is not compatible with the
// vdp_put functions directly.

// TODO: do something to bring the nTextRow/etc in better synchronicity
// with the conio_x/conio_y variables

#ifndef CONIO_H
#define CONIO_H

#include "vdp.h"
#include <stdarg.h>

#ifdef MYBANK
#include "banking.h"
#endif

// get a VRAM address based on the screen mode we're in
extern int conio_x,conio_y;
unsigned int vdp_cursor_addr();

// term_set_bg_color - sets the character background color in attribute-based text modes
extern unsigned int conio_scrnCol;

#define FOREGROUND (conio_scrnCol >> 4)
#define BACKGROUND (conio_scrnCol & 0x0f)

unsigned int term_set_bg_color(unsigned int color);

// term_set_border_color - set the border color on the TI
unsigned int term_set_border_color(unsigned int x);

// cclear - write spaces
void cclear(unsigned int length);

// cclearxy - write spaces at a location
void cclearxy(int col, int row, int v);

// clear the screen
void clrscr();
#ifdef MYBANK
DECLARE_BANKED_VOID(clrscr, BANK(9), bk_clrscr, (), ())
DECLARE_BANKED(vdp_cursor_addr, BANK(8), unsigned int, bk_vdp_cursor_addr, (), ())
#endif

// print a char (with control characters)
void cputc(int ch);

// print a string (knows control codes)
void cputs(const char *s);

// enable/disable the cgetc cursor
#define cursor(x) conio_cursorFlag=(x)

// change the x location only
#define gotox(x) conio_x = (x)

// change the xy location
#define gotoxy(x,y) conio_x = (x); conio_y = (y)

// change the y location only
#define gotoy(y) conio_y = (y)

// check for a key - simulates a 1-key buffer
unsigned char kbhit();

// reverses the text display - not supported but you could make your own character set
// unsigned char reverse(unsigned char x);

// returns the dimensions of the screen -- this is not valid until you have called set_graphics(), set_text() or set_text80() (80 for F18/9938 only)
void screensize(unsigned char *x, unsigned char *y);

// changes the color of the text - works in TEXT mode only and changes ALL text on the screen
// unless in text80color mode, or text64 mode, which allow separate color per character.
unsigned int term_set_text_color(unsigned int color);

// return the x position
inline int wherex() { return conio_x; }

// return the y position
inline int wherey() { return conio_y; }

#endif /* CONIO_H */

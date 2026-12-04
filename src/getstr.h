#ifndef _GETSTR_H
#define _GETSTR_H 1

#include "banking.h"

extern int history_on;

// limit is the maximum content length and must be positive. var must hold at
// least limit + 1 bytes; initial text beyond limit is truncated.
void term_gets(char* var, int limit, int backspace);

unsigned int cgetc(unsigned int cursor);
#define CUR_OVERWRITE 0x5F
#define CUR_INSERT 0xDB

void history_mode(int enable);

DECLARE_BANKED_VOID(term_gets, BANK(8), bk_getstr, (char* var, int limit, int backspace), (var, limit, backspace))
DECLARE_BANKED(cgetc, BANK(8), unsigned int, bk_cgetc, (unsigned int cursor), (cursor))

#endif
#ifndef _HANDLE_EXECUTABLE_H
#define _HANDLE_EXECUTABLE_H 1

#include "banking.h"

int handleExecutable(char* ext);

char* str_token_next(char* dst, char* str, int delim);

void snapshotSAMS(int* snapshot);
void restoreSAMS(int* snapshot);


DECLARE_BANKED(handleExecutable, BANK(14), int, bk_handleExecutable, (char *ext), (ext))
DECLARE_BANKED(str_token_next, BANK(14), char*, bk_token_cursor, (char* dst, char* str, int delim), (dst, str, delim))
DECLARE_BANKED_VOID(snapshotSAMS, BANK(14), bk_snapshotSAMS, (int* snapshot), (snapshot))
DECLARE_BANKED_VOID(restoreSAMS, BANK(14), bk_restoreSAMS, (int* snapshot), (snapshot))

#endif
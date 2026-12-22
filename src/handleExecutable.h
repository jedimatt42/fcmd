#ifndef _HANDLE_EXECUTABLE_H
#define _HANDLE_EXECUTABLE_H 1

#include "banking.h"

int handleExecutable(char* ext);

char* str_token_next(char* dst, char* str, int delim);

void snapshotSAMS(int* snapshot);
void restoreSAMS(int* snapshot);


DECLARE_BANKED(handleExecutable, BANK(14), int, bk_handleExecutable, (char *ext), (ext))
/**
 * Stateless, non-destructive token extraction -- the cursor travels through the
 * caller's variables instead of a global.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `dst` | `char*` | Receives the token, NUL-terminated. No size limit -- size it yourself for the longest expected token. |
 * | `str` | `char*` | The remaining string, or the cursor returned by the previous call. Pass `0` to signal end-of-iteration (writes an empty `dst`, returns `0`). |
 * | `delim` | `int` | Delimiter byte value. |
 *
 * **Returns:** a pointer **into `str` past the delimiter** -- the cursor for the
 * next call -- or `0` when there is nothing after the delimiter.
 *
 * **Details:** unlike `str_token`, **empty tokens are preserved** (`"a;;b"`
 * yields `"a"`, `""`, `"b"`), and the input is never modified. The idiomatic
 * loop:
 *
 * ```c
 * char* cursor = path;
 * while (str_token_next(entry, cursor, ';') != 0) {
 *   if (entry[0] == 0) continue;   // skip empties if you want strtok-style
 *   ...
 * }
 * ```
 */
DECLARE_BANKED(str_token_next, BANK(14), char*, bk_token_cursor, (char* dst, char* str, int delim), (dst, str, delim))
DECLARE_BANKED_VOID(snapshotSAMS, BANK(14), bk_snapshotSAMS, (int* snapshot), (snapshot))
DECLARE_BANKED_VOID(restoreSAMS, BANK(14), bk_restoreSAMS, (int* snapshot), (snapshot))

#endif

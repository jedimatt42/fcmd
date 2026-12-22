#ifndef _STRUTIL_H
#define _STRUTIL_H 1

#include <string.h>
#include "banking.h"

int str_cmp(const char* a, const char* b);
int str_cmp_icase(const char* a, const char* b);
int str_equals(char* a, char* b);
int str_index_of(const char* str, int c);
int str_last_index_of(const char* str, int c, int start);
int str_startswith(const char* str, const char* prefix);
int str_endswith(const char* str, const char* suffix);
int str_from_basic(const char* str, char* buf);
char* str_token(char *str, int delim);
char* str_token_peek(char* str, int delim);
void str_set(char* buffer, int value, int limit);
char* str_cat(char* dst, const char* add);
char* str_ncopy(char* dest, char* src, int limit);
void strpad(char* dest, int limit, int pad);
int hex_to_int(char* s);

extern char *lasts;

static inline void setstrtok(char *str)
{
    lasts = str;
}

// string constants in ROM cannot be passed directly.. use this utility to hoist them to ram first.
extern char str2ram_buf[128];

static inline char* str2ram(const char* str) {
    memcpy(str2ram_buf, str, 128);
    return str2ram_buf;
}

/**
 * Byte-wise string comparison.
 *
 * **Returns:** negative if `a < b`, `0` if equal, positive if `a > b` -- the
 * magnitude is the difference of the first differing bytes. A strict prefix sorts
 * before the longer string.
 */
DECLARE_BANKED(str_cmp, BANK(1), int, bk_strcmp, (const char *a, const char *b), (a, b))
/**
 * Case-insensitive comparison. ASCII `A-Z` folds to lowercase; bytes >= 0x80
 * compare by unsigned value. Sign convention as `str_cmp`.
 */
DECLARE_BANKED(str_cmp_icase, BANK(1), int, bk_strcmpi, (const char *a, const char *b), (a, b))
DECLARE_BANKED(str_equals, BANK(1), int, bk_str_equals, (const char *a, const char *b), (a, b))
/**
 * Finds the first occurrence of byte value `c`.
 *
 * **Parameters:** `c` is compared byte-wise; pass values 0..255. The NUL
 * terminator itself is never matched.
 *
 * **Returns:** the 0-based index, or **-1** when absent.
 */
DECLARE_BANKED(str_index_of, BANK(1), int, bk_indexof, (const char *str, int c), (str, c))
/**
 * Searches **backwards** for byte `c`, starting at the explicit index `start`
 * (inclusive) and walking toward index 0.
 *
 * **Parameters:** `start` must be a valid in-range index (conventionally
 * `str_len(str) - 1`). It is **not** clamped to the string length, and passing
 * -1 returns -1 immediately. Searching from beyond the NUL can match garbage
 * bytes after the terminator.
 *
 * **Returns:** the found index, or -1.
 */
DECLARE_BANKED(str_last_index_of, BANK(1), int, bk_lindexof, (const char *str, int c, int start), (str, c, start))
/**
 * **Returns:** 1 if `str` begins with `prefix`, else 0. Empty prefix matches.
 * Null-safe on `str` (returns 0).
 */
DECLARE_BANKED(str_startswith, BANK(1), int, bk_str_startswith, (const char *str, const char *prefix), (str, prefix))
/**
 * **Returns:** 1 if `str` ends with `suffix`, 0 otherwise. An empty suffix
 * matches everything. Case-sensitive, byte-wise.
 */
DECLARE_BANKED(str_endswith, BANK(1), int, bk_str_endswith, (const char *str, const char *suffix), (str, suffix))
/**
 * Converts a **TI BASIC length-prefixed string** (one length byte, then that
 * many characters, no NUL -- the format used by disk catalogs and `CALL LOAD`
 * data) into a C string.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `str` | `char*` | Points at the length byte. |
 * | `buf` | `char*` | Destination; needs `length + 1` bytes. |
 *
 * **Returns:** the number of characters copied (the length byte's value).
 */
DECLARE_BANKED(str_from_basic, BANK(1), int, bk_basicToCstr, (const char *str, char *buf), (str, buf))
/**
 * Destructive tokenizer with classic `strtok` semantics and a single global
 * cursor.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `str` | `char*` | The string to tokenize on the **first** call; pass `0` (NULL) on subsequent calls to resume where the last token ended. Must be writable RAM -- delimiters are overwritten with NUL. |
 * | `delim` | `int` | A single delimiter byte value. |
 *
 * **Returns:** pointer **into `str`** at the next token (leading delimiters
 * skipped, so no empty tokens), or `0` when exhausted.
 *
 * **Details:** because state is one global cursor, two strings cannot be
 * tokenized with this function simultaneously -- use `str_token_next` for that,
 * or finish one loop before starting another. The next call from FC's own
 * `str_token(0, ...)` convention resumes from the cursor; nothing resets it
 * except starting a new tokenization with a non-null `str`.
 */
DECLARE_BANKED(str_token, BANK(1), char *, bk_strtok, (char *str, int delim), (str, delim))
/**
 * Returns the **next token without consuming it**.
 *
 * **Parameters:** same convention as `str_token`: pass the string on first use,
 * `0` to peek relative to the global cursor position.
 *
 * **Returns:** pointer to a shared static 256-byte buffer holding the copy, or
 * `0` when exhausted. Each call overwrites the previous peek. Tokens longer than
 * 255 bytes overflow that buffer.
 *
 * **Details:** does not mutate the input and does not advance the `str_token`
 * cursor, so the standard pattern is peek-to-inspect, then `str_token(0, delim)`
 * to actually advance.
 *
 * ## Summary Tables
 *
 * ### Not-found / false conventions
 *
 * | Function | Failure indicator |
 * | -------- | ----------------- |
 * | `str_index_of`, `str_last_index_of` | -1 |
 * | `str_token`, `str_token_peek`, `str_token_next` | `0` (NULL) |
 * | `str_cmp`, `str_cmp_icase` | sign of result |
 * | `str_startswith`, `str_endswith` | 0 |
 * | `str_to_int`, `hex_to_int` | 0 (also a legitimate value) |
 *
 * ### Buffer ownership
 *
 * | Function | Buffer | Size | Reuse behavior |
 * | -------- | -------- | ---- | -------------- |
 * | `str_from_uint` | private static | 8 | clobbered by next call |
 * | `hex_from_uint` | private static | 5 | clobbered by next call |
 * | `str_from_float` | private static | 80 | clobbered by next call |
 * | `str_token_peek` | shared static `peekbuf` | 256 | clobbered by next call |
 * | others | caller-owned | -- | -- |
 *
 * ## See Also
 *
 * - [TIPI API](tipi.md) and [Socket Buffer API](sockbuf.md) -- network strings.
 * - [Terminal API](terminal.md) -- printing the results.
 */
DECLARE_BANKED(str_token_peek, BANK(1), char *, bk_strtokpeek, (char *str, int delim), (str, delim))
/**
 * **Fills** `limit` bytes of `buffer` with the low byte of `value` (this is a
 * `memset`, not "set character at index").
 *
 * **Parameters:** `value` is truncated to 8 bits; `limit` is the byte count and
 * is never checked against the real size of `buffer`. No NUL termination is
 * added -- `str_set(buf, 0, sizeof buf)` is the idiom for a cleared, terminated
 * buffer.
 *
 * **Returns:** nothing.
 */
DECLARE_BANKED_VOID(str_set, BANK(1), bk_strset, (char *buffer, int value, int limit), (buffer, value, limit))
/**
 * Appends `add` to the end of `dst`.
 *
 * **Returns:** `dst`. No bounds checking -- `dst` must have room for both plus a
 * NUL.
 */
DECLARE_BANKED(str_cat, BANK(1), char *, bk_strcat, (char *dst, const char *add), (dst, add))
/**
 * Copies at most `limit` bytes of `src`, **always NUL-terminating** at the stop
 * point.
 *
 * **Returns:** `dest`.
 *
 * **Differences from C `strncpy`:** no NUL padding of the remainder -- bytes
 * past the copy point keep whatever was in `dest`. Safe truncation: `dest` needs
 * `min(limit, strlen(src)) + 1` bytes. Use this for anything coming from
 * untrusted lengths.
 */
DECLARE_BANKED(str_ncopy, BANK(1), char *, bk_strncpy, (char *dest, char *src, int limit), (dest, src, limit))
DECLARE_BANKED_VOID(strpad, BANK(1), bk_strpad, (char *dest, int limit, int pad), (dest, limit, pad))
/**
 * Parses a hexadecimal string.
 *
 * **Parameters:** `s` -- optional leading whitespace, optional single `+`/`-`
 * sign, then hex digits. **Only `0-9` and uppercase `A-F` are recognized** --
 * lowercase letters stop the parse (`"1f"` yields 1, `"ff"` yields 0). No `0x`
 * support (a leading `"0x"` stops at the `x` and yields 0).
 *
 * **Returns:** the value (a 16-bit pattern; `"FFFF"` arrives as -1 in a signed
 * `int`), or `0` on empty input or when the magnitude exceeds 16 bits.
 */
DECLARE_BANKED(hex_to_int, BANK(1), int, bk_htoi, (char* s), (s))


#endif

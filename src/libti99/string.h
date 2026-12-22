// String code for the TI-99/4A by Tursi
// You can copy this file and use it at will ;)

#ifndef STRING_H
#define STRING_H

#include <banking.h>

// str_len - returns the length of a zero terminated string
int str_len(const char *s);

// converts a string to an integer. No overflow detection, ignores
// leading whitespace, and converts to the first non-digit character.
int str_to_int(char *s);

// copy a zero-terminated string from s to d, returns d
char *str_copy(char *d, const char *s);

// copy a block of memory from src to dest, of cnt bytes. Returns dest.
void *memcpy(void *dest, const void *src, int cnt);

// returns a pointer to a static string, a number converted as unsigned
// Not thread safe, don't use from interrupt handlers.
char *str_from_uint(unsigned int x);

// returns a pointer to a static hex string, a number converted as unsigned
// Not thread safe, don't use from interrupt handlers.
char* hex_from_uint(unsigned int x);

// bank switchable routines
/**
 * Counts bytes up to the first NUL. No bounds protection.
 */
DECLARE_BANKED(str_len, BANK(1), int, bk_strlen, (const char *s), (s))
/**
 * Parses a decimal integer.
 *
 * **Behavior:** skips leading whitespace (any byte <= 32); accepts an optional
 * sign (`-` then also an optional `+`); consumes `0-9` until any other
 * character, which ends the parse silently.
 *
 * **Returns:** the value; `0` for empty/no-digits input, and `0` on overflow --
 * the 16-bit accumulator that wraps returns 0 rather than clamping, so values
 * outside `0..32767` magnitude come back as 0.
 */
DECLARE_BANKED(str_to_int, BANK(1), int, bk_atoi, (char *s), (s))
/**
 * Copies `s` including its NUL into `d`.
 *
 * **Returns:** `d`. No bounds checking (unlike `str_ncopy`). Code-space/literal
 * `s` is fine; `d` must be writable.
 */
DECLARE_BANKED(str_copy, BANK(1), char *, bk_strcpy, (char *d, const char *s), (d, s))
/**
 * Converts a 16-bit value to decimal text, interpreted **unsigned**.
 *
 * **Returns:** pointer to a static 8-byte buffer (`"0"` .. `"65535"`, plus NUL).
 * A negative `int` prints its unsigned magnitude (`-1` -> `"65535"`); there is no
 * signed formatting anywhere in this family. Clobbered by the next call.
 */
DECLARE_BANKED(str_from_uint, BANK(1), char *, bk_uint2str, (unsigned int x), (x))
/**
 * Converts a 16-bit value to hexadecimal text.
 *
 * **Parameters:** `x` -- treated as unsigned 16-bit (e.g. `0xFFFF` ->
 * `"FFFF"` even though the `int` is negative).
 *
 * **Returns:** pointer to a static 5-byte buffer holding **exactly four uppercase
 * hex digits with leading zeros** and a NUL (`"0000"`..`"FFFF"`). No prefix.
 * Clobbered by the next call.
 */
DECLARE_BANKED(hex_from_uint, BANK(1), char *, bk_uint2hex, (unsigned int x), (x))

#endif /* STRING_H */

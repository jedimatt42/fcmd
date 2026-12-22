#ifndef _FLOAT2STR_H
#define _FLOAT2STR_H 1

#include "banking.h"

char* str_from_float(double a);

/**
 * Formats a `double` (the TI 8-byte radix-100 float) as text.
 *
 * **Returns:** pointer to a static 80-byte buffer, clobbered by the next call.
 *
 * **Format rules (no rounding is performed -- up to 14 significant digits are
 * emitted):**
 *
 * - Zero prints as `"0"`.
 * - Negative values print with a leading `-`.
 * - Ordinary magnitudes print fixed-point with as many fractional digits as the
 *   mantissa holds, padding small whole numbers with trailing zeros.
 * - Values below `0.000001` (but not zero) print as `0.000...digits`.
 * - Very large or very small magnitudes print scientific notation:
 *   `d.dddde[NN]` or with a negative exponent `d.dddde-NN` (lowercase `e`).
 */
DECLARE_BANKED(str_from_float, BANK(1), char*, bk_float2str, (double a), (a))

#endif

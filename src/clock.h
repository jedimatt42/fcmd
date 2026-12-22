#ifndef _CLOCK_H
#define _CLOCK_H 1

#include "banking.h"

struct DateTime {
  unsigned int year;
  unsigned char month;
  unsigned char day;
  unsigned char hours;
  unsigned char minutes;
  unsigned char seconds;
  unsigned char pm;
  unsigned char dayOfWeek;
};

void detectClock();
void time_get(struct DateTime* dt);
void clock_hook();
void drawBar();
void pretty_time(struct DateTime* dt);

DECLARE_BANKED_VOID(detectClock, BANK(5), bk_detectClock, (), ())
/**
 * Fills the caller's `DateTime` with the current date and time.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `dt` | `struct DateTime*` | Destination (declared in `fc_api.h`, 10 bytes). |
 *
 * **Returns:** nothing; results are in `*dt`.
 *
 * ```c
 * struct DateTime {
 *   int  year;        // 4-digit year (0 if unknown/not set)
 *   char month;       // 1..12
 *   char day;         // 1..31
 *   char hours;       // 1..12 -- 12-hour clock (see pm)
 *   char minutes;     // 0..59
 *   char seconds;     // 0..59
 *   char pm;          // 0 = AM, 1 = PM
 *   char dayOfWeek;   // 0-based (TIPI/CorComp convention)
 * };
 * ```
 *
 * **Details:**
 *
 * - Hours are converted to **12-hour** form: 00:00 becomes 12 AM, 13:05 becomes
 *   1:05 PM. The 24-hour value is not preserved anywhere in the struct.
 * - `year` is normalized to a full four-digit year (TIPI/CorComp send a
 *   2-digit year that FC adds 2000 to). The Myarc MBP clock has no year, so
 *   `year` reads 0 on that path.
 * - `dayOfWeek` follows the source: TIPI/CorComp report 0-based, the IDE card's
 *   BASIC `DAYOFWEEK$` (1-7) is decremented to 0-based. Treat 0 = Sunday.
 *
 * **Behavior with no clock present:** the struct is zeroed first and the
 * 12-hour conversion still runs, so a machine with no detectable clock gets
 * `year=0, month=0, day=0, dayOfWeek=0, hours=12, minutes=0, seconds=0, pm=0`.
 * A `month == 0` is the reliable "no clock" sentinel.
 *
 * ## See Also
 *
 * - [TIPI API](tipi.md) -- the transport behind `PI.CLOCK`.
 * - [DSR API](dsr.md) -- reading the clock pseudo-file manually.
 */
DECLARE_BANKED_VOID(time_get, BANK(5), bk_datetime, (struct DateTime* dt), (dt))
DECLARE_BANKED_VOID(clock_hook, BANK(5), bk_clock_hook, (), ())
DECLARE_BANKED_VOID(drawBar, BANK(5), bk_drawBar, (), ())

#endif

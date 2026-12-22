#ifndef _SOUNDLIST_H
#define _SOUNDLIST_H 1

#include "banking.h"

void snd_start(const unsigned char *list);
void snd_tick(void);
int  snd_playing(void);
void snd_stop(void);
void snd_play(const unsigned char *list);

/**
 * Arms and starts a soundlist **without blocking** -- it advances only as you
 * call `snd_tick`.
 *
 * **Parameters:** as `snd_play`.
 *
 * **Returns:** nothing. The first commands execute on the first tick. Starting a
 * new list while one plays replaces it.
 */
DECLARE_BANKED_VOID(snd_start, BANK(13), bk_snd_start, (const unsigned char *list), (list))
/**
 * Advances playback by exactly one tick (one frame's worth of time).
 *
 * **Parameters / returns:** none. No-op when nothing is playing. Call once per
 * video frame in your main loop, or from a v-blank service.
 *
 * ## Example
 *
 * ```c
 * char riff[] = {
 *   0x03, 0x81, 0xB4, 0x90, 0x08,   // 440 Hz tone, full volume, hold 8 ticks
 *   0x03, 0x82, 0x58, 0x90, 0x08,   // 587 Hz,  hold 8
 *   0x01, 0x9F, 0x00                // mute, delay 0 = end
 * };
 *
 * int main() {
 *   snd_start(riff);
 *   while (snd_playing()) {
 *     // ... game loop ...
 *     // call snd_tick() once per frame
 *   }
 *   return 0;
 * }
 * ```
 *
 * ## See Also
 *
 * - [Audio API](audio.md) -- chip register encoding, one-shot beeps.
 * - [Speech API](speech.md) -- continuous LPC speech, separately.
 */
DECLARE_BANKED_VOID(snd_tick,  BANK(13), bk_snd_tick,  (), ())
/**
 * **Returns:** non-zero while a soundlist is active, 0 when idle.
 */
DECLARE_BANKED(snd_playing,     BANK(13), int, bk_snd_playing, (), ())
/**
 * Aborts the current soundlist immediately and mutes all four generators.
 *
 * **Parameters / returns:** none.
 */
DECLARE_BANKED_VOID(snd_stop,  BANK(13), bk_snd_stop,  (), ())
/**
 * Plays a soundlist to completion, **blocking the program**.
 *
 * **Parameters:** `list` -- CPU address of the encoded list (a `char[]`
 * array works).
 *
 * **Returns:** nothing; returns after the terminating 0 delay and a final mute +
 * frame. Every note's bytes are re-strobed once at completion so the chip ends
 * muted (`>9F >BF >DF >FF`).
 */
DECLARE_BANKED_VOID(snd_play,  BANK(13), bk_snd_play,  (const unsigned char *list), (list))

#endif

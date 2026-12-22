#ifndef _HONK_H
#define _HONK_H 1

#include "banking.h"

void audio_honk();
void audio_beep();
void playtipi();

/**
 * Plays the low system honk (~218 Hz for ~10 video frames). Used by FC's own
 * line-editor overflow (`term_gets`) and general "error" feedback.
 *
 * **Parameters / returns:** none. Blocks until complete.
 *
 * ## See Also
 *
 * - [Soundlist API](snd.md) -- custom tones, chords, and non-blocking playback.
 * - [Speech API](speech.md) -- the TMS5220 speech synthesizer.
 */
DECLARE_BANKED_VOID(audio_honk, BANK(13), bk_honk, (), ())
/**
 * Plays the high system beep (~1398 Hz for ~10 video frames).
 *
 * **Parameters / returns:** none. Blocks until complete.
 */
DECLARE_BANKED_VOID(audio_beep, BANK(13), bk_beep, (), ())
DECLARE_BANKED_VOID(playtipi,   BANK(13), bk_playtipi, (), ())

#endif

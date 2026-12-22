Two one-shot system sounds, produced on the TMS9919 sound generator through
the console speaker. Both are implemented as canned soundlists played through
the [Soundlist API](snd.md), so each call **blocks** for the note's duration
(about 167 ms).

## Hardware Reference

The sound chip is written at memory-mapped port `>8400` (partially decoded --
any even address in `>8400`..`>85FE`). Registers are addressed by the high
nibble of each written byte:

| Register | Prefix | Notes |
| -------- | ------ | ----- |
| Tone 1 frequency | `>8z` + `>xy` | 12-bit divisor `xyz` in hex nibbles; frequency = 111860.8 / `xyz` Hz. |
| Tone 1 volume | `>9v` | `v` = 0 (loudest) .. `F` (off). |
| Tone 2 / 3 frequency, volume | `>A..`/`>B..`, `>C..`/`>D..` | same pattern. |
| Noise control / volume | `>Em` / `>Fv` | |

`audio_beep` programs tone 1 at divisor `>050` (~1398 Hz), full volume;
`audio_honk` uses `>200` (~218 Hz). All other generators are held off, and the
note ends with `>9F` (tone 1 off).

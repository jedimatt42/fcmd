Drives the TI **Speech Synthesizer** peripheral (TMS5220 chip + 64K phrase
ROM). Three usage styles:

1. **Vocabulary phrases** -- built-in phrases addressed by the `VOCAB_*`
   constants in `vocab.h`.
2. **LPC data** -- custom speech encoded as raw TMS5220 speak-external byte
   streams in memory.
3. **Streaming** -- start/continue stepping through an LPC buffer yourself
   (e.g. from a frame loop) so playback overlaps other work.

## Hardware Reference

| Item | Value |
| ---- | ----- |
| Status read port | `>9000` (needs spacing; FC installs a safe-read stub in scratchpad) |
| Command/data write port | `>9400` |
| Commands | reset `>70`, speak external `>60`, speak vocab `>50`, load address `>40`, read `>10` |
| Status bits | TALK `>80` (1 = speaking), LOW `>40` (1 = FIFO empty/low) |
| Detect signature | reading PHROM address 0 returns `>AA` |

The speech chip requires its FIFO topped up roughly once per video frame --
that cadence is built into these routines.

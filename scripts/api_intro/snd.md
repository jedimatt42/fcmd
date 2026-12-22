Plays **console ROM-style soundlists**: compact byte-coded programs that strobe
the TMS9919 sound chip and wait a number of video-blank ticks. Force Command
executes one soundlist at a time; `audio_beep`/`audio_honk` are just canned
lists (see [Audio API](audio.md)).

## The Soundlist Format

A soundlist is a byte array in CPU memory:

```
list  := block*
block := opcode bytes... delay
```

| Opcode | Form | Meaning |
| ------ | ---- | ------- |
| `0x01`..`0xFE` | `N b1 b2 ... bN D` | Write N raw bytes to the sound chip port `>8400` (TMS9919 register writes -- frequencies and attenuators), then hold for **D ticks**. **D = 0 ends the playback** when this is the final block's delay (any delay of 0 terminates at that point). |
| `0x00` / `0xFF` | `op lo hi` | Jump: continue playback at the 16-bit little-endian CPU address `hi*256+lo` (the console's chain/link opcodes), consuming one tick of dead time. Lets captured ROM lists chain across buffers. |

Data bytes may themselves be 0x00/0xFF -- the opcode position is only read at
block boundaries. Chip byte encoding: see [Audio API](audio.md#hardware-reference)
-- e.g. a 440 Hz tone at full volume is `>81 >B4 >90`.

**One tick = one call to `snd_tick`.** FC's blocking player drives it from the
60 Hz (NTSC) / 50 Hz (PAL) v-blank, so a delay of `D` is roughly `D/60`
seconds. If you drive it yourself, call `snd_tick` once per video frame (or
from your v-blank handler) for musically accurate timing.

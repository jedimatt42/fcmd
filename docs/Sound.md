# Sound API

ForceCommand's `snd_*` API plays sound lists without using the console ROM's
interrupt-driven sound player. The list lives in CPU memory, and your program
controls when the next entry is processed.

This is the API to use from ForceCommand executables. Do not use the console
ROM sound-list pointers at `>83CC` and `>83CE`, and do not expect the console
interrupt routine to advance a list for you.

## Functions

| Function | Purpose |
| --- | --- |
| `snd_start(list)` | Start a list. The first entry is processed on the next `snd_tick()`. |
| `snd_tick()` | Process the next entry, or count down the current delay by one tick. |
| `snd_playing()` | Return nonzero while a list is active, including while waiting on a delay. |
| `snd_stop()` | Stop playback and mute all four sound channels. |
| `snd_play(list)` | Blocking convenience: wait for vertical blank and call `snd_tick()` until the list ends, then mute. |

`snd_start()` only records the list pointer and marks playback active.
Something must call `snd_tick()` once per frame for as long as
`snd_playing()` is true.

`snd_play()` is the simplest choice for a short sound effect. It blocks until
the list finishes, so the caller does not need its own frame loop:

```c
static const unsigned char beep[] = {
    0x06, 0xbf, 0xdf, 0xff, 0x80, 0x05, 0x92, 0x0a,
    0x01, 0x9f, 0x00
};

snd_play(beep);
```

For background sound, start the list and tick it from your own loop:

```c
snd_start(beep);

while (running) {
    /* ... your application's work ... */

    /* Once per frame, after your vertical-blank wait. */
    if (snd_playing()) {
        snd_tick();
    }
}

snd_stop();
```

Do not call `snd_tick()` in a tight loop. It has no internal time source: one
call is one frame of playback. `snd_play()` waits for vertical blank before
each tick, which is why it can be used as a blocking call.

## Sound list format

Lists are arrays of bytes in CPU memory. The API supports the same list
commands as the console player, but the list pointer is a CPU address, not a
VDP address.

| First byte | Meaning |
| --- | --- |
| `0x01`–`0xFE` | Data block. That many sound-chip bytes follow, then one delay byte. |
| `0x00` | Set pointer. The next two bytes are the low and high byte of a new CPU address. Processing continues there after a one-tick delay. |
| `0xFF` | Set pointer. The console player uses this to toggle data paths; `snd_tick()` ignores the toggle and handles it like `0x00`. |

A data block is laid out as:

```text
+-------+--------+--------+-----+--------+-------+
| count | byte 1 | byte 2 | ... | byte N | delay |
+-------+--------+--------+-----+--------+-------+
```

* `count` is 1–254.
* Each data byte is written directly to the SN76489/TMS9919 sound chip.
* `delay` is the number of ticks to wait before processing the next command.
  A delay of `0` ends playback: `snd_playing()` becomes false and no further
  entries are processed.

A delay of `0` stops the player but does **not** mute the sound chip. End a
list with a volume-off block, or call `snd_stop()` (which `snd_play()` does
automatically).

To chain or loop a list, point to the next list with a set-pointer entry:

```text
0x00, low byte of address, high byte of address
```

The address is a 16-bit CPU address. Keep all lists in static or global memory:
`snd_start()` stores the pointer and `snd_tick()` dereferences it later, so a
stack-local list must not go out of scope while playback is active.

## Example list

The `beep` array above is a single data block:

```text
0x06                         count = 6 sound-chip bytes
0xbf 0xdf 0xff 0x80 0x05 0x92  raw sound-chip writes
0x0a                         delay = 10 ticks
0x01                         next data block: count = 1
0x9f                         volume off
0x00                         delay = 0, end of list
```

The bytes written to the chip are raw SN76489/TMS9919 register data. A short
tone is produced by setting a channel's volume and frequency, then turning the
volume off before the list ends.

## Timing and interaction with ForceCommand

* The API writes directly to the sound chip and does not depend on the console
  interrupt routine, interrupts being enabled, or VDP sound-list storage.
* `snd_play()` uses a vertical-blank wait between ticks. If your program already
  waits for vertical blank, call `snd_tick()` from that loop instead of using
  `snd_play()`.
* Keep sound lists in CPU memory that remains valid for the whole playback.
* `snd_stop()` mutes all four channels. Call it before returning from an
  executable if a background list is still active.
* The console's `>83CC`/`>83CE` sound state is not used by this API. Do not start
  a second list through the console interface while the API is playing.

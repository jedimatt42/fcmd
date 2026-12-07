# Hardware Compatibility

## File Management

Force Command has been tested either through real hardware or emulation to manage files on the following storage devices:

* TIPI (hardware)
* Texas Instruments DSSD Floppy Disk Controller (hardware)
* Corcomp Floppy Disk Controller (hardware)
* Myarc HFDC (emulation)
* Myarc EXP-1 Ramdisk (emulation)
* Foundation Ramdisk w/Myarc DSR (hardware)
* Theiry's IDE w/Fred Kaal's IDEAL DSR (hardware)
* Fred Kaal's HDX (community)
* Horizon Ramdisk (emulation)
* WHT SCSI (hardware)

Tests were at a moment in time. If you see something, say something. I don't retest hardware I don't have otherwise.

## Display

* 40x24 column text mode on the TMS9918 VDP (emulation)
* 80x26 column text mode on 9938/58 VDPs (emulation, issues reported on real hardware)
* 80x30 column text mode with color on F18A display adapter (hardware)

## Clock

DSR based clocks:

* IDE.TIME
* CLOCK
* PI.CLOCK

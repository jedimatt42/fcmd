# Hardware Compatibility

ForceCommand 3.0 requires SAMS memory. At least 128 KB (32 pages) is required.

## File management

ForceCommand has been tested either through real hardware or emulation to manage
files on the following storage devices:

* TIPI (hardware)
* Texas Instruments DSSD Floppy Disk Controller (hardware)
* CorComp Floppy Disk Controller (hardware)
* Myarc HFDC (emulation)
* Myarc EXP-1 Ramdisk (emulation)
* Foundation Ramdisk with Myarc DSR (hardware)
* Thierry's IDE with Fred Kaal's IDEAL DSR (hardware)
* Fred Kaal's HDX (community)
* Horizon Ramdisk (emulation)
* WHT SCSI (hardware)

File, direct input/output, and sector I/O use CPU-side PAB buffers when the
storage card supports them. CPU-buffer support has been implemented for TIPI,
Horizon Ramdisk, Myarc HFDC, IDE, and SCSI controllers. Other cards fall back to
the VDP path.

Tests were at a moment in time. If you see something, say something; hardware
the author does not have is not retested.

## Display

* 40×24 text on the TMS9918A (emulation)
* 40×24 text on the TMS9929A (PAL)
* 80×26 text on V9938/V9958 VDPs (emulation; issues have been reported on real
  hardware)
* 80×24 and 80×30 text with per-character color on the F18A (hardware)
* 80×24, 80×48, and 80×60 text on the PICO9918

VDP detection identifies the apparent VDP type before unlocking an F18A or
running the VRAM bank test. `f18a` is the only command that unlocks an F18A, and
on a V9938/F18A hybrid it permanently selects the F18A personality until a power
cycle.

## Clock

DSR-based clocks:

* `IDE.TIME`
* `CLOCK`

Other supported clocks:

* `PI.CLOCK` (TIPI network time)
* `MBP` / `MBPII` (limited; does not track the current year)

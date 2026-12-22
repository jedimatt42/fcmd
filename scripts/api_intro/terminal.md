The Terminal API provides console text output, keyboard scanning, cursor
positioning, color control, and a small line-editing input routine. All
functions in this family operate on Force Command's text screen, whose size
depends on the active screen mode (see [Graphics](gfx.md) and
[Video / VDP](vdp.md)): typically 40x24 in TEXT mode, 80x24/26/30 in 80-column
modes, or the tile grid in graphics modes.

FC dispatches these entry points from banked console code; from a C program
they behave like ordinary function calls.

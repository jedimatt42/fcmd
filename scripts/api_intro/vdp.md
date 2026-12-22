Direct access to the TMS9918/9938/9958/F18A Video Display Processor. Two
operations are exposed through the ForceCommand dispatch API: `vdp_cursor_addr`
reads the current text cursor's VRAM address, and `vdp_setchar` writes one
character byte to a VRAM address.

Direct port access and low-level helpers are provided as inline functions and
macros in `ioports.h` (see [SDK Constants and Macros](constants.md)),
and higher-level drawing should use the [Graphics API](gfx.md), which manages
tables and coordinate spaces for you.

## VDP Ports

| Port | Direction | Meaning |
| ---- | --------- | ------- |
| `>8C00` | write | VDP data write (`VDPWD`) |
| `>8C02` | write | VDP address/control write (`VDPWA`) |
| `>8800` | read | VDP data read (`VDPRD`) |
| `>8802` | read | VDP status register |
| `>8802` | write | VDP register/address control |

Write a 16-bit VRAM address to `>8C02` as two bytes: low byte first, then the
high 6 bits plus a read (`0x0000`) or write (`0x4000`) flag in bit 14 (plus
9938/F18A page bits for addresses above 16K). Reads must set the address with
a **read** transaction; writes with a **write** transaction.

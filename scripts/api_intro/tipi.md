Low-level access to the **TIPI** cartridge (Raspberry Pi co-processor speaking
over the TI's ROM/CRU interface). Force Command itself routes file, clock, and
network services through TIPI, so most programs never call these directly --
they are for custom TIPI services, diagnostics, and the raw request/response
mailbox protocol.

The TIPI card exposes two special entry points in its DSR header at `>4010`
(*recvmsg*) and `>4012` (*sendmsg*); FC's wrappers enable the card's ROM
window via CRU, invoke those routines with the GPL workspace (where **R0 =
length, R1 = buffer**), and hide the window again. The actual handshake with
the Pi runs through the card's shared RAM pages and CRU status/request ports.

## Message Framing

A TIPI message is a byte blob whose **first byte selects the Pi-side
service**. Well-known extension services:

| First byte | Service |
| ---------- | ------- |
| `0x20` | mouse |
| `0x21` | net-variables |
| `0x22` | TCP sockets (see [Networking](net.md)) |
| `0x23` | UDP |
| `0x24` | TLS sockets |
| `0x25` | user log |

Responses begin with the service's own data or status bytes (single
`255`=GOOD / `0`=BAD for control operations; raw bytes for data reads).

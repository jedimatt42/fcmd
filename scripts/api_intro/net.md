Socket access through the TIPI cartridge's raw-extension services. The `tcp_`
family speaks plain TCP; the `tls_` family is identical except that the TIPI
server wraps the connection in TLS (unverified: no certificate checking). The
two families maintain **separate handle namespaces** -- TCP socket 0 and TLS
socket 0 are different connections.

For line- and stream-buffered reading on top of these calls, see the
[Socket Buffer API](sockbuf.md).

## Core Concepts

- **Socket IDs are chosen by your program**, a single byte 0..255. FC holds no
  table; each call forwards the ID to the TIPI service, which keys open
  sockets by that byte. Opening an ID that is already connected closes the
  old socket first. Convention in FC programs: 0 = control connection,
  1 = data connection.
- **Every operation blocks only until the TIPI answers.** The server's
  `recv` is non-blocking, so reads *poll*: a zero return means "nothing
  buffered right now", not an error. Connect and send block on the Pi until
  the TCP/TLS handshake or the full write completes or fails.
- TIPI requires the card to be enabled around each transaction; FC does
  `tipi_on()`/`tipi_off()` internally, so [TIPI API](tipi.md) calls are not
  needed directly, though TIPI must be present.
- Payloads are capped at **256 bytes per send call**; larger transfers must be
  chunked.
- Status results are one byte: **255 = success, 0 = failure** (the server's
  GOOD/BAD convention).

## Protocol Constants

FC encodes each socket operation as a TIPI raw-extension message:

| Byte | Meaning |
| ---- | ------- |
| `[0]` | service: `0x22` TCP, `0x24` TLS |
| `[1]` | socket ID |
| `[2]` | sub-op: `0x01` open, `0x02` close, `0x03` write, `0x04` read |
| `[3..]` | open: `"host:port"` ASCII (no NUL); write: payload; read: 16-bit big-endian max length in the *request*, none in the response |

#ifndef _ti_socket_h
#define _ti_socket_h 1

#include "banking.h"

unsigned int tcp_connect(unsigned int socketId, char* hostname, char* port);
unsigned int tcp_close(unsigned int socketId);
int tcp_send_chars(unsigned int socketId, char* buf, int size);
int tcp_read_socket(unsigned int socketId, char* buf, int bufsize);

/**
 * Opens an outgoing TCP connection (sub-op `0x01`).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `socketId` | `int` | Handle byte your program assigns, 0..255. |
 * | `hostname` | `char*` | Host name or dotted-IP literal, e.g. `"fuzzy.ridgeway.org"`. |
 * | `port` | `char*` | **Decimal string**, e.g. `"23"`, `"8080"` -- build with `str_from_uint`. |
 *
 * **Returns:** `255` on success, `0` on failure (name lookup, connect refused, no
 * TIPI). Blocks until the TCP connection completes or errors.
 */
DECLARE_BANKED(tcp_connect, BANK(7), unsigned int, bk_tcp_connect, (unsigned int socketId, char* hostname, char* port), (socketId, hostname, port))
/**
 * Closes a TCP socket (sub-op `0x02`).
 *
 * **Parameters:** `socketId` 0..255.
 *
 * **Returns:** the server status byte -- 255 (even for an ID that was not open).
 */
DECLARE_BANKED(tcp_close, BANK(7), unsigned int, bk_tcp_close, (unsigned int socketId), (socketId))
/**
 * Sends bytes (sub-op `0x03`).
 *
 * **Parameters:** `size` bytes from `buf`; **silently truncated to 256**.
 *
 * **Returns:** `255` when the server accepted and sent everything; `0` on
 * failure (the server also tears the socket down on failure). Blocks until the
 * write completes.
 */
DECLARE_BANKED(tcp_send_chars, BANK(7), int, bk_tcp_send_chars, (unsigned int socketId, char* buf, int size), (socketId, buf, size))
/**
 * Polls the socket for data (sub-op `0x04`).
 *
 * **Parameters:** `buf` destination (CPU), `bufsize` maximum bytes.
 *
 * **Returns:** the number of bytes placed in `buf` -- **0 when nothing is
 * buffered**. A closed peer eventually reads as permanently empty; there is no
 * distinct EOF code. Bytes land raw (no NUL).
 */
DECLARE_BANKED(tcp_read_socket, BANK(7), int, bk_tcp_read_socket, (unsigned int socketId, char* buf, int bufsize), (socketId, buf, bufsize))

unsigned int tls_connect(unsigned int socketId, char* hostname, char* port);
unsigned int tls_close(unsigned int socketId);
int tls_send_chars(unsigned int socketId, char* buf, int size);
int tls_read_socket(unsigned int socketId, char* buf, int bufsize);

/**
 * TLS variant of `tcp_connect`: the TIPI server wraps the socket in TLS
 * handshaking (no certificate verification). Same parameters and returns; the
 * handshake makes failures slower to reject than plain TCP.
 */
DECLARE_BANKED(tls_connect, BANK(7), unsigned int, bk_tls_connect, (unsigned int socketId, char* hostname, char* port), (socketId, hostname, port))
/**
 * TLS variant of `tcp_close`. Same parameters and returns.
 */
DECLARE_BANKED(tls_close, BANK(7), unsigned int, bk_tls_close, (unsigned int socketId), (socketId))
/**
 * TLS variant of `tcp_send_chars` (256-byte chunking applies to the plaintext
 * fed per call).
 *
 * ## Typical Loop Shape
 *
 * ```c
 * if (tcp_connect(0, host, "80") != 0) {
 *   tcp_send_chars(0, request, str_len(request));
 *   // poll for a response
 *   int n = tcp_read_socket(0, buf, 256);
 *   while (n == 0) { n = tcp_read_socket(0, buf, 256); }
 *   tcp_close(0);
 * }
 * ```
 *
 * For HTTP-like protocols with CRLF-terminated lines, layer
 * [`sockbuf_readline`](sockbuf.md) on top instead of raw polling.
 *
 * ## See Also
 *
 * - [Socket Buffer API](sockbuf.md) -- buffered line/stream reads.
 * - [TIPI API](tipi.md) -- the underlying transport.
 * - [String API](str.md) -- building port strings and payloads.
 */
DECLARE_BANKED(tls_send_chars, BANK(7), int, bk_tls_send_chars, (unsigned int socketId, char* buf, int size), (socketId, buf, size))
/**
 * TLS variant of `tcp_read_socket`. Decrypted bytes are delivered to `buf`;
 * returns the count or 0 when none are available.
 */
DECLARE_BANKED(tls_read_socket, BANK(7), int, bk_tls_read_socket, (unsigned int socketId, char* buf, int bufsize), (socketId, buf, bufsize))

#endif

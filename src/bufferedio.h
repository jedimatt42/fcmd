#ifndef _BUFFERED_IO_H
#define _BUFFERED_IO_H 1

#include "banking.h"

struct SocketBuffer {
    unsigned int socket_id;
    char buffer[256];
    int available;
    char lastline[256];
    int loaded;
    int tls;
};

#define TLS 1
#define TCP 0


void sockbuf_init(struct SocketBuffer* socket_buf, int tls, unsigned int socketId);
char* sockbuf_readline(struct SocketBuffer* socket_buf);
int sockbuf_readstream(struct SocketBuffer* socket_buf, char* block, int limit);

/**
 * Resets a buffer record and binds it to a socket.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `socket_buf` | `struct SocketBuffer*` | Record to initialize. |
 * | `tls` | `int` | `TLS` (1) to read via the tls_ family, `TCP` (0) for plain. Any non-zero value means TLS. |
 * | `socketId` | `int` | The socket handle byte already used with `tcp_connect`/`tls_connect`. |
 *
 * **Returns:** nothing.
 *
 * **Details:** zeroes both buffers and the read/available cursors. **Does not
 * open the socket** -- connect before or after init; data simply will not arrive
 * until the connection exists.
 */
DECLARE_BANKED_VOID(sockbuf_init, BANK(7), bk_init_socket_buffer, (struct SocketBuffer* socket_buf, int tls, unsigned int socketId), (socket_buf, tls, socketId));
/**
 * Assembles one line of text from the socket.
 *
 * **Parameters:** `socket_buf` an initialized buffer bound to a connected socket.
 *
 * **Returns:** a pointer to `sb->lastline` (a NUL-terminated C string) or **`0`
 * (NULL)** when nothing complete could be read.
 *
 * **Details:**
 *
 * - A line terminates at **LF** (10). A CR (13) consumes itself plus an
 *   optional following LF, but a bare CR does not end the line.
 * - **The terminator bytes are kept**: the returned string still ends with
 *   `\r\n` or `\n`. Strip them before comparing:
 *   `int n = str_len(line); while (n > 0 && (line[n-1] == 10 || line[n-1] == 13)) line[n-1] = 0;`
 * - Lines longer than 255 characters cannot be returned (NULL).
 * - NULL is ambiguous: it means "no line right now" -- the reader retried its
 *   refill five times and gave up. It is not a reliable closed-connection
 *   signal; retry or track protocol state yourself.
 * - The pointer aliases `sb->lastline`, which is **cleared at the start of every
 *   call** -- copy anything you need to keep before reading the next line.
 */
DECLARE_BANKED(sockbuf_readline, BANK(7), char*, bk_readline, (struct SocketBuffer* socket_buf), (socket_buf));
/**
 * Fills a CPU block with raw stream bytes.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `socket_buf` | `struct SocketBuffer*` | Initialized buffer bound to a connected socket. |
 * | `block` | `char*` | Destination, CPU memory. |
 * | `limit` | `int` | Bytes wanted. |
 *
 * **Returns:** the number of bytes actually placed (0..`limit`). 0 means the
 * socket produced nothing across the retry window.
 *
 * **Details:** consumes from the internal 256-byte buffer first, refilling from
 * the socket as needed (always in 256-byte pulls). When a refill comes back
 * empty it retries after a short delay, up to **5 consecutive empty reads**,
 * then returns whatever partial data it has -- so treat a short count as
 * "keep calling" rather than "error". No NUL termination is added.
 *
 * ## See Also
 *
 * - [Networking API](net.md) -- connect/send/close.
 * - [String API](str.md) -- working with the returned lines.
 */
DECLARE_BANKED(sockbuf_readstream, BANK(7), int, bk_readstream, (struct SocketBuffer* socket_buf, char* block, int limit), (socket_buf, block, limit));

#endif

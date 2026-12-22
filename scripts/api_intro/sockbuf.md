A reentrant buffered reader over the [Networking API](net.md). Each
`struct SocketBuffer` wraps one socket ID and adds block buffering, line
assembly, and retry-with-timeout semantics that raw `tcp_read_socket` polling
lacks.

## Structure

```c
struct SocketBuffer {
  int   socket_id;   // TIPI socket handle byte
  char  buffer[256]; // block buffer pulled from the socket
  int   available;   // unread bytes remaining in buffer
  char  lastline[256]; // line returned by sockbuf_readline
  int   loaded;      // read cursor into buffer
  int   tls;         // 0 = tcp_read_socket, non-zero = tls_read_socket
};
```

The record is caller-allocated (stack or static) and is about 524 bytes --
it embeds both buffers. One `SocketBuffer` per socket; the functions touch
only the record you pass, so multiple sockets can be buffered concurrently.

`TCP` (0) and `TLS` (1) are defined in `fc_api.h` for the `tls` field.

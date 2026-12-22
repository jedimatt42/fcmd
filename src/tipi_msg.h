#ifndef _tipi_msg_h
#define _tipi_msg_h 1

#include "banking.h"


int tipi_on();

void tipi_off();

void tipi_recvmsg(unsigned int* len, char* buf);

void tipi_sendmsg(unsigned int len, const char* buf);

/**
 * Ensures the TIPI card is present and enables its window.
 *
 * **Returns:** `1` when the card was found and is now enabled, `0` when no TIPI
 * is present.
 *
 * **Details:** the first call scans CRU bases `>1000`..`>1F00` for a card whose
 * DSR list leads with the device name `"TIPI"` and caches its base; later calls
 * just toggle the enable bit. FC's higher services (network, mouse, time) call
 * this internally.
 */
DECLARE_BANKED(tipi_on, BANK(7), int, bk_tipi_on, (), ())
/**
 * Disables the TIPI card's ROM/shared-RAM window (CRU bit 0 clear on the card's
 * base). The Pi-side state (open sockets, etc.) is unaffected; call `tipi_on`
 * again before further access.
 *
 * **Parameters / returns:** none.
 */
DECLARE_BANKED_VOID(tipi_off, BANK(7), bk_tipi_off, (), ())
/**
 * Receives one TIPI response message.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `len` | `int*` | In: normally ignored (the mailbox protocol self-describes length). **Out: number of bytes actually placed in `buf`.** |
 * | `buf` | `char*` | Destination; must be able to hold a full TIPI message (up to ~32KB, practically: size it for the service's contract). |
 *
 * **Returns:** nothing (result in `*len`). Blocks until the Pi answers the
 * outstanding request.
 *
 * **Details:** must follow a `tipi_on()` and a matching `tipi_sendmsg()` — the
 * TIPI transaction is a strict request/response pair; skipping the recv leaves
 * the mailbox state inconsistent for the next sender.
 */
DECLARE_BANKED_VOID(tipi_recvmsg, BANK(7), bk_tipi_recvmsg, (unsigned int* len, char* buf), (len, buf))
/**
 * Sends one TIPI request message.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `len` | `int` | Exact byte count to send (a NUL terminator is usually *not* included). |
 * | `buf` | `char*` | Source bytes; `buf[0]` is the service code. |
 *
 * **Returns:** nothing. Requires `tipi_on()` to have succeeded.
 *
 * **Manual request/response example:**
 *
 * ```c
 * char req[16];
 * int  respLen;
 * char resp[8];
 * req[0] = 0x25;                // user-log service
 * str_copy(req + 1, "hello from fcmd");
 * tipi_on();
 * tipi_sendmsg(1 + str_len(req + 1), req);
 * tipi_recvmsg(&respLen, resp); // drain the GOOD byte
 * tipi_off();
 * ```
 *
 * ## See Also
 *
 * - [Networking API](net.md) -- TCP/TLS services built on this transport.
 * - [Mouse API](mouse.md) -- the `0x20` mouse service.
 * - [Time API](time.md) -- clock resolution via TIPI's `PI.CLOCK` pseudo-file.
 */
DECLARE_BANKED_VOID(tipi_sendmsg, BANK(7), bk_tipi_sendmsg, (unsigned int len, const char* buf), (len, buf))

#endif

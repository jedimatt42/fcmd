#ifndef _tipi_mouse
#define _tipi_mouse 1

#include "banking.h"

void tipi_log(char* msg);

/**
 * Writes a text line to the TIPI server's user log (service `0x25`).
 *
 * **Parameters:** `msg` NUL-terminated text; at most ~255 bytes (the payload
 * buffer is 256 including the service byte).
 *
 * **Returns:** nothing. Silently does nothing when no TIPI card is present. The
 * server's single acknowledgment byte is read and discarded, honoring the
 * service contract.
 */
DECLARE_BANKED_VOID(tipi_log, BANK(0), bk_tipi_log, (char* msg), (msg))

#endif


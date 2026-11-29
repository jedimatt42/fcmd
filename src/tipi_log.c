#include "banks.h"
#define MYBANK BANK(0)

#include "tipi_log.h"
#include "tipi_msg.h"
#include <string.h>

void tipi_log(char* msg) {
  char logcode = 0x25;
  unsigned int readcount = 0;
  if (bk_tipi_on()) {
    char payload[256];
    payload[0] = logcode;
    bk_strcpy(payload + 1, msg);
    bk_tipi_sendmsg(bk_strlen(payload), payload);
    // contract with TIPI is that this will always read 1 bytes.
    int result;
    bk_tipi_recvmsg(&readcount, (char*)&result);
    bk_tipi_off();
  }
}


#include "banks.h"

#define MYBANK BANK(0)

#include "exec.h"
#include "globals.h"
#include "strutil.h"
#include "parsing.h"

extern int fc_cc_ledger[3];

int exec_cmd(char* command) {
  // we can't just use handleCommand without implementing some protections for the API caller.
  // 0. set a flag, so we know we are coming in from an API
  api_exec = 1;

  // copy the command onto the stack, so that upper memory expansion can be paged out.
  char stack_command[256];
  bk_strncpy(stack_command, command, 255);
  int result = bk_handleCommand(stack_command);

  // A launched command can remap the >E000/>F000 heap windows directly.
  // Invalidate the handle page cache so the caller's next dereference maps
  // its handle's page fresh.
  fc_cc_ledger[0] = 0;
  fc_cc_ledger[1] = 0;
  fc_cc_ledger[2] = 0;

  api_exec = 0;
  return result;
}

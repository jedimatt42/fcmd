#ifndef _EXEC_H
#define _EXEC_H 1

#include "banking.h"

int exec_cmd(char* command);

/**
 * Runs one Force Command shell command line **synchronously** and returns its
 * error level.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `command` | `char*` | A full command line exactly as typed at the FC prompt: `"DIR DSK1."`, `"MYPROG arg1"`, `"X = 5"`, even `"IF ... THEN ..."`. `$VAR` substitution and shell preprocessing apply. Truncated to 255 characters. |
 *
 * **Returns:** the shell's result value for the command: `0` on success,
 * non-zero error level otherwise (a launched executable's own exit status flows
 * through). A non-zero result also makes the shell print `error result: N` --
 * suppress that by ending the child normally or accepting the banner.
 *
 * **Details:**
 *
 * - The command runs nested inside your process: built-in commands execute
 *   directly; executables are loaded into their own SAMS pages and run to
 *   completion before you resume.
 * - State changes made by the command (CD, variable assignments, PATH edits)
 *   persist in the shared shell environment after the call.
 * - Your code and data banks remain mapped; with SAMS present FC copies the
 *   command into a private buffer so upper memory can be safely repaged during
 *   the launch.
 * - ForceCommand's heap handle window cache is invalidated before returning,
 *   so SAMS heap handles remain valid across the launched command.
 */
DECLARE_BANKED(exec_cmd, BANK(0), int, bk_exec, (char* command), (command))

#endif

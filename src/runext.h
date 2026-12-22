#ifndef _RUN_EXT_H
#define _RUN_EXT_H 1

#include "banking.h"

int runExecutable(const char* ext);

DECLARE_BANKED(runExecutable, BANK(0), int, bk_runExecutable, (const char* ext), (ext))

/* Terminate the current executable without unwinding its call stack. */
void fc_exit(int status);
/**
 * Terminates your program and returns to Force Command.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `status` | `int` | Exit code reported to the shell. `0` = success; non-zero triggers the shell's `error result: N` message and may prompt extra environment restoration. |
 *
 * **Returns:** never.
 *
 * **Details:**
 *
 * - `fc_exit` is a **non-local exit**: it restores the stack pointer saved when
 *   the loader entered your program and jumps directly to the shell's resume
 *   point with `status` in the result register. Your `main` never "returns"
 *   through normal frames, and **no cleanup code after call sites runs** --
 *   release handles, close files, and restore mappings *before* calling it.
 * - Falling off the end of `main` is equivalent to `fc_exit` with your `return`
 *   value; use `fc_exit` for early exits from deep in the call stack.
 * - Calling `fc_exit` outside a program context (no executable launched) stops
 *   the machine in a spin loop -- it only works where FC's loader expected a
 *   return.
 *
 * ## See Also
 *
 * - [Variables API](var.md) -- sharing values with launched commands.
 * - [SAMS API](sams.md) -- what process teardown reclaims.
 */
DECLARE_BANKED_VOID(fc_exit, BANK(0), bk_fc_exit, (int status), (status))

#endif

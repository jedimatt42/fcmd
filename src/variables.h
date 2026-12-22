#ifndef _VARIABLES_H
#define _VARIABLES_H

#include "banking.h"

// Lets keep these odd numbers so null terminate makes even
#define MAX_VAR_NAME 11
#define MAX_VAR_VAL 81

// var_set() return statuses. VAR_OK is 0 so callers can test it as a boolean.
#define VAR_OK 0
#define VAR_ERR_INVALID_NAME 1
#define VAR_ERR_NAME_TOO_LONG 2
#define VAR_ERR_VALUE_TOO_LONG 3
#define VAR_ERR_ENV_FULL 4

// Copy the value of variable `name` into `buf`. `limit` is the size of `buf`,
// including the trailing NUL. Returns 1 when found and copied, 0 otherwise.
// The name is not modified. No pointer into the FC dictionary is returned.
int var_get(const char* name, char* buf, int limit);
// Create/update a variable, or remove it when `value` is NULL or empty.
// Returns a VAR_* status. It never prints; the caller reports errors.
int var_set(const char* name, const char* value);
void printVars();
void initSystemVars();

DECLARE_BANKED_VOID(initSystemVars, BANK(4), bk_initSystemVars, (), ())
/**
 * Looks up an environment variable and copies its value into the caller's
 * buffer.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `name` | `char*` | Variable name. **Case-insensitive**; the caller's buffer is not modified. Maximum length 11 characters. |
 * | `buf` | `char*` | Destination buffer for the NUL-terminated value. |
 * | `limit` | `int` | Capacity of `buf` in bytes, including the terminator. |
 *
 * **Returns:** `1` when the variable was found and copied, `0` when it is not
 * set (or the name/buffer/limit is invalid). Test it explicitly:
 *
 * ```c
 * if (var_get("PATH", buf, 128)) { term_puts(buf); }
 * ```
 *
 * **Details:**
 *
 * - The value is copied into your buffer; it remains valid independently of
 *   later `var_set`/dictionary changes.
 * - If the value is longer than `limit - 1`, it is truncated to fit.
 * - `buf[0]` is set to NUL before the lookup, so an unset variable leaves an
 *   empty string.
 */
DECLARE_BANKED(var_get, BANK(4), int, bk_vars_get, (const char* name, char* buf, int limit), (name, buf, limit))
/**
 * Creates or updates an environment variable.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `name` | `char*` | Variable name, 1..11 characters. Case is normalized to upper internally; the caller's buffer is not modified. |
 * | `value` | `char*` | New value, up to 81 characters. **`NULL` or an empty string deletes the variable.** |
 *
 * **Returns:** one of the `VAR_*` status codes:
 *
 * | Status | Value | Meaning |
 * | ------ | ----- | ------- |
 * | `VAR_OK` | `0` | The variable was set or removed. |
 * | `VAR_ERR_INVALID_NAME` | `1` | `name` is `NULL`. |
 * | `VAR_ERR_NAME_TOO_LONG` | `2` | The name exceeds 11 characters. |
 * | `VAR_ERR_VALUE_TOO_LONG` | `3` | The value exceeds 81 characters. |
 * | `VAR_ERR_ENV_FULL` | `4` | The environment dictionary cannot grow. |
 *
 * Test the result explicitly and report your own error:
 *
 * ```c
 * if (var_set("PATH", new_path) != VAR_OK) {
 *     term_puts("unable to update PATH\n");
 * }
 * ```
 *
 * **Details:**
 *
 * - `var_set` is quiet: it never prints to the terminal. The shell's `NAME=value`
 *   path prints the user-facing error messages.
 * - A rejected name or value makes **no change**; the previous value is kept.
 * - The store is **RAM-only**: assignments do not persist to TIPI or any config
 *   file and are lost on reboot.
 * - Setting persists into the shell environment after your program exits, so a
 *   program can leave variables behind for later commands (use deletion to clean
 *   up).
 * - `var_set("NAME", "value")` is equivalent to the shell line `NAME=value`.
 *
 * ## Common Variables
 *
 * | Name | Meaning |
 * | ---- | ------- |
 * | `PATH` | Semicolon-separated search path for executables (`;`-delimited -- parse with `str_token_next`). |
 * | `CLOCK` | Which clock device `time_get` uses (set at boot). |
 * | `WIDTH` | Console width override. |
 *
 * ## See Also
 *
 * - [Execution API](exec.md) -- commands see the same environment.
 * - [String API](str.md) -- parsing multi-value variables.
 */
DECLARE_BANKED(var_set, BANK(4), int, bk_vars_set, (const char* name, const char* value), (name, value))

#endif

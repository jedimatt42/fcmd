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
DECLARE_BANKED(var_get, BANK(4), int, bk_vars_get, (const char* name, char* buf, int limit), (name, buf, limit))
DECLARE_BANKED(var_set, BANK(4), int, bk_vars_set, (const char* name, const char* value), (name, value))

#endif
#ifndef _PARSING_H
#define _PARSING_H 1

#include "dsrutil.h"

#define PR_OPTIONAL 0x0000
#define PR_REQUIRED 0x0001
#define PR_WILDCARD 0x0002

int handleCommand(char * buffer);
int must_close_command(char* buffer);
int is_comment_line(char* buffer);
int parse_label(char* buffer, char* name, int limit);

void path_parse(char* str_in, struct DeviceServiceRoutine** dsr, char* buffer, int requirements);
int globMatches(char* filename);

#include "banking.h"

DECLARE_BANKED(handleCommand, BANK(10), int, bk_handleCommand, (char* buffer), (buffer))
DECLARE_BANKED(must_close_command, BANK(10), int, bk_must_close_command, (char* buffer), (buffer))
DECLARE_BANKED(is_comment_line, BANK(10), int, bk_is_comment_line, (char* buffer), (buffer))
DECLARE_BANKED(parse_label, BANK(10), int, bk_parse_label, (char* buffer, char* name, int limit), (buffer, name, limit))
/**
 * Parses a device-qualified path (the way Force Command shell commands do) into a
 * DSR reference plus a cleaned path string.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `str_in` | `char*` | Raw input; may contain trailing arguments -- the first space-delimited token is the path. **Modified in place** (must be writable RAM). |
 * | `dsr` | `struct DeviceServiceRoutine**` | Out: receives the found device, or 0 on failure. Defaults to the current DSR first. |
 * | `buffer` | `char*` | Out: device-qualified path (at least 256 bytes), e.g. `"DSK1.SUB.MYFILE.TXT"`. |
 * | `requirements` | `int` | Bit flags (`PR_*` constants), below. |
 *
 * **Returns:** nothing -- check `*dsr == 0` for failure.
 *
 * **Predefined constants:**
 *
 * | Constant | Value | Meaning |
 * | -------- | ----- | ------- |
 * | `PR_OPTIONAL` | 0 | No path given is fine: resolve to the current DSR and current path. |
 * | `PR_REQUIRED` | 1 | A path must be present; missing input yields `*dsr = 0`. |
 * | `PR_WILDCARD` | 2 | Split a trailing `.*`/`.EXT` glob off into FC's global filter (for DIR-style filtering). |
 *
 * **Details:** recognizes an optional 4-hex-digit CRU base prefix
 * (`"1100.DSK1.FILE"`), the special relative name `".."` (parent directory), and
 * falls back to treating the token as relative to the current path. No colon
 * syntax -- nested directories are expressed with dots (`"TIPI.GAMES.SAVE."`).
 */
DECLARE_BANKED_VOID(path_parse, BANK(10), bk_parsePathParam, (char* str_in, struct DeviceServiceRoutine** dsr, char* buffer, int requirements), (str_in, dsr, buffer, requirements))
DECLARE_BANKED(globMatches, BANK(10), int, bk_globMatches, (char* filename), (filename))

#endif

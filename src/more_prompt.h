#ifndef _more_prompt
#define _more_prompt 1

#include "banking.h"

void more_clear_prompt_line();
int more_prompt();

DECLARE_BANKED_VOID(more_clear_prompt_line, BANK(1), bk_more_clear_prompt_line, (), ())
DECLARE_BANKED(more_prompt, BANK(1), int, bk_more_prompt, (), ())

#endif

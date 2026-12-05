#ifndef _B17_HELP_VARS_H
#define _B17_HELP_VARS_H 1

#include "banking.h"

int moreHelpVars(char* tok);

DECLARE_BANKED(moreHelpVars, BANK(17), int, bk_moreHelpVars, (char* tok), (tok))

#endif

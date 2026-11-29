#ifndef _GPU_SCROLL_H
#define _GPU_SCROLL_H 1

#include "banking.h"

void gpu_scroll_text();
void fast_scrn_scroll_text();
void set_text_scroll();

DECLARE_BANKED_VOID(gpu_scroll_text, BANK(7), bk_gpu_scroll_text, (), ())
DECLARE_BANKED_VOID(set_text_scroll, BANK(7), bk_set_text_scroll, (), ())

#endif

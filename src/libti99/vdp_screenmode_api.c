#include "banks.h"
#define MYBANK BANK(17)

#include "banking.h"
#include "vdp.h"

DECLARE_BANKED_VOID(set_graphics, BANK(8), bk_set_graphics,
                    (int sprite_mode), (sprite_mode))
DECLARE_BANKED_VOID(set_text, BANK(8), bk_set_text, (), ())
DECLARE_BANKED_VOID(set_text80x30_color, BANK(8), bk_set_text80x30_color,
                    (), ())
DECLARE_BANKED_VOID(set_text80_height, BANK(8), bk_set_text80_height,
                    (int height), (height))
DECLARE_BANKED_VOID(set_text80_color, BANK(8), bk_set_text80_color,
                    (int height), (height))

int vdp_screenmode(int mode) {
    switch (mode) {
    case VDP_SCREENMODE_GRAPHICS:
        bk_set_graphics(VDP_SPR_8x8);
        break;
    case VDP_SCREENMODE_TEXT:
        bk_set_text();
        break;
    case VDP_SCREENMODE_TEXT80:
        bk_set_text80_height(24);
        break;
    case VDP_SCREENMODE_TEXT80X26:
        bk_set_text80_height(26);
        break;
    case VDP_SCREENMODE_TEXT80X24_ECM:
        bk_set_text80_color(24);
        break;
    case VDP_SCREENMODE_TEXT80X30:
        bk_set_text80x30_color();
        break;
    case VDP_SCREENMODE_TEXT80X48:
        bk_set_text80_color(48);
        break;
    case VDP_SCREENMODE_TEXT80X60:
        bk_set_text80_color(60);
        break;
    }
    return gUnblank;
}

#include "banks.h"
#define MYBANK BANK(16)

#include "graphics_internal.h"
#include "globals.h"

int gfx_get_info(struct GfxInformation* info) {
    if (!info) return GFX_ERR_INVALID;

    /*
     * The table addresses and screen size are live VDP state, not a property
     * of the last gfx_screen() call. ForceCommand's `height` command changes
     * the text layout without going through gfx_screen(), so the cached
     * addresses from the first gfx_get_info() go stale. In 80x48, for
     * example, the colour table moves from >1380 to >1800; a program that
     * still wrote attributes at the 80x60 address would overwrite the
     * character generator at >1000.
     */
    gfx_info.width = displayWidth;
    gfx_info.height = displayHeight;
    gfx_info.image_addr = gImage;
    gfx_info.pattern_addr = gPattern;
    gfx_info.color_addr = gColor;
    gfx_info.sprite_addr = gSprite;
    gfx_info.sprite_pattern_addr = gSpritePat;

    /*
     * Re-classify text layouts on every call so a `height` change is
     * reflected. Graphics and multicolor modes keep the mode information
     * cached by gfx_screen(); only their live table addresses are refreshed.
     */
    if (nTextFlags & (TEXT_WIDTH_40 | TEXT_WIDTH_80)) {
        int attrs = (nTextFlags & TEXT_FLAG_HAS_ATTRIBUTES) != 0;
        int f18a = (nTextFlags & TEXT_FLAG_IS_F18A) != 0;

        gfx_info.physical_width = displayWidth;
        gfx_info.physical_height = displayHeight;
        gfx_info.colors = 16;
        gfx_info.color_model = attrs ? GFX_COLOR_ATTRIBUTES : GFX_COLOR_INDEXED;
        gfx_info.capabilities = GFX_CAP_TEXT;
        if (displayWidth == 80 && attrs) {
            gfx_info.capabilities |= GFX_CAP_ATTRIBUTES | GFX_CAP_TILES |
                                     GFX_CAP_SPRITES | GFX_CAP_SPRITE_STATUS;
        }
        if (f18a) {
            gfx_info.capabilities |= GFX_CAP_F18A_GPU;
        }
        if (vdp_type == VDP_F18A) {
            gfx_info.capabilities |= GFX_CAP_PALETTE;
        }

        if (displayWidth == 40) {
            gfx_info.mode = GFX_MODE_TEXT40;
        } else if (!attrs) {
            gfx_info.mode = displayHeight == 24 ? GFX_MODE_TEXT80
                                                : GFX_MODE_TEXT80X26;
        } else if (displayHeight == 24) {
            gfx_info.mode = GFX_MODE_F18A_TEXT80X24;
        } else if (displayHeight == 48) {
            gfx_info.mode = GFX_MODE_F18A_TEXT80X48;
        } else if (displayHeight == 60) {
            gfx_info.mode = GFX_MODE_F18A_TEXT80X60;
        } else {
            gfx_info.mode = GFX_MODE_F18A_TEXT80X30;
        }

        gfx_info.display_page = 0;
        gfx_info.draw_page = 0;
        gfx_info.page_count = 1;
        gfx_info.sprite_count = (gfx_info.capabilities & GFX_CAP_SPRITES) ? 32 : 0;
    }

    gfx_info.vdp_type = vdp_info_type();
    gfx_info.isPal = pal;
    *info = gfx_info;
    return GFX_OK;
}

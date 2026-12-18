#include "banks.h"
#define MYBANK BANK(16)

#include "f18a_gpu.h"
#include "graphics_internal.h"
#include "detect_vdp.h"
#include "globals.h"
#include "terminal.h"
#include "vdp_internal.h"
#include "oem.h"

/*
 * Graphics modes overwrite the VDP pattern/name tables that held the text
 * character set, so the builtin ROM font must be restored when returning to a
 * text mode. Custom fonts are an explicit user action through the FONT
 * utility; screen setup must never perform disk I/O.
 */
static void reload_charset(void) {
    bk_defineChars();
}

/*
 * Same-bank helper (this module runs in BANK(16)); it is called only from the
 * mode setup routines below, so it does not need to be a banked call. Keeping
 * it local avoids passing nine arguments through the bank trampoline, which
 * cannot carry stack arguments (F7).
 */
static void gfx_set_mode_info(int mode, int width, int height, int physical_width,
                              int physical_height, int colors, int color_model,
                              int capabilities, int page_count) {
    if (VDP_IS_F18A(vdp_type)) {
        capabilities |= GFX_CAP_PALETTE | GFX_CAP_F18A_GPU;
    }
    gfx_info.vdp_type = vdp_info_type();
    gfx_info.isPal = pal;
    gfx_info.mode = mode;
    gfx_info.width = width;
    gfx_info.height = height;
    gfx_info.physical_width = physical_width;
    gfx_info.physical_height = physical_height;
    gfx_info.colors = colors;
    gfx_info.color_model = color_model;
    gfx_info.sprite_count = (capabilities & GFX_CAP_SPRITES) ? 32 : 0;
    gfx_info.display_page = 0;
    gfx_info.draw_page = 0;
    gfx_info.page_count = page_count;
    gfx_info.capabilities = capabilities;
    gfx_info.image_addr = gImage;
    gfx_info.pattern_addr = gPattern;
    gfx_info.color_addr = gColor;
    gfx_info.sprite_addr = gSprite;
    gfx_info.sprite_pattern_addr = gSpritePat;
    gfx_cursor_x = 0;
    gfx_cursor_y = 0;
}

static void set_resources(unsigned int pab, unsigned int buffer,
                          unsigned int file_buffer, unsigned int size) {
    bk_vdp_screen_mode_changed_ex(VDP_SCREENMODE_GRAPHICS, pab, buffer,
                                  file_buffer, size);
}

static void gfx_vdp_memset(unsigned int address, int value, int count) {
    gfx_vdp_set_address(address, 1);
    while (count--) VDPWD = value;
}

/*
 * Large graphics clears can use the F18A GPU BLKCPY fill, which repeats a
 * byte at GPU speed instead of spending one CPU store per byte. Graphics
 * modes expect the F18A to be locked, so restore the lock after the fill.
 */
static void gfx_fill_fast(unsigned int address, int value, int count) {
    if (count >= 24 && bk_vdp_fill_fast(address, value, count)) {
        VDP_SET_REGISTER(0x39, 0x00);
        return;
    }
    gfx_vdp_memset(address, value, count);
}

/*
 * Graphics II / Multicolor need a unique pattern (name table) entry per screen
 * cell. The name table is filled with 0..255 repeated, matching the VDP's
 * automatic selection of the three 2K pattern banks (the "three repeats" trick).
 */
static void init_bitmap_names(unsigned int address) {
    int i;
    gfx_vdp_set_address(address, 1);
    for (i = 0; i < 768; i++) {
        VDPWD = (unsigned char)i;
    }
}

static void set_tms_registers(int mode1, int mode0, int sit, int ct,
                              int pdt, int sal, int sdt) {
    VDP_SET_REGISTER(VDP_REG_MODE1, VDP_MODE1_16K);
    VDP_SET_REGISTER(VDP_REG_MODE0, mode0);
    VDP_SET_REGISTER(VDP_REG_SIT, sit);
    VDP_SET_REGISTER(VDP_REG_CT, ct);
    VDP_SET_REGISTER(VDP_REG_PDT, pdt);
    VDP_SET_REGISTER(VDP_REG_SAL, sal);
    VDP_SET_REGISTER(VDP_REG_SDT, sdt);
    VDP_SET_REGISTER(VDP_REG_COL, (gfx_foreground << 4) | gfx_background);
    VDP_SET_REGISTER(VDP_REG_MODE1, mode1);
    VDP_REG1_KSCAN_MIRROR = mode1;
}

static void clear_graphics1(void) {
    gfx_fill_fast(gImage, 0, 768);
    gfx_fill_fast(gColor, (gfx_foreground << 4) | gfx_background, 32);
    gfx_fill_fast(gSprite, 208, 128);
}

/*
 * Multicolor uses a different scheme from Graphics II. A pattern name selects an
 * 8-byte pattern, and only bytes (char_row & 3)*2 and +1 are displayed for that
 * row; so each pattern serves four rows and names are made unique per four-row
 * group with ((char_row>>2)<<5 | char_col).
 */
static void init_multicolor_names(unsigned int address) {
    int i;
    gfx_vdp_set_address(address, 1);
    for (i = 0; i < 768; i++) {
        int row = i >> 5;
        int col = i & 31;
        VDPWD = (unsigned char)(((row >> 2) << 5) | col);
    }
}

static void clear_bitmap(void) {
    gfx_fill_fast(gPattern, 0, 0x1800);
    init_bitmap_names(gImage);
    gfx_fill_fast(gColor, (gfx_foreground << 4) | gfx_background, 0x1800);
    if (gSprite) gfx_fill_fast(gSprite, 208, 128);
}

static void clear_multicolor(void) {
    gfx_fill_fast(gPattern, (gfx_background << 4) | gfx_background, 0x800);
    init_multicolor_names(gImage);
    gfx_fill_fast(gSprite, 208, 128);
}

static unsigned int bitmap_bytes(void) {
    if (gfx_info.mode == GFX_MODE_GRAPHICS7 || bk_gfx_is_yjk_mode(gfx_info.mode)) {
        return (unsigned int)gfx_info.width * gfx_info.height;
    }
    if (gfx_info.mode == GFX_MODE_GRAPHICS5) {
        return (unsigned int)(gfx_info.width >> 2) * gfx_info.height;
    }
    return (unsigned int)(gfx_info.width >> 1) * gfx_info.height;
}

static unsigned char packed_color(int color) {
    if (gfx_info.mode == GFX_MODE_GRAPHICS5) {
        color &= 3;
        return (unsigned char)((color << 6) | (color << 4) |
                               (color << 2) | color);
    }
    if (gfx_info.mode == GFX_MODE_GRAPHICS4 ||
        gfx_info.mode == GFX_MODE_GRAPHICS6) {
        return (unsigned char)((color << 4) | color);
    }
    return (unsigned char)color;
}

static void clear_yamaha(void) {
    gfx_vdp_memset(gImage, packed_color(gfx_background), bitmap_bytes());
}

static int setup_graphics1(int flags) {
    set_tms_registers(VDP_MODE1_16K | VDP_MODE1_UNBLANK |
                      VDP_MODE1_INT | gfx_sprite_mode, 0, 0, 0x0e, 1, 6, 1);
    gUnblank = VDP_MODE1_16K | VDP_MODE1_UNBLANK |
               VDP_MODE1_INT | gfx_sprite_mode;
    gImage = 0;
    gColor = 0x380;
    gPattern = 0x800;
    gSprite = 0x300;
    gSpritePat = 0x800;
    nTextFlags = TEXT_WIDTH_32;
    displayWidth = 32;
    displayHeight = 24;
    clear_graphics1();
    // Optional: load the standard character set into the pattern table so
    // term_puts()/tui_* can write uppercase text using the character tiles.
    // Games with their own font pass flags without GFX_SCREEN_LOAD_FONT.
    if (flags & GFX_SCREEN_LOAD_FONT) {
        reload_charset();
    }
    set_resources(0x3a00, 0x2800, 0x2900, 0x0c00);
    gfx_set_mode_info(GFX_MODE_GRAPHICS1, 32, 24, 256, 192, 16,
                         GFX_COLOR_INDEXED, GFX_CAP_TILES | GFX_CAP_SPRITES |
                         GFX_CAP_SPRITE_STATUS, 1);
    return GFX_OK;
}

static int setup_text40(void) {
    bk_vdp_screenmode(VDP_SCREENMODE_TEXT);
    displayWidth = 40;
    displayHeight = 24;
    gfx_set_mode_info(GFX_MODE_TEXT40, 40, 24, 40, 24, 16,
                         GFX_COLOR_INDEXED, GFX_CAP_TEXT, 1);
    reload_charset();
    bk_term_cls();
    return GFX_OK;
}

static int setup_graphics2(void) {
    // Pattern 0x0000-0x17FF, sprite patterns 0x1800-0x1FFF,
    // color 0x2000-0x37FF, name 0x3800-0x3AFF, file buffer 0x3B00-0x3CFF,
    // parameter buffer 0x3D00-0x3DFF, PAB 0x3E00-0x3EFF, GPU mailbox
    // 0x3F00-0x3F2F, GPU staging 0x3F30-0x3F7F, sprite attributes 0x3F80.
    // This keeps the F18A/PICO9918 GPU workspace clear of every table.
    set_tms_registers(VDP_MODE1_16K | VDP_MODE1_UNBLANK |
                      VDP_MODE1_INT | gfx_sprite_mode, VDP_MODE0_BITMAP,
                      0x0e, 0xff, 3, 0x7f, 3);
    gUnblank = VDP_MODE1_16K | VDP_MODE1_UNBLANK |
               VDP_MODE1_INT | gfx_sprite_mode;
    gImage = 0x3800;
    gColor = 0x2000;
    gPattern = 0;
    gSprite = 0x3f80;
    gSpritePat = 0x1800;
    nTextFlags = TEXT_FLAG_IS_BITMAPPED;
    displayWidth = 256;
    displayHeight = 192;
    clear_bitmap();
    set_resources(0x3e00, 0x3d00, 0x3b00, 0x0200);
    gfx_set_mode_info(GFX_MODE_GRAPHICS2, 256, 192, 256, 192, 16,
                         GFX_COLOR_INDEXED, GFX_CAP_PIXELS | GFX_CAP_LINES |
                         GFX_CAP_CIRCLES | GFX_CAP_PAINT | GFX_CAP_SPRITES |
                         GFX_CAP_SPRITE_STATUS, 1);
    return GFX_OK;
}

static int setup_multicolor(void) {
    // Pattern 0x0000-0x07FF, name 0x0800-0x0AFF, sprite attributes 0x1B00,
    // sprite patterns 0x1000-0x17FF (color table unused).
    set_tms_registers(VDP_MODE1_16K | VDP_MODE1_UNBLANK | VDP_MODE1_INT |
                      VDP_MODE1_MULTI | gfx_sprite_mode, 0, 2, 0, 0, 0x36, 2);
    gUnblank = VDP_MODE1_16K | VDP_MODE1_UNBLANK | VDP_MODE1_INT |
               VDP_MODE1_MULTI | gfx_sprite_mode;
    gImage = 0x800;
    gColor = 0;
    gPattern = 0;
    gSprite = 0x1b00;
    gSpritePat = 0x1000;
    nTextFlags = TEXT_FLAG_IS_MULTICOLOR;
    displayWidth = 64;
    displayHeight = 48;
    clear_multicolor();
    set_resources(0x3b00, 0x2800, 0x2900, 0x0c00);
    gfx_set_mode_info(GFX_MODE_MULTICOLOR, 64, 48, 256, 192, 16,
                         GFX_COLOR_INDEXED, GFX_CAP_PIXELS | GFX_CAP_LINES |
                         GFX_CAP_CIRCLES | GFX_CAP_PAINT | GFX_CAP_SPRITES |
                         GFX_CAP_SPRITE_STATUS, 1);
    return GFX_OK;
}

static int setup_text80_height(int mode, int height, int vdp_mode) {
    bk_vdp_screenmode(vdp_mode);
    displayWidth = 80;
    displayHeight = height;
    gfx_set_mode_info(mode, 80, height, 80, height, 16, GFX_COLOR_INDEXED,
                         GFX_CAP_TEXT, 1);
    reload_charset();
    bk_term_cls();
    return GFX_OK;
}

static int setup_text80(void) {
    return setup_text80_height(GFX_MODE_TEXT80, 24,
                               VDP_SCREENMODE_TEXT80);
}

static int setup_text80x26(void) {
    return setup_text80_height(GFX_MODE_TEXT80X26, 26,
                               VDP_SCREENMODE_TEXT80X26);
}

static int setup_text80_color(int mode, int height, int vdp_mode) {
    bk_vdp_screenmode(vdp_mode);
    displayWidth = 80;
    displayHeight = height;
    gfx_set_mode_info(mode, 80, height, 80, height, 16,
                         GFX_COLOR_ATTRIBUTES, GFX_CAP_TEXT | GFX_CAP_ATTRIBUTES |
                         GFX_CAP_TILES | GFX_CAP_SPRITES | GFX_CAP_SPRITE_STATUS |
                         GFX_CAP_F18A_GPU,
                         1);
    reload_charset();
    bk_term_cls();
    return GFX_OK;
}

static int setup_text80x30(void) {
    return setup_text80_color(GFX_MODE_F18A_TEXT80X30, 30,
                              VDP_SCREENMODE_TEXT80X30);
}

static int setup_f18a_text80x24(void) {
    return setup_text80_color(GFX_MODE_F18A_TEXT80X24, 24,
                              VDP_SCREENMODE_TEXT80X24_ECM);
}

static int setup_text80x48(void) {
    return setup_text80_color(GFX_MODE_F18A_TEXT80X48, 48,
                              VDP_SCREENMODE_TEXT80X48);
}

static int setup_text80x60(void) {
    return setup_text80_color(GFX_MODE_F18A_TEXT80X60, 60,
                              VDP_SCREENMODE_TEXT80X60);
}

static int setup_yamaha_bitmap(int mode, int flags) {
    int mode0;
    int width;
    int height = 212;
    int colors;
    int color_model;
    int page_count = 1;
    unsigned int buffer;
    unsigned int file_buffer;
    unsigned int file_buffer_size;
    int sit = 0x1f;
    int sprite_attr = 0;
    int sprite_pattern = 0;
    int capabilities = GFX_CAP_PIXELS | GFX_CAP_LINES | GFX_CAP_CIRCLES |
                       GFX_CAP_PAINT | GFX_CAP_COPY;
    if (flags) return GFX_ERR_UNSUPPORTED;
    switch (mode) {
    case GFX_MODE_GRAPHICS3:
        gImage = 0x1800;
        gColor = 0x2000;
        gPattern = 0;
        mode0 = 4; width = 256; height = 192; colors = 16;
        color_model = GFX_COLOR_INDEXED;
        buffer = 0x1c00; file_buffer = 0x1e00; file_buffer_size = 0x200;
        capabilities &= ~GFX_CAP_COPY;
        break;
    case GFX_MODE_GRAPHICS4:
        mode0 = 6; width = 256; colors = 16;
        color_model = GFX_COLOR_INDEXED;
        buffer = 0xef00; file_buffer = 0xf000; file_buffer_size = 0xe00;
        page_count = 2; capabilities |= GFX_CAP_PAGES;
        sprite_attr = 0xf4; sprite_pattern = 0x0e;
        capabilities |= GFX_CAP_SPRITES | GFX_CAP_SPRITE_STATUS;
        break;
    case GFX_MODE_GRAPHICS5:
        mode0 = 8; width = 512; colors = 4;
        color_model = GFX_COLOR_INDEXED;
        buffer = 0xef00; file_buffer = 0xf000; file_buffer_size = 0xe00;
        page_count = 2; capabilities |= GFX_CAP_PAGES;
        sprite_attr = 0xf4; sprite_pattern = 0x0e;
        capabilities |= GFX_CAP_SPRITES | GFX_CAP_SPRITE_STATUS;
        break;
    case GFX_MODE_GRAPHICS6:
        mode0 = 10; width = 512; colors = 16;
        color_model = GFX_COLOR_INDEXED;
        buffer = 0xd500; file_buffer = 0xd600; file_buffer_size = 0x2600;
        sprite_attr = 0xf8; sprite_pattern = 0x1e;
        break;
    case GFX_MODE_GRAPHICS7:
        mode0 = 14; width = 256; colors = 256;
        color_model = GFX_COLOR_DIRECT;
        buffer = 0xd500; file_buffer = 0xd600; file_buffer_size = 0x2600;
        sprite_attr = 0xf8; sprite_pattern = 0x1e;
        break;
    default:
        return GFX_ERR_INVALID;
    }
    VDP_SET_REGISTER(VDP_REG_MODE1, VDP_MODE1_TEXT);
    VDP_SET_REGISTER(VDP_REG_MODE0, mode0);
    int mode1 = VDP_MODE1_UNBLANK | VDP_MODE1_INT |
                (gfx_sprite_mode & (VDP_MODE1_SPRMODE16x16 | VDP_MODE1_SPRMAG));
    VDP_SET_REGISTER(VDP_REG_MODE1, mode1);
    // KSCAN restores VDP register 1 from here on keypress; keep it in sync so a
    // keypress in a graphics mode cannot switch the mode back.
    VDP_REG1_KSCAN_MIRROR = mode1;
    if (mode == GFX_MODE_GRAPHICS3) {
        VDP_SET_REGISTER(VDP_REG_SIT, 6);
        VDP_SET_REGISTER(VDP_REG_CT, 0xff);
        VDP_SET_REGISTER(VDP_REG_PDT, 3);
    } else {
        VDP_SET_REGISTER(VDP_REG_SIT, sit);
        VDP_SET_REGISTER(VDP_REG_CT, 0);
        VDP_SET_REGISTER(VDP_REG_PDT, 0);
    }
    VDP_SET_REGISTER(VDP_REG_SAL, sprite_attr);
    VDP_SET_REGISTER(VDP_REG_SDT, sprite_pattern);
    VDP_SET_REGISTER(8, 8);
    VDP_SET_REGISTER(9, height == 212 ? 0x80 : 0);
    VDP_SET_REGISTER(VDP_REG_COL, gfx_border & 0x0f);
    gUnblank = mode1;
    if (mode != GFX_MODE_GRAPHICS3) {
        gImage = 0;
        gPattern = 0;
        gColor = 0;
    }
    gSprite = sprite_attr == 0 ? 0 :
              (mode == GFX_MODE_GRAPHICS4 || mode == GFX_MODE_GRAPHICS5 ?
               0x7a00 : 0xfc00);
    gSpritePat = sprite_pattern == 0 ? 0 :
                 (mode == GFX_MODE_GRAPHICS4 || mode == GFX_MODE_GRAPHICS5 ?
                  0x7000 : 0xf000);
    nTextFlags = TEXT_FLAG_IS_BITMAPPED;
    displayWidth = width;
    displayHeight = height;
    gfx_set_mode_info(mode, width, height, width, height, colors,
                         color_model, capabilities, page_count);
    if (mode == GFX_MODE_GRAPHICS3) clear_bitmap();
    else clear_yamaha();
    if (gSprite) gfx_vdp_memset(gSprite, 208, 128);
    set_resources(mode == GFX_MODE_GRAPHICS3 ? 0x1d00 :
                  (mode == GFX_MODE_GRAPHICS6 || mode == GFX_MODE_GRAPHICS7 ?
                   0xd400 : 0xec00),
                  buffer, file_buffer, file_buffer_size);
    return GFX_OK;
}

static int setup_yjk(int mode, int flags) {
    int result = setup_yamaha_bitmap(GFX_MODE_GRAPHICS7, flags);
    if (result != GFX_OK) return result;
    VDP_SET_REGISTER(25, mode == GFX_MODE_YJK_YAE ? 0x18 : 0x08);
    gfx_info.mode = mode;
    gfx_info.colors = 0;
    gfx_info.color_model = GFX_COLOR_YJK;
    gfx_info.capabilities |= GFX_CAP_YJK;
    return GFX_OK;
}

int gfx_setup_mode(int mode, int sprite_mode, int flags) {
    (void)sprite_mode;
    GFX_VDP_GUARD();
    // The console screen-blank timeout (counted by the console ISR) is not a
    // feature we want in any mode; an odd value can never reach zero.
    VDP_SCREEN_TIMEOUT = 1;
    if (vdp_type == VDP_9938 || vdp_type == VDP_9958) {
        VDP_SET_REGISTER(0x0e, 0);
    }
    // The F18A is locked by gfx_screen() before dispatch; mode setup routines
    // are responsible for unlocking it again if they need enhanced registers.
    if (mode == GFX_MODE_TEXT40 || mode == GFX_MODE_TEXT80 ||
        mode == GFX_MODE_TEXT80X26 ||
        mode == GFX_MODE_F18A_TEXT80X24 ||
        mode == GFX_MODE_F18A_TEXT80X30 ||
        mode == GFX_MODE_F18A_TEXT80X48 ||
        mode == GFX_MODE_F18A_TEXT80X60) {
        // text setups install their own vdpchar/scrn_scroll
        int result;
        if (mode == GFX_MODE_TEXT40) result = setup_text40();
        else if (mode == GFX_MODE_TEXT80) result = setup_text80();
        else if (mode == GFX_MODE_TEXT80X26) result = setup_text80x26();
        else if (mode == GFX_MODE_F18A_TEXT80X24) result = setup_f18a_text80x24();
        else if (mode == GFX_MODE_F18A_TEXT80X30) result = setup_text80x30();
        else if (mode == GFX_MODE_F18A_TEXT80X48) result = setup_text80x48();
        else result = setup_text80x60();
        if (result == GFX_OK) {
            // The F18A lock/reboot at gfx_screen entry resets VR7; re-apply the
            // active text colors so the mode is visible before gfx_color is
            // called (TEXT80 was blank on the F18A without this).
            VDP_SET_REGISTER(VDP_REG_COL,
                             (gfx_foreground << 4) | gfx_background);
        }
        return result;
    }
    // Graphics modes: use the default character writer (GRAPHICS1 displays tile
    // text through it), disable scrolling, and keep the console ISR from doing
    // screen timeout / sprite motion / sound-list processing.
    vdpchar = vdpchar_default;
    scrn_scroll = scrn_scroll_none;
    VDP_INT_CTRL = VDP_INT_CTRL_DISABLE_ALL;
    /*
     * Install or verify the F18A/PICO9918 GPU base for every graphics mode
     * that has a setup routine. The staging and boot areas are reserved in
     * all layouts, including Graphics 2. Graphics modes expect the F18A
     * locked after setup.
     */
    if (VDP_IS_F18A(vdp_type)) {
        bk_f18a_gpu_init();
        VDP_SET_REGISTER(0x39, 0x00);
    }
    if (mode == GFX_MODE_GRAPHICS1) return setup_graphics1(flags);
    if (mode == GFX_MODE_GRAPHICS2) return setup_graphics2();
    if (mode == GFX_MODE_MULTICOLOR) return setup_multicolor();
    if (bk_gfx_is_yjk_mode(mode)) return setup_yjk(mode, flags);
    return setup_yamaha_bitmap(mode, flags);
}

int gfx_clear_mode(int color) {
    GFX_VDP_GUARD();
    if (bk_gfx_is_text_mode(gfx_info.mode)) {
        bk_term_cls();
        return GFX_OK;
    }
    if (gfx_info.mode == GFX_MODE_GRAPHICS1) {
        gfx_background = color;
        clear_graphics1();
    } else if (gfx_info.mode == GFX_MODE_GRAPHICS2 ||
               gfx_info.mode == GFX_MODE_GRAPHICS3) {
        gfx_background = color;
        clear_bitmap();
    } else if (gfx_info.mode == GFX_MODE_MULTICOLOR) {
        gfx_background = color;
        clear_multicolor();
    } else if (bk_gfx_is_yjk_mode(gfx_info.mode)) {
        return GFX_ERR_UNSUPPORTED;
    } else {
        gfx_fill_fast(gImage, packed_color(color), bitmap_bytes());
    }
    return GFX_OK;
}

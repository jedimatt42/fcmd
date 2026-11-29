#include "banks.h"
#define MYBANK BANK(8)

#include "vdp.h"
#include "vdp_internal.h"
#include "f18a_gpu.h"
#include "gpu_scroll.h"
#include "graphics.h"
#include "detect_vdp.h"

// TODO: text modes should not rely on conio support if possible...

extern unsigned int conio_scrnCol; // conio_bgcolor.c
extern unsigned int displayWidth;  // globals.c
extern unsigned int displayHeight; // globals.c

static void vdpchar80color(int pAddr, int ch) {
    VDP_SET_ADDRESS_WRITE(pAddr);
    VDPWD=ch;
    VDP_SET_ADDRESS_WRITE(pAddr-gImage+gColor);
    VDPWD=conio_scrnCol;
}

void fast_scrn_scroll_text() {
    // Use the F18A's built-in BLKCPY routine for the row moves and fills.
    bk_gpu_scroll_text();
}

struct Text80Layout {
    unsigned int image;
    unsigned int sprite;
    unsigned int pattern;
    unsigned int sprite_pattern;
    unsigned int color;
};

// Index 0=24 rows, 1=30, 2=48, 3=60.
static const struct Text80Layout text80_layouts[4] = {
    { 0x0000, 0x0A00, 0x1000, 0x0800, 0x1800 },
    { 0x0000, 0x0A00, 0x1000, 0x0800, 0x1800 },
    { 0x0000, 0x0F00, 0x1000, 0x1000, 0x1800 },
    { 0x0000, 0x1300, 0x2800, 0x2800, 0x1380 }
};

void set_text80_color(int height)
{
    int x = set_text80_color_raw(height);
    VDP_SET_REGISTER(VDP_REG_MODE1, x);
    VDP_REG1_KSCAN_MIRROR = x;
    if (height == 30) {
        vdp_screen_mode_changed(VDP_SCREENMODE_TEXT80X30);
    } else if (height == 48) {
        vdp_screen_mode_changed(VDP_SCREENMODE_TEXT80X48);
    } else if (height == 60) {
        vdp_screen_mode_changed(VDP_SCREENMODE_TEXT80X60);
    } else {
        vdp_screen_mode_changed(VDP_SCREENMODE_TEXT80);
    }
}

void set_text80x30_color(void)
{
    set_text80_color(30);
}

// requires F18A!! height is 24, 30, 48, or 60.
// 48/60 rows use the PICO9918 M5 bit (R0 bit 3) and need more VRAM than the
// 24/30-row layouts, so the tables are repositioned per height.
int set_text80_color_raw(int height) {
    int rows;
    int layout = 0;
    int mode0 = VDP_MODE0_80COL;
    int flags = TEXT_FLAG_IS_F18A | TEXT_FLAG_HAS_ATTRIBUTES | TEXT_WIDTH_80;

    // unlock the F18A (should be done before setting the mode)
    unlock_f18a();

    if (height == 30) {
        rows = 30;
        layout = 1;
        flags |= TEXT_HEIGHT_30;
    } else if (height == 48) {
        rows = 48;
        layout = 2;
        mode0 |= 0x08; // PICO9918 M5: 48 rows at 1x vertical scaling
        flags |= TEXT_HEIGHT_48;
    } else if (height == 60) {
        rows = 60;
        layout = 3;
        mode0 |= 0x08; // PICO9918 M5: 60 rows at 1x vertical scaling
        flags |= TEXT_HEIGHT_60;
    } else {
        height = 24;
        rows = 24;
        flags |= TEXT_HEIGHT_24;
    }

    nTextRow = 80 * (rows - 1);
    nTextEnd = (80 * rows) - 1;
    nTextPos = nTextRow;
    nTextFlags = flags;
    displayWidth = 80;
    displayHeight = rows;

    int unblank = VDP_MODE1_16K | VDP_MODE1_UNBLANK | VDP_MODE1_TEXT | VDP_MODE1_INT | VDP_MODE1_SPRMODE16x16;

    // 24/30 rows: text 0x0000, sprite attr 0x0A00, font 0x1000,
    // sprite patterns 0x0800, attributes 0x1800.
    // 48 rows: text 0x0000-0x0EFF, sprite attr 0x0F00, font/sprite
    // patterns 0x1000, attributes 0x1800-0x26FF. Sprites share the font
    // pattern table because the 48-row name table covers 0x0800.
    // 60 rows: text 0x0000-0x12BF, sprite attr 0x1300, attributes
    // 0x1380-0x263F, font/sprite patterns 0x2800-0x2FFF.
    const struct Text80Layout* l = &text80_layouts[layout];
    gImage = l->image;
    gSprite = l->sprite;
    gPattern = l->pattern;
    gSpritePat = l->sprite_pattern;
    gColor = l->color;

    VDP_SET_REGISTER(VDP_REG_MODE0, mode0);
    VDP_SET_REGISTER(VDP_REG_MODE1, VDP_MODE1_16K | VDP_MODE1_TEXT | VDP_MODE1_SPRMODE16x16);
    // R49 bit 6 selects 30 rows; combined with M5 it selects 60 rows.
    VDP_SET_REGISTER(0x31, (height == 30 || height == 60) ? 0x40 : 0x00);
    VDP_SET_REGISTER(0x32, 0x02); // set Position-based tile attributes
    VDP_SET_REGISTER(VDP_REG_SIT, gImage >> 10);
    VDP_SET_REGISTER(VDP_REG_PDT, gPattern >> 11);
    VDP_SET_REGISTER(VDP_REG_CT, gColor >> 6);
    VDP_SET_REGISTER(VDP_REG_SAL, gSprite >> 7);
    VDP_SET_REGISTER(VDP_REG_SDT, gSpritePat >> 11);
    VDP_SET_REGISTER(24 /* palette select */, 0x00);

    vdpchar = vdpchar80color;

    // set_text_scroll() turns sprites off when it installs the GPU scroll.
    vdpmemset(gSprite, 0xd0, 128);
    vdpmemset(gColor, conio_scrnCol, nTextEnd + 1);

    gUnblank = unblank;
    return unblank;
}

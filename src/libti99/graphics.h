#ifndef FORCECOMMAND_GRAPHICS_H
#define FORCECOMMAND_GRAPHICS_H 1

#include "banking.h"

/* High-level graphics modes. Values are an internal ABI detail. */
#define GFX_MODE_GRAPHICS1       0
#define GFX_MODE_TEXT40          1
#define GFX_MODE_GRAPHICS2       2
#define GFX_MODE_BITMAP          GFX_MODE_GRAPHICS2
#define GFX_MODE_MULTICOLOR      3
#define GFX_MODE_GRAPHICS3       4
#define GFX_MODE_GRAPHICS4       5
#define GFX_MODE_GRAPHICS5       6
#define GFX_MODE_GRAPHICS6       7
#define GFX_MODE_GRAPHICS7       8
#define GFX_MODE_TEXT80          9  /* Standard V9938/V9958 80x24, no F18A ECM. */
#define GFX_MODE_YJK_YAE         10
#define GFX_MODE_YJK_RGB         11
#define GFX_MODE_YJK             12
#define GFX_MODE_F18A_TEXT80X30  13
/* F18A attribute text layouts, using F18A ECM. */
#define GFX_MODE_F18A_TEXT80X24  14
#define GFX_MODE_F18A_TEXT80X48  15
#define GFX_MODE_F18A_TEXT80X60  16
/* Standard V9938/V9958 80x26 Text80, without F18A ECM. */
#define GFX_MODE_TEXT80X26       17

/* Screen setup flags. */
#define GFX_SCREEN_INTERLACED    0x0001
#define GFX_SCREEN_LOAD_FONT     0x0002  /* GRAPHICS1: load the ROM font into the pattern table */

/* Sprite setup values. */
#define GFX_SPRITE_8X8           0x00
#define GFX_SPRITE_8X8_MAG       0x01
#define GFX_SPRITE_16X16         0x02
#define GFX_SPRITE_16X16_MAG     0x03

/* Return values. */
#define GFX_OK                   0
#define GFX_ERR_INVALID          -1
#define GFX_ERR_UNSUPPORTED      -2
#define GFX_ERR_WRONG_MODE       -3
#define GFX_ERR_RANGE            -4
#define GFX_ERR_BUSY             -5
#define GFX_ERR_NO_VRAM          -6

/* Capability bits reported by GfxInformation. */
#define GFX_CAP_TEXT             0x0001
#define GFX_CAP_TILES            0x0002
#define GFX_CAP_PIXELS           0x0004
#define GFX_CAP_LINES            0x0008
#define GFX_CAP_CIRCLES          0x0010
#define GFX_CAP_PAINT            0x0020
#define GFX_CAP_COPY             0x0040
#define GFX_CAP_PAGES            0x0080
#define GFX_CAP_PALETTE          0x0100
#define GFX_CAP_SPRITES          0x0200
#define GFX_CAP_SPRITE_STATUS    0x0400
#define GFX_CAP_YJK              0x0800
#define GFX_CAP_ATTRIBUTES       0x1000
#define GFX_CAP_F18A_GPU         0x2000  /* built-in GPU BLKCPY/catalog API */

/* Color models. */
#define GFX_COLOR_INDEXED        0
#define GFX_COLOR_DIRECT         1
#define GFX_COLOR_YJK            2
#define GFX_COLOR_ATTRIBUTES     3

/* Drawing operators and styles. */
#define GFX_OP_PSET              0
#define GFX_OP_PRESET            1
#define GFX_OP_AND               2
#define GFX_OP_OR                3
#define GFX_OP_XOR               4
#define GFX_LINE_NORMAL          0x00
#define GFX_LINE_BOX             0x01
#define GFX_LINE_FILL            0x02
#define GFX_COLOR_DEFAULT        -1

#define GFX_RGB(r, g, b) \
    ((((r) & 0x0f) << 8) | (((g) & 0x0f) << 4) | ((b) & 0x0f))

struct GfxInformation {
    int isPal;
    int vdp_type;
    int mode;
    int width;
    int height;
    int physical_width;
    int physical_height;
    int colors;
    int color_model;
    int sprite_count;
    int display_page;
    int draw_page;
    int page_count;
    int capabilities;
    unsigned int image_addr;
    unsigned int pattern_addr;
    unsigned int color_addr;
    unsigned int sprite_addr;
    unsigned int sprite_pattern_addr;
};

struct GfxSpriteStatus {
    int collision;
    int fifth_sprite;
    int overflow;
};

/*
 * Parameter block for gfx_copy. Passed by pointer so the call stays within
 * the seven register arguments the banked-call ABI supports.
 */
struct GfxCopy {
    int source_page;
    int destination_page;
    int x1;
    int y1;
    int x2;
    int y2;
    int destination_x;
    int destination_y;
    int op;
};

int gfx_screen(int mode, int sprite_mode, int flags);
int gfx_get_info(struct GfxInformation* info);
int gfx_color(int foreground, int background, int border);
int gfx_set_page(int display_page, int draw_page);
int gfx_set_cursor(int x, int y);
int gfx_get_cursor(int* x, int* y);
int gfx_clear(int color);
int gfx_pset(int x, int y, int color, int op);
int gfx_preset(int x, int y, int color, int op);
int gfx_point(int x, int y, int* color);
int gfx_line(int x1, int y1, int x2, int y2, int color, int style, int op);
int gfx_circle(int center_x, int center_y, int radius, int color, int op);
int gfx_ellipse(int center_x, int center_y, int radius_x, int radius_y,
                int color, int op);
int gfx_paint(int x, int y, int color, int border_color, int op);
int gfx_draw(const char* commands, int color, int op);
int gfx_copy(const struct GfxCopy* args);
int gfx_pattern_define(int pattern, const unsigned char* data, int bytes);
int gfx_tile(int x, int y, int pattern, int color);
int gfx_sprite_pattern(int pattern, const unsigned char* data, int bytes);
int gfx_sprite(int number, int pattern, int color, int x, int y);
int gfx_sprite_loc(int number, int x, int y);
int gfx_sprite_color(int number, int color);
int gfx_sprite_pattern_index(int number, int pattern);
int gfx_sprite_hide(int number);
int gfx_sprite_enable(int enabled);
int gfx_sprite_status(struct GfxSpriteStatus* status);
int gfx_palette_set(int index, int red, int green, int blue);

/**
 * Selects a display mode, reprogramming the VDP and relocating FC's internal VDP
 * buffers.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `mode` | `int` | A `GFX_MODE_*` constant. |
 * | `sprite_mode` | `int` | One of `GFX_SPRITE_*` (0..3) -- required even in modes without sprites. |
 * | `flags` | `int` | `GFX_SCREEN_*` bits or 0. Any non-zero flag currently fails with `GFX_ERR_UNSUPPORTED` (interlaced is not implemented). |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_INVALID` (bad `sprite_mode`), or
 * `GFX_ERR_UNSUPPORTED` (mode not available on the detected VDP;
 * `GFX_MODE_F18A_TEXT80X24/30/48/60` without 16x16 sprites; any flags set).
 *
 * **Details:**
 *
 * - Runs with interrupts masked; clears the screen, resets the graphics cursor to
 *   (0,0), and updates what `gfx_get_info` reports.
 * - On an F18A/PICO9918, ordinary Text80 modes use 9938-compatible mode without
 *   F18A ECM; `GFX_MODE_F18A_TEXT80X24/30` select the F18A ECM attribute modes.
 *   `GFX_CAP_PALETTE` is advertised in every mode when an F18A-compatible device
 *   is present. `GFX_CAP_F18A_GPU` is also advertised in every supported text
 *   and TMS9918A-compatible graphics mode on F18A/PICO9918 hardware; the mode
 *   setup installs the GPU base and keeps its VRAM workspace clear.
 * - `GFX_MODE_TEXT80` selects standard 80x24 Text80; `GFX_MODE_TEXT80X26`
 *   selects standard 80x26 Text80. Neither uses F18A ECM.
 * - `GFX_MODE_F18A_TEXT80X24` directly selects F18A ECM 80x24. On a PICO9918,
 *   `gfx_screen` also accepts `GFX_MODE_F18A_TEXT80X48` and
 *   `GFX_MODE_F18A_TEXT80X60`; all F18A ECM text modes require
 *   `GFX_SPRITE_16X16`.
 * - Mode/VDP support matrix: see the mode table above.
 * - Switching modes changes all VDP table addresses and the location of the
 *   file-system VDP staging buffers -- re-query `gfx_get_info` and avoid caching
 *   raw VDP addresses across a mode switch.
 */
DECLARE_BANKED(gfx_screen, BANK(14), int, bk_gfx_screen, (int mode, int sprite_mode, int flags), (mode, sprite_mode, flags))
/**
 * Fills the caller's structure with the current display state.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `info` | `struct GfxInformation*` | Destination record (see the layout above). |
 *
 * **Returns:** `GFX_OK` or `GFX_ERR_INVALID` (null pointer).
 *
 * **Details:** valid immediately after boot -- before any `gfx_screen` call FC
 * synthesizes a record for the active text mode. Field semantics are documented
 * with the struct above; `colors` is 0 in YJK modes (the legal color space there
 * is the full 12-bit RGB range).
 */
DECLARE_BANKED(gfx_get_info, BANK(16), int, bk_gfx_get_info, (struct GfxInformation* info), (info))
/**
 * Sets the drawing colors used as defaults by the other graphics calls.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `foreground` | `int` | New foreground; `GFX_COLOR_DEFAULT` (-1) keeps the current value. Range checked against the mode's color model (YJK: 0..0x0FFF). |
 * | `background` | `int` | New background; -1 keeps the current value. |
 * | `border` | `int` | New border color; must be 0..15 (**-1 not accepted here**). |
 *
 * **Returns:** `GFX_OK` or `GFX_ERR_RANGE` (out-of-range color).
 *
 * **Details:** side effects depend on mode -- text modes also update the terminal
 * colors (`term_set_text_color`/`term_set_bg_color`); GRAPHICS1/TEXT40/GRAPHICS2/
 * MULTICOLOR push `(fg << 4) | bg` to VDP register 7, where the high nibble
 * doubles as the border on classic hardware; GRAPHICS3..7 write only the border
 * into register 7. YJK modes keep fg/bg as drawing defaults only -- the border
 * setting is ignored there.
 */
DECLARE_BANKED(gfx_color, BANK(14), int, bk_gfx_color, (int foreground, int background, int border), (foreground, background, border))
/**
 * Selects which VRAM page is displayed and which is drawn to.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `display_page`, `draw_page` | `int` | Page numbers, `0 .. page_count-1`. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_UNSUPPORTED` (mode is not paged, or the two
 * arguments differ), `GFX_ERR_RANGE` (page number out of range).
 *
 * **Details:** only GRAPHICS4 and GRAPHICS5 have two pages, and the current
 * implementation requires `display_page == draw_page` -- there is no
 * draw-offscreen/flip capability yet. Changing pages changes
 * `GfxInformation.image_addr`; all drawing (and `gfx_copy` base addressing)
 * follows the new draw page.
 */
DECLARE_BANKED(gfx_set_page, BANK(14), int, bk_gfx_set_page, (int display_page, int draw_page), (display_page, draw_page))
/**
 * Sets the graphics cursor (the `gfx_draw` pen position).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int` | Logical coordinates. |
 *
 * **Returns:** `GFX_OK` or `GFX_ERR_RANGE` (outside the active page).
 */
DECLARE_BANKED(gfx_set_cursor, BANK(14), int, bk_gfx_set_cursor, (int x, int y), (x, y))
/**
 * Reads the current graphics cursor (the `gfx_draw` pen position).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int*` | Out pointers receiving the logical cursor position. **Both must be non-NULL**; if either is NULL the call returns `GFX_ERR_INVALID`. |
 *
 * **Returns:** `GFX_OK` or `GFX_ERR_INVALID`.
 *
 * **Details:** the graphics cursor is independent of the text cursor;
 * `gfx_pset`, `gfx_preset`, and other plotting calls move it to their last
 * plotted position, and `gfx_screen`/mode changes reset it to (0,0).
 */
DECLARE_BANKED(gfx_get_cursor, BANK(14), int, bk_gfx_get_cursor, (int* x, int* y), (x, y))
/**
 * Clears the active drawing page.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `color` | `int` | Fill color; `GFX_COLOR_DEFAULT` (-1) uses the current background. Validated against the active color model. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_INVALID` (null-ish state), `GFX_ERR_RANGE`
 * (invalid color), `GFX_ERR_WRONG_MODE`, or `GFX_ERR_UNSUPPORTED` (YJK modes do
 * not support clear).
 *
 * **Details:**
 *
 * - Text modes: behaves like `term_cls`.
 * - GRAPHICS1: resets name table, color table, and hides sprites.
 * - Bitmap modes (GRAPHICS2/3): clears patterns, names, and color table; hides
 *   sprites if a sprite table is configured.
 * - MULTICOLOR: refills the shared pattern with the background nibble.
 * - GRAPHICS4..7: fills the active page's image with the packed representation of
 *   `color` (nibble-duplicated for 4bpp modes, doubled-bit for 2bpp GRAPHICS5,
 *   full byte for GRAPHICS7).
 * - **Sets the current background color to `color` as a side effect.**
 */
DECLARE_BANKED(gfx_clear, BANK(14), int, bk_gfx_clear, (int color), (color))
/**
 * Plots one pixel (or color cell).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int` | Logical coordinates, `0 .. width-1` / `0 .. height-1` from `gfx_get_info`. |
 * | `color` | `int` | Color in the active model; -1 selects the current foreground. |
 * | `op` | `int` | `GFX_OP_*` combining new color with existing pixel color. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_RANGE` (bad coordinate, color, or a result of
 * the op that the mode cannot represent), `GFX_ERR_WRONG_MODE` (no
 * `GFX_CAP_PIXELS`), `GFX_ERR_INVALID` (unknown op), `GFX_ERR_UNSUPPORTED`
 * (AND/OR/XOR in YJK).
 *
 * **Details:** on success the graphics cursor moves to (`x`,`y`). In GRAPHICS2/3,
 * setting a pixel stores the color into the **upper nibble** of that 8-pixel
 * group's color byte -- all set pixels in the group share it (classic bitmap
 * constraint). MULTICOLOR addresses 2x2-pixel cells. Writes always go to the
 * visible page.
 */
DECLARE_BANKED(gfx_pset, BANK(19), int, bk_gfx_pset, (int x, int y, int color, int op), (x, y, color, op))
/**
 * Plots a pixel, conventionally to "erase" it.
 *
 * **Parameters:** identical to [`gfx_pset`](#gfx_pset).
 *
 * **Difference:** `color == -1` defaults to the **background** color (instead of
 * the foreground). Everything else -- coordinate checks, `op` behavior, cursor
 * side effect -- is identical to `gfx_pset`. In named-bitmap modes an explicit
 * color equal to the current background is what actually clears the pixel bit,
 * so `gfx_preset(x, y, GFX_COLOR_DEFAULT, GFX_OP_PSET)` is the idiomatic erase.
 */
DECLARE_BANKED(gfx_preset, BANK(19), int, bk_gfx_preset, (int x, int y, int color, int op), (x, y, color, op))
/**
 * Reads the logical color of one pixel (or color cell).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int` | Logical coordinates. |
 * | `color` | `int*` | Out pointer receiving the color. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_INVALID` (null out pointer),
 * `GFX_ERR_WRONG_MODE` (mode lacks `GFX_CAP_PIXELS`), `GFX_ERR_RANGE` (out of
 * bounds).
 *
 * **Details:** the value is decoded to the mode's color model: palette index in
 * indexed modes (in GRAPHICS2/3 the color-table nibble for the pixel's 8-pixel
 * group), 0..255 raw byte in GRAPHICS7, and a `GFX_RGB`-packed 12-bit value in
 * YJK modes (decoded from the shared 4-pixel chroma group, so it reflects
 * neighbor-induced color bleed).
 */
DECLARE_BANKED(gfx_point, BANK(19), int, bk_gfx_point, (int x, int y, int* color), (x, y, color))
/**
 * Draws a line, rectangle outline, or filled rectangle.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x1`, `y1`, `x2`, `y2` | `int` | Endpoints (or opposite corners for BOX/FILL styles) in logical coordinates. |
 * | `color` | `int` | Draw color; -1 selects the foreground. |
 * | `style` | `int` | `GFX_LINE_NORMAL`, `GFX_LINE_BOX`, `GFX_LINE_FILL`, or `GFX_LINE_BOX \| GFX_LINE_FILL`. Any other bits -> `GFX_ERR_INVALID`. |
 * | `op` | `int` | `GFX_OP_*` applied per pixel. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no `GFX_CAP_LINES`),
 * `GFX_ERR_INVALID` (bad style bits), `GFX_ERR_RANGE` (endpoint or color out of
 * bounds -- no clipping).
 *
 * **Details:** NORMAL is a Bresenham line; FILL fills the inclusive rectangle
 * (corners are normalized); BOX draws the four edges; the per-pixel plotter is
 * the public `gfx_pset`, so the graphics cursor ends wherever the last pixel was
 * written and a mid-draw error (e.g. an op producing an invalid color) aborts
 * with a partially drawn figure.
 */
DECLARE_BANKED(gfx_line, BANK(20), int, bk_gfx_line, (int x1, int y1, int x2, int y2, int color, int style, int op), (x1, y1, x2, y2, color, style, op))
/**
 * Draws a circle outline centered at (`center_x`, `center_y`).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `center_x`, `center_y` | `int` | Center in logical coordinates. |
 * | `radius` | `int` | Radius in pixels; must be > 0. In the 512-wide modes the horizontal radius is doubled internally so the shape stays round on screen. |
 * | `color` | `int` | Outline color; `GFX_COLOR_DEFAULT` (-1) selects the current foreground. |
 * | `op` | `int` | `GFX_OP_*` applied per pixel. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no `GFX_CAP_CIRCLES`),
 * `GFX_ERR_INVALID` (non-positive radius), or `GFX_ERR_RANGE` (color invalid, or
 * the circle would extend outside the drawing page).
 *
 * **Details:** midpoint circle algorithm with 8-way symmetry; every point is
 * plotted through the pixel layer, so `op` applies per pixel. The whole circle
 * must fit inside the drawing area -- there is no clipping.
 */
DECLARE_BANKED(gfx_circle, BANK(20), int, bk_gfx_circle, (int center_x, int center_y, int radius, int color, int op), (center_x, center_y, radius, color, op))
/**
 * Draws an axis-aligned ellipse outline centered at (`center_x`, `center_y`).
 *
 * **Parameters:** `radius_x`/`radius_y` are the horizontal and vertical radii in
 * pixels and must both be > 0; `color` and `op` are as for
 * [`gfx_circle`](#gfx_circle). `GFX_COLOR_DEFAULT` selects the current
 * foreground.
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE`, `GFX_ERR_INVALID` (non-positive
 * radius), or `GFX_ERR_RANGE` (invalid color, or the bounding box extends outside
 * the drawing page).
 *
 * **Details:** the midpoint circle algorithm with the vertical component scaled
 * by `radius_y / radius_x`. The whole ellipse must fit inside the drawing area;
 * there is no clipping.
 */
DECLARE_BANKED(gfx_ellipse, BANK(20), int, bk_gfx_ellipse, (int center_x, int center_y, int radius_x, int radius_y, int color, int op), (center_x, center_y, radius_x, radius_y, color, op))
/**
 * Flood-fills the contiguous region of the color at (`x`,`y`).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int` | Seed position, logical coordinates. |
 * | `color` | `int` | Fill color; -1 selects the foreground. |
 * | `border_color` | `int` | Color that stops the fill; **-1 also selects the foreground** (a known quirk -- pass the border color explicitly). |
 * | `op` | `int` | `GFX_OP_*` applied per pixel. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no `GFX_CAP_PAINT`),
 * `GFX_ERR_RANGE` (out-of-bounds seed or bad color), `GFX_ERR_BUSY` when the
 * 256-entry scan stack overflows on a very large open region.
 *
 * **Details:** 4-connected software flood fill. If the target area's current
 * color already equals the fill or border color, returns `GFX_OK` and paints
 * nothing.
 */
DECLARE_BANKED(gfx_paint, BANK(20), int, bk_gfx_paint, (int x, int y, int color, int border_color, int op), (x, y, color, border_color, op))
/**
 * Executes a vector drawing command string from the current graphics cursor.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `commands` | `char*` | Null-terminated command string (grammar below). |
 * | `color` | `int` | Pen color; -1 selects the foreground. |
 * | `op` | `int` | `GFX_OP_*` applied to every plotted pixel. |
 *
 * **Returns:** `GFX_OK`; otherwise the first error encountered
 * (`GFX_ERR_INVALID` for unparsable numbers or unknown letters,
 * `GFX_ERR_RANGE` when a move exits the page).
 *
 * **Command grammar** (case-insensitive; spaces, tabs, and commas ignored):
 *
 * | Command | Effect |
 * | ------- | ------ |
 * | `M x y` | Move the graphics cursor to absolute logical position (`x`,`y`). |
 * | `U d` / `D d` / `L d` / `R d` | Draw up / down / left / right by `d` pixels (default 1). |
 * | `E d` / `F d` / `G d` / `H d` | Draw diagonals: E = up-right, F = down-right, G = down-left, H = up-left, at slope ±1. |
 * | `B` prefix | Any movement letter may be preceded by `B` to move the cursor **without** drawing (`BU 5`, `BR10`, ...). |
 *
 * Signed distances are accepted (`L-5` moves right by 5 -- sign flips the axis).
 * Each drawing movement is rendered with `gfx_line(..., GFX_LINE_NORMAL, op)`,
 * so the pixel capabilities of the active mode apply. Example:
 * `"R40 D20 L40 U20"` strokes a rectangle.
 */
DECLARE_BANKED(gfx_draw, BANK(6), int, bk_gfx_draw, (const char* commands, int color, int op), (commands, color, op))
/**
 * Copies a rectangle of pixels, within or between VRAM pages. The parameters are
 * passed in a `struct GfxCopy` because the banked-call ABI allows only seven
 * register arguments.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `args` | `struct GfxCopy*` | Source/destination geometry and operation (see below). |
 *
 * ```c
 * struct GfxCopy {
 *   int source_page;
 *   int destination_page;
 *   int x1;
 *   int y1;
 *   int x2;
 *   int y2;
 *   int destination_x;
 *   int destination_y;
 *   int op;
 * };
 * ```
 *
 * The source rectangle is inclusive (`x2 >= x1`, `y2 >= y1`) and must lie fully
 * inside the source page. The destination's top-left is (`destination_x`,
 * `destination_y`); the whole target rectangle must fit inside the page. Page
 * numbers must be less than `page_count` (0 for non-paged modes). `op` is a
 * `GFX_OP_*` applied per destination pixel.
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_INVALID` (null `args`), `GFX_ERR_UNSUPPORTED`
 * (mode lacks `GFX_CAP_COPY` -- available in GRAPHICS4..7 and YJK),
 * `GFX_ERR_RANGE` (page or rectangle out of bounds).
 *
 * **Details:** per-pixel software copy (the VDP command engine is not used). Row
 * and column iteration order automatically reverses when the destination
 * overlaps later source positions, so self-copy (scrolling a region) is safe.
 */
DECLARE_BANKED(gfx_copy, BANK(6), int, bk_gfx_copy, (const struct GfxCopy* args), (args))
/**
 * Uploads an 8-byte character pattern (tile bitmap).
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `pattern` | `int` | Pattern index 0..255. |
 * | `data` | `char*` | CPU pointer to the 8 pattern rows (1 byte per row, bit 7 = leftmost pixel). |
 * | `bytes` | `int` | Must be **exactly 8**. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no `GFX_CAP_TILES`),
 * `GFX_ERR_INVALID` (null data or `bytes != 8`), `GFX_ERR_RANGE`.
 *
 * **Details:** writes to `pattern_addr + pattern * 8`. Available in GRAPHICS1 and
 * F18A_TEXT80X30, where the pattern table is the character ROM mirror -- in
 * TEXT80X30 the font occupies it by default, so defining patterns replaces
 * glyphs.
 *
 * ## Gotchas
 *
 * - Named-bitmap color sharing (GRAPHICS2/3): setting two pixels of the same
 *   8-pixel group to different colors makes them both the last color written.
 * - YJK writing re-encodes a 4-pixel group, altering the low bits of neighboring
 *   pixels' luma -- expect color bleed when plotting single YJK pixels.
 * - `gfx_screen` interlace is declared in the API surface but currently returns
 *   `GFX_ERR_UNSUPPORTED`. Use `gfx_ellipse` for non-circular shapes; partial
 *   arcs are not available.
 * - Sprite coordinates bypass the logical coordinate space: in 212-line modes you
 *   typically want `y = 255 - (212 - row)`-style conversions or restrict to the
 *   visible window; experiment per hardware.
 *
 * ## See Also
 *
 * - [Terminal API](terminal.md) for text output in text modes.
 * - [Video / VDP API](vdp.md) for register-level access outside the abstraction.
 * - [F18A GPU API](f18a-gpu.md) for the built-in GPU block copy/fill routines
 *   advertised by `GFX_CAP_F18A_GPU`.
 * - [Mouse API](mouse.md) -- the F18A mouse pointer uses sprites 0 and 1.
 */
DECLARE_BANKED(gfx_pattern_define, BANK(16), int, bk_gfx_pattern_define, (int pattern, const unsigned char* data, int bytes), (pattern, data, bytes))
/**
 * Places a character/tile cell.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `x`, `y` | `int` | Tile coordinates (GRAPHICS1: 0..31 / 0..23; TEXT80X30: 0..79 / 0..29). |
 * | `pattern` | `int` | Pattern index 0..255. |
 * | `color` | `int` | Color for the cell (see mode notes). |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (mode is not GRAPHICS1 or
 * F18A_TEXT80X30, or lacks `GFX_CAP_TILES`), `GFX_ERR_RANGE`.
 *
 * **Details:**
 *
 * - GRAPHICS1: writes the name byte and sets the color byte of the containing
 *   8-pattern group to `(color << 4) | background` -- all set pixels of the
 *   group share this color (classic G1 constraint).
 * - F18A_TEXT80X30: writes a per-cell attribute byte at
 *   `color_addr + y * 80 + x`; pass a full attribute value (`(fg << 4) | bg`)
 *   in the 0..15-checked range for meaningful results.
 */
DECLARE_BANKED(gfx_tile, BANK(16), int, bk_gfx_tile, (int x, int y, int pattern, int color), (x, y, pattern, color))
/**
 * Uploads one sprite's pattern bitmap.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `pattern` | `int` | Pattern index: 0..255 (8x8 modes) or 0..63 (16x16 modes). |
 * | `data` | `char*` | CPU pointer to the pattern bytes. |
 * | `bytes` | `int` | Must be **exactly 8** for 8x8/magnified 8x8, **exactly 32** for 16x16/magnified 16x16, matching the active `gfx_screen` sprite mode. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no `GFX_CAP_SPRITES`),
 * `GFX_ERR_INVALID` (null data or size mismatch), `GFX_ERR_RANGE` (pattern index).
 *
 * **Details:** copies to `sprite_pattern_addr + pattern * bytes` in VRAM. Sprite
 * pattern space is shared with the character patterns in classic modes
 * (GRAPHICS1/2/MULTICOLOR), so character glyphs at the same indexes will be
 * overwritten -- keep fonts and sprite art disjoint.
 */
DECLARE_BANKED(gfx_sprite_pattern, BANK(16), int, bk_gfx_sprite_pattern, (int pattern, const unsigned char* data, int bytes), (pattern, data, bytes))
/**
 * Positions and displays one hardware sprite.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `number` | `int` | Sprite index 0..31. |
 * | `pattern` | `int` | Sprite pattern index: 0..255 in 8x8 modes, 0..63 in 16x16 modes. |
 * | `color` | `int` | Sprite color 0..15 (`COLOR_*`; 0 = transparent). |
 * | `x`, `y` | `int` | **Raw VDP sprite coordinates**, each 0..255 -- not the logical drawing space. X=0 is the left edge; Y is offset by the classic 32-row encoding where 255 is the first visible row and 208 hides the sprite. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no `GFX_CAP_SPRITES`),
 * `GFX_ERR_RANGE` (any parameter out of range).
 *
 * **Details:** writes the 4-byte attribute tuple `[Y, X, PATTERN, COLOR]` into
 * the sprite attribute table. Magnification and 8x8-vs-16x16 come from the
 * `sprite_mode` passed to `gfx_screen`, not this call. For partial updates use
 * [`gfx_sprite_loc`](#gfx_sprite_loc), [`gfx_sprite_color`](#gfx_sprite_color),
 * or [`gfx_sprite_pattern_index`](#gfx_sprite_pattern_index).
 */
DECLARE_BANKED(gfx_sprite, BANK(16), int, bk_gfx_sprite, (int number, int pattern, int color, int x, int y), (number, pattern, color, x, y))
/**
 * Moves an already-visible sprite.
 *
 * **Parameters / returns:** as [`gfx_sprite`](#gfx_sprite), but pattern and color
 * are left as-is. `x`, `y` are again raw VDP sprite coordinates 0..255.
 */
DECLARE_BANKED(gfx_sprite_loc, BANK(16), int, bk_gfx_sprite_loc, (int number, int x, int y), (number, x, y))
/**
 * Changes an existing sprite's color without touching its position or pattern.
 *
 * **Parameters:** `number` sprite index 0..31; `color` TI color 0..15.
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no sprites), or `GFX_ERR_RANGE`
 * (index or color out of range).
 */
DECLARE_BANKED(gfx_sprite_color, BANK(16), int, bk_gfx_sprite_color, (int number, int color), (number, color))
/**
 * Changes which pattern an existing sprite displays, leaving its position and
 * color alone.
 *
 * **Parameters:** `number` sprite index 0..31; `pattern` 0..255 in 8x8 modes or
 * 0..63 in 16x16 modes.
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE` (no sprites), or `GFX_ERR_RANGE`
 * (index or pattern out of range for the active sprite mode).
 */
DECLARE_BANKED(gfx_sprite_pattern_index, BANK(16), int, bk_gfx_sprite_pattern_index, (int number, int pattern), (number, pattern))
/**
 * Hides one sprite.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `number` | `int` | Sprite index 0..31. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_WRONG_MODE`, or `GFX_ERR_RANGE`.
 *
 * **Details:** writes Y = 208 into the attribute entry -- the classic TI hide
 * technique, which on 9918-class hardware also ends display of higher-numbered
 * sprites for the current frame. Pattern and color are untouched.
 */
DECLARE_BANKED(gfx_sprite_hide, BANK(16), int, bk_gfx_sprite_hide, (int number), (number))
/**
 * Globally enables or disables sprites.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `enabled` | `int` | Non-zero enables, zero disables. |
 *
 * **Returns:** `GFX_OK` or `GFX_ERR_WRONG_MODE` (no `GFX_CAP_SPRITES`).
 *
 * **Details:** on disable all 32 sprites are hidden. In classic TMS modes the
 * flag is tracked but the hardware keeps sprites alive whenever enabled; the
 * effective global switch is the F18A extended sprite register write used in
 * TEXT80X30 mode.
 */
DECLARE_BANKED(gfx_sprite_enable, BANK(16), int, bk_gfx_sprite_enable, (int enabled), (enabled))
/**
 * Reads the hardware sprite status flags.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `status` | `struct GfxSpriteStatus*` | Out record: `collision`, `fifth_sprite`, `overflow`. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_INVALID` (null), `GFX_ERR_WRONG_MODE` (no
 * `GFX_CAP_SPRITE_STATUS`).
 *
 * **Details:** selects VDP status register 0 and reads it, so this **clears the
 * VDP interrupt latch** as a side effect and consumes the latched flags -- poll it
 * once per frame. `fifth_sprite` is the sprite index (0x1F when none).
 */
DECLARE_BANKED(gfx_sprite_status, BANK(16), int, bk_gfx_sprite_status, (struct GfxSpriteStatus* status), (status))
/**
 * Programs one entry of the VDP palette. **F18A only.**
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `index` | `int` | Palette entry 0..63 (F18A banked palettes; 0..15 address the classic set). |
 * | `red`, `green`, `blue` | `int` | Intensity components, each 0..15. |
 *
 * **Returns:** `GFX_OK`, `GFX_ERR_RANGE` (index or component out of bounds),
 * `GFX_ERR_UNSUPPORTED` (no F18A present).
 *
 * **Details:** FC maintains a 4-bank x 16-entry CPU-side shadow palette
 * initialized to the TI defaults; this call updates the shadow and rewrites the
 * whole 32-byte bank to the F18A (reg 47 select). On TMS9918/9938/9958 hardware
 * the palette is fixed and every call fails.
 */
DECLARE_BANKED(gfx_palette_set, BANK(14), int, bk_gfx_palette_set, (int index, int red, int green, int blue), (index, red, green, blue))

#endif

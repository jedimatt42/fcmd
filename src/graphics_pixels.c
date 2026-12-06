#include "banks.h"
#define MYBANK BANK(19)

#include "graphics_internal.h"
#include "f18a_gpu.h"

static unsigned char vram_read(unsigned int address) {
    gfx_vdp_set_address(address, 0);
    __asm__("NOP");
    return VDPRD;
}

static void vram_write(unsigned int address, unsigned char value) {
    gfx_vdp_set_address(address, 1);
    VDPWD = value;
}

static int pixel_address(unsigned int base, int x, int y,
                         unsigned int* address, unsigned char* mask,
                         int* shift) {
    int mode = gfx_info.mode;
    if (mode == GFX_MODE_GRAPHICS2 || mode == GFX_MODE_GRAPHICS3) {
        unsigned int name = gImage + (unsigned int)(y >> 3) * 32 + (x >> 3);
        unsigned int pattern = vram_read(name);
        unsigned int offset = ((unsigned int)(y >> 6) << 11) +
                              (pattern << 3) + (y & 7);
        *address = gPattern + offset;
        *mask = (unsigned char)(0x80 >> (x & 7));
        *shift = 0;
        return GFX_OK;
    }
    if (mode == GFX_MODE_MULTICOLOR) {
        int char_row = y >> 1;
        int char_col = x >> 1;
        int dot_row = y & 1;
        unsigned int name = gImage + (unsigned int)char_row * 32 + char_col;
        unsigned int pattern = vram_read(name);
        *address = gPattern + (pattern << 3) + ((char_row & 3) << 1) + dot_row;
        *mask = (unsigned char)((x & 1) ? 0x0f : 0xf0);
        *shift = (x & 1) ? 0 : 4;
        return GFX_OK;
    }
    if (mode == GFX_MODE_GRAPHICS4 || mode == GFX_MODE_GRAPHICS6) {
        *address = base + (unsigned int)y * (gfx_info.width >> 1) + (x >> 1);
        *mask = (x & 1) ? 0x0f : 0xf0;
        *shift = (x & 1) ? 0 : 4;
        return GFX_OK;
    }
    if (mode == GFX_MODE_GRAPHICS5) {
        *address = base + (unsigned int)y * (gfx_info.width >> 2) + (x >> 2);
        *mask = (unsigned char)(3 << ((3 - (x & 3)) << 1));
        *shift = (3 - (x & 3)) << 1;
        return GFX_OK;
    }
    if (mode == GFX_MODE_GRAPHICS7 || bk_gfx_is_yjk_mode(mode)) {
        *address = base + (unsigned int)y * gfx_info.width + x;
        *mask = 0xff;
        *shift = 0;
        return GFX_OK;
    }
    return GFX_ERR_WRONG_MODE;
}

static int yjk_pixel(unsigned int base, int x, int y, int* color) {
    unsigned int group = base + (unsigned int)y * gfx_info.width + (x & ~3);
    unsigned char bytes[4];
    int i;
    for (i = 0; i < 4; i++) bytes[i] = vram_read(group + i);
    int j = ((bytes[2] & 7) << 3) | (bytes[3] & 7);
    int k = ((bytes[0] & 7) << 3) | (bytes[1] & 7);
    if (j & 0x20) j -= 64;
    if (k & 0x20) k -= 64;
    int y_value = bytes[x & 3] >> 3;
    int red = y_value + j;
    int green = y_value + k;
    int blue = (5 * y_value - 2 * j - k) / 4;
    if (red < 0) red = 0; if (red > 63) red = 63;
    if (green < 0) green = 0; if (green > 63) green = 63;
    if (blue < 0) blue = 0; if (blue > 63) blue = 63;
    *color = ((red * 15 / 63) << 8) | ((green * 15 / 63) << 4) |
             (blue * 15 / 63);
    return GFX_OK;
}

int gfx_get_pixel_base(unsigned int base, int x, int y, int* color) {
    GFX_VDP_GUARD();
    unsigned int address;
    unsigned char mask;
    int shift;
    if (bk_gfx_is_yjk_mode(gfx_info.mode)) return yjk_pixel(base, x, y, color);
    if (pixel_address(base, x, y, &address, &mask, &shift) != GFX_OK) {
        return GFX_ERR_WRONG_MODE;
    }
    unsigned char value = vram_read(address);
    *color = (value & mask) >> shift;
    if (gfx_info.mode == GFX_MODE_GRAPHICS2 ||
        gfx_info.mode == GFX_MODE_GRAPHICS3) {
        unsigned char color_byte = vram_read(gColor + (address - gPattern));
        *color = (value & mask) ? (color_byte >> 4) : (color_byte & 0x0f);
    }
    return GFX_OK;
}

static int apply_op(int old_color, int color, int op) {
    switch (op) {
    case GFX_OP_PSET:
    case GFX_OP_PRESET: return color;
    case GFX_OP_AND: return old_color & color;
    case GFX_OP_OR: return old_color | color;
    case GFX_OP_XOR: return old_color ^ color;
    default: return -1;
    }
}

static int set_yjk_pixel(unsigned int base, int x, int y, int color) {
    int red = ((color >> 8) & 0x0f) * 4;
    int green = ((color >> 4) & 0x0f) * 4;
    int blue = (color & 0x0f) * 4;
    int y_value = (4 * blue + 2 * red + green) / 8;
    int j = red - y_value;
    int k = green - y_value;
    if (y_value < 0) y_value = 0;
    if (y_value > 31) y_value = 31;
    if (j < -32) j = -32; if (j > 31) j = 31;
    if (k < -32) k = -32; if (k > 31) k = 31;
    unsigned int group = base + (unsigned int)y * gfx_info.width + (x & ~3);
    unsigned char bytes[4];
    int i;
    for (i = 0; i < 4; i++) bytes[i] = vram_read(group + i) & 0xf8;
    bytes[0] |= k & 7;
    bytes[1] |= (k >> 3) & 7;
    bytes[2] |= j & 7;
    bytes[3] |= (j >> 3) & 7;
    bytes[x & 3] = (unsigned char)((y_value << 3) | (bytes[x & 3] & 7));
    for (i = 0; i < 4; i++) vram_write(group + i, bytes[i]);
    return GFX_OK;
}

int gfx_set_pixel_base(unsigned int base, int x, int y, int color, int op) {
    GFX_VDP_GUARD();
    int old_color;
    int result = gfx_get_pixel_base(base, x, y, &old_color);
    if (result != GFX_OK) return result;
    int new_color = apply_op(old_color, color, op);
    if (new_color < 0) return GFX_ERR_INVALID;
    if (!bk_gfx_color_valid(new_color)) return GFX_ERR_RANGE;
    if (bk_gfx_is_yjk_mode(gfx_info.mode)) {
        if (op != GFX_OP_PSET && op != GFX_OP_PRESET) return GFX_ERR_UNSUPPORTED;
        return set_yjk_pixel(base, x, y, new_color);
    }
    unsigned int address;
    unsigned char mask;
    int shift;
    pixel_address(base, x, y, &address, &mask, &shift);
    unsigned char value = vram_read(address);
    if (gfx_info.mode == GFX_MODE_GRAPHICS2 ||
        gfx_info.mode == GFX_MODE_GRAPHICS3) {
        unsigned int color_address = gColor + (address - gPattern);
        unsigned char color_byte = vram_read(color_address);
        if (new_color == gfx_background) {
            value &= (unsigned char)~mask;
        } else {
            value |= mask;
            color_byte = (unsigned char)((new_color << 4) | (color_byte & 0x0f));
            vram_write(color_address, color_byte);
        }
        vram_write(address, value);
    } else {
        value = (unsigned char)((value & ~mask) | ((new_color << shift) & mask));
        vram_write(address, value);
    }
    return GFX_OK;
}

static int check_pixel(int x, int y) {
    if (x < 0 || y < 0 || x >= gfx_info.width || y >= gfx_info.height) {
        return GFX_ERR_RANGE;
    }
    return (gfx_info.capabilities & GFX_CAP_PIXELS) ? GFX_OK : GFX_ERR_WRONG_MODE;
}

int gfx_pset(int x, int y, int color, int op) {
    int result = check_pixel(x, y);
    if (result != GFX_OK) return result;
    if (color == GFX_COLOR_DEFAULT) color = gfx_foreground;
    if (!bk_gfx_color_valid(color)) return GFX_ERR_RANGE;
    result = gfx_set_pixel_base(gImage, x, y, color, op);
    if (result == GFX_OK) { gfx_cursor_x = x; gfx_cursor_y = y; }
    return result;
}

int gfx_preset(int x, int y, int color, int op) {
    int result = check_pixel(x, y);
    if (result != GFX_OK) return result;
    if (color == GFX_COLOR_DEFAULT) color = gfx_background;
    if (!bk_gfx_color_valid(color)) return GFX_ERR_RANGE;
    result = gfx_set_pixel_base(gImage, x, y, color, op);
    if (result == GFX_OK) { gfx_cursor_x = x; gfx_cursor_y = y; }
    return result;
}

int gfx_point(int x, int y, int* color) {
    int result = check_pixel(x, y);
    if (result != GFX_OK) return result;
    if (!color) return GFX_ERR_INVALID;
    return gfx_get_pixel_base(gImage, x, y, color);
}

/*
 * Fills a horizontal run with one VRAM read/modify/write per stored byte
 * instead of one per pixel. Only PSET/PRESET are handled here; the other
 * operators need the per-pixel color resolution performed by
 * gfx_set_pixel_base (including GRAPHICS2's shared color nibble).
 */
static int fill_span_slow(int x1, int x2, int y, int color, int op) {
    int x;
    int result;
    for (x = x1; x <= x2; x++) {
        result = gfx_set_pixel_base(gImage, x, y, color, op);
        if (result != GFX_OK) return result;
    }
    gfx_cursor_x = x2;
    gfx_cursor_y = y;
    return GFX_OK;
}

/*
 * Store a constant byte run. The F18A GPU BLKCPY fill is used when available
 * and the run is large enough to amortize the mailbox handshake; otherwise
 * this is a single-address CPU loop. Graphics modes expect the F18A to stay
 * locked, so re-lock it after a GPU fill.
 */
static void block_fill(unsigned int address, int value, int count) {
    if (count <= 0) return;
    if (count >= 24 && bk_vdp_fill_fast(address, value, count)) {
        VDP_SET_REGISTER(0x39, 0x00);
        return;
    }
    gfx_vdp_set_address(address, 1);
    while (count--) VDPWD = (unsigned char)value;
}

int gfx_fill_span(int x1, int x2, int y, int color, int op) {
    int end_x = x2;
    int mode;
    int result;

    if (x1 > x2) {
        int tmp = x1;
        x1 = x2;
        x2 = tmp;
    }
    result = check_pixel(x1, y);
    if (result != GFX_OK) return result;
    result = check_pixel(x2, y);
    if (result != GFX_OK) return result;
    if (color == GFX_COLOR_DEFAULT) {
        color = (op == GFX_OP_PRESET) ? gfx_background : gfx_foreground;
    }
    if (!bk_gfx_color_valid(color)) return GFX_ERR_RANGE;
    if (op != GFX_OP_PSET && op != GFX_OP_PRESET) {
        return fill_span_slow(x1, x2, y, color, op);
    }

    mode = gfx_info.mode;
    GFX_VDP_GUARD();

    if (mode == GFX_MODE_GRAPHICS2 || mode == GFX_MODE_GRAPHICS3) {
        // One pattern byte per 8-pixel group, with the group color in the
        // mirroring color-table byte.
        int first = x1 >> 3;
        int last = x2 >> 3;
        int group;
        for (group = first; group <= last; group++) {
            unsigned int address;
            unsigned char mask;
            int shift;
            unsigned char bits = 0;
            unsigned char value;
            int bit;
            int lo = group == first ? (x1 & 7) : 0;
            int hi = group == last ? (x2 & 7) : 7;
            pixel_address(gImage, group << 3, y, &address, &mask, &shift);
            for (bit = lo; bit <= hi; bit++) {
                bits |= (unsigned char)(0x80 >> bit);
            }
            value = vram_read(address);
            if (color == gfx_background) {
                value &= (unsigned char)~bits;
            } else {
                value |= bits;
            }
            vram_write(address, value);
            if (color != gfx_background) {
                unsigned int color_address = gColor + (address - gPattern);
                unsigned char color_byte = vram_read(color_address);
                vram_write(color_address,
                           (unsigned char)((color_byte & 0x0f) |
                                           ((color << 4) & 0xf0)));
            }
        }
    } else if (mode == GFX_MODE_MULTICOLOR) {
        // Two pixels per pattern byte (high nibble = even x).
        int first = x1 >> 1;
        int last = x2 >> 1;
        int group;
        unsigned char fill = (unsigned char)((color << 4) | (color & 0x0f));
        for (group = first; group <= last; group++) {
            unsigned int address;
            unsigned char mask;
            int shift;
            unsigned char byte_mask = 0;
            unsigned char value;
            int pixel = group << 1;
            if (pixel >= x1) byte_mask |= 0xf0;
            if (pixel + 1 <= x2) byte_mask |= 0x0f;
            pixel_address(gImage, pixel, y, &address, &mask, &shift);
            value = vram_read(address);
            value = (unsigned char)((value & ~byte_mask) | (fill & byte_mask));
            vram_write(address, value);
        }
    } else if (mode == GFX_MODE_GRAPHICS4 || mode == GFX_MODE_GRAPHICS6) {
        // Contiguous bitmap: two pixels per byte. The two edge pixels use the
        // normal per-pixel path (which handles the shared byte correctly);
        // only fully covered interior bytes go through the block fill.
        unsigned int row = gImage + (unsigned int)y * (gfx_info.width >> 1);
        int first = x1;
        int last = x2;
        unsigned char fill = (unsigned char)((color << 4) | (color & 0x0f));
        if (first & 1) {
            result = gfx_set_pixel_base(gImage, first, y, color, op);
            if (result != GFX_OK) return result;
            first++;
        }
        if (!(last & 1)) {
            result = gfx_set_pixel_base(gImage, last, y, color, op);
            if (result != GFX_OK) return result;
            last--;
        }
        if (first <= last) {
            block_fill(row + (first >> 1), fill, ((last - first) >> 1) + 1);
        }
    } else if (mode == GFX_MODE_GRAPHICS5) {
        // Four 2-bit pixels per byte.
        unsigned int row = gImage + (unsigned int)y * (gfx_info.width >> 2);
        int first = x1;
        int last = x2;
        unsigned char fill = (unsigned char)(((color & 3) << 6) |
                                             ((color & 3) << 4) |
                                             ((color & 3) << 2) |
                                             (color & 3));
        while ((first & 3) && first <= last) {
            result = gfx_set_pixel_base(gImage, first, y, color, op);
            if (result != GFX_OK) return result;
            first++;
        }
        while ((last & 3) != 3 && last >= first) {
            result = gfx_set_pixel_base(gImage, last, y, color, op);
            if (result != GFX_OK) return result;
            last--;
        }
        if (first <= last) {
            block_fill(row + (first >> 2), fill, ((last - first) >> 2) + 1);
        }
    } else if (mode == GFX_MODE_GRAPHICS7) {
        // One pixel per byte.
        unsigned int row = gImage + (unsigned int)y * gfx_info.width;
        block_fill(row + x1, color & 0xff, x2 - x1 + 1);
    } else {
        // YJK needs the per-pixel color transform.
        return fill_span_slow(x1, x2, y, color, op);
    }

    gfx_cursor_x = end_x;
    gfx_cursor_y = y;
    return GFX_OK;
}

/*
 * The seed cell (8x8) must be uniform target before the full-screen walk.
 * Ordinary small fills usually fail here after a handful of reads.
 */
static int g2_cell_uniform(int x, int y, int target) {
    int row;
    int cell_x = x & ~7;
    int cell_y = y & ~7;
    for (row = 0; row < 8; row++) {
        unsigned int address;
        unsigned char mask;
        int shift;
        unsigned char pattern_byte;
        unsigned char color_byte;
        int effective;
        pixel_address(gImage, cell_x, cell_y + row, &address, &mask, &shift);
        pattern_byte = vram_read(address);
        color_byte = vram_read(gColor + (address - gPattern));
        if (pattern_byte == 0x00) {
            effective = color_byte & 0x0f;
        } else if (pattern_byte == 0xff) {
            effective = color_byte >> 4;
        } else {
            return 0;
        }
        if (effective != target) return 0;
    }
    return 1;
}

/*
 * GRAPHICS2/3 full-screen fast path. If every displayed pixel already equals
 * target, the flood fill covers the whole screen, so the pattern and color
 * tables can be rewritten with block fills (large contiguous runs) instead of
 * one gfx_pset per pixel. Returns non-zero when the fill was handled.
 */
int gfx_paint_full(int x, int y, int target, int color, int op) {
    static const int table_len = 0x1800;
    int i;
    int mode = gfx_info.mode;
    int first_low = -1;
    int low_uniform = 1;
    unsigned char pattern_buf[64];
    unsigned char color_buf[64];

    if (mode != GFX_MODE_GRAPHICS2 && mode != GFX_MODE_GRAPHICS3) return 0;
    if (op != GFX_OP_PSET && op != GFX_OP_PRESET) return 0;
    if (color == GFX_COLOR_DEFAULT) {
        color = (op == GFX_OP_PRESET) ? gfx_background : gfx_foreground;
    }
    if (!bk_gfx_color_valid(color)) return 0;
    if (color == target) return 0;

    GFX_VDP_GUARD();
    if (!g2_cell_uniform(x, y, target)) return 0;

    for (i = 0; i < table_len; i += 64) {
        int n = table_len - i;
        int j;
        if (n > 64) n = 64;
        gfx_vdp_set_address(gPattern + i, 0);
        for (j = 0; j < n; j++) pattern_buf[j] = VDPRD;
        gfx_vdp_set_address(gColor + i, 0);
        for (j = 0; j < n; j++) color_buf[j] = VDPRD;
        for (j = 0; j < n; j++) {
            unsigned char pattern_byte = pattern_buf[j];
            unsigned char color_byte = color_buf[j];
            int effective;
            if (pattern_byte == 0x00) {
                effective = color_byte & 0x0f;
            } else if (pattern_byte == 0xff) {
                effective = color_byte >> 4;
            } else {
                return 0;
            }
            if (effective != target) return 0;
            if (first_low < 0) first_low = color_byte & 0x0f;
            else if ((color_byte & 0x0f) != first_low) low_uniform = 0;
        }
    }

    block_fill(gPattern, color == gfx_background ? 0x00 : 0xff, table_len);
    if (color != gfx_background) {
        if (low_uniform) {
            block_fill(gColor,
                       (first_low & 0x0f) | ((color << 4) & 0xf0), table_len);
        } else {
            for (i = 0; i < table_len; i++) {
                unsigned char color_byte = vram_read(gColor + i);
                vram_write(gColor + i,
                           (unsigned char)((color_byte & 0x0f) |
                                           ((color << 4) & 0xf0)));
            }
        }
    }
    return 1;
}

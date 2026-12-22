The Graphics API is Force Command's unified display and drawing interface. It
replaces the legacy `vdp_screenmode` path: `gfx_screen` selects a display mode,
`gfx_get_info` reports the active mode's geometry and capabilities, and the
drawing calls (pixels, lines, circles, tiles, sprites, palettes) operate on the
active mode through a consistent logical coordinate system and status-code
convention.

All `gfx_` functions return `GFX_OK` (0) on success or a negative `GFX_ERR_*`
status code (documented per function). Calls are dispatched into FC's banked
graphics code; every VDP transaction runs with interrupts masked.

## Predefined Constants

These constants are defined in `fc_api.h`.

### Screen modes — `gfx_screen` `mode` argument

| Constant | Value | Notes |
| -------- | ----- | ----- |
| `GFX_MODE_GRAPHICS1` | 0 | 32x24 tiles, 16 colors (4 per 8x1 cell group), sprites. All VDPs. |
| `GFX_MODE_TEXT40` | 1 | 40x24 text, global 2-color pair. All VDPs. |
| `GFX_MODE_GRAPHICS2` / `GFX_MODE_BITMAP` | 2 | 256x192 named-bitmap pixels, 16 colors, sprites. All VDPs. |
| `GFX_MODE_MULTICOLOR` | 3 | 64x48 color cells (2x2 px each). All VDPs. |
| `GFX_MODE_GRAPHICS3` | 4 | 256x192 named bitmap, no sprites. 9938/9958 (also works as plain bitmap). |
| `GFX_MODE_GRAPHICS4` | 5 | 256x212 pixels, 16 colors, **2 VRAM pages**. 9938/9958. |
| `GFX_MODE_GRAPHICS5` | 6 | 512x212 pixels, 4 colors, **2 pages**. 9938/9958. |
| `GFX_MODE_GRAPHICS6` | 7 | 512x212 pixels, 16 colors, copy support, no sprites. 9938/9958. |
| `GFX_MODE_GRAPHICS7` | 8 | 256x212 pixels, 256 colors (direct), no sprites. 9938/9958. |
| `GFX_MODE_TEXT80` | 9 | Standard 80x24 Text80, global colors, no F18A ECM. 9938/9958. |
| `GFX_MODE_YJK_YAE` | 10 | 256x212 YJK color (9958). |
| `GFX_MODE_YJK_RGB` | 11 | 256x212 YJK color (9958). |
| `GFX_MODE_YJK` | 12 | 256x212 YJK color (9958). |
| `GFX_MODE_F18A_TEXT80X30` | 13 | 80x30 text with per-cell attributes and sprites. **F18A/PICO9918.** |
| `GFX_MODE_F18A_TEXT80X24` | 14 | 80x24 F18A ECM text with per-cell attributes. **F18A/PICO9918.** |
| `GFX_MODE_F18A_TEXT80X48` | 15 | 80x48 text with per-cell attributes. **PICO9918:** selectable with `gfx_screen` (16x16 sprites required); also reported after the shell `height 48` command. |
| `GFX_MODE_F18A_TEXT80X60` | 16 | 80x60 text with per-cell attributes. **PICO9918:** selectable with `gfx_screen` (16x16 sprites required); also reported after the shell `height 60` command. |
| `GFX_MODE_TEXT80X26` | 17 | Standard 80x26 Text80, global colors, no F18A ECM. 9938/9958. |

### Sprite mode — `gfx_screen` `sprite_mode` argument

| Constant | Value |
| -------- | ----- |
| `GFX_SPRITE_8X8` | 0 |
| `GFX_SPRITE_8X8_MAG` | 1 (8x8, magnified to 16x16) |
| `GFX_SPRITE_16X16` | 2 |
| `GFX_SPRITE_16X16_MAG` | 3 |

### Flags — `gfx_screen` `flags` argument

| Constant | Value | Notes |
| -------- | ----- | ----- |
| `GFX_SCREEN_INTERLACED` | 0x0001 | Reserved. Currently accepted only on Yamaha bitmap modes and then rejected with `GFX_ERR_UNSUPPORTED`; use 0. |
| `GFX_SCREEN_LOAD_FONT` | 0x0002 | GRAPHICS1 only: load the console ROM font into the pattern table during `gfx_screen`. |

### Status codes (return values)

| Constant | Value | Meaning |
| -------- | ----- | ------- |
| `GFX_OK` | 0 | Success. |
| `GFX_ERR_INVALID` | -1 | Bad argument (null pointer, unparsable data, unknown enum value). |
| `GFX_ERR_UNSUPPORTED` | -2 | Operation not supported by hardware/mode (e.g. palette on TMS9918, arcs, page flip mismatch). |
| `GFX_ERR_WRONG_MODE` | -3 | Active mode lacks the capability the call requires. |
| `GFX_ERR_RANGE` | -4 | Coordinate, color, index, or size out of bounds. |
| `GFX_ERR_BUSY` | -5 | Temporary resource exhausted (flood-fill stack overflow). |
| `GFX_ERR_NO_VRAM` | -6 | Reserved; not currently returned. |

### Color model (`GfxInformation.color_model`)

| Constant | Value | Encoding of `color` arguments |
| -------- | ----- | ----------------------------- |
| `GFX_COLOR_INDEXED` | 0 | TI palette index 0..15 (or 0..3 in GRAPHICS5). |
| `GFX_COLOR_DIRECT` | 1 | Raw 8-bit value (GRAPHICS7). |
| `GFX_COLOR_YJK` | 2 | 12-bit packed RGB via `GFX_RGB(r,g,b)`; each component 0..15. |
| `GFX_COLOR_ATTRIBUTES` | 3 | Per-cell attribute byte (F18A/PICO9918 attribute text modes). |

### Drawing operations (`op` arguments)

| Constant | Value | Effect on destination pixel |
| -------- | ----- | --------------------------- |
| `GFX_OP_PSET` | 0 | Replace with the new color. |
| `GFX_OP_PRESET` | 1 | Same as PSET at the pixel layer; conventionally "erase" because `gfx_preset` defaults the color to the background. |
| `GFX_OP_AND` | 2 | Bitwise AND with existing color value. |
| `GFX_OP_OR` | 3 | Bitwise OR with existing color value. |
| `GFX_OP_XOR` | 4 | Bitwise XOR with existing color value. |

AND/OR/XOR are not supported in YJK modes (`GFX_ERR_UNSUPPORTED`).

### Line styles (`gfx_line` `style` argument)

| Constant | Value | Meaning |
| -------- | ----- | ------- |
| `GFX_LINE_NORMAL` | 0x00 | Bresenham line only. |
| `GFX_LINE_BOX` | 0x01 | Draw the rectangle border defined by the two corners. |
| `GFX_LINE_FILL` | 0x02 | Fill the rectangle defined by the two corners. Combine with BOX for a filled, bordered rectangle. |

### Capabilities bitmask (`GfxInformation.capabilities`)

| Constant | Value | Meaning |
| -------- | ----- | ------- |
| `GFX_CAP_TEXT` | 0x0001 | Text grid coordinates. |
| `GFX_CAP_TILES` | 0x0002 | `gfx_pattern_define` / `gfx_tile`. |
| `GFX_CAP_PIXELS` | 0x0004 | `gfx_pset` / `gfx_preset` / `gfx_point`. |
| `GFX_CAP_LINES` | 0x0008 | `gfx_line`. |
| `GFX_CAP_CIRCLES` | 0x0010 | `gfx_circle` / `gfx_ellipse`. |
| `GFX_CAP_PAINT` | 0x0020 | `gfx_paint`. |
| `GFX_CAP_COPY` | 0x0040 | `gfx_copy`. |
| `GFX_CAP_PAGES` | 0x0080 | Paged VRAM (`gfx_set_page`). |
| `GFX_CAP_PALETTE` | 0x0100 | Palette programming (set whenever an F18A is detected). |
| `GFX_CAP_SPRITES` | 0x0200 | Hardware sprites. |
| `GFX_CAP_SPRITE_STATUS` | 0x0400 | Collision/overflow reporting. |
| `GFX_CAP_YJK` | 0x0800 | YJK color space. |
| `GFX_CAP_ATTRIBUTES` | 0x1000 | Per-cell color attributes. |
| `GFX_CAP_F18A_GPU` | 0x2000 | Public F18A GPU API (see [F18A GPU API](f18a-gpu.md)); reported in all F18A/PICO9918 text modes and in the TMS9918A-compatible graphics modes (Graphics 1, Graphics 2, and Multicolor). |

### Colors and helpers

TI palette indices used by all indexed modes and by `term_*`/`vdp_*` colors:

| Constant | Value | Color | | Constant | Value | Color |
| -------- | ----- | ----- | - | -------- | ----- | ----- |
| `COLOR_TRANS` | 0x00 | Transparent | | `COLOR_MEDRED` | 0x08 | Medium red |
| `COLOR_BLACK` | 0x01 | Black | | `COLOR_LTRED` | 0x09 | Light red |
| `COLOR_MEDGREEN` | 0x02 | Medium green | | `COLOR_DKYELLOW` | 0x0A | Dark yellow |
| `COLOR_LTGREEN` | 0x03 | Light green | | `COLOR_LTYELLOW` | 0x0B | Light yellow |
| `COLOR_DKBLUE` | 0x04 | Dark blue | | `COLOR_DKGREEN` | 0x0C | Dark green |
| `COLOR_LTBLUE` | 0x05 | Light blue | | `COLOR_MAGENTA` | 0x0D | Magenta |
| `COLOR_DKRED` | 0x06 | Dark red | | `COLOR_GRAY` | 0x0E | Gray (medium) |
| `COLOR_CYAN` | 0x07 | Cyan | | `COLOR_WHITE` | 0x0F | White |

`GFX_COLOR_DEFAULT` is -1: "use the current default color" where accepted.

The `GFX_RGB(r, g, b)` packing (each component 0..15) produces the 12-bit
values used in YJK/direct color contexts:

```
value = ((r & 0x0F) << 8) | ((g & 0x0F) << 4) | (b & 0x0F)
```

In C, `GFX_RGB(r, g, b)` performs this packing; the equivalent manual expression is:
`int c = ((r & 0x0F) << 8) | ((g & 0x0F) << 4) | (b & 0x0F);`

### VDP device identifiers (`GfxInformation.vdp_type`)

| Constant | Value |
| -------- | ----- |
| `VDP_F18A` | 0xF18A |
| `VDP_PICO9918` | 0xF198 |
| `VDP_9938` | 0x9938 |
| `VDP_9958` | 0x9958 |
| `VDP_9918` | 0x9918 |

PICO9918 is F18A-compatible but reports its own type. Test for both when using
F18A-only features (`VDP_IS_F18A` is also defined in `fc_api.h`):

```c
int is_f18a = info.vdp_type == VDP_F18A || info.vdp_type == VDP_PICO9918;
```

## The Graphics Structures

`struct GfxInformation`, `struct GfxSpriteStatus`, and `struct GfxCopy` are
declared in `fc_api.h` with the following layouts (`GfxInformation` is 19
ints = 38 bytes):

```c
struct GfxInformation {
  int isPal;               // 1 = PAL (50Hz) console
  int vdp_type;            // VDP_F18A | VDP_PICO9918 | VDP_9938 | VDP_9958 | VDP_9918
  int mode;                // active GFX_MODE_*
  int width;               // logical drawing width  (0..width-1 valid x)
  int height;              // logical drawing height  (0..height-1 valid y)
  int physical_width;      // real display resolution, pixels
  int physical_height;
  int colors;              // count of legal color indices (0 in YJK modes)
  int color_model;         // GFX_COLOR_*
  int sprite_count;        // 32 when sprites are available, else 0
  int display_page;        // page currently shown
  int draw_page;           // page drawing targets
  int page_count;          // 1, or 2 in GRAPHICS4/5
  int capabilities;        // GFX_CAP_* bitmask
  int image_addr;          // VDP address of the name/image table
  int pattern_addr;        // VDP pattern table
  int color_addr;          // VDP color/attribute table
  int sprite_addr;         // VDP sprite attribute table
  int sprite_pattern_addr; // VDP sprite pattern generator table
};

struct GfxSpriteStatus {
  int collision;     // 1 = any sprite coincidence was latched
  int fifth_sprite;  // index of the 5th sprite on a line (0x1F = none)
  int overflow;      // 1 = more than 32 sprites / sprite limit condition
};
```

```c
struct GfxCopy {
  int source_page;
  int destination_page;
  int x1, y1, x2, y2;   // inclusive source rectangle
  int destination_x, destination_y;
  int op;               // GFX_OP_*
};
```

The table address fields change whenever `gfx_screen` or `gfx_set_page` runs --
always read them from `gfx_get_info` rather than hard-coding.

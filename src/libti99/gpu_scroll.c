#include "banks.h"
#define MYBANK BANK(7)

#include "gpu_scroll.h"
#include "f18a_gpu.h"
#include "graphics.h"
#include "vdp_internal.h"
#include <vdp.h>

// conio_bgcolor.c
extern unsigned int conio_scrnCol;

void gpu_scroll_text() {
    const int line = nTextEnd - nTextRow + 1;
    const int totalRows = (nTextEnd + 1) / line;
    const int first = nTitleLine ? 1 : 0;
    const int rows = totalRows - 1 - first;

    // Scroll the text rows up with the built-in BLKCPY routine.
    f18a_gpu_blkcpy(gImage + (first + 1) * line, gImage + first * line,
                    rows * line);
    f18a_gpu_blkfill(gImage + nTextRow, ' ', line);

    // Attribute-based text modes have a color table the same size as SIT.
    if (nTextFlags & TEXT_FLAG_HAS_ATTRIBUTES) {
        f18a_gpu_blkcpy(gColor + (first + 1) * line, gColor + first * line,
                        rows * line);
        f18a_gpu_blkfill(gColor + nTextRow, (int)conio_scrnCol, line);
    }
}

/* Select the scroll routine for a text mode. */
void set_text_scroll() {
    if (f18a_gpu_init() != GFX_OK) {
        scrn_scroll = scrn_scroll_default;
        return;
    }

    // Sprites become active while the F18A is unlocked.
    VDP_SET_REGISTER(0x33, 0x00);
    scrn_scroll = fast_scrn_scroll_text;
}

#include "banks.h"
#define MYBANK BANK(8)

#include "vdp.h"
#include "vdp_internal.h"
#include "detect_vdp.h"
#include "f18a_gpu.h"
#include "gpu_scroll.h"
#include "dsrutil.h"

void vdp_screen_mode_changed_ex(int mode, unsigned int pab,
                                unsigned int buffer,
                                unsigned int file_buffer,
                                unsigned int file_buffer_size) {
  bk_dsr_set_vdp_buffers(pab, buffer, file_buffer, file_buffer_size);
}

void vdp_screen_mode_changed(int mode) {
	unsigned int buffer = 0x2300;
	unsigned int pab = 0x2160;
	unsigned int file_buffer = 0x2400;
	unsigned int file_buffer_size = 0x1100;
	if (mode == VDP_SCREENMODE_GRAPHICS) {
		// The standard graphics pattern table ends at 0x2800.
		buffer = 0x2800;
		file_buffer = 0x2900;
	} else if (mode == VDP_SCREENMODE_TEXT80X48) {
		// Attributes end at 0x2700.
		pab = 0x2700;
		buffer = 0x2900;
		file_buffer = 0x2A00;
	} else if (mode == VDP_SCREENMODE_TEXT80X60) {
		// The PAB uses the gap after the attribute table. Keep the file
		// buffer below the F18A GPU workspace at 0x3F00.
		pab = 0x2640;
		buffer = 0x3000;
		file_buffer = 0x3100;
		file_buffer_size = 0xC00;
	}
	vdp_screen_mode_changed_ex(mode, pab, buffer, file_buffer, file_buffer_size);
	if (mode == VDP_SCREENMODE_GRAPHICS) {
		if (VDP_IS_F18A(vdp_type)) {
			bk_f18a_gpu_init();
			VDP_SET_REGISTER(0x39, 0x00);
		}
	} else {
		bk_set_text_scroll();
	}
}

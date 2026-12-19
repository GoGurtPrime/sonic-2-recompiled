/*
 * The video display processor, at the level the game uses it: the control
 * and data ports, the registers, VRAM, CRAM, VSRAM and DMA, plus a renderer
 * that draws one scanline at a time.
 *
 * It is not cycle accurate. DMA completes instantly and there is no FIFO.
 */
#ifndef S2C_VDP_H
#define S2C_VDP_H

#include "mem.h"

#define VDP_WIDTH 320
#define VDP_HEIGHT 224

struct VDP {
	u8 reg[32];
	u8 vram[0x10000];
	u16 cram[64];
	u16 vsram[40];
	u32 colour[64]; /* CRAM converted to 0xAARRGGBB */
	u16 addr;
	u8 code;
	bool pending;   /* first half of a two-word command has been written */
	bool fill_armed; /* DMA fill waits for the next data port write */
};
extern struct VDP vdp;

void vdp_reset(void);
void vdp_control_w(u16 value);
void vdp_data_w(u16 value);
u16 vdp_data_r(void);
u16 vdp_status_r(void);

/* Draw the 224 visible lines into a VDP_WIDTH x VDP_HEIGHT buffer. `hint`
 * is called where the horizontal interrupt would fire, if it is enabled. */
void vdp_render_frame(u32 *framebuffer, void (*hint)(void));

/* True while the display is in interlace mode 2 (double vertical resolution),
 * which the two-player split screen uses. vdp_render_frame then blends the
 * two fields of each line into one. */
bool vdp_interlaced(void);

/* The same picture at full interlaced resolution: VDP_WIDTH x (2 * VDP_HEIGHT).
 * Outside interlace mode every line is simply doubled. */
void vdp_render_frame_448(u32 *framebuffer, void (*hint)(void));

/* Debug view: all 2048 tiles of VRAM in greyscale, 64 per row.
 * The buffer is 512 x 256. */
void vdp_render_tiles(u32 *out);

/* Debug: replace the displayed colours with a fixed ramp, so a picture can
 * be inspected even when the game's palette hides it. CRAM is not changed. */
void vdp_use_debug_palette(void);

#endif

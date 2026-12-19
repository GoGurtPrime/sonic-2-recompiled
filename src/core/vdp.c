#include <string.h>

#include "vdp.h"

struct VDP vdp;

/* Measured output levels of the Mega Drive's 3-bit colour channels. */
static const u8 colour_level[8] = { 0, 52, 87, 116, 144, 172, 206, 255 };

static void set_cram(int index, u16 value)
{
	value &= 0xEEE;
	vdp.cram[index] = value;
	vdp.colour[index] = 0xFF000000u
		| (u32)colour_level[(value >> 1) & 7] << 16
		| (u32)colour_level[(value >> 5) & 7] << 8
		| (u32)colour_level[(value >> 9) & 7];
}

void vdp_reset(void)
{
	memset(&vdp, 0, sizeof vdp);
	for (int i = 0; i < 64; i++)
		set_cram(i, 0);
}

/* ---- ports ------------------------------------------------------------- */

/* One word through the data port to whatever the command selected. */
static void write_word(u16 value)
{
	switch (vdp.code & 0xF) {
	case 1: { /* VRAM */
		u16 at = vdp.addr & 0xFFFE;
		if (vdp.addr & 1) { /* odd address: the bytes land swapped */
			vdp.vram[at] = (u8)value;
			vdp.vram[at + 1] = (u8)(value >> 8);
		} else {
			vdp.vram[at] = (u8)(value >> 8);
			vdp.vram[at + 1] = (u8)value;
		}
		break;
	}
	case 3: /* CRAM */
		set_cram((vdp.addr >> 1) & 63, value);
		break;
	case 5: /* VSRAM */
		if (((vdp.addr >> 1) & 63) < 40)
			vdp.vsram[(vdp.addr >> 1) & 63] = value & 0x7FF;
		break;
	}
	vdp.addr += vdp.reg[15];
}

static u32 dma_length(void)
{
	u32 length = vdp.reg[19] | vdp.reg[20] << 8;
	return length ? length : 0x10000;
}

static void dma_start(void)
{
	switch (vdp.reg[23] >> 6) {
	case 0:
	case 1: { /* 68000 memory to VDP */
		u32 source = (u32)(vdp.reg[23] & 0x7F) << 17 | vdp.reg[22] << 9 | vdp.reg[21] << 1;
		for (u32 n = dma_length(); n; n--) {
			write_word(r16(source));
			/* the source wraps within a 128K block */
			source = (source & 0xFE0000) | ((source + 2) & 0x1FFFF);
		}
		vdp.reg[21] = (u8)(source >> 1);
		vdp.reg[22] = (u8)(source >> 9);
		vdp.reg[19] = vdp.reg[20] = 0;
		break;
	}
	case 2: /* fill: starts on the next data port write */
		vdp.fill_armed = true;
		break;
	case 3: { /* VRAM copy */
		u16 source = (u16)(vdp.reg[21] | vdp.reg[22] << 8);
		for (u32 n = dma_length(); n; n--) {
			vdp.vram[vdp.addr] = vdp.vram[source++];
			vdp.addr += vdp.reg[15];
		}
		vdp.reg[19] = vdp.reg[20] = 0;
		break;
	}
	}
}

void vdp_control_w(u16 value)
{
	if (!vdp.pending) {
		if ((value & 0xC000) == 0x8000) { /* register write */
			int index = (value >> 8) & 0x1F;
			if (index < 24)
				vdp.reg[index] = (u8)value;
			return;
		}
		vdp.code = (vdp.code & 0x3C) | (u8)(value >> 14);
		vdp.addr = (vdp.addr & 0xC000) | (value & 0x3FFF);
		vdp.pending = true;
	} else {
		vdp.pending = false;
		vdp.code = (vdp.code & 0x03) | ((value >> 2) & 0x3C);
		vdp.addr = (vdp.addr & 0x3FFF) | (u16)((value & 3) << 14);
		if ((vdp.code & 0x20) && (vdp.reg[1] & 0x10))
			dma_start();
	}
}

void vdp_data_w(u16 value)
{
	vdp.pending = false;
	write_word(value);
	if (vdp.fill_armed) {
		vdp.fill_armed = false;
		for (u32 n = dma_length(); n; n--) {
			vdp.vram[vdp.addr ^ 1] = (u8)(value >> 8);
			vdp.addr += vdp.reg[15];
		}
		vdp.reg[19] = vdp.reg[20] = 0;
	}
}

u16 vdp_data_r(void)
{
	u16 value = 0;
	vdp.pending = false;
	switch (vdp.code & 0xF) {
	case 0: {
		u16 at = vdp.addr & 0xFFFE;
		value = (u16)(vdp.vram[at] << 8 | vdp.vram[at + 1]);
		break;
	}
	case 4:
		if (((vdp.addr >> 1) & 63) < 40)
			value = vdp.vsram[(vdp.addr >> 1) & 63];
		break;
	case 8:
		value = vdp.cram[(vdp.addr >> 1) & 63];
		break;
	}
	vdp.addr += vdp.reg[15];
	return value;
}

/* The game only polls the status register to wait for a blanking period or
 * for DMA to finish. The port has no beam position: interrupt handlers are
 * called at the right moment, so both blanking bits always read as set, and
 * DMA is never busy. */
u16 vdp_status_r(void)
{
	vdp.pending = false;
	return 0x3400 | 0x0200 | 0x0008 | 0x0004;
}

/* ---- rendering --------------------------------------------------------- */

/* Each layer is drawn into a line buffer of these: bits 0-5 are the CRAM
 * index, bit 6 is the priority flag, and 0 means transparent. */
#define PRIORITY 0x40

static const u16 plane_cells[4] = { 32, 64, 32, 128 };

/*
 * Interlace mode 2 (register 12 bits 1-2 both set), which the two-player
 * split screen uses: the picture has twice the vertical resolution, shown as
 * two fields of 224 lines each. Tiles are 8x16 and take 64 bytes, vertical
 * scroll and sprite Y positions count half-lines, and sprite Y is 10 bits
 * with the top of the screen at 256.
 *
 * The renderer draws one line of one field at a time: `v` below is the line
 * number in half-lines (2 * y + field), and tile_rows is 8 or 16.
 */
static bool interlace;

static inline u16 vram16(u32 at)
{
	return (u16)(vdp.vram[at & 0xFFFF] << 8 | vdp.vram[(at + 1) & 0xFFFF]);
}

/* One pixel of a tile, with the name table entry's flips applied. */
static inline u8 tile_pixel(u16 entry, int col, int row)
{
	u8 pair;
	if (entry & 0x0800)
		col ^= 7;
	if (interlace) {
		if (entry & 0x1000)
			row ^= 15;
		pair = vdp.vram[((entry & 0x3FF) * 64 + row * 4 + (col >> 1)) & 0xFFFF];
	} else {
		if (entry & 0x1000)
			row ^= 7;
		pair = vdp.vram[((entry & 0x7FF) * 32 + row * 4 + (col >> 1)) & 0xFFFF];
	}
	return (col & 1) ? (pair & 0x0F) : (pair >> 4);
}

static inline u8 layer_value(u16 entry, u8 pixel)
{
	if (!pixel)
		return 0;
	return (u8)(((entry >> 9) & 0x30) | pixel | ((entry & 0x8000) ? PRIORITY : 0));
}

/* Scroll planes: plane 0 is A, plane 1 is B. `y` is the screen line and `v`
 * the line in the plane's own units (the same, or half-lines when interlaced). */
static void render_plane(int y, int v, int plane, u8 *line, int width)
{
	u32 name_table = plane ? (u32)(vdp.reg[4] & 0x07) << 13 : (u32)(vdp.reg[2] & 0x38) << 10;
	u32 cells_wide = plane_cells[vdp.reg[16] & 3];
	u32 cells_high = plane_cells[(vdp.reg[16] >> 4) & 3];
	int row_shift = interlace ? 4 : 3;
	u32 row_mask = interlace ? 15 : 7;
	u32 vscroll_mask = interlace ? 0x7FF : 0x3FF;

	/* Horizontal scroll: one value for the screen, per 8 lines, or per line. */
	u32 scroll_table = (u32)(vdp.reg[13] & 0x3F) << 10;
	u32 scroll_row = 0;
	switch (vdp.reg[11] & 3) {
	case 1: scroll_row = y & 7; break;
	case 2: scroll_row = y & ~7; break;
	case 3: scroll_row = y; break;
	}
	u32 hscroll = vram16(scroll_table + scroll_row * 4 + plane * 2) & 0x3FF;
	bool column_vscroll = (vdp.reg[11] & 4) != 0;

	for (int x = 0; x < width; x++) {
		u32 vscroll = vdp.vsram[column_vscroll ? (x >> 4) * 2 + plane : plane] & vscroll_mask;
		u32 py = (v + vscroll) & ((cells_high << row_shift) - 1);
		u32 px = (x - hscroll) & (cells_wide * 8 - 1);
		u16 entry = vram16(name_table + ((py >> row_shift) * cells_wide + (px >> 3)) * 2);
		line[x] = layer_value(entry, tile_pixel(entry, px & 7, py & row_mask));
	}
}

/* The window replaces plane A over part of the screen and does not scroll. */
static void render_window(int y, int v, u8 *line, int width)
{
	bool h40 = (vdp.reg[12] & 1) != 0;
	int from = 0, to = 0;
	int split_y = (vdp.reg[18] & 0x1F) * 8;
	bool whole_line = (vdp.reg[18] & 0x80) ? y >= split_y : y < split_y;

	if (whole_line) {
		to = width;
	} else {
		int split_x = (vdp.reg[17] & 0x1F) * 16;
		if (vdp.reg[17] & 0x80) {
			from = split_x;
			to = width;
		} else {
			to = split_x;
		}
	}
	if (to > width)
		to = width;

	u32 name_table = (u32)(vdp.reg[3] & (h40 ? 0x3C : 0x3E)) << 10;
	u32 cells_wide = h40 ? 64 : 32;
	int row = interlace ? (v & 15) : (y & 7);
	for (int x = from; x < to; x++) {
		u16 entry = vram16(name_table + ((y >> 3) * cells_wide + (x >> 3)) * 2);
		line[x] = layer_value(entry, tile_pixel(entry, x & 7, row));
	}
}

/* Sprites: walk the link list in order. Earlier sprites are in front, so a
 * pixel is only written where nothing has been drawn yet. */
static void render_sprites(int v, u8 *line, int width)
{
	bool h40 = (vdp.reg[12] & 1) != 0;
	u32 table = (u32)(vdp.reg[5] & (h40 ? 0x7E : 0x7F)) << 9;
	int max_sprites = h40 ? 80 : 64;
	int max_on_line = h40 ? 20 : 16;
	int pixels_left = width;
	int on_line = 0;
	bool seen_unmasked = false;
	int link = 0;
	int cell_rows = interlace ? 16 : 8;
	int row_shift = interlace ? 4 : 3;

	for (int n = 0; n < max_sprites; n++) {
		const u8 *sprite = &vdp.vram[(table + link * 8) & 0xFFF8];
		int top = interlace ? ((sprite[0] << 8 | sprite[1]) & 0x3FF) - 256
		                    : ((sprite[0] << 8 | sprite[1]) & 0x1FF) - 128;
		int cells_wide = ((sprite[2] >> 2) & 3) + 1;
		int cells_high = (sprite[2] & 3) + 1;

		if (v >= top && v < top + cells_high * cell_rows) {
			u16 entry = (u16)(sprite[4] << 8 | sprite[5]);
			int raw_x = (sprite[6] << 8 | sprite[7]) & 0x1FF;

			if (++on_line > max_on_line)
				break;
			/* A sprite at X = 0 hides the rest of the line, as long as
			 * an ordinary sprite came before it. */
			if (raw_x == 0) {
				if (seen_unmasked)
					break;
			} else {
				seen_unmasked = true;
			}

			int row = v - top;
			if (entry & 0x1000)
				row = cells_high * cell_rows - 1 - row;
			for (int i = 0; i < cells_wide * 8; i++) {
				int x = raw_x - 128 + i;
				if (x < 0 || x >= width || line[x])
					continue;
				int col = (entry & 0x0800) ? cells_wide * 8 - 1 - i : i;
				/* tiles within a sprite run top to bottom, then left to right */
				u32 tile = (entry & 0x7FF) + (col >> 3) * cells_high + (row >> row_shift);
				u32 at = interlace ? (tile & 0x3FF) * 64 + (row & 15) * 4
				                   : tile * 32 + (row & 7) * 4;
				u8 pair = vdp.vram[(at + ((col & 7) >> 1)) & 0xFFFF];
				u8 pixel = (col & 1) ? (pair & 0x0F) : (pair >> 4);
				line[x] = layer_value(entry, pixel);
			}
			pixels_left -= cells_wide * 8;
			if (pixels_left <= 0)
				break;
		}

		link = sprite[3] & 0x7F;
		if (link == 0)
			break;
	}
}

/* Screen line y of the given field (always field 0 when not interlaced). */
static void render_line(int y, int field, u32 *out)
{
	/* Not handled: shadow/highlight (unused by the game). In 32-cell mode
	 * the picture is drawn at the left. */
	int width = (vdp.reg[12] & 1) ? 320 : 256;
	u32 backdrop = vdp.colour[vdp.reg[7] & 0x3F];
	u8 plane_a[VDP_WIDTH], plane_b[VDP_WIDTH], sprites[VDP_WIDTH];

	if (!(vdp.reg[1] & 0x40)) { /* display disabled */
		for (int x = 0; x < VDP_WIDTH; x++)
			out[x] = backdrop;
		return;
	}

	interlace = (vdp.reg[12] & 6) == 6;
	int v = interlace ? y * 2 + field : y;

	memset(sprites, 0, sizeof sprites);
	render_plane(y, v, 1, plane_b, width);
	render_plane(y, v, 0, plane_a, width);
	render_window(y, v, plane_a, width);
	render_sprites(v, sprites, width);

	for (int x = 0; x < width; x++) {
		u8 s = sprites[x], a = plane_a[x], b = plane_b[x];
		u32 colour;
		if (s & PRIORITY)      colour = vdp.colour[s & 0x3F];
		else if (a & PRIORITY) colour = vdp.colour[a & 0x3F];
		else if (b & PRIORITY) colour = vdp.colour[b & 0x3F];
		else if (s)            colour = vdp.colour[s & 0x3F];
		else if (a)            colour = vdp.colour[a & 0x3F];
		else if (b)            colour = vdp.colour[b & 0x3F];
		else                   colour = backdrop;
		out[x] = colour;
	}
	for (int x = width; x < VDP_WIDTH; x++)
		out[x] = 0xFF000000u;
}

bool vdp_interlaced(void)
{
	return (vdp.reg[12] & 6) == 6;
}

/* The common loop: `lines_out` is 1 for the ordinary 224-line picture or 2
 * for the 448-line one. Register changes made by the horizontal interrupt
 * take effect from the next line, as on the hardware. */
static void render_frame(u32 *framebuffer, void (*hint)(void), int lines_out)
{
	/* The horizontal interrupt counter is loaded from register 10, counts
	 * down once per line, and fires and reloads when it runs out. */
	int counter = vdp.reg[10];
	u32 other[VDP_WIDTH];

	for (int y = 0; y < VDP_HEIGHT; y++) {
		u32 *out = framebuffer + y * lines_out * VDP_WIDTH;
		render_line(y, 0, out);
		if (lines_out == 2) {
			/* 448 lines: the second field, or the same line again */
			if (vdp_interlaced())
				render_line(y, 1, out + VDP_WIDTH);
			else
				memcpy(out + VDP_WIDTH, out, VDP_WIDTH * sizeof(u32));
		} else if (vdp_interlaced()) {
			/* 224 lines: both fields of this line, blended, which is
			 * roughly what a television shows */
			render_line(y, 1, other);
			for (int x = 0; x < VDP_WIDTH; x++)
				out[x] = 0xFF000000u
					| (((out[x] >> 1) & 0x7F7F7F) + ((other[x] >> 1) & 0x7F7F7F)
					   + (out[x] & other[x] & 0x010101));
		}
		if (--counter < 0) {
			counter = vdp.reg[10];
			if ((vdp.reg[0] & 0x10) && hint)
				hint();
		}
	}
}

void vdp_render_frame(u32 *framebuffer, void (*hint)(void))
{
	render_frame(framebuffer, hint, 1);
}

void vdp_render_frame_448(u32 *framebuffer, void (*hint)(void))
{
	render_frame(framebuffer, hint, 2);
}

void vdp_render_tiles(u32 *out)
{
	interlace = false;
	for (int tile = 0; tile < 2048; tile++) {
		for (int row = 0; row < 8; row++) {
			for (int col = 0; col < 8; col++) {
				u8 pixel = tile_pixel((u16)tile, col, row);
				out[((tile / 64) * 8 + row) * 512 + (tile % 64) * 8 + col] =
					0xFF000000u | (u32)(pixel * 17) * 0x010101u;
			}
		}
	}
}

void vdp_use_debug_palette(void)
{
	/* a different tint per palette line, brightness by colour index */
	static const u8 tint[4][3] = { { 1, 1, 1 }, { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
	for (int i = 0; i < 64; i++) {
		u32 level = (u32)(i & 15) * 17;
		const u8 *t = tint[i >> 4];
		vdp.colour[i] = 0xFF000000u
			| (t[0] ? level : level / 3) << 16
			| (t[1] ? level : level / 3) << 8
			| (t[2] ? level : level / 3);
	}
}

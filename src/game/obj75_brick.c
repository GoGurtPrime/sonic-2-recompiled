/*
 * Object 75 - Brick from MCZ (spiked ball on a swinging chain of bricks).
 * s2.asm: Obj75 (Sprite_28BC8), Obj75_Init, Obj75_Main, loc_28D3E, loc_28D6C.
 */
#include "s2.h"

void Obj75_Init(void);
void Obj75_Main(void);
void loc_28D3E(void);
void loc_28D6C(void);

static u8 ror8(u8 v, unsigned n)
{
	n &= 7;
	return (u8)((v >> n) | (v << ((8 - n) & 7)));
}

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

void Obj75(void)
{
	if (r8(a0 + render_flags) & (1 << render_flags_multi_sprite)) {
		SETW(d0, object_display_list_size * 5);
		DisplaySprite3();
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj75_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj75_Init(); break;
	case 2: Obj75_Main(); break;
	case 4: loc_28D6C(); break;
	default: not_yet_fatal("Obj75: routine outside Obj75_Index");
	}
}

/* loc_28BEE: */
void Obj75_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj75_MapUnc_28D8A);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 1, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 5);
	w8(a0 + width_pixels, 32 / 2);
	w16(a0 + objoff_30, r16(a0 + x_pos));
	w16(a0 + objoff_32, r16(a0 + y_pos));
	SETB(d1, r8(a0 + subtype));
	SETB(d0, B(d1));
	SETW(d1, W(d1) & 0xF);
	SETB(d0, B(d0) & 0xF0);
	SETW(d0, EXT8(B(d0)));
	SETW(d0, W(d0) << 3);
	w16(a0 + objoff_34, W(d0));

	/* This turns the X-flip and Y-flip bits into an angle. */
	SETB(d0, r8(a0 + status));
	SETB(d0, ror8(B(d0), status_npc_y_flip + 1));
	SETB(d0, B(d0) & 0xC0);
	w8(a0 + angle, B(d0));

	if (B(d1) == 0xF) {
		w8(a0 + routine, r8(a0 + routine) + 2);
		w8(a0 + priority, 4);
		w8(a0 + mapping_frame, 2);
		return;
	}
	w8(a0 + collision_flags, col_24x24 | col_hurt);
	if (!AllocateObjectAfterCurrent()) {
		Obj75_Main();
		return;
	}
	w8(a1 + id, r8(a0 + id)); /* load obj75 */
	w32(a1 + mappings, r32(a0 + mappings));
	w16(a1 + art_tile, r16(a0 + art_tile));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + render_flags, r8(a1 + render_flags) | (1 << render_flags_multi_sprite));
	w8(a1 + mainspr_width, 128 / 2);
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, r16(a0 + y_pos));
	w8(a1 + mainspr_childsprites, B(d1));
	SETW(d1, W(d1) - 1);
	a2 = a1 + subspr_data;

	do {
		w16(a2, W(d2)); /* sub?_x_pos */
		a2 += 2;
		w16(a2, W(d3)); /* sub?_y_pos */
		a2 += 2;
		w16(a2, 1);     /* sub?_mapframe */
		a2 += 2;
	} while (dbf(&d1));

	w16(a1 + x_pos, W(d2));
	w16(a1 + y_pos, W(d3));
	w8(a1 + mainspr_mapframe, 0);
	w32(a0 + objoff_3C, a1);
	w8(a1 + mainspr_height, 128 / 2);
	w8(a1 + render_flags, r8(a1 + render_flags) | (1 << render_flags_explicit_height));
	Obj75_Main();
}

/* loc_28CCA: */
void Obj75_Main(void)
{
	bool borrow;

	d0 = 0;
	d1 = 0;
	SETW(d0, r16(a0 + objoff_34));
	w16(a0 + angle, r16(a0 + angle) + W(d0));
	SETB(d0, r8(a0 + angle));
	CalcSine();
	SETW(d2, r16(a0 + objoff_32));
	SETW(d3, r16(a0 + objoff_30));
	d6 = 0;
	a1 = r32(a0 + objoff_3C); /* a1=object */
	SETB(d6, r8(a1 + mainspr_childsprites));
	borrow = W(d6) < 1;
	SETW(d6, W(d6) - 1);
	if (borrow) {
		loc_28D3E();
		return;
	}
	SWAP(d0);
	SWAP(d1);
	d0 = (u32)((s32)d0 >> 4);
	d1 = (u32)((s32)d1 >> 4);
	d4 = 0;
	d5 = 0;
	a2 = a1 + subspr_data;

	do {
		u32 saved_d4 = d4, saved_d5 = d5;
		SWAP(d4);
		SWAP(d5);
		SETW(d4, W(d4) + W(d2));
		SETW(d5, W(d5) + W(d3));
		w16(a2, W(d5)); /* sub?_x_pos */
		a2 += 2;
		w16(a2, W(d4)); /* sub?_y_pos */
		a2 += 2;
		d4 = saved_d4;
		d5 = saved_d5;
		d4 += d0;
		d5 += d1;
		a2 += next_subspr - 4;
	} while (dbf(&d6));

	SWAP(d4);
	SWAP(d5);
	SETW(d4, W(d4) + W(d2));
	SETW(d5, W(d5) + W(d3));
	w16(a0 + x_pos, W(d5));
	w16(a0 + y_pos, W(d4));
	w16(a1 + x_pos, r16(a1 + sub6_x_pos));
	w16(a1 + y_pos, r16(a1 + sub6_y_pos));
	loc_28D3E();
}

void loc_28D3E(void)
{
	if (r16(Two_player_mode) != 0) {
		DisplaySprite();
		return;
	}
	SETW(d0, r16(a0 + objoff_30));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= 0x280) {
		DisplaySprite();
		return;
	}
	a1 = r32(a0 + objoff_3C); /* a1=object */
	DeleteObject2();
	DeleteObject();
}

void loc_28D6C(void)
{
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	SETW(d2, 0x10);
	SETW(d3, 0x11);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	MarkObjGone();
}

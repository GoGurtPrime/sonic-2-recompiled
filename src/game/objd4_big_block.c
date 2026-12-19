/*
 * Object D4 - Big block from CNZ that moves back and forth.
 * s2.asm: ObjD4 (Sprite_2B8EC) .. ObjD4_Vertical.
 */
#include "s2.h"

/* Sprite_2B8EC: */
void ObjD4(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjD4_Index + EXT16(W(d0))));
	/* off_2B8FA: ObjD4_Index */
	switch (W(d0)) {
	case 0: ObjD4_Init(); break;
	case 2: ObjD4_Main(); break;
	default: not_yet_fatal("ObjD4: routine outside ObjD4_Index");
	}
}

/* loc_2B8FE: */
void ObjD4_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, ObjD4_MapUnc_2B9CA);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_BigMovingBlock, 2, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 64 / 2);
	w8(a0 + priority, 4);
	w16(a0 + objoff_30, r16(a0 + x_pos));
	w16(a0 + objoff_32, r16(a0 + y_pos));
	w16(a0 + x_sub, 0x8000);
	w16(a0 + y_sub, 0x8000);
	if (r8(a0 + subtype) == 0) {
		w16(a0 + x_pos, r16(a0 + x_pos) - 0x60);
		if (r8(a0 + status) & (1 << status_npc_x_flip))
			w16(a0 + x_pos, r16(a0 + x_pos) + 0xC0);
	} else {
		/* loc_2B95A: */
		w16(a0 + y_pos, r16(a0 + y_pos) - 0x60);
		if (r8(a0 + status) & (1 << status_npc_y_flip))
			w16(a0 + y_pos, r16(a0 + y_pos) + 0xC0);
	}
	ObjD4_Main();
}

/* loc_2B96E: */
void ObjD4_Main(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d1, r16(ObjD4_Types + EXT16(W(d0))));
	/* off_2B99E: ObjD4_Types */
	switch (W(d0)) {
	case 0: ObjD4_Horizontal(); break;
	case 2: ObjD4_Vertical(); break;
	default: not_yet_fatal("ObjD4: subtype outside ObjD4_Types");
	}
	ObjectMove();
	SETW(d1, 0x2B);
	SETW(d2, 0x20);
	SETW(d3, 0x21);
	SETW(d4, saved_x);
	SolidObject();
	SETW(d0, r16(a0 + objoff_30));
	MarkObjGone2();
}

/* loc_2B9A2: */
void ObjD4_Horizontal(void)
{
	d1 = 4;
	SETW(d0, r16(a0 + objoff_30));
	if (!(W(d0) > r16(a0 + x_pos))) /* bhi.s + */
		SETW(d1, -W(d1));
	/* + */
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d1));
}

/* loc_2B9B6: */
void ObjD4_Vertical(void)
{
	d1 = 4;
	SETW(d0, r16(a0 + objoff_32));
	if (!(W(d0) > r16(a0 + y_pos))) /* bhi.s + */
		SETW(d1, -W(d1));
	/* + */
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d1));
}

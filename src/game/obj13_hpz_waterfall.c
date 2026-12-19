/*
 * Object 13 - Waterfall in Hidden Palace Zone (unused)
 * s2.asm: Obj13 (Sprite_203AC) .. Obj13_ChkDel, Obj13_LoadSubObject.
 */
#include "s2.h"

/* Sprite_203AC: */
void Obj13(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj13_Index + EXT16(W(d0))));
	/* off_203BA: Obj13_Index */
	switch (W(d0)) {
	case 0: Obj13_Init(); break;
	case 2: Obj13_Main(); break;
	case 4: Obj13_ChkDel(); break;
	default: not_yet_fatal("Obj13: routine outside Obj13_Index");
	}
}

/* loc_203C0: */
void Obj13_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj13_MapUnc_20528);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HPZ_Waterfall, 3, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 1);
	w8(a0 + mapping_frame, 0x12);
	Obj13_LoadSubObject();
	w8(a1 + y_radius, 320 / 2);
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_explicit_height);
	w32(a0 + objoff_38, a1);
	w16(a0 + objoff_34, r16(a0 + y_pos));
	w16(a0 + objoff_36, r16(a0 + y_pos));
	if (r8(a0 + subtype) < 0x10) {
		loc_2046C();
		return;
	}
	Obj13_LoadSubObject();
	w32(a0 + objoff_3C, a1);
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) + 0x98);
	loc_2046C();
}

/* loc_20428: */
void Obj13_LoadSubObject(void)
{
	if (!AllocateObjectAfterCurrent())
		return; /* rts */
	w8(a1 + id, ObjID_HPZWaterfall); /* load obj13 */
	w8(a1 + routine, r8(a1 + routine) + 4);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w32(a1 + mappings, Obj13_MapUnc_20528);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_HPZ_Waterfall, 3, 1));
	Adjust2PArtPointer2();
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + width_pixels, 32 / 2);
	w8(a1 + priority, 1);
}

void loc_2046C(void)
{
	d1 = 0;
	SETB(d1, r8(a0 + subtype));
	SETW(d0, r16(a0 + objoff_34));
	SETW(d0, W(d0) - 0x78);
	SETW(d1, W(d1) << 4);
	SETW(d0, W(d0) + W(d1));
	w16(a0 + y_pos, W(d0));
	w16(a0 + objoff_34, W(d0));
	Obj13_Main();
}

/* loc_20486: */
void Obj13_Main(void)
{
	a1 = r32(a0 + objoff_38); /* a1=object */
	w8(a0 + mapping_frame, 0x12);
	SETW(d0, r16(a0 + objoff_34));
	SETW(d1, r16(Water_Level_1));
	if (W(d1) < W(d0))
		SETW(d0, W(d1));
	/* + */
	w16(a0 + y_pos, W(d0));
	SETW(d0, W(d0) - r16(a0 + objoff_36));
	SETW(d0, W(d0) + 0x80);
	if ((s16)W(d0) < 0)
		goto loc_204F0;
	SETW(d0, W(d0) >> 4);
	SETW(d1, W(d0));
	if (W(d0) >= 0xF)
		d0 = 0xF;
	/* + */
	w8(a1 + mapping_frame, B(d0));
	if (r8(a0 + subtype) < 0x10)
		goto loc_204D8;
	a1 = r32(a0 + objoff_3C); /* a1=object */
	{
		bool borrow = W(d1) < 0xF;
		SETW(d1, W(d1) - 0xF);
		if (borrow)
			d1 = 0;
	}
	/* + */
	SETW(d1, W(d1) + 0x13);
	w8(a1 + mapping_frame, B(d1));

loc_204D8:
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo17_DeleteObject */
		return;
	}
	DisplaySprite(); /* JmpTo9_DisplaySprite */
	return;

loc_204F0:
	d0 = 0x13;
	w8(a0 + mapping_frame, B(d0));
	w8(a1 + mapping_frame, B(d0));
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo17_DeleteObject */
		return;
	}
}

/* loc_20510: */
void Obj13_ChkDel(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo17_DeleteObject */
		return;
	}
	DisplaySprite(); /* JmpTo9_DisplaySprite */
}

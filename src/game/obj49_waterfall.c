/*
 * Object 49 - Waterfall from EHZ
 * s2.asm: Obj49 (Sprite_20B9E) .. Obj49_Display.
 */
#include "s2.h"

/* Sprite_20B9E: */
void Obj49(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj49_Index + EXT16(W(d0))));
	/* off_20BAC: Obj49_Index */
	switch (W(d0)) {
	case 0: Obj49_Init(); break;
	case 2: Obj49_ChkDel(); break;
	default: not_yet_fatal("Obj49: routine outside Obj49_Index");
	}
}

/* loc_20BB0: Obj49_Main: */
void Obj49_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj49_MapUnc_20C50);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Waterfall, 1, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 64 / 2);
	w16(a0 + objoff_30, r16(a0 + x_pos));
	w8(a0 + priority, 0);
	w8(a0 + y_radius, 256 / 2);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_explicit_height);
	Obj49_ChkDel();
}

/* loc_20BEA: */
void Obj49_ChkDel(void)
{
	if (r16(Two_player_mode) == 0) {
		SETW(d0, r16(a0 + x_pos));
		SETW(d0, W(d0) & 0xFF80);
		SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
		if (W(d0) > 0x280) {
			DeleteObject(); /* JmpTo18_DeleteObject */
			return;
		}
	}
	/* + */
	SETW(d1, r16(a0 + x_pos));
	SETW(d2, W(d1));
	SETW(d1, W(d1) - 0x40);
	SETW(d2, W(d2) + 0x40);
	SETB(d3, r8(a0 + subtype));
	w8(a0 + mapping_frame, 0);
	SETW(d0, r16(MainCharacter + x_pos));
	if (W(d0) < W(d1))
		goto loc_20C36;
	if (W(d0) >= W(d2))
		goto loc_20C36;
	w8(a0 + mapping_frame, 1);
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + B(d3));
	DisplaySprite(); /* JmpTo10_DisplaySprite */
	return;

loc_20C36:
	SETW(d0, r16(Sidekick + x_pos));
	if (W(d0) < W(d1))
		goto Obj49_Display;
	if (W(d0) >= W(d2))
		goto Obj49_Display;
	w8(a0 + mapping_frame, 1);

/* loc_20C48: */
Obj49_Display:
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + B(d3));
	DisplaySprite(); /* JmpTo10_DisplaySprite */
}

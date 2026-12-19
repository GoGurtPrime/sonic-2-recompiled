/*
 * Object 7D - Points that can be gotten at the end of an act (leftover from
 * S1) (unused).
 * s2.asm: Obj7D (Sprite_1F624), Obj7D_Init, Obj7D_NoAdd, Obj7D_Main.
 */
#include "s2.h"

/* FIX: hidden_points_value - The 100-point hidden bonus (subtype 3) gives only 10 points */

/* Sprite_1F624: */
void Obj7D(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_1F632: Obj7D_States: Obj7D_Index */
	SETW(d1, r16(Obj7D_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj7D_Init(); break;
	case 0x2: Obj7D_Main(); break;
	default:  not_yet_fatal("Obj7D: routine outside Obj7D_Index");
	}
}

/* loc_1F636: */
void Obj7D_Init(void)
{
	u16 index;

	d2 = 0x10;
	SETW(d3, W(d2));
	SETW(d3, W(d3) + W(d3));
	a1 = MainCharacter; /* a1=character */
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d2));
	if (W(d0) >= W(d3)) {
		Obj7D_NoAdd();
		return;
	}
	SETW(d1, r16(a1 + y_pos));
	SETW(d1, W(d1) - r16(a0 + y_pos));
	SETW(d1, W(d1) + W(d2));
	if (W(d1) >= W(d3)) {
		Obj7D_NoAdd();
		return;
	}
	if (r16(Debug_placement_mode) != 0) {
		Obj7D_NoAdd();
		return;
	}
	if (r8(f_bigring) != 0) {
		Obj7D_NoAdd();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj7D_MapUnc_1F6FE);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_EndPoints, 0, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 0);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + mapping_frame, r8(a0 + subtype));
	w16(a0 + objoff_30, 0x77);
	SETW(d0, SndID_Bonus);
	PlaySound();
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) + W(d0));
	index = W(d0);
	/* word_1F6D2 */
	SETW(d0, r16(word_1F6D2 + EXT16(W(d0))));
	if (fix.hidden_points_value && index == 6) {
		/* This should give 100 points, not 10 (the table has 1 instead
		 * of 10). */
		SETW(d0, 10);
	}
	AddPoints();
	Obj7D_NoAdd();
}

void Obj7D_NoAdd(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo11_DeleteObject */
		return;
	}
}

/* loc_1F6DA: */
void Obj7D_Main(void)
{
	w16(a0 + objoff_30, r16(a0 + objoff_30) - 1);
	if ((s16)r16(a0 + objoff_30) < 0) {
		DeleteObject(); /* JmpTo12_DeleteObject */
		return;
	}
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo12_DeleteObject */
		return;
	}
	DisplaySprite();
}

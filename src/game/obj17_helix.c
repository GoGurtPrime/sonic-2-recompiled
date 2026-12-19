/*
 * Object 17 - GHZ rotating log helix spikes (from Sonic 1, unused).
 * s2.asm: Obj17 (Sprite_10310), Obj17_Init, Obj17_MakeHelix, Obj17_Main,
 * Obj17_DelAll, Obj17_DelLoop, Obj17_RotateSpike, Obj17_Display.
 */
#include "s2.h"

/* Sprite_10310: */
void Obj17(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_1031E: Obj17_Index */
	SETW(d1, r16(Obj17_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj17_Init(); break;
	case 2: Obj17_Main(); break;
	case 4: Obj17_Display(); break;
	default: not_yet_fatal("Obj17: routine outside Obj17_Index");
	}
}

/* loc_10324: Obj17_Main: */
void Obj17_Init(void)
{
	bool borrow;

	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj17_MapUnc_10452);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_GHZ_Spiked_Log, 2, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 3);
	w8(a0 + width_pixels, 16 / 2);
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	SETB(d4, r8(a0 + id));
	a2 = a0 + subtype; /* move helix length to a2 */
	d1 = 0;
	SETB(d1, r8(a2)); /* move a2 to d1 */
	w8(a2, 0);
	a2 += 1;
	SETW(d0, W(d1));
	SETW(d0, W(d0) >> 1);
	SETW(d0, W(d0) << 4);
	SETW(d3, W(d3) - W(d0));
	borrow = B(d1) < 2;
	SETB(d1, B(d1) - 2);
	if (borrow) {
		Obj17_Main();
		return;
	}
	d6 = 0;
	/* loc_10372: Obj17_MakeHelix: */
	do {
		if (!AllocateObjectAfterCurrent())
			break;
		w8(a0 + subtype, r8(a0 + subtype) + 1);
		SETW(d5, W(a1));
		SETW(d5, W(d5) - (u16)Object_RAM);
		SETW(d5, W(d5) >> object_size_bits);
		SETW(d5, W(d5) & 0x7F);
		w8(a2, B(d5));
		a2 += 1;
		w8(a1 + routine, 4);
		w8(a1 + id, B(d4)); /* load obj17 */
		w16(a1 + y_pos, W(d2));
		w16(a1 + x_pos, W(d3));
		w32(a1 + mappings, r32(a0 + mappings));
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_GHZ_Spiked_Log, 2, 0));
		Adjust2PArtPointer2();
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + priority, 3);
		w8(a1 + width_pixels, 16 / 2);
		w8(a1 + objoff_3E, B(d6));
		SETB(d6, B(d6) + 1);
		SETB(d6, B(d6) & 7);
		SETW(d3, W(d3) + 0x10);
		if (W(d3) == r16(a0 + x_pos)) {
			w8(a0 + objoff_3E, B(d6));
			SETB(d6, B(d6) + 1);
			SETB(d6, B(d6) & 7);
			SETW(d3, W(d3) + 0x10);
			w8(a0 + subtype, r8(a0 + subtype) + 1);
		}
	} while (dbf(&d1)); /* repeat d1 times (helix length) */

	Obj17_Main();
}

/* loc_103E8: Obj17_Action: */
void Obj17_Main(void)
{
	Obj17_RotateSpike();
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		Obj17_DelAll();
		return;
	}
	DisplaySprite();
}

/* loc_10404: */
void Obj17_DelAll(void)
{
	bool borrow;

	d2 = 0;
	a2 = a0 + subtype; /* move helix length to a2 */
	SETB(d2, r8(a2)); /* move a2 to d2 */
	a2 += 1;
	borrow = B(d2) < 2;
	SETB(d2, B(d2) - 2);
	if (!borrow) {
		/* loc_10410: Obj17_DelLoop: */
		do {
			d0 = 0;
			SETB(d0, r8(a2));
			a2 += 1;
			SETW(d0, W(d0) << object_size_bits);
			d0 += Object_RAM;
			a1 = d0; /* a1=object */
			DeleteObject2(); /* delete object */
		} while (dbf(&d2)); /* repeat d2 times (helix length) */
	}
	/* loc_10426: BranchTo2_DeleteObject: */
	DeleteObject();
}

/* sub_1042A: */
void Obj17_RotateSpike(void)
{
	SETB(d0, r8(Logspike_anim_frame));
	w8(a0 + collision_flags, col_none); /* make object harmless */
	SETB(d0, B(d0) + r8(a0 + objoff_3E));
	SETB(d0, B(d0) & 7);
	w8(a0 + mapping_frame, B(d0)); /* change current frame */
	if (B(d0) != 0)
		return;
	w8(a0 + collision_flags, col_8x32 | col_hurt); /* make object harmful */
}

/* loc_1044A: */
void Obj17_Display(void)
{
	Obj17_RotateSpike();
	DisplaySprite();
}

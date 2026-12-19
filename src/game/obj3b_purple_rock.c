/*
 * Object 3B - Purple rock (leftover from S1). s2.asm: Obj3B (Sprite_15CC8),
 * Obj3B_Init, Obj3B_Main.
 */
#include "s2.h"

/* ----------------------------------------------------------------------------
 * Object 3B - Purple rock (leftover from S1)
 * ----------------------------------------------------------------------------
 * Sprite_15CC8: */
void Obj3B(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_15CD6: */
	SETW(d1, r16(Obj3B_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj3B_Init(); break; /* 0 */
	case 0x2: Obj3B_Main(); break; /* 2 */
	default:  not_yet_fatal("Obj3B: routine outside Obj3B_Index");
	}
}

/* loc_15CDA: */
void Obj3B_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj3B_MapUnc_15D2E);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_GHZ_Purple_Rock, 3, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 38 / 2);
	w8(a0 + priority, 4);
	Obj3B_Main();
}

/* loc_15D02: */
void Obj3B_Main(void)
{
	SETW(d1, 0x1B);
	SETW(d2, 0x10);
	SETW(d3, 0x10);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	/* This code contains a bugfix that Sonic 1 lacks: in Sonic 1,
	 * DisplaySprite is called right here, resulting in a
	 * display-after-delete bug when DeleteObject is called.
	 * This, combined with leftover debugging code in REV00's BuildSprites
	 * function, show that an effort was made to eliminate
	 * display-after-delete bugs during Sonic 2's development. */
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

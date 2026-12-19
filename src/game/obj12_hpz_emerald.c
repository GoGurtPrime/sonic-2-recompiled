/*
 * Object 12 - Emerald from Hidden Palace Zone (unused)
 * s2.asm: Obj12 (Sprite_2031C) .. Obj12_Main.
 */
#include "s2.h"

/* Sprite_2031C: */
void Obj12(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj12_Index + EXT16(W(d0))));
	/* off_2032A: Obj12_Index */
	switch (W(d0)) {
	case 0: Obj12_Init(); break;
	case 2: Obj12_Main(); break;
	default: not_yet_fatal("Obj12: routine outside Obj12_Index");
	}
}

/* loc_2032E: */
void Obj12_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj12_MapUnc_20382);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HPZ_Emerald, 3, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 64 / 2);
	w8(a0 + priority, 4);
	Obj12_Main();
}

/* loc_20356: */
void Obj12_Main(void)
{
	SETW(d1, 0x20);
	SETW(d2, 0x10);
	SETW(d3, 0x10);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		/* JmpTo16_DeleteObject (removeJmpTos is off, so this is a
		 * real jump to DeleteObject) */
		DeleteObject();
		return;
	}
	DisplaySprite(); /* JmpTo8_DisplaySprite */
}

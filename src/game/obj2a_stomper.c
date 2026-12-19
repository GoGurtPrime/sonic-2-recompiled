/*
 * Object 2A - Stomper from MCZ.
 * s2.asm: Obj2A (Sprite_115C4), Obj2A_Init, Obj2A_Main.
 */
#include "s2.h"

/* Sprite_115C4: */
void Obj2A(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_115D2: Obj2A_Index */
	SETW(d1, r16(Obj2A_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj2A_Init(); break;
	case 2: Obj2A_Main(); break;
	default: not_yet_fatal("Obj2A: routine outside Obj2A_Index");
	}
}

/* loc_115D6: */
void Obj2A_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj2A_MapUnc_11666);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 2, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	w16(a0 + objoff_32, r16(a0 + y_pos));
	w8(a0 + y_radius, 160 / 2);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_explicit_height);
	Obj2A_Main();
}

/* loc_11610: */
void Obj2A_Main(void)
{
	if (r8(a0 + routine_secondary) == 0) {
		w16(a0 + objoff_30, r16(a0 + objoff_30) + 1);
		if (r16(a0 + objoff_30) == 0x60)
			w8(a0 + routine_secondary, 2);
	} else {
		/* subq.w #8 / bhi: branch while the result is above zero (no
		 * borrow and not zero) */
		bool hi = r16(a0 + objoff_30) > 8;
		w16(a0 + objoff_30, r16(a0 + objoff_30) - 8);
		if (!hi) {
			w16(a0 + objoff_30, 0);
			w8(a0 + routine_secondary, 0);
		}
	}
	SETW(d0, r16(a0 + objoff_32));
	SETW(d0, W(d0) - r16(a0 + objoff_30));
	w16(a0 + y_pos, W(d0));
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	SETW(d2, 0x40);
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	MarkObjGone();
}

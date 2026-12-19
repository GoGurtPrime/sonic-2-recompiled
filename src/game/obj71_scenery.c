/*
 * Object 71 - Bridge stake and pulsing orb from Hidden Palace Zone (and MTZ
 * lava bubble).
 * s2.asm: Obj71 (Sprite_112F0), Obj71_Init, Obj71_Main.
 */
#include "s2.h"

/* Sprite_112F0: */
void Obj71(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_112FE: Obj71_Index */
	SETW(d1, r16(Obj71_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj71_Init(); break;
	case 2: Obj71_Main(); break;
	default: not_yet_fatal("Obj71: routine outside Obj71_Index");
	}
}

/* loc_1131A: */
void Obj71_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF);
	SETW(d0, W(d0) << 3);
	a1 = Obj71_InitData;
	a1 = a1 + EXT16(W(d0));
	w8(a0 + mapping_frame, r8(a1));
	w32(a0 + mappings, r32(a1));
	a1 += 4;
	w16(a0 + art_tile, r16(a1));
	a1 += 2;
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, r8(a1));
	a1 += 1;
	w8(a0 + priority, r8(a1));
	a1 += 1;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF0);
	SETB(d0, B(d0) >> 4);
	w8(a0 + anim, B(d0));
	Obj71_Main();
}

/* loc_1135C: */
void Obj71_Main(void)
{
	a1 = Ani_obj71;
	AnimateSprite();
	MarkObjGone();
}

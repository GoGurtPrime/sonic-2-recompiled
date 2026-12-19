/*
 * Object 29 - "100 points" text.
 * s2.asm: Obj29 (Sprite_11DC6), Obj29_Init, Obj29_Main.
 */
#include "s2.h"

/* Sprite_11DC6: */
void Obj29(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj29_Index + EXT16(W(d0))));
	/* off_11DD4: Obj29_Index */
	switch (index) {
	case 0: Obj29_Init(); break;
	case 2: Obj29_Main(); break;
	default: not_yet_fatal("Obj29: routine outside Obj29_Index");
	}
}

void Obj29_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj29_MapUnc_11ED0);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Numbers, 0, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 1);
	w8(a0 + width_pixels, 16 / 2);
	w16(a0 + y_vel, (u16)-0x300); /* set initial speed (upwards) */
	Obj29_Main();
}

void Obj29_Main(void)
{
	if ((s16)r16(a0 + y_vel) >= 0) { /* test speed */
		DeleteObject();          /* if it's positive (>= 0), delete the object */
		return;
	}
	ObjectMove();                                      /* move the points */
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);           /* slow down */
	DisplaySprite();
}

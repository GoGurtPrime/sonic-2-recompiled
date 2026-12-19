/*
 * Object 38 - Shield.
 * s2.asm: Obj38 (Sprite_1D8F2) .. return_1D976.
 */
#include "s2.h"

/* Sprite_1D8F2: */
void Obj38(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj38_Index + EXT16(W(d0))));
	/* off_1D900: Obj38_Index */
	switch (index) {
	case 0: Obj38_Main(); break;
	case 2: Obj38_Shield(); break;
	default: not_yet_fatal("Obj38: routine outside Obj38_Index");
	}
}

/* loc_1D904: */
void Obj38_Main(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj38_MapUnc_1DBE4);
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 1);
	w8(a0 + width_pixels, 48 / 2);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Shield, 0, 0));
	Adjust2PArtPointer();
	Obj38_Shield();
}

/* loc_1D92C: */
void Obj38_Shield(void)
{
	a2 = EXT16(r16(a0 + parent)); /* a2=character */
	if (r8(a2 + status_secondary) & (1 << status_secondary_invincible))
		return; /* return_1D976 */
	if (!(r8(a2 + status_secondary) & (1 << status_secondary_shield))) {
		DeleteObject(); /* JmpTo7_DeleteObject */
		return;
	}
	w16(a0 + x_pos, r16(a2 + x_pos));
	w16(a0 + y_pos, r16(a2 + y_pos));
	w8(a0 + status, r8(a2 + status));
	w16(a0 + art_tile, r16(a0 + art_tile) & drawing_mask);
	if ((s16)r16(a2 + art_tile) < 0)
		w16(a0 + art_tile, r16(a0 + art_tile) | high_priority);
	Obj38_Display();
}

/* loc_1D964: */
void Obj38_Display(void)
{
	a1 = Ani_obj38;
	AnimateSprite();
	DisplaySprite();
}

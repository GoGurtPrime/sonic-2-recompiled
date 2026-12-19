/*
 * Object 25 - A ring (usually only placed through placement mode).
 * s2.asm: Obj25 (Sprite_11F44) .. Obj25_Delete. CollectRing is in rings.c.
 *
 * ring_base_x_pos = objoff_32
 */
#include "s2.h"

/* Sprite_11F44: Obj_Ring: */
void Obj25(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj25_Index + EXT16(W(d0))));
	/* off_11F52: Obj25_Index */
	switch (index) {
	case 0: Obj25_Init(); break;
	case 2: Obj25_Animate(); break;
	case 4: Obj25_Collect(); break;
	case 6: Obj25_Sparkle(); break;
	case 8: Obj25_Delete(); break;
	default: not_yet_fatal("Obj25: routine outside Obj25_Index");
	}
}

/* loc_11F5C: Obj_25_sub_0: */
void Obj25_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + ring_base_x_pos, r16(a0 + x_pos));
	w32(a0 + mappings, Obj25_MapUnc_12382);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Ring, 1, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 2);
	w8(a0 + collision_flags, col_12x12 | col_item);
	w8(a0 + width_pixels, 16 / 2);
	Obj25_Animate();
}

/* loc_11F90: Obj_25_sub_2: */
void Obj25_Animate(void)
{
	w8(a0 + mapping_frame, r8(Rings_anim_frame));
	SETW(d0, r16(a0 + ring_base_x_pos));
	MarkObjGone2();
}

/* loc_11F9E: Obj_25_sub_4: */
void Obj25_Collect(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + collision_flags, col_none);
	w8(a0 + priority, 1);
	CollectRing();
	Obj25_Sparkle();
}

/* loc_11FB0: Obj_25_sub_6: */
void Obj25_Sparkle(void)
{
	a1 = Ani_Ring;
	AnimateSprite();
	DisplaySprite();
}

/* loc_11FBE: BranchTo4_DeleteObject */
void Obj25_Delete(void)
{
	DeleteObject();
}

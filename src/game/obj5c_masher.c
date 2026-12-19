/*
 * Object 5C - Masher (jumping piranha fish badnik) from EHZ.
 * s2.asm: Obj5C (Sprite_2D394) .. Obj5C_Main.
 *
 * Obj5C_initial_y_pos = objoff_30
 */
#include "s2.h"

static void Obj5C_Init(void);
static void Obj5C_Main(void);

/* Sprite_2D394: */
void Obj5C(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_2D3A6: Obj5C_Index */
	SETW(d1, r16(Obj5C_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj5C_Init(); break;
	case 2: Obj5C_Main(); break;
	default: not_yet_fatal("Obj5C: routine outside Obj5C_Index");
	}
	MarkObjGone();
}

/* loc_2D3AA: */
static void Obj5C_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj5C_MapUnc_2D442);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Masher, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	w8(a0 + collision_flags, col_24x32);
	w8(a0 + width_pixels, 32 / 2);
	w16(a0 + y_vel, (u16)-0x400);
	w16(a0 + Obj5C_initial_y_pos, r16(a0 + y_pos)); /* set initial (and lowest) y position */
	Obj5C_Main();
}

/* loc_2D3E4: */
static void Obj5C_Main(void)
{
	a1 = Ani_obj5C;
	AnimateSprite();
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x18); /* apply gravity */
	SETW(d0, r16(a0 + Obj5C_initial_y_pos));
	if (W(d0) < r16(a0 + y_pos)) { /* has object reached its initial y position? */
		w16(a0 + y_pos, W(d0));
		w16(a0 + y_vel, (u16)-0x500); /* jump */
	}
	w8(a0 + anim, 1);
	SETW(d0, W(d0) - 0xC0);
	if (W(d0) >= r16(a0 + y_pos))
		return;
	w8(a0 + anim, 0);
	if ((s16)r16(a0 + y_vel) < 0) /* is object falling? */
		return; /* if not, branch */
	w8(a0 + anim, 2); /* use closed mouth animation */
}

/*
 * Object 4A - Octus (octopus badnik) from OOZ.
 * s2.asm: Obj4A (Sprite_2CA14) .. Obj4A_FireBullet.
 *
 * octus_start_position = objoff_2A
 */
#include "s2.h"

static void Obj4A_Init(void);
static void Obj4A_Main(void);
static void Obj4A_Angry(void);
static void Obj4A_Bullet(void);
static void Obj4A_WaitForCharacter(void);
static void Obj4A_DelayBeforeMoveUp(void);
static void Obj4A_MoveUp(void);
static void Obj4A_Hover(void);
static void Obj4A_MoveDown(void);
static void Obj4A_FireBullet(void);

/* Sprite_2CA14: */
void Obj4A(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_2CA22: Obj4A_Index */
	SETW(d1, r16(Obj4A_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj4A_Init(); break;
	case 2: Obj4A_Main(); break;
	case 4: Obj4A_Angry(); break; /* unused */
	case 6: Obj4A_Bullet(); break;
	default: not_yet_fatal("Obj4A: routine outside Obj4A_Index");
	}
}

/* loc_2CA2A: */
static void Obj4A_Bullet(void)
{
	w16(a0 + objoff_2C, r16(a0 + objoff_2C) - 1);
	if ((s16)r16(a0 + objoff_2C) >= 0)
		return;
	ObjectMove();
	a1 = Ani_obj4A;
	AnimateSprite();
	MarkObjGone();
}

/* loc_2CA46: Used by removed sub-object */
static void Obj4A_Angry(void)
{
	w16(a0 + objoff_2C, r16(a0 + objoff_2C) - 1);
	if (r16(a0 + objoff_2C) == 0) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* loc_2CA52: */
static void Obj4A_Init(void)
{
	w32(a0 + mappings, Obj4A_MapUnc_2CBFE);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Octus, 1, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + collision_flags, col_32x16);
	w8(a0 + priority, 4);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + y_radius, 22 / 2);
	w8(a0 + x_radius, 16 / 2);
	ObjectMoveAndFall();
	ObjCheckFloorDist();
	if ((s16)W(d1) < 0) {
		w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
		w16(a0 + y_vel, 0);
		w8(a0 + routine, r8(a0 + routine) + 2);
		SETW(d0, r16(a0 + x_pos));
		SETW(d0, W(d0) - r16(MainCharacter + x_pos));
		if ((s16)W(d0) < 0)
			w8(a0 + status, r8(a0 + status) ^ (1 << status_npc_x_flip));
	}
	w16(a0 + octus_start_position, r16(a0 + y_pos));
}

/* loc_2CAB8: */
static void Obj4A_Main(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_2CAD4: Obj4A_Main_Index */
	SETW(d1, r16(Obj4A_Main_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj4A_WaitForCharacter(); break;
	case 2: Obj4A_DelayBeforeMoveUp(); break;
	case 4: Obj4A_MoveUp(); break;
	case 6: Obj4A_Hover(); break;
	case 8: Obj4A_MoveDown(); break;
	default: not_yet_fatal("Obj4A: routine_secondary outside Obj4A_Main_Index");
	}
	a1 = Ani_obj4A;
	AnimateSprite();
	MarkObjGone();
}

/* loc_2CADE: */
static void Obj4A_WaitForCharacter(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) - r16(MainCharacter + x_pos));
	if ((s16)W(d0) > 0x80)
		return;
	if ((s16)W(d0) < -0x80)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim, 3);
	w16(a0 + objoff_2C, 0x20);
}

/* loc_2CB04: */
static void Obj4A_DelayBeforeMoveUp(void)
{
	w16(a0 + objoff_2C, r16(a0 + objoff_2C) - 1);
	if ((s16)r16(a0 + objoff_2C) >= 0)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim, 4);
	w16(a0 + y_vel, (u16)-0x200);
	ObjectMove();
}

/* loc_2CB20: */
static void Obj4A_MoveUp(void)
{
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x10);
	if ((s16)r16(a0 + y_vel) < 0) {
		ObjectMove();
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2C, 60);
	Obj4A_FireBullet();
}

/* loc_2CB3A: */
static void Obj4A_Hover(void)
{
	w16(a0 + objoff_2C, r16(a0 + objoff_2C) - 1);
	if ((s16)r16(a0 + objoff_2C) >= 0)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
}

/* loc_2CB48: */
static void Obj4A_MoveDown(void)
{
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x10);
	SETW(d0, r16(a0 + y_pos));
	if (W(d0) < r16(a0 + octus_start_position)) {
		ObjectMove();
		return;
	}
	w8(a0 + routine_secondary, 0);
	w8(a0 + anim, 0);
	w16(a0 + y_vel, 0);
	w8(a0 + mapping_frame, 1);
}

/* loc_2CB70: */
static void Obj4A_FireBullet(void)
{
	/* In the Simon Wai beta, the object loads another object
	 * here, which makes it look angry as it fires.
	 * This object would have used Obj4A_Angry. */
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_Octus); /* load obj4A */
	w8(a1 + routine, 6);
	w32(a1 + mappings, Obj4A_MapUnc_2CBFE);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Octus, 1, 0));
	w8(a1 + priority, 4);
	w8(a1 + width_pixels, 32 / 2);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + objoff_2C, 0xF);
	w8(a1 + render_flags, r8(a0 + render_flags));
	w8(a1 + status, r8(a0 + status));
	w8(a1 + anim, 2);
	w8(a1 + collision_flags, col_8x8 | col_hurt);
	w16(a1 + x_vel, (u16)-0x200);
	if (r8(a1 + render_flags) & (1 << render_flags_x_flip))
		w16(a1 + x_vel, (u16)-r16(a1 + x_vel));
}

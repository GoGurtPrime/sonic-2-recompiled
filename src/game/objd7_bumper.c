/*
 * Object D7 - Bumper from Casino Night Zone (hexagonal, optionally moving).
 * s2.asm: ObjD7 (Sprite_2C448) .. loc_2C5F8.
 */
#include "s2.h"

static void ObjD7_Init(void);
static void ObjD7_Main(void);
static void ObjD7_BouncePlayerOff(void);
static void ObjD7_MainContinued(void);

/* Sprite_2C448: */
void ObjD7(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(ObjD7_Index + EXT16(W(d0))));
	/* off_2C456: ObjD7_Index */
	switch (index) {
	case 0: ObjD7_Init(); break;
	case 2: ObjD7_Main(); break;
	default: not_yet_fatal("ObjD7: routine outside ObjD7_Index");
	}
}

/* loc_2C45A: */
static void ObjD7_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, ObjD7_MapUnc_2C626);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CNZHexBumper, 2, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 1);
	w8(a0 + collision_flags, col_32x16 | col_special);
	if (r8(a0 + status) & 1 << status_npc_x_flip)
		w8(a0 + objoff_34, 1);
	SETW(d0, r16(a0 + x_pos));
	SETW(d1, W(d0));
	SETW(d0, W(d0) - 0x60);
	w16(a0 + objoff_30, W(d0));
	SETW(d1, W(d1) + 0x60);
	w16(a0 + objoff_32, W(d1));
	ObjD7_Main();
}

/* loc_2C4AC: */
static void ObjD7_Main(void)
{
	u8 old;

	SETB(d0, r8(a0 + collision_property));
	if (B(d0) == 0) {
		ObjD7_MainContinued();
		return;
	}
	a1 = MainCharacter; /* a1=character */
	old = r8(a0 + collision_property);
	w8(a0 + collision_property, old & ~1);
	if (old & 1)
		ObjD7_BouncePlayerOff();
	a1 = Sidekick; /* a1=character */
	old = r8(a0 + collision_property);
	w8(a0 + collision_property, old & ~2);
	if (old & 2)
		ObjD7_BouncePlayerOff();
	w8(a0 + collision_property, 0);
	ObjD7_MainContinued();
}

/* loc_2C4D8: */
static void ObjD7_BouncePlayerOff(void)
{
	SETW(d1, r16(a0 + x_pos));
	SETW(d2, r16(a0 + y_pos));
	SETW(d1, W(d1) - r16(a1 + x_pos));
	SETW(d2, W(d2) - r16(a1 + y_pos));
	CalcAngle();
	SETB(d0, B(d0) + 0x20);
	SETW(d0, W(d0) & 0xC0);
	if (W(d0) == 0x40) {
		/* loc_2C516: ObjD7_BounceDown: */
		w16(a1 + x_vel, r16(a1 + x_vel) - 0x200);
		if ((s16)W(d1) < 0)
			w16(a1 + x_vel, r16(a1 + x_vel) + 0x400);
		w16(a1 + y_vel, (u16)-0x800);
		w8(a0 + anim, 1);
	} else if (W(d0) == 0x80) {
		/* loc_2C534: ObjD7_BounceRight: */
		w16(a1 + x_vel, 0x800);
		w8(a0 + anim, 2);
	} else if (W(d0) == 0xC0) {
		/* loc_2C542: ObjD7_BounceUp: */
		w16(a1 + x_vel, r16(a1 + x_vel) - 0x200);
		if ((s16)W(d1) < 0)
			w16(a1 + x_vel, r16(a1 + x_vel) + 0x400);
		w16(a1 + y_vel, 0x800);
		w8(a0 + anim, 1);
	} else {
		w16(a1 + x_vel, (u16)-0x800);
		w8(a0 + anim, 2);
	}
	/* loc_2C55E: ObjD7_BounceEnd: */
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_rolljumping));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	w8(a1 + jumping, 0);
	SETW(d0, SndID_Bumper);
	PlaySound();
}

/* loc_2C57E: */
static void ObjD7_MainContinued(void)
{
	a1 = Ani_objD7;
	AnimateSprite();
	if (r8(a0 + subtype) == 0) {
		MarkObjGone();
		return;
	}
	if (r8(a0 + objoff_34) != 0) {
		SETW(d0, r16(a0 + x_pos));
		SETW(d0, W(d0) - 1);
		if (W(d0) == r16(a0 + objoff_30))
			w8(a0 + objoff_34, 0);
		w16(a0 + x_pos, W(d0));
	} else {
		/* loc_2C5AE: */
		SETW(d0, r16(a0 + x_pos));
		SETW(d0, W(d0) + 1);
		if (W(d0) == r16(a0 + objoff_32))
			w8(a0 + objoff_34, 1);
		w16(a0 + x_pos, W(d0));
	}

	/* loc_2C5C4: */
	if (r16(Two_player_mode) != 0) {
		DisplaySprite();
		return;
	}
	SETW(d0, r16(a0 + objoff_30));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		SETW(d0, r16(a0 + objoff_32));
		SETW(d0, W(d0) & 0xFF80);
		SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
		if (W(d0) > 0x280)
			goto loc_2C5F8;
	}
	DisplaySprite();
	return;

loc_2C5F8:
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0) {
		u32 addr = a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0));
		w8(addr, r8(addr) & ~0x80);
	}
	DeleteObject();
}

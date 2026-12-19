/*
 * Object 44 - Round bumper from Casino Night Zone.
 * s2.asm: Obj44 (Sprite_1F730), Obj44_Init, Obj44_Main,
 * Obj44_BumpCharacter, loc_1F83E.
 */
#include "s2.h"

/* Sprite_1F730: */
void Obj44(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_1F73E: Obj44_States: Obj44_Index */
	SETW(d1, r16(Obj44_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj44_Init(); break;
	case 0x2: Obj44_Main(); break;
	default:  not_yet_fatal("Obj44: routine outside Obj44_Index");
	}
}

/* loc_1F742: */
void Obj44_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj44_Main */
	w32(a0 + mappings, Obj44_MapUnc_1F85A);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CNZRoundBumper, 2, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 1);
	w8(a0 + collision_flags, col_16x16_alt | col_special);
	Obj44_Main();
}

/* loc_1F770: */
void Obj44_Main(void)
{
	u8 property;

	SETB(d0, r8(a0 + collision_property));
	if (B(d0) == 0) {
		loc_1F83E();
		return;
	}
	a1 = MainCharacter; /* a1=character */
	property = r8(a0 + collision_property);
	w8(a0 + collision_property, property & ~(1 << 0));
	if (property & (1 << 0))
		Obj44_BumpCharacter();
	a1 = Sidekick; /* a1=character */
	property = r8(a0 + collision_property);
	w8(a0 + collision_property, property & ~(1 << 1));
	if (property & (1 << 1))
		Obj44_BumpCharacter();
	w8(a0 + collision_property, 0);
	loc_1F83E();
}

/* loc_1F79C: */
void Obj44_BumpCharacter(void)
{
	SETW(d1, r16(a0 + x_pos));
	SETW(d2, r16(a0 + y_pos));
	SETW(d1, W(d1) - r16(a1 + x_pos));
	SETW(d2, W(d2) - r16(a1 + y_pos));
	CalcAngle();
	SETB(d1, r8(Level_frame_counter));
	SETW(d1, W(d1) & 3);
	SETW(d0, W(d0) + W(d1));
	CalcSine();
	d1 = (u32)((s32)(s16)W(d1) * -0x700);
	d1 = (u32)((s32)d1 >> 8);
	w16(a1 + x_vel, W(d1));
	d0 = (u32)((s32)(s16)W(d0) * -0x700);
	d0 = (u32)((s32)d0 >> 8);
	w16(a1 + y_vel, W(d0));
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_rolljumping));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	w8(a1 + jumping, 0);
	w8(a0 + anim, 1);
	SETW(d0, SndID_Bumper);
	PlaySound();
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0) {
		u32 entry = a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0));
		if (r8(entry) >= 0x8A)
			return; /* return_1F83C */
		w8(entry, r8(entry) + 1);
	}
	d0 = 1;
	a3 = EXT16(W(a1));
	AddPoints2();
	if (!AllocateObject())
		return; /* return_1F83C */
	w8(a1 + id, ObjID_Points); /* load obj29 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w8(a1 + mapping_frame, 4);
}

void loc_1F83E(void)
{
	a1 = Ani_obj44;
	AnimateSprite();
	MarkObjGone();
}

/*
 * Object 42 - Steam Spring from MTZ.
 * s2.asm: Obj42 (Sprite_26634) .. loc_2683A.
 */
#include "s2.h"

/* Sprite_26634: */
void Obj42(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj42_Index + EXT16(W(d0))));
	/* off_26642: Obj42_Index */
	switch (W(d0)) {
	case 0: Obj42_Init(); break;
	case 2: loc_26688(); break;
	case 4: loc_2683A(); break;
	default: not_yet_fatal("Obj42: routine outside Obj42_Index");
	}
}

/* loc_26648: */
void Obj42_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj42_MapUnc_2686C);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 3, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	Adjust2PArtPointer();
	w8(a0 + mapping_frame, 7);
	w16(a0 + objoff_34, r16(a0 + y_pos));
	w16(a0 + objoff_36, 0x10);
	w16(a0 + y_pos, r16(a0 + y_pos) + 0x10);
	loc_26688();
}

void loc_26688(void)
{
	SETW(d1, 0x1B);
	SETW(d2, 0x10);
	SETW(d3, 0x10);
	SETW(d4, r16(a0 + x_pos));
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	{
		SAVE_REGS(); /* movem.l d1-d4,-(sp) */
		SolidObject_Always_SingleCharacter();
		if (r8(a0 + status) & (1 << p1_standing_bit))
			loc_2678E();
		RESTORE_D(1); RESTORE_D(2); RESTORE_D(3); RESTORE_D(4);
	}
	a1 = Sidekick; /* a1=character */
	d6 = p2_standing_bit;
	SolidObject_Always_SingleCharacter();
	if (r8(a0 + status) & (1 << p2_standing_bit))
		loc_2678E();
	SETB(d0, r8(a0 + routine_secondary));
	if (B(d0) == 0) {
		w16(a0 + objoff_32, r16(a0 + objoff_32) - 1);
		if ((s16)r16(a0 + objoff_32) >= 0)
			goto BranchTo_JmpTo18_MarkObjGone;
		w16(a0 + objoff_32, 0x3B);
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
		goto BranchTo_JmpTo18_MarkObjGone;
	}
	/* loc_266E4: */
	SETB(d0, B(d0) - 2);
	if (B(d0) == 0) {
		w16(a0 + objoff_36, r16(a0 + objoff_36) - 8);
		if (r16(a0 + objoff_36) == 0) {
			w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
			loc_2674C();
			w16(a1 + x_pos, r16(a1 + x_pos) + 0x28);
			loc_2674C();
			w16(a1 + x_pos, r16(a1 + x_pos) - 0x28);
			w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_x_flip);
		}
		/* loc_26708: */
		SETW(d0, r16(a0 + objoff_36));
		SETW(d0, W(d0) + r16(a0 + objoff_34));
		w16(a0 + y_pos, W(d0));
		goto BranchTo_JmpTo18_MarkObjGone;
	}
	/* loc_26716: */
	SETB(d0, B(d0) - 2);
	if (B(d0) == 0) {
		w16(a0 + objoff_32, r16(a0 + objoff_32) - 1);
		if ((s16)r16(a0 + objoff_32) >= 0)
			goto BranchTo_JmpTo18_MarkObjGone;
		w16(a0 + objoff_32, 0x3B);
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
		goto BranchTo_JmpTo18_MarkObjGone;
	}
	/* loc_2672C: */
	w16(a0 + objoff_36, r16(a0 + objoff_36) + 8);
	if (r16(a0 + objoff_36) == 0x10)
		w8(a0 + routine_secondary, 0);
	/* loc_2673C: */
	SETW(d0, r16(a0 + objoff_36));
	SETW(d0, W(d0) + r16(a0 + objoff_34));
	w16(a0 + y_pos, W(d0));

BranchTo_JmpTo18_MarkObjGone:
	MarkObjGone();
}

void loc_2674C(void)
{
	if (!AllocateObject())
		return;
	w8(a1 + id, r8(a0 + id)); /* load obj42 */
	w8(a1 + routine, r8(a1 + routine) + 4);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + objoff_34));
	w8(a1 + anim_frame_duration, 7);
	w32(a1 + mappings, r32(a0 + mappings));
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_MtzSteam, 1, 0));
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
	w8(a1 + width_pixels, 48 / 2);
	w8(a1 + priority, 4);
}

void loc_2678E(void)
{
	if (r8(a0 + routine_secondary) != 2)
		return;
	loc_26798();
}

void loc_26798(void)
{
	w16(a1 + y_vel, -0xA00);
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a1 + anim, AniIDSonAni_Spring);
	w8(a1 + routine, 2);
	w8(a1 + spindash_flag, 0);
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0)
		w16(a1 + x_vel, 0);
	if (d0 & 1) {
		w16(a1 + inertia, 1);
		w8(a1 + flip_angle, 1);
		w8(a1 + anim, AniIDSonAni_Walk);
		w8(a1 + flips_remaining, 0);
		w8(a1 + flip_speed, 4);
		if (!(d0 & 2))
			w8(a1 + flips_remaining, 1);
		if (r8(a1 + status) & (1 << status_player_x_flip)) {
			w8(a1 + flip_angle, -r8(a1 + flip_angle));
			w16(a1 + inertia, -r16(a1 + inertia));
		}
	}
	/* loc_26808: */
	SETB(d0, B(d0) & 0xC);
	if (B(d0) == 4) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
	}
	if (B(d0) == 8) {
		w8(a1 + top_solid_bit, 0xE);
		w8(a1 + lrb_solid_bit, 0xF);
	}
	SETW(d0, SndID_Spring);
	PlaySound();
}

void loc_2683A(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) < 0) {
		w8(a0 + anim_frame_duration, 7);
		w8(a0 + collision_flags, col_none);
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
		if (r8(a0 + mapping_frame) == 3)
			w8(a0 + collision_flags, col_32x8 | col_hurt);
		if (r8(a0 + mapping_frame) == 7) {
			DeleteObject(); /* JmpTo30_DeleteObject */
			return;
		}
	}
	DisplaySprite();
}

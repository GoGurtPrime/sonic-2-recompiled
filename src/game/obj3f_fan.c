/*
 * Object 3F - Fan from OOZ.
 * s2.asm: Obj3F (Sprite_2A7B0) .. return_2AA10.
 */
#include "s2.h"

/* Sprite_2A7B0: */
void Obj3F(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj3F_Index + EXT16(W(d0))));
	/* off_2A7BE: Obj3F_Index */
	switch (W(d0)) {
	case 0: Obj3F_Init(); break;
	case 2: Obj3F_Horizontal(); break; /* pushes horizontally */
	case 4: Obj3F_Vertical(); break;   /* pushes vertically */
	default: not_yet_fatal("Obj3F: routine outside Obj3F_Index");
	}
}

/* loc_2A7C4: */
void Obj3F_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj3F_MapUnc_2AA12);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_OOZFanHoriz, 3, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	if ((s8)r8(a0 + subtype) >= 0) {
		Obj3F_Horizontal();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj3F_MapUnc_2AAC4);
	Obj3F_Vertical();
}

/* Common head of Obj3F_Horizontal and Obj3F_Vertical: the on/off timer.
 * Then: true = the fan is off (objoff_32 clear). */
static bool Obj3F_Timer(void)
{
	if (!(r8(a0 + subtype) & (1 << 1))) {
		w16(a0 + objoff_30, r16(a0 + objoff_30) - 1);
		if ((s16)r16(a0 + objoff_30) < 0) {
			bool was_set;
			w16(a0 + objoff_34, 0);
			w16(a0 + objoff_30, 0x78);
			was_set = (r8(a0 + objoff_32) & 1) != 0;
			w8(a0 + objoff_32, r8(a0 + objoff_32) ^ 1);
			if (was_set)
				w16(a0 + objoff_30, 0xB4);
		}
	}
	/* loc_2A82A / loc_2A926: */
	return r8(a0 + objoff_32) == 0;
}

/* The fan-blade animation (loc_2A86A / loc_2A966) and the shared ending
 * (BranchTo_JmpTo26_MarkObjGone). which: 0 horizontal, 1 vertical. */
static void Obj3F_Common(int vertical)
{
	if (!Obj3F_Timer()) {
		w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
		if ((s8)r8(a0 + anim_frame_duration) >= 0)
			goto mark_gone;
		if (r16(a0 + objoff_34) >= 0x400)
			goto mark_gone;
		w16(a0 + objoff_34, r16(a0 + objoff_34) + 0x2A);
		w8(a0 + anim_frame_duration, r8(a0 + objoff_34));
		goto advance;
	}

	/* loc_2A84E / loc_2A94A: */
	a1 = MainCharacter; /* a1=character */
	if (vertical) loc_2A990(); else loc_2A894();
	a1 = Sidekick; /* a1=character */
	if (vertical) loc_2A990(); else loc_2A894();
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		goto mark_gone;
	w8(a0 + anim_frame_duration, 0);

advance:
	/* loc_2A86A: */
	w8(a0 + anim_frame, r8(a0 + anim_frame) + 1);
	if (r8(a0 + anim_frame) >= 6)
		w8(a0 + anim_frame, 0);
	/* loc_2A87C: */
	d0 = 0;
	if (r8(a0 + subtype) & 1)
		d0 = 5;
	/* loc_2A888: */
	SETB(d0, B(d0) + r8(a0 + anim_frame));
	w8(a0 + mapping_frame, B(d0));

mark_gone:
	/* BranchTo_JmpTo26_MarkObjGone: */
	MarkObjGone();
}

/* loc_2A802: */
void Obj3F_Horizontal(void)
{
	Obj3F_Common(0);
}

void loc_2A894(void)
{
	bool borrow;

	if (r8(a1 + routine) >= 4)
		return;
	if (r8(a1 + obj_control) != 0)
		return;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if (!(r8(a0 + status) & (1 << status_npc_x_flip)))
		SETW(d0, -W(d0));

	/* loc_2A8B4: */
	SETW(d0, W(d0) + 0x50);
	if (W(d0) >= 0xF0)
		return;
	SETW(d1, r16(a1 + y_pos));
	SETW(d1, W(d1) + 0x60);
	borrow = W(d1) < r16(a0 + y_pos);
	SETW(d1, W(d1) - r16(a0 + y_pos));
	if (borrow)
		return;
	if (W(d1) >= 0x70)
		return;
	borrow = W(d0) < 0x50;
	SETW(d0, W(d0) - 0x50);
	if (borrow) {
		SETW(d0, ~W(d0));
		SETW(d0, W(d0) + W(d0));
	}

	/* loc_2A8DC: */
	SETW(d0, W(d0) + 0x60);
	if (!(r8(a0 + status) & (1 << status_npc_x_flip)))
		SETW(d0, -W(d0));

	/* loc_2A8EA: */
	SETB(d0, -B(d0));
	SETW(d0, (u16)((s16)W(d0) >> 4));
	if (r8(a0 + subtype) & 1)
		SETW(d0, -W(d0));

	/* loc_2A8F8: */
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0));
	/* return_2A8FC: */
}

/* loc_2A8FE: */
void Obj3F_Vertical(void)
{
	Obj3F_Common(1);
}

void loc_2A990(void)
{
	bool borrow;

	if (r8(a1 + routine) >= 4)
		return;
	if (r8(a1 + obj_control) != 0)
		return;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + 0x40);
	if (W(d0) >= 0x80)
		return;
	d1 = 0;
	SETB(d1, r8(Oscillating_Data + 0x14));
	SETW(d1, W(d1) + r16(a1 + y_pos));
	SETW(d1, W(d1) + 0x60);
	borrow = W(d1) < r16(a0 + y_pos);
	SETW(d1, W(d1) - r16(a0 + y_pos));
	if (borrow)
		return;
	if (W(d1) >= 0x90)
		return;
	borrow = W(d1) < 0x60;
	SETW(d1, W(d1) - 0x60);
	if (!borrow) {
		SETW(d1, ~W(d1));
		SETW(d1, W(d1) + W(d1));
	}
	/* + */
	SETW(d1, W(d1) + 0x60);
	SETW(d1, -W(d1));
	SETW(d1, (u16)((s16)W(d1) >> 4));
	w16(a1 + y_pos, r16(a1 + y_pos) + W(d1));
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w16(a1 + y_vel, 0);
	w16(a1 + inertia, 1);
	if (r8(a1 + flip_angle) != 0)
		return;
	w8(a1 + flip_angle, 1);
	w8(a1 + anim, AniIDSonAni_Walk);
	w8(a1 + flips_remaining, 0x7F);
	w8(a1 + flip_speed, 8);
	/* return_2AA10: */
}

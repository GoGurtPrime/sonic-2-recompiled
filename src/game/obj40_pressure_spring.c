/*
 * Object 40 - Pressure spring from CPZ, ARZ, and MCZ (the red "diving board" springboard).
 * s2.asm: Obj40 (Sprite_26370) .. loc_26546.
 */
#include "s2.h"

/* FIX: pressure_spring_flipped_launch - Flipped pressure springs cannot launch as high as unflipped ones */

/* Sprite_26370: */
void Obj40(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj40_Index + EXT16(W(d0))));
	/* off_26382: Obj40_Index */
	switch (W(d0)) {
	case 0: Obj40_Init(); break;
	case 2: Obj40_Main(); break;
	default: not_yet_fatal("Obj40: routine outside Obj40_Index");
	}
	MarkObjGone();
}

/* loc_2638C: */
void Obj40_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj40_MapUnc_265F4);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_LeverSpring, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 56 / 2);
	w8(a0 + priority, 4);
	w8(a0 + status, r8(a0 + status) | 1 << status_npc_no_balancing);
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 2); /* there is enough data for this to be capped at 4 */
	w16(a0 + objoff_30, r16(Obj40_Strengths + EXT16(W(d0)))); /* this is never read */
	Obj40_Main();
}

/* loc_263C8: */
void Obj40_Main(void)
{
	a1 = Ani_obj40;
	AnimateSprite();
	SETW(d1, 0x27);
	SETW(d2, 8);
	SETW(d4, r16(a0 + x_pos));
	a2 = Obj40_SlopeData_DiagUp;
	if (r8(a0 + mapping_frame) != 0)
		a2 = Obj40_SlopeData_Straight;
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	{
		SAVE_REGS(); /* movem.l d1-d4,-(sp) */
		SlopedSolid_SingleCharacter();
		if (r8(a0 + status) & (1 << p1_standing_bit))
			loc_2641E();
		RESTORE_D(1); RESTORE_D(2); RESTORE_D(3); RESTORE_D(4);
	}
	a1 = Sidekick; /* a1=character */
	d6 = p2_standing_bit;
	SlopedSolid_SingleCharacter();
	if (r8(a0 + status) & (1 << p2_standing_bit))
		loc_2641E();
}

void loc_2641E(void)
{
	if (!(r8(a0 + status) & (1 << status_npc_x_flip))) {
		SETW(d0, r16(a0 + x_pos));
		SETW(d0, W(d0) - 0x10);
		if (W(d0) < r16(a1 + x_pos))
			loc_26446();
		return;
	}
	/* loc_26436: */
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) + 0x10);
	if (W(d0) >= r16(a1 + x_pos))
		loc_26446();
}

void loc_26446(void)
{
	if (r8(a0 + anim) != 1) {
		w16(a0 + anim, (1 << 8) | (0 << 0));
		return;
	}
	/* loc_26456: */
	if (r8(a0 + mapping_frame) != 0)
		return;
	loc_2645E();
}

void loc_2645E(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) - 0x1C);
	SETW(d0, W(d0) - r16(a1 + x_pos));
	SETW(d0, -W(d0));
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		SETW(d0, ~W(d0));
		if (fix.pressure_spring_flipped_launch) {
			SETW(d0, W(d0) + 2 * 0x1C);
		} else {
			/* This should be 2*$1C instead of $27. As is, this makes it
			 * impossible to get as high of a launch from flipped pressure springs
			 * as you can for unflipped ones. */
			SETW(d0, W(d0) + 0x27);
		}
	}
	/* loc_2647A: */
	if ((s16)W(d0) < 0)
		d0 = 0;
	/* loc_26480: */
	a3 = byte_26550;
	SETB(d0, r8(a3 + EXT16(W(d0))));
	w16(a1 + y_vel, -0x400);
	w8(a1 + y_vel, r8(a1 + y_vel) - B(d0));
	w8(a1 + status, r8(a1 + status) | 1 << status_player_x_flip);
	if (!(r8(a0 + status) & (1 << status_npc_x_flip))) {
		w8(a1 + status, r8(a1 + status) & ~(1 << status_player_x_flip));
		SETB(d0, -B(d0));
	}
	/* loc_264AA: */
	SETW(d1, r16(a1 + x_vel)); /* mvabs.w x_vel(a1),d1 */
	if ((s16)W(d1) < 0)
		SETW(d1, -W(d1));
	if (W(d1) >= 0x400)
		w8(a1 + x_vel, r8(a1 + x_vel) - B(d0));
	/* loc_264BC: */
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a1 + anim, AniIDSonAni_Spring);
	w8(a1 + routine, 2);
	w8(a1 + spindash_flag, 0);
	SETB(d0, r8(a0 + subtype));
	if (d0 & 1) {
		w16(a1 + inertia, 1);
		w8(a1 + flip_angle, 1);
		w8(a1 + anim, AniIDSonAni_Walk);
		w8(a1 + flips_remaining, 1);
		w8(a1 + flip_speed, 8);
		if (!(d0 & 2))
			w8(a1 + flips_remaining, 3);
		/* loc_2650E: */
		if (r8(a1 + status) & (1 << status_player_x_flip)) {
			w8(a1 + flip_angle, -r8(a1 + flip_angle));
			w16(a1 + inertia, -r16(a1 + inertia));
		}
	}
	/* loc_2651E: */
	SETB(d0, B(d0) & 0xC);
	if (B(d0) == 4) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
	}
	/* loc_26534: */
	if (B(d0) == 8) {
		w8(a1 + top_solid_bit, 0xE);
		w8(a1 + lrb_solid_bit, 0xF);
	}
	/* loc_26546: */
	SETW(d0, SndID_Spring);
	PlaySound();
}

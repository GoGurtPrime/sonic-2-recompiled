/*
 * Object 0B - Section of pipe that tips you off from CPZ
 * s2.asm: Obj0B (Sprite_2009C) .. BranchTo_JmpTo3_MarkObjGone.
 *
 * obj0B_duration_current = objoff_30
 * obj0B_duration_initial = objoff_32
 * obj0B_delay = objoff_36
 */
#include "s2.h"

/* Sprite_2009C: */
void Obj0B(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj0B_Index + EXT16(W(d0))));
	/* off_200AA: Obj0B_Index */
	switch (W(d0)) {
	case 0: Obj0B_Init(); break;
	case 2: loc_20104(); break;
	case 4: loc_20112(); break;
	default: not_yet_fatal("Obj0B: routine outside Obj0B_Index");
	}
}

/* loc_200B0: */
void Obj0B_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj0B_MapUnc_201A0);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CPZAnimatedBits, 3, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF0);
	SETW(d0, W(d0) + 0x10);
	SETW(d1, W(d0));
	SETW(d0, W(d0) - 1);
	w16(a0 + obj0B_duration_current, W(d0));
	w16(a0 + obj0B_duration_initial, W(d0));
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF);
	SETW(d0, W(d0) + 1);
	SETW(d0, W(d0) << 4);
	w8(a0 + obj0B_delay, B(d0));
	loc_20104();
}

void loc_20104(void)
{
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) + r8(a0 + obj0B_delay));
	if (B(d0) != 0) {
		loc_2013C();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	loc_20112();
}

void loc_20112(void)
{
	w16(a0 + obj0B_duration_current, r16(a0 + obj0B_duration_current) - 1);
	if ((s16)r16(a0 + obj0B_duration_current) >= 0)
		goto loc_20130;
	w16(a0 + obj0B_duration_current, 0x7F);
	if (r8(a0 + anim) != 0)
		w16(a0 + obj0B_duration_current, r16(a0 + obj0B_duration_initial));
	/* + */
	w8(a0 + anim, r8(a0 + anim) ^ 1); /* bchg #0,anim(a0) */

loc_20130:
	a1 = Ani_obj0B;
	AnimateSprite();
	loc_2013C();
}

void loc_2013C(void)
{
	if (r8(a0 + mapping_frame) == 0) {
		d1 = 0;
		SETB(d1, r8(a0 + width_pixels));
		d3 = 0x11;
		SETW(d4, r16(a0 + x_pos));
		PlatformObject();
		MarkObjGone(); /* JmpTo3_MarkObjGone */
		return;
	}
	/* + */
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0)
		goto BranchTo_JmpTo3_MarkObjGone;
	{
		u8 st = r8(a0 + status);
		w8(a0 + status, st & ~(1 << p1_standing_bit));
		if (st & (1 << p1_standing_bit)) {
			w8(MainCharacter + status, r8(MainCharacter + status) & ~(1 << status_player_on_object));
			w8(MainCharacter + status, r8(MainCharacter + status) | 1 << status_player_in_air);
		}
	}
	/* + */
	{
		u8 st = r8(a0 + status);
		w8(a0 + status, st & ~(1 << p2_standing_bit));
		if (!(st & (1 << p2_standing_bit)))
			goto BranchTo_JmpTo3_MarkObjGone;
	}
	w8(Sidekick + status, r8(Sidekick + status) & ~(1 << status_player_on_object));
	w8(Sidekick + status, r8(Sidekick + status) | 1 << status_player_in_air);

BranchTo_JmpTo3_MarkObjGone:
	MarkObjGone(); /* JmpTo3_MarkObjGone */
}

/*
 * Object 2B - Rising pillar from ARZ.
 * s2.asm: Obj2B (Sprite_25A5A) .. loc_25C64.
 */
#include "s2.h"

/* FIX: rising_pillar_size - ARZ's rising pillar vanishes while still partly on screen */

/* Sprite_25A5A: */
void Obj2B(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj2B_Index + EXT16(W(d0))));
	/* off_25A68: Obj2B_Index */
	switch (W(d0)) {
	case 0: Obj2B_Init(); break;
	case 2: Obj2B_Main(); break;
	case 4: loc_25B8E(); break;
	default: not_yet_fatal("Obj2B: routine outside Obj2B_Index");
	}
}

/* loc_25A6E: */
void Obj2B_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj2B_MapUnc_25C6E);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 1, 0));
	Adjust2PArtPointer();
	if (fix.rising_pillar_size) {
		w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg | 1 << render_flags_explicit_height);
		w8(a0 + width_pixels, 56 / 2);
		w8(a0 + y_radius, 64 / 2);
	} else {
		/* This should use the accurate height check and larger size values, since
		 * right now it vanishes whilst partially on-screen. */
		w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
		w8(a0 + width_pixels, 32 / 2);
		w8(a0 + y_radius, 48 / 2);
	}
	w8(a0 + priority, 4);
	Obj2B_Main();
}

/* loc_25A9C: */
void Obj2B_Main(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */

	loc_25B28();
	if (fix.rising_pillar_size) {
		d1 = 0x10 + 0xB;
	} else {
		/* Read above. */
		d1 = 0;
		SETB(d1, r8(a0 + width_pixels));
		SETW(d1, W(d1) + 0xB);
	}
	d2 = 0;
	SETB(d2, r8(a0 + y_radius));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, saved_x);
	SolidObject();
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) != 0) {
		loc_25ACE();
		return;
	}
	MarkObjGone();
}

void loc_25ACE(void)
{
	a4 = word_25BBE;
	a2 = byte_25BB0;
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 7);
	loc_25BF6();
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	loc_25AF6();
	a1 = Sidekick; /* a1=character */
	SETB(d6, B(d6) + 1);
	loc_25AF6();
	loc_25B8E();
}

void loc_25AF6(void)
{
	u8 mask = (u8)(1 << (B(d6) & 7));
	u8 old = r8(a0 + status);

	w8(a0 + status, old & ~mask); /* bclr d6,status(a0) */
	if (!(old & mask))
		return; /* return_25B26 */
	w8(a1 + status, r8(a1 + status) | 1 << status_player_rolling);
	w8(a1 + y_radius, 28 / 2);
	w8(a1 + x_radius, 14 / 2);
	w8(a1 + anim, AniIDSonAni_Roll);
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a1 + routine, 2);
}

void loc_25B28(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_25B36 + EXT16(W(d0))));
	/* off_25B36 */
	switch (W(d0)) {
	case 0: loc_25B3C(); break;
	case 2: loc_25B66(); break;
	case 4: return; /* return_25B64 */
	default: not_yet_fatal("Obj2B: routine_secondary outside off_25B36");
	}
}

void loc_25B3C(void)
{
	if (r16(Debug_placement_mode) != 0)
		return;
	a1 = MainCharacter; /* a1=character */
	loc_25B4C();
	a1 = Sidekick; /* a1=character */
	loc_25B4C();
}

void loc_25B4C(void)
{
	bool carry;

	SETW(d0, r16(a0 + x_pos));
	carry = W(d0) < r16(a1 + x_pos);
	SETW(d0, W(d0) - r16(a1 + x_pos));
	if (carry)
		SETW(d0, -W(d0));
	/* loc_25B58: */
	if (W(d0) >= 0x40)
		return; /* return_25B64 */
	w8(a0 + routine_secondary, 2);
}

void loc_25B66(void)
{
	bool carry = r16(a0 + objoff_34) < 1;

	w16(a0 + objoff_34, r16(a0 + objoff_34) - 1);
	if (!carry)
		return; /* return_25B8C */
	w16(a0 + objoff_34, 3);
	w16(a0 + y_pos, r16(a0 + y_pos) - 4);
	w8(a0 + y_radius, r8(a0 + y_radius) + 8 / 2);
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
	if (r8(a0 + mapping_frame) != 6)
		return;
	w8(a0 + routine_secondary, 4);
}

void loc_25B8E(void)
{
	if (r8(a0 + objoff_3F) != 0) {
		w8(a0 + objoff_3F, r8(a0 + objoff_3F) - 1);
	} else {
		/* loc_25B9A: */
		ObjectMove();
		w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
	}
	/* loc_25BA4: */
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject(); /* JmpTo28_DeleteObject */
		return;
	}
	DisplaySprite();
}

void loc_25BF6(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + mapping_frame));
	SETW(d0, W(d0) + W(d0));
	a3 = r32(a0 + mappings);
	a3 += EXT16(r16(a3 + EXT16(W(d0))));
	SETW(d1, r16(a3));
	a3 += 2;
	SETW(d1, W(d1) - 1);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_static_mappings);
	SETB(d4, r8(a0 + id));
	SETB(d5, r8(a0 + render_flags));
	a1 = a0;
	goto loc_25C24;

loc_25C1C:
	if (!AllocateObjectAfterCurrent())
		goto loc_25C64;
	a3 += 8;

loc_25C24:
	w8(a1 + routine, 4);
	w8(a1 + id, B(d4)); /* load obj2B? */
	w32(a1 + mappings, a3);
	w8(a1 + render_flags, B(d5));
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + art_tile, r16(a0 + art_tile));
	w8(a1 + priority, r8(a0 + priority));
	w8(a1 + width_pixels, r8(a0 + width_pixels));
	w16(a1 + x_vel, r16(a4));
	a4 += 2;
	w16(a1 + y_vel, r16(a4));
	a4 += 2;
	w8(a1 + objoff_3F, r8(a2));
	a2 += 1;
	if (dbf(&d1))
		goto loc_25C1C;

loc_25C64:
	SETW(d0, SndID_SlowSmash);
	PlaySound();
}

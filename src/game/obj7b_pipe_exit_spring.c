/*
 * Object 7B - Warp pipe exit spring from CPZ.
 * s2.asm: Obj7B (Sprite_29590), Obj7B_Init, Obj7B_Main, loc_29648,
 * loc_29686, loc_296B6, loc_296C2, loc_29736.
 */
#include "s2.h"

void Obj7B_Init(void);
void Obj7B_Main(void);
void loc_296C2(void);

void Obj7B(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj7B_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj7B_Init(); break;
	case 2: Obj7B_Main(); break;
	default: not_yet_fatal("Obj7B: routine outside Obj7B_Index");
	}
	if (r16(Two_player_mode) != 0) {
		DisplaySprite();
		return;
	}
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo40_DeleteObject */
		return;
	}
	DisplaySprite();
}

/* loc_295C8: */
void Obj7B_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj7B_MapUnc_29780);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CPZTubeSpring, 0, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | (1 << render_flags_level_fg));
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 1);
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 2);
	w16(a0 + objoff_30, r16(Obj7B_Strengths + EXT16(W(d0))));
	Adjust2PArtPointer();
	Obj7B_Main();
}

/* loc_295FE: */
void Obj7B_Main(void)
{
	if (r8(a0 + mapping_frame) != 1) {
		u32 s1, s2, s3, s4;

		SETW(d1, 0x1B);
		SETW(d2, 8);
		SETW(d3, 0x10);
		SETW(d4, r16(a0 + x_pos));
		a1 = MainCharacter; /* a1=character */
		d6 = p1_standing_bit;
		s1 = d1; s2 = d2; s3 = d3; s4 = d4;
		SolidObject_Always_SingleCharacter();
		if (r8(a0 + status) & (1 << p1_standing_bit))
			loc_296C2();
		d1 = s1; d2 = s2; d3 = s3; d4 = s4;
		a1 = Sidekick; /* a1=character */
		d6 = p2_standing_bit;
		SolidObject_Always_SingleCharacter();
		if (r8(a0 + status) & (1 << p2_standing_bit))
			loc_296C2();
	}

	/* loc_29648: */
	SETW(d4, r16(a0 + x_pos));
	SETW(d5, W(d4));
	SETW(d4, W(d4) - 0x10);
	SETW(d5, W(d5) + 0x10);
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 0x30);
	SETW(d0, r16(MainCharacter + x_pos));
	if (W(d0) < W(d4))
		goto loc_29686;
	if (W(d0) >= W(d5))
		goto loc_29686;
	SETW(d0, r16(MainCharacter + y_pos));
	if (W(d0) < W(d2))
		goto loc_29686;
	if (W(d0) >= W(d3))
		goto loc_29686;
	if (r8(a0 + prev_anim) == 2)
		goto loc_29686;
	w8(a0 + anim, 2);

loc_29686:
	SETW(d0, r16(Sidekick + x_pos));
	if (W(d0) < W(d4))
		goto loc_296B6;
	if (W(d0) >= W(d5))
		goto loc_296B6;
	SETW(d0, r16(Sidekick + y_pos));
	if (W(d0) < W(d2))
		goto loc_296B6;
	if (W(d0) >= W(d3))
		goto loc_296B6;
	if (r16(Tails_CPU_routine) == 4) /* TailsCPU_Flying */
		goto loc_296B6;
	if (r8(a0 + prev_anim) == 3)
		goto loc_296B6;
	w8(a0 + anim, 3);

loc_296B6:
	a1 = Ani_obj7B;
	AnimateSprite();
}

void loc_296C2(void)
{
	w16(a0 + anim, (1 << 8) | (0 << 0));
	w16(a1 + y_pos, r16(a1 + y_pos) + 4);
	w16(a1 + y_vel, r16(a0 + objoff_30));
	w8(a1 + status, r8(a1 + status) | (1 << status_player_in_air));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a1 + anim, AniIDSonAni_Spring);
	w8(a1 + routine, 2);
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
			w8(a1 + flip_angle, (u8)-r8(a1 + flip_angle));
			w16(a1 + inertia, (u16)-r16(a1 + inertia));
		}
	}

	/* loc_29736: */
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

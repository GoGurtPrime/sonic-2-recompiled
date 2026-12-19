/*
 * Object 41 - Spring (all orientations).
 * s2.asm: Obj41 (Sprite_18888) .. loc_18FA0, before Obj41_SlopeData_DiagUp.
 * The slope data, animation script and mappings stay in ROM.
 */
#include "s2.h"

#define BTST(v, n) (((v) >> (n)) & 1)

/* bset/bclr #n,offset(aN): byte operations on memory */
static void bset_mem(u32 addr, unsigned n) { w8(addr, (u8)(r8(addr) | (1u << (n & 7)))); }
static void bclr_mem(u32 addr, unsigned n) { w8(addr, (u8)(r8(addr) & ~(1u << (n & 7)))); }

/* Sprite_18888: */
void Obj41(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj41_Index + EXT16(W(d0))));
	/* off_1889C: Obj41_Index */
	switch (W(d0)) {
	case 0x0: Obj41_Init(); break;
	case 0x2: Obj41_Up(); break;
	case 0x4: Obj41_Horizontal(); break;
	case 0x6: Obj41_Down(); break;
	case 0x8: Obj41_DiagonallyUp(); break;
	case 0xA: Obj41_DiagonallyDown(); break;
	default:  not_yet_fatal("Obj41: routine outside Obj41_Index");
	}
	MarkObjGone();
}

/* loc_188A8: */
void Obj41_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj41_MapUnc_1901C);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_VrtclSprng, 0, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	u16 index;

	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) >> 3);
	SETW(d0, W(d0) & 0xE);
	index = W(d0);
	SETW(d0, r16(Obj41_Init_Subtypes + EXT16(W(d0))));
	/* off_188DE: Obj41_Init_Subtypes */
	switch (index) {
	case 0x0: Obj41_Init_Common(); break; /* Obj41_Init_Up */
	case 0x2: Obj41_Init_Horizontal(); break;
	case 0x4: Obj41_Init_Down(); break;
	case 0x6: Obj41_Init_DiagonallyUp(); break;
	case 0x8: Obj41_Init_DiagonallyDown(); break;
	default:  not_yet_fatal("Obj41_Init: subtype outside Obj41_Init_Subtypes");
	}
}

/* loc_188E8: */
void Obj41_Init_Horizontal(void)
{
	w8(a0 + routine, 4);
	w8(a0 + anim, 2);
	w8(a0 + mapping_frame, 3);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HrzntlSprng, 0, 0));
	w8(a0 + width_pixels, 16 / 2);
	Obj41_Init_Common();
}

/* loc_18908: */
void Obj41_Init_Down(void)
{
	w8(a0 + routine, 6);
	w8(a0 + mapping_frame, 6);
	bset_mem(a0 + status, status_npc_y_flip);
	Obj41_Init_Common();
}

/* loc_1891C: */
void Obj41_Init_DiagonallyUp(void)
{
	w8(a0 + routine, 8);
	w8(a0 + anim, 4);
	w8(a0 + mapping_frame, 7);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_DignlSprng, 0, 0));
	Obj41_Init_Common();
}

/* loc_18936: */
void Obj41_Init_DiagonallyDown(void)
{
	w8(a0 + routine, 0xA);
	w8(a0 + anim, 4);
	w8(a0 + mapping_frame, 0xA);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_DignlSprng, 0, 0));
	bset_mem(a0 + status, status_npc_y_flip);
	Obj41_Init_Common();
}

/* loc_18954: Obj41_Init_Up: */
void Obj41_Init_Common(void)
{
	/* checks color of spring */
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 2);
	w16(a0 + objoff_30, r16(Obj41_Strengths + EXT16(W(d0))));
	if (BTST(d0, 1)) {
		bset_mem(a0 + art_tile, palette_bit_0);
		w32(a0 + mappings, Obj41_MapUnc_19032);
	}
	Adjust2PArtPointer();
}

/* loc_18980: */
void Obj41_Up(void)
{
	u32 s1, s2, s3, s4;

	SETW(d1, 0x1B);
	SETW(d2, 8);
	SETW(d3, 0x10);
	SETW(d4, r16(a0 + x_pos));
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	s1 = d1; s2 = d2; s3 = d3; s4 = d4;
	SolidObject_Always_SingleCharacter();
	if (BTST(r8(a0 + status), p1_standing_bit))
		loc_189CA();
	/* loc_189A8: */
	d1 = s1; d2 = s2; d3 = s3; d4 = s4;
	a1 = Sidekick; /* a1=character */
	d6 = p2_standing_bit;
	SolidObject_Always_SingleCharacter();
	if (BTST(r8(a0 + status), p2_standing_bit))
		loc_189CA();
	/* loc_189C0: */
	a1 = Ani_obj41;
	AnimateSprite();
}

void loc_189CA(void)
{
	w16(a0 + anim, (1 << 8) | (0 << 0));
	w16(a1 + y_pos, r16(a1 + y_pos) + 8);
	w16(a1 + y_vel, r16(a0 + objoff_30));
	bset_mem(a1 + status, status_player_in_air);
	bclr_mem(a1 + status, status_player_on_object);
	w8(a1 + anim, AniIDSonAni_Spring);
	w8(a1 + routine, 2);
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0)
		w16(a1 + x_vel, 0);
	/* loc_189FE: */
	if (BTST(d0, 0)) {
		w16(a1 + inertia, 1);
		w8(a1 + flip_angle, 1);
		w8(a1 + anim, AniIDSonAni_Walk);
		w8(a1 + flips_remaining, 0);
		w8(a1 + flip_speed, 4);
		if (!BTST(d0, 1))
			w8(a1 + flips_remaining, 1);
		/* loc_18A2E: */
		if (BTST(r8(a1 + status), status_player_x_flip)) {
			w8(a1 + flip_angle, (u8)-r8(a1 + flip_angle));
			w16(a1 + inertia, (u16)-r16(a1 + inertia));
		}
	}
	/* loc_18A3E: */
	SETB(d0, B(d0) & 0xC);
	if (B(d0) == 4) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
	}
	/* loc_18A54: */
	if (B(d0) == 8) {
		w8(a1 + top_solid_bit, 0xE);
		w8(a1 + lrb_solid_bit, 0xF);
	}
	/* loc_18A66: */
	SETW(d0, SndID_Spring);
	PlaySound();
}

/* loc_18A70: */
void Obj41_Horizontal(void)
{
	u32 s1, s2, s3, s4;
	bool borrow;

	SETW(d1, 0x13);
	SETW(d2, 0xE);
	SETW(d3, 0xF);
	SETW(d4, r16(a0 + x_pos));
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	s1 = d1; s2 = d2; s3 = d3; s4 = d4;
	SolidObject_Always_SingleCharacter();
	if (BTST(r8(a0 + status), p1_pushing_bit)) {
		SETB(d1, r8(a0 + status));
		SETW(d0, r16(a0 + x_pos));
		borrow = W(d0) < r16(a1 + x_pos);
		SETW(d0, W(d0) - r16(a1 + x_pos));
		if (!borrow)
			SETB(d1, B(d1) ^ (1 << status_npc_x_flip));
		/* loc_18AA8: */
		SETB(d1, B(d1) & (1 << status_npc_x_flip));
		if (B(d1) == 0)
			loc_18AEE();
	}
	/* loc_18AB0: */
	d1 = s1; d2 = s2; d3 = s3; d4 = s4;
	a1 = Sidekick; /* a1=character */
	d6 = p2_standing_bit;
	SolidObject_Always_SingleCharacter();
	if (BTST(r8(a0 + status), p2_pushing_bit)) {
		SETB(d1, r8(a0 + status));
		SETW(d0, r16(a0 + x_pos));
		borrow = W(d0) < r16(a1 + x_pos);
		SETW(d0, W(d0) - r16(a1 + x_pos));
		if (!borrow)
			SETB(d1, B(d1) ^ (1 << status_npc_x_flip));
		/* loc_18AD8: */
		SETB(d1, B(d1) & (1 << status_npc_x_flip));
		if (B(d1) == 0)
			loc_18AEE();
	}
	/* loc_18AE0: */
	loc_18BC6();
	a1 = Ani_obj41;
	AnimateSprite();
}

void loc_18AEE(void)
{
	w16(a0 + anim, (3 << 8) | (0 << 0));
	w16(a1 + x_vel, r16(a0 + objoff_30));
	w16(a1 + x_pos, r16(a1 + x_pos) + 8);
	bset_mem(a1 + status, status_player_x_flip);
	if (!BTST(r8(a0 + status), status_npc_x_flip)) {
		bclr_mem(a1 + status, status_player_x_flip);
		w16(a1 + x_pos, r16(a1 + x_pos) - 0x10);
		w16(a1 + x_vel, (u16)-r16(a1 + x_vel));
	}
	/* loc_18B1C: */
	w16(a1 + move_lock, 0xF);
	w16(a1 + inertia, r16(a1 + x_vel));
	if (!BTST(r8(a1 + status), status_player_rolling))
		w8(a1 + anim, AniIDSonAni_Walk);
	/* loc_18B36: */
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0)
		w16(a1 + y_vel, 0);
	/* loc_18B42: */
	if (BTST(d0, 0)) {
		w16(a1 + inertia, 1);
		w8(a1 + flip_angle, 1);
		w8(a1 + anim, AniIDSonAni_Walk);
		w8(a1 + flips_remaining, 1);
		w8(a1 + flip_speed, 8);
		if (!BTST(d0, 1))
			w8(a1 + flips_remaining, 3);
		/* loc_18B72: */
		if (BTST(r8(a1 + status), status_player_x_flip)) {
			w8(a1 + flip_angle, (u8)-r8(a1 + flip_angle));
			w16(a1 + inertia, (u16)-r16(a1 + inertia));
		}
	}
	/* loc_18B82: */
	SETB(d0, B(d0) & 0xC);
	if (B(d0) == 4) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
	}
	/* loc_18B98: */
	if (B(d0) == 8) {
		w8(a1 + top_solid_bit, 0xE);
		w8(a1 + lrb_solid_bit, 0xF);
	}
	/* loc_18BAA: */
	bclr_mem(a0 + status, p1_pushing_bit);
	bclr_mem(a0 + status, p2_pushing_bit);
	bclr_mem(a1 + status, status_player_pushing);
	SETW(d0, SndID_Spring);
	PlaySound();
}

void loc_18BC6(void)
{
	u16 saved_d0;

	if (r8(a0 + anim) == 3)
		return; /* return_18C7E */
	SETW(d0, r16(a0 + x_pos));
	SETW(d1, W(d0));
	SETW(d1, W(d1) + 0x28);
	if (BTST(r8(a0 + status), status_npc_x_flip)) {
		SETW(d1, W(d0));
		SETW(d0, W(d0) - 0x28);
	}
	/* loc_18BE8: */
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, W(d2));
	SETW(d2, W(d2) - 0x18);
	SETW(d3, W(d3) + 0x18);
	a1 = MainCharacter; /* a1=character */
	if (BTST(r8(a1 + status), status_player_in_air))
		goto loc_18C3C;
	SETW(d4, r16(a1 + inertia));
	if (BTST(r8(a0 + status), status_npc_x_flip))
		SETW(d4, -W(d4));
	/* loc_18C10: */
	if ((s16)W(d4) < 0)
		goto loc_18C3C;
	SETW(d4, r16(a1 + x_pos));
	if (W(d4) < W(d0))
		goto loc_18C3C;
	if (W(d4) >= W(d1))
		goto loc_18C3C;
	SETW(d4, r16(a1 + y_pos));
	if (W(d4) < W(d2))
		goto loc_18C3C;
	if (W(d4) >= W(d3))
		goto loc_18C3C;
	saved_d0 = W(d0);
	loc_18AEE();
	SETW(d0, saved_d0);

loc_18C3C:
	a1 = Sidekick; /* a1=character */
	if (BTST(r8(a1 + status), status_player_in_air))
		return;
	SETW(d4, r16(a1 + inertia));
	if (BTST(r8(a0 + status), status_npc_x_flip))
		SETW(d4, -W(d4));
	/* loc_18C56: */
	if ((s16)W(d4) < 0)
		return;
	SETW(d4, r16(a1 + x_pos));
	if (W(d4) < W(d0))
		return;
	if (W(d4) >= W(d1))
		return;
	SETW(d4, r16(a1 + y_pos));
	if (W(d4) < W(d2))
		return;
	if (W(d4) >= W(d3))
		return;
	loc_18AEE();
	/* return_18C7E: */
}

/* loc_18C80: */
void Obj41_Down(void)
{
	u32 s1, s2, s3, s4;

	SETW(d1, 0x1B);
	SETW(d2, 8);
	SETW(d3, 0x10);
	SETW(d4, r16(a0 + x_pos));
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	s1 = d1; s2 = d2; s3 = d3; s4 = d4;
	SolidObject_Always_SingleCharacter();
	if (W(d4) == (u16)-2)
		loc_18CC6();
	/* loc_18CA6: */
	d1 = s1; d2 = s2; d3 = s3; d4 = s4;
	a1 = Sidekick; /* a1=character */
	d6 = p2_standing_bit;
	SolidObject_Always_SingleCharacter();
	if (W(d4) == (u16)-2)
		loc_18CC6();
	/* loc_18CBC: */
	a1 = Ani_obj41;
	AnimateSprite();
}

void loc_18CC6(void)
{
	w16(a0 + anim, (1 << 8) | (0 << 0));
	w16(a1 + y_pos, r16(a1 + y_pos) - 8);
	w16(a1 + y_vel, r16(a0 + objoff_30));
	w16(a1 + y_vel, (u16)-r16(a1 + y_vel));
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0)
		w16(a1 + x_vel, 0);
	/* loc_18CE6: */
	if (BTST(d0, 0)) {
		w16(a1 + inertia, 1);
		w8(a1 + flip_angle, 1);
		w8(a1 + anim, AniIDSonAni_Walk);
		w8(a1 + flips_remaining, 0);
		w8(a1 + flip_speed, 4);
		if (!BTST(d0, 1))
			w8(a1 + flips_remaining, 1);
		/* loc_18D16: */
		if (BTST(r8(a1 + status), status_player_x_flip)) {
			w8(a1 + flip_angle, (u8)-r8(a1 + flip_angle));
			w16(a1 + inertia, (u16)-r16(a1 + inertia));
		}
	}
	/* loc_18D26: */
	SETB(d0, B(d0) & 0xC);
	if (B(d0) == 4) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
	}
	/* loc_18D3C: */
	if (B(d0) == 8) {
		w8(a1 + top_solid_bit, 0xE);
		w8(a1 + lrb_solid_bit, 0xF);
	}
	/* loc_18D4E: */
	bset_mem(a1 + status, status_player_in_air);
	bclr_mem(a1 + status, status_player_on_object);
	w8(a1 + routine, 2);
	SETW(d0, SndID_Spring);
	PlaySound();
}

/* loc_18D6A: */
void Obj41_DiagonallyUp(void)
{
	u32 s1, s2, s3, s4;

	SETW(d1, 0x1B);
	SETW(d2, 0x10);
	SETW(d4, r16(a0 + x_pos));
	a2 = Obj41_SlopeData_DiagUp;
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	s1 = d1; s2 = d2; s3 = d3; s4 = d4;
	SlopedSolid_SingleCharacter();
	if (BTST(r8(a0 + status), p1_standing_bit))
		loc_18DB4();
	/* loc_18D92: */
	d1 = s1; d2 = s2; d3 = s3; d4 = s4;
	a1 = Sidekick; /* a1=character */
	d6 = p2_standing_bit;
	SlopedSolid_SingleCharacter();
	if (BTST(r8(a0 + status), p2_standing_bit))
		loc_18DB4();
	/* loc_18DAA: */
	a1 = Ani_obj41;
	AnimateSprite();
}

void loc_18DB4(void)
{
	if (!BTST(r8(a0 + status), status_npc_x_flip)) {
		SETW(d0, r16(a0 + x_pos));
		SETW(d0, W(d0) - 4);
		if (W(d0) < r16(a1 + x_pos)) {
			loc_18DD8();
			return;
		}
		return;
	}
	/* loc_18DCA: */
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) + 4);
	if (W(d0) >= r16(a1 + x_pos)) {
		loc_18DD8();
		return;
	}
}

void loc_18DD8(void)
{
	w16(a0 + anim, (5 << 8) | (0 << 0));
	w16(a1 + y_vel, r16(a0 + objoff_30));
	w16(a1 + x_vel, r16(a0 + objoff_30));
	w16(a1 + y_pos, r16(a1 + y_pos) + 6);
	w16(a1 + x_pos, r16(a1 + x_pos) + 6);
	bset_mem(a1 + status, status_player_x_flip);
	if (!BTST(r8(a0 + status), status_npc_x_flip)) {
		bclr_mem(a1 + status, status_player_x_flip);
		w16(a1 + x_pos, r16(a1 + x_pos) - 0xC);
		w16(a1 + x_vel, (u16)-r16(a1 + x_vel));
	}
	/* loc_18E10: */
	bset_mem(a1 + status, status_player_in_air);
	bclr_mem(a1 + status, status_player_on_object);
	w8(a1 + anim, AniIDSonAni_Spring);
	w8(a1 + routine, 2);
	SETB(d0, r8(a0 + subtype));
	if (BTST(d0, 0)) {
		w16(a1 + inertia, 1);
		w8(a1 + flip_angle, 1);
		w8(a1 + anim, AniIDSonAni_Walk);
		w8(a1 + flips_remaining, 1);
		w8(a1 + flip_speed, 8);
		if (!BTST(d0, 1))
			w8(a1 + flips_remaining, 3);
		/* loc_18E5C: */
		if (BTST(r8(a1 + status), status_player_x_flip)) {
			w8(a1 + flip_angle, (u8)-r8(a1 + flip_angle));
			w16(a1 + inertia, (u16)-r16(a1 + inertia));
		}
	}
	/* loc_18E6C: */
	SETB(d0, B(d0) & 0xC);
	if (B(d0) == 4) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
	}
	/* loc_18E82: */
	if (B(d0) == 8) {
		w8(a1 + top_solid_bit, 0xE);
		w8(a1 + lrb_solid_bit, 0xF);
	}
	/* loc_18E94: */
	SETW(d0, SndID_Spring);
	PlaySound();
}

/* loc_18E9E: */
void Obj41_DiagonallyDown(void)
{
	u32 s1, s2, s3, s4;

	SETW(d1, 0x1B);
	SETW(d2, 0x10);
	SETW(d4, r16(a0 + x_pos));
	a2 = Obj41_SlopeData_DiagDown;
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	s1 = d1; s2 = d2; s3 = d3; s4 = d4;
	SlopedSolid_SingleCharacter();
	if (W(d4) == (u16)-2)
		loc_18EE6();
	/* loc_18EC4: */
	d1 = s1; d2 = s2; d3 = s3; d4 = s4;
	a1 = Sidekick; /* a1=character */
	d6 = p2_standing_bit;
	SlopedSolid_SingleCharacter();
	if (W(d4) == (u16)-2)
		loc_18EE6();
	/* loc_18EDA: */
	a1 = Ani_obj41;
	AnimateSprite();
	/* (an unreachable rts follows in the original) */
}

void loc_18EE6(void)
{
	w16(a0 + anim, (5 << 8) | (0 << 0));
	w16(a1 + y_vel, r16(a0 + objoff_30));
	w16(a1 + y_vel, (u16)-r16(a1 + y_vel));
	w16(a1 + x_vel, r16(a0 + objoff_30));
	w16(a1 + y_pos, r16(a1 + y_pos) - 6);
	w16(a1 + x_pos, r16(a1 + x_pos) + 6);
	bset_mem(a1 + status, status_player_x_flip);
	if (!BTST(r8(a0 + status), status_npc_x_flip)) {
		bclr_mem(a1 + status, status_player_x_flip);
		w16(a1 + x_pos, r16(a1 + x_pos) - 0xC);
		w16(a1 + x_vel, (u16)-r16(a1 + x_vel));
	}
	/* loc_18F22: */
	bset_mem(a1 + status, status_player_in_air);
	bclr_mem(a1 + status, status_player_on_object);
	w8(a1 + routine, 2);
	SETB(d0, r8(a0 + subtype));
	if (BTST(d0, 0)) {
		w16(a1 + inertia, 1);
		w8(a1 + flip_angle, 1);
		w8(a1 + anim, AniIDSonAni_Walk);
		w8(a1 + flips_remaining, 1);
		w8(a1 + flip_speed, 8);
		if (!BTST(d0, 1))
			w8(a1 + flips_remaining, 3);
		/* loc_18F68: */
		if (BTST(r8(a1 + status), status_player_x_flip)) {
			w8(a1 + flip_angle, (u8)-r8(a1 + flip_angle));
			w16(a1 + inertia, (u16)-r16(a1 + inertia));
		}
	}
	/* loc_18F78: */
	SETB(d0, B(d0) & 0xC);
	if (B(d0) == 4) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
	}
	/* loc_18F8E: */
	if (B(d0) == 8) {
		w8(a1 + top_solid_bit, 0xE);
		w8(a1 + lrb_solid_bit, 0xF);
	}
	/* loc_18FA0: */
	SETW(d0, SndID_Spring);
	PlaySound();
}

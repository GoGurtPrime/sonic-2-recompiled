/*
 * Object 45 - Pressure spring from OOZ.
 * s2.asm: Obj45 (Sprite_240F8) .. return_244D0.
 *
 * obj45_strength = objoff_30 (word), obj45_frame = objoff_32 (word),
 * obj45_original_x_pos = objoff_34 (word), obj45_compress = objoff_36 (byte)
 */
#include "s2.h"

/* FIX: obj45_bad_subtype - subtype $30 indexes past Obj45_InitRoutines (works by luck) */

static void Obj45_Init(void);
static void Obj45_InitHorizontal(void);
static void Obj45_InitVertical(void);
static void Obj45_Vertical(void);
static void Obj45_LaunchCharacterVertical(void);
static void loc_241D4(void);
static void Obj45_Horizontal(void);
static void loc_2433C(void);
static void Obj45_LaunchCharacterHorizontal(void);
static void loc_243EA(void);

#define BTST_MEM(addr, bit) ((r8(addr) >> ((bit) & 7)) & 1)

/* Sprite_240F8: */
void Obj45(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj45_Index + EXT16(W(d0))));
	/* off_2410A: */
	switch (W(d0)) {
	case 0: Obj45_Init(); break;
	case 2: Obj45_Vertical(); break;
	case 4: Obj45_Horizontal(); break;
	default: not_yet_fatal("Obj45: routine outside Obj45_Index");
	}
	MarkObjGone();
}

/* loc_24110: */
static void Obj45_Init(void)
{
	u32 target;

	/* Much of this object's code is copied from the spring object, Obj41. */
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj45_MapUnc_2451A);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_PushSpring, 2, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) >> 3);
	if (fix.obj45_bad_subtype) {
		/* This bugfix is a bit of a hack: ideally, the Oil Ocean Zone Act 2
		 * object layout should be corrected to not contain instances of this
		 * object with an invalid subtype, but this will have to do. */
		SETW(d0, W(d0) & 2);
	} else {
		/* Some instances of this object use a subtype of $30, which results
		 * in d0 being 6 here. Due to sheer luck, this ends up branching to
		 * 'Obj45_InitHorizontal' instead of crashing the game. */
		SETW(d0, W(d0) & 0xE);
	}
	SETW(d0, r16(Obj45_InitRoutines + EXT16(W(d0))));
	/* off_24146: jmp Obj45_InitRoutines(pc,d0.w) */
	target = Obj45_InitRoutines + EXT16(W(d0));
	if (target == ADDR_Obj45_InitVertical)
		Obj45_InitVertical();
	else if (target == ADDR_Obj45_InitHorizontal)
		Obj45_InitHorizontal();
	else
		not_yet_fatal("Obj45_Init: jump outside Obj45_InitRoutines");
}

/* loc_2414A: */
static void Obj45_InitHorizontal(void)
{
	w8(a0 + routine, 4);
	w8(a0 + anim, 1);
	w8(a0 + mapping_frame, 0xA);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_PushSpring, 2, 0));
	w8(a0 + width_pixels, 40 / 2);
	w16(a0 + obj45_original_x_pos, r16(a0 + x_pos));
	Obj45_InitVertical();
}

/* loc_2416E: */
static void Obj45_InitVertical(void)
{
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 2);
	/* word_24182: Obj45_Strengths: -$1000 (strong), -$A00 (weak) */
	w16(a0 + obj45_strength, r16(Obj45_Strengths + EXT16(W(d0))));
	Adjust2PArtPointer();
}

/* loc_24186: */
static void Obj45_Vertical(void)
{
	/* Is a player stood on this object? */
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0) {
		/* No; release the spring. */
		if (r8(a0 + obj45_frame) != 0)
			w8(a0 + obj45_frame, r8(a0 + obj45_frame) - 1);
	} else {
		/* loc_2419C: */
		/* Yes; compress the spring. */
		if (r8(a0 + obj45_frame) == 9) {
			Obj45_LaunchCharacterVertical();
			return;
		}
		w8(a0 + obj45_frame, r8(a0 + obj45_frame) + 1);
	}

	/* loc_241A8: */
	/* Handle solidity. */
	d3 = 0;
	SETB(d3, r8(a0 + obj45_frame));
	w8(a0 + mapping_frame, B(d3));
	SETW(d3, W(d3) + W(d3));
	SETW(d1, 27);
	SETW(d2, 20);
	SETW(d4, r16(a0 + x_pos));
	SolidObject45();
}

/* loc_241C6: */
static void Obj45_LaunchCharacterVertical(void)
{
	a1 = MainCharacter;
	d6 = p1_standing_bit;
	loc_241D4();
	a1 = Sidekick;
	d6 = p2_standing_bit;
	loc_241D4();
}

static void loc_241D4(void)
{
	/* If this isn't the character that's stood on this object, then return. */
	bool was_set = BTST_MEM(a0 + status, d6);
	w8(a0 + status, r8(a0 + status) & ~(1 << (d6 & 7)));
	if (!was_set)
		return; /* return_24278 */
	/* Launch the character into the air. */
	w16(a1 + y_vel, r16(a0 + obj45_strength));
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a1 + anim, AniIDSonAni_Spring);
	w8(a1 + routine, 2);
	/* Clear the character's X velocity if the high bit of the subtype is set. */
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0)
		w16(a1 + x_vel, 0);

	/* loc_24206: */
	if (d0 & 1) {
		/* Make the character flip. */
		w16(a1 + inertia, 1);
		w8(a1 + flip_angle, 1);
		w8(a1 + anim, AniIDSonAni_Walk);
		w8(a1 + flips_remaining, 0);
		w8(a1 + flip_speed, 4);
		/* If this is a strong spring, then make the character flip twice. */
		if (!(d0 & 2))
			w8(a1 + flips_remaining, 1);

		/* loc_24236: */
		/* Correct some details to account for the character's direction. */
		if (r8(a1 + status) & (1 << status_player_x_flip)) {
			w8(a1 + flip_angle, (u8)-r8(a1 + flip_angle));
			w16(a1 + inertia, (u16)-r16(a1 + inertia));
		}
	}

	/* loc_24246: */
	/* Handle plane-switching. */
	SETB(d0, B(d0) & 0xC);
	if (B(d0) == 4) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
	}
	/* loc_2425C: */
	if (B(d0) == 8) {
		w8(a1 + top_solid_bit, 0xE);
		w8(a1 + lrb_solid_bit, 0xF);
	}
	/* loc_2426E: */
	SETW(d0, SndID_Spring);
	PlaySound();
}

/* loc_2427A: */
static void Obj45_Horizontal(void)
{
	u32 s1, s2, s3, s4;

	w8(a0 + obj45_compress, 0);
	SETW(d1, 31);
	SETW(d2, 12);
	SETW(d3, 13);
	SETW(d4, r16(a0 + x_pos));
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	s1 = d1; s2 = d2; s3 = d3; s4 = d4; /* movem.l d1-d4,-(sp) */
	SolidObject_Always_SingleCharacter();
	if (W(d4) == 1) {
		SETB(d1, r8(a0 + status));
		SETW(d2, r16(a0 + x_pos));
		{
			bool borrow = W(d2) < r16(a1 + x_pos);
			SETW(d2, W(d2) - r16(a1 + x_pos));
			if (!borrow)
				SETB(d1, B(d1) ^ (1 << status_player_x_flip));
		}
		/* loc_242B6: */
		SETB(d1, B(d1) & (1 << status_player_x_flip));
		if (B(d1) == 0)
			loc_2433C();
	}

	/* loc_242C0: */
	d1 = s1; d2 = s2; d3 = s3; d4 = s4; /* movem.l (sp)+,d1-d4 */
	a1 = Sidekick; /* a1=character */
	d6 = p2_standing_bit;
	SolidObject_Always_SingleCharacter();
	if (W(d4) == 1) {
		SETB(d1, r8(a0 + status));
		SETW(d2, r16(a0 + x_pos));
		{
			bool borrow = W(d2) < r16(a1 + x_pos);
			SETW(d2, W(d2) - r16(a1 + x_pos));
			if (!borrow)
				SETB(d1, B(d1) ^ (1 << status_player_x_flip));
		}
		/* loc_242E6: */
		SETB(d1, B(d1) & (1 << status_player_x_flip));
		if (B(d1) == 0)
			loc_2433C();
	}

	/* loc_242EE: */
	if (r8(a0 + obj45_compress) != 0)
		return;
	SETW(d0, r16(a0 + obj45_original_x_pos));
	if (W(d0) == r16(a0 + x_pos))
		return;
	if (W(d0) < r16(a0 + x_pos)) {
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) - 4);
		w16(a0 + x_pos, r16(a0 + x_pos) - 4);
		if (W(d0) >= r16(a0 + x_pos)) {
			w8(a0 + mapping_frame, 0xA);
			w16(a0 + x_pos, r16(a0 + obj45_original_x_pos));
		}
	} else {
		/* loc_2431C: */
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) - 4);
		w16(a0 + x_pos, r16(a0 + x_pos) + 4);
		if (W(d0) < r16(a0 + x_pos)) {
			w8(a0 + mapping_frame, 0xA);
			w16(a0 + x_pos, r16(a0 + obj45_original_x_pos));
		}
	}

	/* loc_24336: */
	Obj45_LaunchCharacterHorizontal();
}

static void loc_2433C(void)
{
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		if (r8(a1 + status) & (1 << status_player_x_flip))
			return; /* return_243CE */
		if (W(d0) == 0) {
			if (r16(a1 + inertia) == 0)
				return;
			if ((s16)r16(a1 + inertia) >= 0)
				goto loc_243C8;
			return;
		}
		/* loc_2435E: */
		SETW(d0, r16(a0 + obj45_original_x_pos));
		SETW(d0, W(d0) + 0x12);
		if (W(d0) == r16(a0 + x_pos))
			goto loc_243C8;
		w16(a0 + x_pos, r16(a0 + x_pos) + 1);
		d0 = 1;
		SETW(d1, 0x40);
	} else {
		/* loc_24378: */
		if (!(r8(a1 + status) & (1 << status_player_x_flip)))
			return;
		if (W(d0) == 0) {
			if ((s16)r16(a1 + inertia) < 0)
				goto loc_243C8;
			return;
		}
		/* loc_2438E: */
		SETW(d0, r16(a0 + obj45_original_x_pos));
		SETW(d0, W(d0) - 0x12);
		if (W(d0) == r16(a0 + x_pos))
			goto loc_243C8;
		w16(a0 + x_pos, r16(a0 + x_pos) - 1);
		d0 = (u32)-1;
		SETW(d1, (u16)-0x40);
	}

	/* loc_243A6: */
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0));
	w16(a1 + inertia, W(d1));
	w16(a1 + x_vel, 0);
	SETW(d0, r16(a0 + obj45_original_x_pos));
	{
		bool borrow = W(d0) < r16(a0 + x_pos);
		SETW(d0, W(d0) - r16(a0 + x_pos));
		if (borrow)
			SETW(d0, (u16)-W(d0));
	}
	/* loc_243C0: */
	SETW(d0, W(d0) + 0xA);
	w8(a0 + mapping_frame, B(d0));

loc_243C8:
	w8(a0 + obj45_compress, 1);
}

/* loc_243D0: */
static void Obj45_LaunchCharacterHorizontal(void)
{
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & pushing_mask);
	if (B(d0) == 0)
		return; /* return_244D0 */
	a1 = MainCharacter; /* a1=character */
	d6 = p1_pushing_bit;
	loc_243EA();
	a1 = Sidekick; /* a1=character */
	d6 = p2_pushing_bit;
	loc_243EA();
}

static void loc_243EA(void)
{
	bool was_set = BTST_MEM(a0 + status, d6);
	w8(a0 + status, r8(a0 + status) & ~(1 << (d6 & 7)));
	if (!was_set)
		return; /* return_244D0 */
	SETW(d0, r16(a0 + obj45_original_x_pos));
	{
		bool borrow = W(d0) < r16(a0 + x_pos);
		SETW(d0, W(d0) - r16(a0 + x_pos));
		if (borrow)
			SETW(d0, (u16)-W(d0));
	}
	/* loc_243FE: */
	SETW(d0, W(d0) + 0xA);
	SETW(d0, W(d0) << 7);
	SETW(d0, (u16)-W(d0));
	w16(a1 + x_vel, W(d0));
	w16(a1 + x_pos, r16(a1 + x_pos) - 4);
	w8(a1 + status, r8(a1 + status) | 1 << status_player_x_flip);
	if (!(r8(a0 + status) & (1 << status_npc_x_flip))) {
		w8(a1 + status, r8(a1 + status) & ~(1 << status_player_x_flip));
		w16(a1 + x_pos, r16(a1 + x_pos) + 8);
		w16(a1 + x_vel, (u16)-r16(a1 + x_vel));
	}

	/* loc_2442C: */
	w16(a1 + move_lock, 0xF);
	w16(a1 + inertia, r16(a1 + x_vel));
	if (!(r8(a1 + status) & (1 << status_player_rolling)))
		w8(a1 + anim, AniIDSonAni_Walk);

	/* loc_24446: */
	/* Clear the character's Y velocity if the high bit of the subtype is set. */
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0)
		w16(a1 + y_vel, 0);

	/* loc_24452: */
	if (d0 & 1) {
		/* Make the character flip. */
		w16(a1 + inertia, 1);
		w8(a1 + flip_angle, 1);
		w8(a1 + anim, AniIDSonAni_Walk);
		w8(a1 + flips_remaining, 1);
		w8(a1 + flip_speed, 8);
		/* If this is a strong spring, then make the character flip four times. */
		if (!(d0 & 2))
			w8(a1 + flips_remaining, 3);

		/* loc_24482: */
		/* Correct some details to account for the character's direction. */
		if (r8(a1 + status) & (1 << status_player_x_flip)) {
			w8(a1 + flip_angle, (u8)-r8(a1 + flip_angle));
			w16(a1 + inertia, (u16)-r16(a1 + inertia));
		}
	}

	/* loc_24492: */
	/* Handle plane-switching. */
	SETB(d0, B(d0) & 0xC);
	if (B(d0) == 4) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
	}
	/* loc_244A8: */
	if (B(d0) == 8) {
		w8(a1 + top_solid_bit, 0xE);
		w8(a1 + lrb_solid_bit, 0xF);
	}
	/* loc_244BA: */
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	w8(a1 + prev_anim, AniIDSonAni_Run); /* Force character's animation to restart */
	SETW(d0, SndID_Spring);
	PlaySound();
}

/*
 * Object 14 - See saw from Hill Top Zone.
 * s2.asm: Obj14 (Sprite_21928) .. Obj14_SetSolToFaceMainCharacter.
 *
 * objoff_30 = x position kept for MarkObjGone2 (seesaw) / seesaw x (ball)
 * objoff_34 = bottom of seesaw y position (ball)
 * objoff_38 = fastest falling character's y_vel (seesaw)
 * objoff_3A = target angle (seesaw) / ball angle (ball)
 * objoff_3C = parent seesaw (ball)
 */
#include "s2.h"

/* FIX: seesaw_spindash - a player launched by a seesaw while charging a Spin Dash keeps the Spin Dash state in the air */

void Obj14_Init(void);
void Obj14_Main(void);
void Obj14_UpdateMappingAndCollision(void);
void Obj14_SetMapping(void);
void Obj14_Ball_Init(void);
void Obj14_Ball_Main(void);
void Obj14_SetBallToRestOnSeeSaw(void);
void Obj14_Ball_Fly(void);
void Obj14_LaunchCharacter(void);
void Obj14_Animate(void);
void Obj14_SetSolToFaceMainCharacter(void);

/* Sprite_21928: */
void Obj14(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj14_Index + EXT16(W(d0))));
	/* off_2193E: Obj14_Index */
	switch (index) {
	case 0x0: Obj14_Init(); break;
	case 0x2: Obj14_Main(); break;
	case 0x4: break; /* return_21A74 */
	case 0x6: Obj14_Ball_Init(); break;
	case 0x8: Obj14_Ball_Main(); break;
	case 0xA: Obj14_Ball_Fly(); break;
	default:  not_yet_fatal("Obj14: routine outside Obj14_Index");
	}
	SETW(d0, r16(a0 + objoff_30));
	MarkObjGone2();
}

/* loc_2194A: */
void Obj14_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj14_MapUnc_21CF0);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HtzSeeSaw, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	w8(a0 + width_pixels, 96 / 2);
	w16(a0 + objoff_30, r16(a0 + x_pos));
	if (r8(a0 + subtype) == 0) {
		if (AllocateObjectAfterCurrent()) {
			w8(a1 + id, ObjID_Seesaw); /* load obj14 */
			w8(a1 + routine, r8(a1 + routine) + 6);
			w16(a1 + x_pos, r16(a0 + x_pos));
			w16(a1 + y_pos, r16(a0 + y_pos));
			w8(a1 + status, r8(a0 + status));
			w32(a1 + objoff_3C, a0);
		}
	}
/* loc_219A4: */
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		w8(a0 + mapping_frame, 2);
/* loc_219B2: */
	w8(a0 + objoff_3A, r8(a0 + mapping_frame));
	Obj14_Main();
}

void Obj14_Main(void)
{
	bool carry;

	SETB(d1, r8(a0 + objoff_3A));
	if (r8(a0 + status) & (1 << p1_standing_bit)) {
		d1 = 2;
		a1 = MainCharacter; /* a1=character */
		SETW(d0, r16(a0 + x_pos));
		carry = W(d0) < r16(a1 + x_pos);
		SETW(d0, W(d0) - r16(a1 + x_pos));
		if (carry) {
			SETW(d0, -W(d0));
			d1 = 0;
		}
		if (W(d0) < 8)
			d1 = 1;
		if (!(r8(a0 + status) & (1 << p2_standing_bit))) {
			Obj14_UpdateMappingAndCollision();
			return;
		}
		d2 = 2;
		a1 = Sidekick; /* a1=character */
		SETW(d0, r16(a0 + x_pos));
		carry = W(d0) < r16(a1 + x_pos);
		SETW(d0, W(d0) - r16(a1 + x_pos));
		if (carry) {
			SETW(d0, -W(d0));
			d2 = 0;
		}
		if (W(d0) < 8)
			d2 = 1;
		SETW(d1, W(d1) + W(d2));
		if (W(d1) == 3)
			SETW(d1, W(d1) + 1);
		SETW(d1, W(d1) >> 1);
		Obj14_UpdateMappingAndCollision();
		return;
	}

/* loc_21A12: */
	if (r8(a0 + status) & (1 << p2_standing_bit)) {
		d1 = 2;
		a1 = Sidekick; /* a1=character */
		SETW(d0, r16(a0 + x_pos));
		carry = W(d0) < r16(a1 + x_pos);
		SETW(d0, W(d0) - r16(a1 + x_pos));
		if (carry) {
			SETW(d0, -W(d0));
			d1 = 0;
		}
		if (W(d0) < 8)
			d1 = 1;
		Obj14_UpdateMappingAndCollision();
		return;
	}

/* loc_21A38: */
	SETW(d0, r16(MainCharacter + y_vel));
	SETW(d2, r16(Sidekick + y_vel));
	if (!((s16)W(d2) < (s16)W(d0)))
		SETW(d0, W(d2));
	w16(a0 + objoff_38, W(d0));
	Obj14_UpdateMappingAndCollision();
}

/* loc_21A4A: */
void Obj14_UpdateMappingAndCollision(void)
{
	u16 saved_x;

	Obj14_SetMapping();
	a2 = byte_21C8E;
	if (r8(a0 + mapping_frame) & 1)
		a2 = byte_21CBF;
	saved_x = r16(a0 + x_pos);
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	d3 = 8;
	SETW(d4, saved_x);
	SlopedPlatform();
}

/* loc_21A76: */
void Obj14_SetMapping(void)
{
	SETB(d0, r8(a0 + mapping_frame));
	if (B(d0) == B(d1))
		return;
	if (B(d0) < B(d1))
		SETB(d0, B(d0) + 2);
	SETB(d0, B(d0) - 1);
	w8(a0 + mapping_frame, B(d0));
	w8(a0 + objoff_3A, B(d1));
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip));
	if (r8(a0 + mapping_frame) & (1 << 1))
		w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
/* return_21AA0: */
}

/* loc_21AA2: */
void Obj14_Ball_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj14_MapUnc_21D7C);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Sol, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	w8(a0 + collision_flags, col_16x16 | col_hurt);
	w8(a0 + width_pixels, 24 / 2);
	w16(a0 + objoff_30, r16(a0 + x_pos)); /* save seesaw x position */
	w16(a0 + x_pos, r16(a0 + x_pos) + 0x28);
	w16(a0 + y_pos, r16(a0 + y_pos) + 0x10);
	w16(a0 + objoff_34, r16(a0 + y_pos)); /* save bottom of seesaw y position */
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		w16(a0 + x_pos, r16(a0 + x_pos) - 0x50);
		w8(a0 + objoff_3A, 2);
	}
	Obj14_Ball_Main();
}

/* loc_21AFC: */
void Obj14_Ball_Main(void)
{
	bool carry;

	Obj14_Animate();
	a1 = r32(a0 + objoff_3C); /* a1=parent object (seesaw) */
	d0 = 0;
	SETB(d0, r8(a0 + objoff_3A)); /* d0 = ball angle - seesaw angle */
	carry = B(d0) < r8(a1 + objoff_3A);
	SETB(d0, B(d0) - r8(a1 + objoff_3A));
	if (B(d0) == 0) {
		Obj14_SetBallToRestOnSeeSaw();
		return;
	}
	if (carry)
		SETB(d0, -B(d0));
	SETW(d1, -0x818);
	SETW(d2, -0x114);
	if (B(d0) != 1) {
		SETW(d1, -0xAF0);
		SETW(d2, -0xCC);
		if (!((s16)r16(a1 + objoff_38) < 0xA00)) { /* check if character y_vel that jumped on seesaw > 2560 */
			SETW(d1, -0xE00);
			SETW(d2, -0xA0);
		}
	}
	w16(a0 + y_vel, W(d1));
	w16(a0 + x_vel, W(d2));
	SETW(d0, r16(a0 + x_pos));
	carry = W(d0) < r16(a0 + objoff_30);
	SETW(d0, W(d0) - r16(a0 + objoff_30));
	if (carry)
		w16(a0 + x_vel, -r16(a0 + x_vel));
	w8(a0 + routine, r8(a0 + routine) + 2);
	Obj14_Ball_Fly();
}

/* loc_21B56: */
void Obj14_SetBallToRestOnSeeSaw(void)
{
	bool carry;

	a2 = Obj14_YOffsets;
	d0 = 0;
	SETB(d0, r8(a1 + mapping_frame));
	SETW(d2, 0x28);
	SETW(d1, r16(a0 + x_pos));
	carry = W(d1) < r16(a0 + objoff_30);
	SETW(d1, W(d1) - r16(a0 + objoff_30));
	if (carry) {
		SETW(d2, -W(d2));
		SETW(d0, W(d0) + 2);
	}
	SETW(d0, W(d0) + W(d0));
	SETW(d1, r16(a0 + objoff_34)); /* d1 = bottom of seesaw y position */
	SETW(d1, W(d1) + r16(a2 + EXT16(W(d0)))); /* + offset for current angle */
	w16(a0 + y_pos, W(d1)); /* set y position so ball rests on seesaw */
	SETW(d2, W(d2) + r16(a0 + objoff_30));
	w16(a0 + x_pos, W(d2));
	w16(a0 + y_sub, 0);
	w16(a0 + x_sub, 0);
}

void Obj14_Ball_Fly(void)
{
	bool carry;

	Obj14_Animate();
	if ((s16)r16(a0 + y_vel) < 0) {
		ObjectMoveAndFall();
		SETW(d0, r16(a0 + objoff_34)); /* d0 = bottom of seesaw y position */
		SETW(d0, W(d0) - 0x2F);
		if ((s16)W(d0) > (s16)r16(a0 + y_pos))
			return;
		ObjectMoveAndFall();
		return;
	}

/* loc_21BB6: */
	ObjectMoveAndFall();
	a1 = r32(a0 + objoff_3C); /* a1=parent object (seesaw) */
	a2 = Obj14_YOffsets;
	d0 = 0;
	SETB(d0, r8(a1 + mapping_frame));
	SETW(d1, r16(a0 + x_pos));
	carry = W(d1) < r16(a0 + objoff_30);
	SETW(d1, W(d1) - r16(a0 + objoff_30));
	if (carry)
		SETW(d0, W(d0) + 2);
	SETW(d0, W(d0) + W(d0));
	SETW(d1, r16(a0 + objoff_34)); /* d1 = bottom of seesaw y position */
	SETW(d1, W(d1) + r16(a2 + EXT16(W(d0)))); /* + offset for current angle */
	if ((s16)W(d1) > (s16)r16(a0 + y_pos)) /* return if y position < d1 */
		return;
	a1 = r32(a0 + objoff_3C); /* a1=parent object (seesaw) */
	d1 = 2; /* d1 = x_vel >= 0 ? 0 : 2 */
	if ((s16)r16(a0 + x_vel) >= 0)
		d1 = 0;
	w8(a1 + objoff_3A, B(d1)); /* set seesaw angle to d1 */
	w8(a0 + objoff_3A, B(d1)); /* set ball angle to d1 */
	if (B(d1) != r8(a1 + mapping_frame)) {
		u8 bit;

		/* launch main character if stood on seesaw */
		a2 = MainCharacter; /* a2=character */
		bit = r8(a1 + status) & (1 << p1_standing_bit);
		w8(a1 + status, r8(a1 + status) & (u8)~(1 << p1_standing_bit));
		if (bit)
			Obj14_LaunchCharacter();
		/* launch sidekick if stood on seesaw */
		a2 = Sidekick; /* a2=character */
		bit = r8(a1 + status) & (1 << p2_standing_bit);
		w8(a1 + status, r8(a1 + status) & (u8)~(1 << p2_standing_bit));
		if (bit)
			Obj14_LaunchCharacter();
	}
/* loc_21C1E: */
	w16(a0 + x_vel, 0); /* clear ball velocity */
	w16(a0 + y_vel, 0);
	w8(a0 + routine, r8(a0 + routine) - 2); /* set ball to main state */
/* return_21C2A: */
}

/* loc_21C2C: */
void Obj14_LaunchCharacter(void)
{
	w16(a2 + y_vel, r16(a0 + y_vel)); /* set character y velocity to inverse of sol */
	w16(a2 + y_vel, -r16(a2 + y_vel)); /* y velocity */
	w8(a2 + status, r8(a2 + status) | 1 << status_player_in_air); /* set character airborne flag */
	w8(a2 + status, r8(a2 + status) & (u8)~(1 << status_player_on_object)); /* clear character on object flag */
	w8(a2 + jumping, 0); /* clear character jumping flag */
	w8(a2 + anim, AniIDSonAni_Spring); /* set character to spring animation */
	w8(a2 + routine, 2); /* set character to airborne state */
	if (fix.seesaw_spindash) {
		/* If the player charges a Spin Dash on a seesaw, and gets launched by
		 * it, they will retain their Spin Dash state in the air. This fixes
		 * that. */
		w8(a2 + spindash_flag, 0);
	}
	SETW(d0, SndID_Spring); /* play spring sound */
	PlaySound();
}

/* loc_21C66: */
void Obj14_Animate(void)
{
	SETB(d0, r8(Level_frame_counter + 1));
	SETB(d0, B(d0) & 3);
	if (B(d0) == 0)
		w8(a0 + art_tile, r8(a0 + art_tile) ^ (1 << palette_bit_0));
	Obj14_SetSolToFaceMainCharacter();
}

void Obj14_SetSolToFaceMainCharacter(void)
{
	bool carry;

	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip));
	SETW(d0, r16(MainCharacter + x_pos));
	carry = W(d0) < r16(a0 + x_pos);
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if (carry)
		return;
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
/* return_21C8C: */
}

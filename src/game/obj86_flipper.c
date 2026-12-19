/*
 * Object 86 - Flipper from CNZ.
 * s2.asm: Obj86 (Sprite_2B140) .. loc_2B3BC.
 */
#include "s2.h"

#define BTST_B(addr, bit) ((r8(addr) >> ((bit) & 7)) & 1)
#define BSET_B(addr, bit) w8((addr), r8(addr) | (u8)(1 << ((bit) & 7)))
#define BCLR_B(addr, bit) w8((addr), r8(addr) & (u8)~(1 << ((bit) & 7)))

/* Sprite_2B140: */
void Obj86(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj86_Index + EXT16(W(d0))));
	/* off_2B152: Obj86_Index */
	switch (W(d0)) {
	case 0: Obj86_Init(); break;
	case 2: Obj86_UpwardsType(); break;   /* sends you upwards */
	case 4: Obj86_HorizontalType(); break; /* sends you leftward/rightward */
	default: not_yet_fatal("Obj86: routine outside Obj86_Index");
	}
	MarkObjGone();
}

/* loc_2B158: */
void Obj86_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj86_MapUnc_2B45A);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CNZFlipper, 2, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 48 / 2);
	w8(a0 + priority, 4);
	if (r8(a0 + subtype) == 0) {
		Obj86_UpwardsType();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + anim, 2);
	Obj86_HorizontalType();
}

/* loc_2B194: */
void Obj86_UpwardsType(void)
{
	if (r16(Debug_placement_mode) != 0)
		return; /* return_2B208 */
	a2 = byte_2B3C6;
	SETB(d0, r8(a0 + mapping_frame));
	if (B(d0) != 0) {
		a2 = byte_2B3EA;
		SETB(d0, B(d0) - 1);
		if (B(d0) != 0)
			a2 = byte_2B40E;
	}

	/* loc_2B1B6: */
	SETW(d1, 0x23);
	SETW(d2, 6);
	SETW(d4, r16(a0 + x_pos));
	SlopedSolid();
	a3 = a0 + objoff_36;
	a1 = MainCharacter; /* a1=character */
	SETW(d5, r16(Ctrl_1_Logical));
	d6 = p1_standing_bit;
	loc_2B20A();
	a3 += 1;
	a1 = Sidekick; /* a1=character */
	SETW(d5, r16(Ctrl_2));
	d6 = p2_standing_bit;
	loc_2B20A();
	if (r8(a0 + objoff_38) != 0) {
		w8(a0 + objoff_38, 0);
		loc_2B290();
		a3 -= 1;
		a1 = MainCharacter; /* a1=character */
		d6 = p1_standing_bit;
		loc_2B290();
	}

	/* loc_2B1FE: */
	a1 = Ani_obj86;
	AnimateSprite();
}

void loc_2B20A(void)
{
	SETB(d0, r8(a3));
	if (B(d0) != 0)
		goto loc_2B23C;
	if (!BTST_B(a0 + status, d6))
		return; /* return_2B208 */
	w8(a1 + obj_control, 1);
	w8(a1 + y_radius, 28 / 2);
	w8(a1 + x_radius, 14 / 2);
	w8(a1 + anim, AniIDSonAni_Roll);
	{
		bool was_set = BTST_B(a1 + status, status_player_rolling);
		BSET_B(a1 + status, status_player_rolling);
		if (!was_set)
			w16(a1 + y_pos, r16(a1 + y_pos) + 5);
	}

	/* loc_2B238: */
	w8(a3, r8(a3) + 1);
	return;

loc_2B23C:
	SETW(d5, W(d5) & (button_B_mask | button_C_mask | button_A_mask));
	if (W(d5) != 0) {
		/* loc_2B288: */
		w8(a0 + objoff_38, 1);
		return;
	}
	if (!BTST_B(a0 + status, d6)) {
		w8(a1 + obj_control, 0);
		w8(a3, 0);
		return;
	}

	/* loc_2B254: */
	d1 = 0;
	SETB(d1, r8(a0 + mapping_frame));
	SETW(d1, W(d1) - 1);
	BSET_B(a1 + status, status_player_x_flip);
	if (!(r8(a0 + status) & (1 << status_npc_x_flip))) {
		SETW(d1, -W(d1));
		BCLR_B(a1 + status, status_player_x_flip);
	}

	/* loc_2B272: */
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d1));
	SETW(d1, W(d1) << 8);
	w16(a1 + x_vel, W(d1));
	w16(a1 + inertia, W(d1));
	w16(a1 + y_vel, 0);
}

void loc_2B290(void)
{
	{
		bool was_set = BTST_B(a0 + status, d6);
		BCLR_B(a0 + status, d6);
		if (!was_set)
			return; /* return_2B208 */
	}
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		SETW(d0, -W(d0));

	/* loc_2B2AA: */
	SETW(d0, W(d0) + 0x23);
	SETW(d2, W(d0));
	if (W(d2) >= 0x40)
		SETW(d2, 0x40);

	/* loc_2B2BA: */
	SETW(d2, W(d2) << 5);
	SETW(d2, W(d2) + 0x800);
	SETW(d2, -W(d2));
	SETW(d0, (u16)((s16)W(d0) >> 2));
	SETW(d0, W(d0) + 0x40);
	CalcSine();
	d0 = (u32)((s32)(s16)W(d0) * (s32)(s16)W(d2));
	d1 = (u32)((s32)(s16)W(d1) * (s32)(s16)W(d2));
	d0 = (u32)((s32)d0 >> 8);
	d1 = (u32)((s32)d1 >> 8);
	w16(a1 + y_vel, W(d0));
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		SETW(d1, -W(d1));

	/* loc_2B2E2: */
	w16(a1 + x_vel, W(d1));
	BSET_B(a1 + status, status_player_in_air);
	BCLR_B(a1 + status, status_player_on_object);
	w8(a1 + routine, 2);
	w8(a1 + obj_control, 0);
	w8(a0 + anim, 1);
	w8(a3, 0);
	SETW(d0, SndID_Flipper);
	PlaySound();
}

/* loc_2B312: */
void Obj86_HorizontalType(void)
{
	u32 s1, s2, s3, s4;

	SETW(d1, 0x13);
	SETW(d2, 0x18);
	SETW(d3, 0x19);
	SETW(d4, r16(a0 + x_pos));
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	s1 = d1; s2 = d2; s3 = d3; s4 = d4; /* movem.l d1-d4,-(sp) */
	SolidObject_Always_SingleCharacter();
	if (r8(a0 + status) & (1 << p1_pushing_bit))
		loc_2B35C();

	/* loc_2B33A: */
	d1 = s1; d2 = s2; d3 = s3; d4 = s4; /* movem.l (sp)+,d1-d4 */
	a1 = Sidekick; /* a1=character */
	d6 = p2_standing_bit;
	SolidObject_Always_SingleCharacter();
	if (r8(a0 + status) & (1 << p2_pushing_bit))
		loc_2B35C();

	/* loc_2B352: */
	a1 = Ani_obj86;
	AnimateSprite();
}

void loc_2B35C(void)
{
	bool borrow;

	w16(a0 + anim, (3 << 8) | (0 << 0));
	w16(a1 + x_vel, (u16)-0x1000);
	w16(a1 + x_pos, r16(a1 + x_pos) + 8);
	BSET_B(a1 + status, status_player_x_flip);
	SETW(d0, r16(a0 + x_pos));
	borrow = W(d0) < r16(a1 + x_pos);
	SETW(d0, W(d0) - r16(a1 + x_pos));
	if (borrow) {
		BCLR_B(a1 + status, status_player_x_flip);
		w16(a1 + x_pos, r16(a1 + x_pos) - 0x10);
		w16(a1 + x_vel, -r16(a1 + x_vel));
		w16(a0 + anim, (4 << 8) | (0 << 0));
	}

	/* loc_2B392: */
	w16(a1 + move_lock, 0xF);
	w16(a1 + inertia, r16(a1 + x_vel));
	w8(a1 + y_radius, 28 / 2);
	w8(a1 + x_radius, 14 / 2);
	w8(a1 + anim, AniIDSonAni_Roll);
	{
		bool was_set = BTST_B(a1 + status, status_player_rolling);
		BSET_B(a1 + status, status_player_rolling);
		if (!was_set)
			w16(a1 + y_pos, r16(a1 + y_pos) + 5);
	}

	/* loc_2B3BC: */
	SETW(d0, SndID_Flipper);
	PlaySound();
}

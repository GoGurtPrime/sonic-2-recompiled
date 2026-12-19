/*
 * Object D6 - Point pokey / slot machine cage from Casino Night Zone.
 * s2.asm: ObjD6 (Sprite_2BB6C) .. loc_2BE9C.
 */
#include "s2.h"

static void ObjD6_Init(void);
static void ObjD6_Main(void);

/* ---------------------------------------------------------------------------
 * Object D6 - Pokey that gives out points from CNZ
 * --------------------------------------------------------------------------- */
void ObjD6(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(ObjD6_Index + EXT16(W(d0))));
	/* off_2BB7A: ObjD6_Index */
	switch (index) {
	case 0: ObjD6_Init(); break;
	case 2: ObjD6_Main(); break;
	default: not_yet_fatal("ObjD6: routine outside ObjD6_Index");
	}
}

/* loc_2BB7E: */
static void ObjD6_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, ObjD6_MapUnc_2BEBC);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CNZCage, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 48 / 2);
	w8(a0 + priority, 1);
	ObjD6_Main();
}

/* loc_2BBA6: */
static void ObjD6_Main(void)
{
	SETW(d1, 0x23);
	SETW(d2, 0x10);
	SETW(d3, 0x11);
	SETW(d4, r16(a0 + x_pos));
	a2 = a0 + objoff_30;
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	{
		SAVE_REGS(); /* movem.l d1-d4,-(sp) */
		loc_2BBE8();
		RESTORE_D(1);
		RESTORE_D(2);
		RESTORE_D(3);
		RESTORE_D(4);
	}
	a2 = a0 + objoff_34; /* a2=object */
	a1 = Sidekick; /* a1=character */
	d6 = p2_standing_bit;
	loc_2BBE8();
	a1 = Ani_objD6;
	AnimateSprite();
	MarkObjGone();
}

void loc_2BBE8(void)
{
	u16 index;

	SETW(d0, r16(a2));
	index = W(d0);
	SETW(d0, r16(off_2BBF2 + EXT16(W(d0))));
	/* off_2BBF2: */
	switch (index) {
	case 0: loc_2BBF8(); break;
	case 2: loc_2BDF8(); break;
	case 4: loc_2BE9C(); break;
	default: not_yet_fatal("loc_2BBE8: state outside off_2BBF2");
	}
}

void loc_2BBF8(void)
{
	if (r8(a1 + obj_control) != 0)
		return;
	if (r8(a0 + subtype) != 0) {
		if (r16(SlotMachineInUse) != 0)
			return;
	}
	/* loc_2BC0C: */
	SolidObject_Always_SingleCharacter();
	if ((s16)W(d4) >= 0)
		return;
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w16(a1 + inertia, 0);
	w8(a1 + obj_control, 0x81);
	w8(a1 + status, r8(a1 + status) | 1 << status_player_rolling);
	w8(a1 + y_radius, 28 / 2);
	w8(a1 + x_radius, 14 / 2);
	w8(a1 + anim, AniIDSonAni_Roll);
	w8(a0 + anim, 1);
	w16(a2, r16(a2) + 2);
	a2 += 2;
	w16(a2, 0x78);
	w16(a0 + parent, (u16)a1);
	if (r8(a0 + subtype) == 0)
		return;
	if (r8(SlotMachine_Routine) != 0x18) /* Is it the null routine? */
		return; /* Branch if not */
	w8(SlotMachine_Routine, 8); /* => SlotMachine_Routine3 */
	w16(a0 + objoff_2E, 0);
	w16(SlotMachineInUse, 0xFFFF);
	w16(a0 + objoff_2A, 0xFFFF);
	/* return_2BC84: */
}

void loc_2BC86(void)
{
	SETW(d0, r16(SlotMachine_Reward));
	if ((s16)W(d0) >= 0) {
		loc_2BD4E();
		return;
	}
	if ((s16)r16(a0 + objoff_2A) < 0)
		w16(a0 + objoff_2A, 0x64);
	/* + */
	if (r16(a0 + objoff_2A) != 0) {
		if ((r8(Level_frame_counter + 1) & 1) == 0)
			goto loc_2BD48;
		if (r16(a0 + objoff_2C) >= 0x10)
			goto loc_2BD48;
		if (!AllocateObject())
			goto loc_2BD48;
		w8(a1 + id, ObjID_BombPrize); /* load objD3 */
		w32(a1 + mappings, ObjD3_MapUnc_2B8D4);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CNZBonusSpike, 0, 0));
		Adjust2PArtPointer2();
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 32 / 2);
		w8(a1 + priority, 4);
		w16(a1 + casino_prize_display_delay, 0x1E);
		w16(a1 + objoff_2E, r16(a0 + objoff_2E));
		w16(a0 + objoff_2E, r16(a0 + objoff_2E) + 0x90);
		w16(a1 + casino_prize_machine_x_pos, r16(a0 + x_pos));
		w16(a1 + casino_prize_machine_y_pos, r16(a0 + y_pos));
		SETW(d0, r16(a1 + objoff_2E));
		CalcSine();
		SETW(d1, (u16)((s16)W(d1) >> 1));
		SETW(d1, W(d1) + r16(a1 + casino_prize_machine_x_pos));
		w16(a1 + casino_prize_x_pos, W(d1));
		w16(a1 + x_pos, W(d1));
		SETW(d0, (u16)((s16)W(d0) >> 1));
		SETW(d0, W(d0) + r16(a1 + casino_prize_machine_y_pos));
		w16(a1 + casino_prize_y_pos, W(d0));
		w16(a1 + y_pos, W(d0));
		a2 = a0 + objoff_2C;
		w32(a1 + objoff_2A, a2);
		w16(a1 + parent, r16(a0 + parent));
		w16(a0 + objoff_2C, r16(a0 + objoff_2C) + 1);
		w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	}
	/* + */
	if (r16(a0 + objoff_2C) == 0) {
		loc_2BE2E();
		return;
	}

loc_2BD48:
	w16(Bonus_Countdown_3, r16(Bonus_Countdown_3) + 1);
}

void loc_2BD4E(void)
{
	/* (flags from move.w (SlotMachine_Reward).w,d0) */
	if (W(d0) != 0) {
		if ((r8(Level_frame_counter + 1) & 1) == 0)
			return; /* return_2BDF6 */
		if (r16(a0 + objoff_2C) >= 0x10)
			return;
		if (!AllocateObject())
			return;
		w8(a1 + id, ObjID_RingPrize); /* load objDC */
		w32(a1 + mappings, Obj25_MapUnc_12382);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Ring, 1, 0));
		Adjust2PArtPointer2();
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + priority, 3);
		w8(a1 + width_pixels, 16 / 2);
		w16(a1 + casino_prize_display_delay, 0x1A);
		w16(a1 + objoff_2E, r16(a0 + objoff_2E));
		w16(a0 + objoff_2E, r16(a0 + objoff_2E) + 0x89);
		w16(a1 + casino_prize_machine_x_pos, r16(a0 + x_pos));
		w16(a1 + casino_prize_machine_y_pos, r16(a0 + y_pos));
		SETW(d0, r16(a1 + objoff_2E));
		CalcSine();
		SETW(d1, (u16)((s16)W(d1) >> 1));
		SETW(d1, W(d1) + r16(a1 + casino_prize_machine_x_pos));
		w16(a1 + casino_prize_x_pos, W(d1));
		w16(a1 + x_pos, W(d1));
		SETW(d0, (u16)((s16)W(d0) >> 1));
		SETW(d0, W(d0) + r16(a1 + casino_prize_machine_y_pos));
		w16(a1 + casino_prize_y_pos, W(d0));
		w16(a1 + y_pos, W(d0));
		a2 = a0 + objoff_2C;
		w32(a1 + objoff_2A, a2);
		w16(a1 + parent, r16(a0 + parent));
		w16(a0 + objoff_2C, r16(a0 + objoff_2C) + 1);
		w16(SlotMachine_Reward, r16(SlotMachine_Reward) - 1);
	}
	/* + */
	if (r16(a0 + objoff_2C) == 0) {
		loc_2BE2E();
		return;
	}
	/* return_2BDF6: */
}

void loc_2BDF8(void)
{
	if ((r8(a0 + render_flags) & 1 << render_flags_on_screen) == 0) {
		loc_2BE2E();
		return;
	}
	if (r8(a0 + subtype) == 0) {
		loc_2BE28();
		return;
	}
	w16(a0 + objoff_3E, (u16)a1);
	if (r8(SlotMachine_Routine) == 0x18) { /* Is it the null routine? */
		loc_2BC86(); /* Branch if yes */
		return;
	}
	SETB(d0, r8(Vint_runcount + 3));
	SETW(d0, W(d0) & 0xF);
	if (W(d0) != 0)
		return;
	SETW(d0, SndID_CasinoBonus);
	PlaySound();
}

void loc_2BE28(void)
{
	w16(a2 + 2, r16(a2 + 2) - 1);
	if ((s16)r16(a2 + 2) >= 0) {
		loc_2BE5E();
		return;
	}
	loc_2BE2E();
}

void loc_2BE2E(void)
{
	w16(a0 + objoff_2C, 0);
	w8(a0 + anim, 0);
	w8(a1 + objoff_2A, 0);
	w8(a0 + status, r8(a0 + status) & ~(1 << (d6 & 7)));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w16(a1 + y_vel, 0x400);
	w16(a2, r16(a2) + 2);
	a2 += 2;
	w16(a2, 0x1E);
}

void loc_2BE5E(void)
{
	SETW(d0, r16(a2 + 2));
	SETW(d0, W(d0) & 0xF);
	if (W(d0) != 0)
		return;
	SETW(d0, SndID_CasinoBonus);
	PlaySound();
	d0 = 10;
	a3 = EXT16(W(a1));
	AddPoints2();
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_Points); /* load obj29 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w8(a1 + mapping_frame, 0);
}

void loc_2BE9C(void)
{
	w16(a2 + 2, r16(a2 + 2) - 1);
	if ((s16)r16(a2 + 2) >= 0)
		return;
	w16(a2, 0);
	if (r8(a0 + subtype) == 0)
		return;
	w16(SlotMachineInUse, 0);
}

/*
 * Object 3A - End of level results screen. s2.asm: Obj3A (Sprite_14086),
 * loc_140AC (creates the sub-objects from Obj3A_SubObjectMetadata),
 * loc_14102, loc_1413A, loc_14146, loc_14168, loc_1419C, loc_141AA (the
 * bonus tally), loc_14256, loc_14270 (next level from LevelOrder),
 * loc_142B0, loc_142CC.
 */
#include "s2.h"

/* results_screen_object_size = 8 */
#define results_screen_object_size_ 8

/* ----------------------------------------------------------------------------
 * Object 3A - End of level results screen
 * ----------------------------------------------------------------------------
 * Sprite_14086: */
void Obj3A(void) /* (screen-space obj) */
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_14094: */
	SETW(d1, r16(Obj3A_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: loc_140AC(); break;
	case 0x02: loc_14102(); break;
	case 0x04: Obj34_MoveTowardsTargetPosition(); break; /* BranchTo_Obj34_MoveTowardsTargetPosition */
	case 0x06: loc_14146(); break;
	case 0x08: loc_14168(); break;
	case 0x0A: loc_1419C(); break;
	case 0x0C: loc_141AA(); break;
	case 0x0E: loc_1419C(); break;
	case 0x10: loc_14270(); break;
	case 0x12: loc_142B0(); break;
	case 0x14: loc_142CC(); break;
	case 0x16: loc_1413A(); break;
	default:   not_yet_fatal("Obj3A: routine outside Obj3A_Index");
	}
}

void loc_140AC(void)
{
	if (r32(Plc_Buffer) != 0)
		return;
	a1 = a0;
	a2 = Obj3A_SubObjectMetadata;
	d1 = (Obj3A_SubObjectMetadata_End - Obj3A_SubObjectMetadata) / results_screen_object_size_ - 1;

	do {
		/* loc_140BC: */
		for (;;) {
			SETB(d0, r8(a1 + id));
			if (B(d0) == 0)
				break;
			if (B(d0) == ObjID_Results)
				break;
			a1 = a1 + next_object; /* a1=object */
		}

		/* loc_140CE: */
		w8(a1 + id, ObjID_Results); /* load obj3A */
		w16(a1 + x_pixel, r16(a2)); a2 += 2;
		w16(a1 + titlecard_x_target, r16(a2)); a2 += 2;
		w16(a1 + y_pixel, r16(a2)); a2 += 2;
		w8(a1 + routine, r8(a2)); a2 += 1;
		w8(a1 + mapping_frame, r8(a2)); a2 += 1;
		w32(a1 + mappings, MapUnc_EOLTitleCards);
		Adjust2PArtPointer2();
		w8(a1 + render_flags, 0);
		a1 = a1 + next_object; /* a1=object */
	} while (dbf(&d1));

	loc_14102();
}

void loc_14102(void)
{
	d0 = 0;
	if (r16(Player_mode) == 2) {
		SETW(d0, W(d0) + 1);
		if (r8(Graphics_Flags) & (1 << 7))
			SETW(d0, W(d0) + 1);
	}

	/* loc_14118: */
	w8(a0 + mapping_frame, B(d0));
	Obj34_MoveTowardsTargetPosition();
	SETW(d0, r16(a0 + x_pixel));
	if (W(d0) != r16(a0 + titlecard_x_target))
		return; /* return_14138 */
	w8(a0 + routine, 0xA);
	w16(a0 + anim_frame_duration, 0xB4);
	/* return_14138: */
}

void loc_1413A(void)
{
	if (r16(Perfect_rings_left) != 0) {
		DeleteObject();
		return;
	}
	/* BranchTo_Obj34_MoveTowardsTargetPosition */
	Obj34_MoveTowardsTargetPosition();
}

void loc_14146(void)
{
	SETB(d0, r8(Current_Zone));
	if (B(d0) != sky_chase_zone && B(d0) != wing_fortress_zone && B(d0) != death_egg_zone) {
		Obj34_MoveTowardsTargetPosition();
		return;
	}

	/* loc_1415E: */
	w8(a0 + mapping_frame, 5);
	Obj34_MoveTowardsTargetPosition();
}

void loc_14168(void)
{
	SETB(d0, r8(Current_Zone));
	if (B(d0) == sky_chase_zone || B(d0) == wing_fortress_zone || B(d0) == death_egg_zone) {
		DeleteObject(); /* BranchTo9_DeleteObject */
		return;
	}
	if (B(d0) == metropolis_zone_2) {
		d0 = 8;
	} else {
		/* loc_1418E: */
		SETB(d0, r8(Current_Act));
		SETB(d0, B(d0) + 6);
	}

	/* loc_14194: */
	w8(a0 + mapping_frame, B(d0));
	Obj34_MoveTowardsTargetPosition();
}

void loc_1419C(void)
{
	w16(a0 + anim_frame_duration, r16(a0 + anim_frame_duration) - 1);
	if (r16(a0 + anim_frame_duration) == 0)
		w8(a0 + routine, r8(a0 + routine) + 2);

	/* BranchTo18_DisplaySprite */
	DisplaySprite();
}

void loc_141AA(void)
{
	DisplaySprite();
	w8(Update_Bonus_score, 1);
	d0 = 0;
	if (r16(Bonus_Countdown_1) != 0) {
		SETW(d0, W(d0) + 10);
		w16(Bonus_Countdown_1, r16(Bonus_Countdown_1) - 10);
	}

	/* loc_141C6: */
	if (r16(Bonus_Countdown_2) != 0) {
		SETW(d0, W(d0) + 10);
		w16(Bonus_Countdown_2, r16(Bonus_Countdown_2) - 10);
	}

	/* loc_141D6: */
	if (r16(Bonus_Countdown_3) != 0) {
		SETW(d0, W(d0) + 10);
		w16(Bonus_Countdown_3, r16(Bonus_Countdown_3) - 10);
	}

	/* loc_141E6: */
	w16(Total_Bonus_Countdown, r16(Total_Bonus_Countdown) + W(d0));
	if (W(d0) != 0) {
		loc_14256();
		return;
	}
	SETW(d0, SndID_TallyEnd);
	PlaySound();
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + anim_frame_duration, 0xB4);
	if (r16(Total_Bonus_Countdown) < 1000)
		return; /* return_14254 */
	w16(a0 + anim_frame_duration, 0x12C);
	a1 = a0 + next_object; /* a1=object */

	/* loc_14214: */
	while (r8(a1 + id) != 0)
		a1 = a1 + next_object; /* a1=object */

	/* loc_14220: */
	w8(a1 + id, ObjID_Results); /* load obj3A (uses screen-space) */
	w8(a1 + routine, 0x12);
	w16(a1 + x_pixel, spriteScreenPositionXCentered(104));
	w16(a1 + y_pixel, spriteScreenPositionYCentered(40));
	w32(a1 + mappings, MapUnc_EOLTitleCards);
	Adjust2PArtPointer2();
	w8(a1 + render_flags, 0);
	w16(a1 + anim_frame_duration, 60);
	w8(Continue_count, r8(Continue_count) + 1);

	/* return_14254: */
}

void loc_14256(void)
{
	AddPoints();
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 3);
	if (B(d0) != 0)
		return; /* return_14254 */
	SETW(d0, SndID_Blip);
	PlaySound();
}

void loc_14270(void)
{
	d0 = 0;
	SETB(d0, r8(Current_Zone));
	SETW(d0, W(d0) + W(d0));
	SETB(d0, B(d0) + r8(Current_Act));
	SETW(d0, W(d0) + W(d0));
	a1 = LevelOrder;
	if (r16(Two_player_mode) != 0)
		a1 = LevelOrder_2P;

	/* loc_1428C: */
	SETW(d0, r16(a1 + EXT16(W(d0))));
	if ((s16)W(d0) < 0) {
		w8(Game_Mode, GameModeID_SegaScreen); /* => SegaScreen */
		return;
	}

	/* loc_1429C: */
	w16(Current_ZoneAndAct, W(d0));
	w8(Last_star_pole_hit, 0);
	w8(Last_star_pole_hit_2P, 0);
	w16(Level_Inactive_flag, 1);
}

void loc_142B0(void)
{
	if (r16(a0 + anim_frame_duration) != 0) {
		w16(a0 + anim_frame_duration, r16(a0 + anim_frame_duration) - 1);
		return;
	}

	/* loc_142BC: */
	w8(a0 + routine, r8(a0 + routine) + 2);
	SETW(d0, SndID_ContinueJingle);
	PlaySound();
	loc_142CC();
}

void loc_142CC(void)
{
	w16(a0 + anim_frame_duration, r16(a0 + anim_frame_duration) - 1);
	if ((s16)r16(a0 + anim_frame_duration) < 0) {
		w16(a0 + anim_frame_duration, 0x13);
		w8(a0 + anim_frame, r8(a0 + anim_frame) + 1);
		w8(a0 + anim_frame, r8(a0 + anim_frame) & 1);
	}

	/* loc_142E2: */
	d0 = 0xC;
	SETB(d0, B(d0) + r8(a0 + anim_frame));
	w8(a0 + mapping_frame, B(d0));
	if (r8(Level_frame_counter + 1) & (1 << 4)) {
		DisplaySprite();
		return;
	}
}

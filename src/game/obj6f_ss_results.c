/*
 * Object 6F - End of special stage results screen. s2.asm: Obj6F
 * (Sprite_143C0), Obj6F_Init, Obj6F_InitEmeraldText, Obj6F_InitResultTitle,
 * Obj6F_Emerald0..6, Obj6F_P2Rings, Obj6F_P1Rings, loc_1455A,
 * Obj6F_DeleteIfNotEmerald, Obj6F_TimedDisplay, Obj6F_TallyScore,
 * Obj6F_DisplayOnly, Obj6F_TallyPerfect, Obj6F_PerfectBonus,
 * Obj6F_InitAndMoveSuperMsg, Obj6F_MoveTowardsSourcePosition,
 * Obj6F_MoveAndDisplay.
 */
#include "s2.h"

/* results_screen_object_size = 8 */
#define results_screen_object_size_ 8

/* ----------------------------------------------------------------------------
 * Object 6F - End of special stage results screen
 * ----------------------------------------------------------------------------
 * Sprite_143C0: */
void Obj6F(void) /* (note: screen-space obj) */
{
	d0 = 0;
	d6 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_143D0: */
	SETW(d1, r16(Obj6F_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: Obj6F_Init(); break;
	case 0x02: Obj6F_InitEmeraldText(); break;
	case 0x04: Obj6F_InitResultTitle(); break;
	case 0x06: Obj6F_Emerald0(); break;
	case 0x08: Obj6F_Emerald1(); break;
	case 0x0A: Obj6F_Emerald2(); break;
	case 0x0C: Obj6F_Emerald3(); break;
	case 0x0E: Obj6F_Emerald4(); break;
	case 0x10: Obj6F_Emerald5(); break;
	case 0x12: Obj6F_Emerald6(); break;
	case 0x14: Obj34_MoveTowardsTargetPosition(); break; /* BranchTo3_Obj34_MoveTowardsTargetPosition */
	case 0x16: Obj6F_P1Rings(); break;
	case 0x18: Obj6F_P2Rings(); break;
	case 0x1A: Obj6F_DeleteIfNotEmerald(); break;
	case 0x1C: Obj6F_TimedDisplay(); break;
	case 0x1E: Obj6F_TallyScore(); break;
	case 0x20: Obj6F_TimedDisplay(); break;
	case 0x22: Obj6F_DisplayOnly(); break;
	case 0x24: Obj6F_TimedDisplay(); break;
	case 0x26: Obj6F_TimedDisplay(); break;
	case 0x28: Obj6F_TallyPerfect(); break;
	case 0x2A: Obj6F_PerfectBonus(); break;
	case 0x2C: Obj6F_TimedDisplay(); break;
	case 0x2E: Obj6F_DisplayOnly(); break;
	case 0x30: Obj6F_InitAndMoveSuperMsg(); break;
	case 0x32: Obj6F_MoveTowardsSourcePosition(); break;
	case 0x34: Obj6F_MoveAndDisplay(); break;
	default:   not_yet_fatal("Obj6F: routine outside Obj6F_Index");
	}
}

/* loc_14406: */
void Obj6F_Init(void)
{
	if (r32(Plc_Buffer) != 0)
		return;
	a1 = a0;
	a2 = Obj6F_SubObjectMetaData;
	d1 = (Obj6F_SubObjectMetaData_End - Obj6F_SubObjectMetaData) / results_screen_object_size_ - 1;

	do {
		w8(a1 + id, r8(a0 + id)); /* load obj6F */
		w16(a1 + x_pixel, r16(a2));
		w16(a1 + titlecard_x_source, r16(a2)); a2 += 2;
		w16(a1 + titlecard_x_target, r16(a2)); a2 += 2;
		w16(a1 + y_pixel, r16(a2)); a2 += 2;
		w8(a1 + routine, r8(a2)); a2 += 1;
		w8(a1 + mapping_frame, r8(a2)); a2 += 1;
		w32(a1 + mappings, Obj6F_MapUnc_14ED0);
		w8(a1 + width_pixels, 240 / 2);
		w8(a1 + render_flags, 0);
		a1 = a1 + next_object; /* go to next object ; a1=object */
	} while (dbf(&d1)); /* loop */

	Obj6F_InitEmeraldText();
}

/* loc_14450: */
void Obj6F_InitEmeraldText(void)
{
	if (r8(Got_Emerald) != 0)
		w8(a0 + mapping_frame, 4); /* "Chaos Emerald" */
	if (r8(Emerald_count) == 7)
		w8(a0 + mapping_frame, 0x19); /* "Chaos Emeralds" */
	SETW(d0, r16(a0 + titlecard_x_target));
	if (W(d0) == r16(a0 + x_pixel)) {
		w8(a0 + routine, 0x1C); /* => Obj6F_TimedDisplay */
		w16(a0 + anim_frame_duration, 0xB4);
	}

	/* BranchTo2_Obj34_MoveTowardsTargetPosition */
	Obj34_MoveTowardsTargetPosition();
}

/* loc_14484: */
void Obj6F_InitResultTitle(void)
{
	if (r8(Emerald_count) == 7) {
		d0 = 0x16; /* "Sonic has all the" */
	} else {
		if (r8(Got_Emerald) == 0) {
			DeleteObject();
			return;
		}
		d0 = 1; /* "Sonic got a" */
	}
	if (r16(Player_mode) == 2) {
		SETW(d0, W(d0) + 1); /* "Miles got a" or "Miles has all the" */
		if (r8(Graphics_Flags) & (1 << 7))
			SETW(d0, W(d0) + 1); /* "Tails got a" or "Tails has all the" */
	}
	w8(a0 + mapping_frame, B(d0));
	Obj34_MoveTowardsTargetPosition();
}

/* loc_144B6: */
void Obj6F_Emerald6(void)
{
	SETW(d6, W(d6) + 1);
	Obj6F_Emerald5();
}

/* loc_144B8: */
void Obj6F_Emerald5(void)
{
	SETW(d6, W(d6) + 1);
	Obj6F_Emerald4();
}

/* loc_144BA: */
void Obj6F_Emerald4(void)
{
	SETW(d6, W(d6) + 1);
	Obj6F_Emerald3();
}

/* loc_144BC: */
void Obj6F_Emerald3(void)
{
	SETW(d6, W(d6) + 1);
	Obj6F_Emerald2();
}

/* loc_144BE: */
void Obj6F_Emerald2(void)
{
	SETW(d6, W(d6) + 1);
	Obj6F_Emerald1();
}

/* loc_144C0: */
void Obj6F_Emerald1(void)
{
	SETW(d6, W(d6) + 1);
	Obj6F_Emerald0();
}

/* loc_144C2: */
void Obj6F_Emerald0(void)
{
	a1 = Got_Emeralds_array;
	if (r8(a1 + EXT16(W(d6))) == 0) {
		DeleteObject();
		return;
	}
	if (r8(Vint_runcount + 3) & 1)
		DisplaySprite();
}

/* loc_144DC: */
void Obj6F_P2Rings(void)
{
	if (r16(Player_mode) != 0) {
		DeleteObject();
		return;
	}
	if (r8(SpecialStageResults + routine) == 0x26) { /* Do we need space for perfect countdown? */
		DeleteObject();                               /* Branch if yes */
		return;
	}
	d0 = 0xE; /* "Miles rings" */
	if (r8(Graphics_Flags) & (1 << 7))
		SETW(d0, W(d0) + 1); /* "Tails rings" */
	a1 = Bonus_Countdown_2;
	loc_1455A();
}

/* loc_14500: */
void Obj6F_P1Rings(void)
{
	if (r8(SpecialStageResults + routine) == 0x26) { /* Do we need space for perfect countdown? */
		w16(Bonus_Countdown_1, 5000);                 /* Perfect bonus */
		w8(a0 + routine, 0x2A);                       /* => Obj6F_PerfectBonus */
		w16(a0 + y_pixel, spriteScreenPositionYCentered(48));
		w8(Update_Bonus_score, 0xFF);                 /* set to -1 (update) */
		SETW(d0, SndID_Signpost);
		PlaySound();
		w16(SpecialStageResults + anim_frame_duration, 0x5A);
		Obj6F_PerfectBonus();
		return;
	}

	SETW(d0, r16(Player_mode));
	if (W(d0) != 0) {
		w16(a0 + y_pixel, spriteScreenPositionYCentered(48));
		bool zero = W(d0) == 1;
		SETW(d0, W(d0) - 1);
		if (!zero) {
			d0 = 0xE; /* "Miles rings" */
			if (r8(Graphics_Flags) & (1 << 7))
				SETW(d0, W(d0) + 1); /* "Tails rings" */
			a1 = Bonus_Countdown_2;
			loc_1455A();
			return;
		}
	}

	d0 = 0xD; /* "Sonic rings" */
	a1 = Bonus_Countdown_1;
	loc_1455A();
}

void loc_1455A(void)
{
	if (r16(a1) == 0)
		SETW(d0, W(d0) + 5); /* Rings text with zero points */
	w8(a0 + mapping_frame, B(d0));

	/* BranchTo3_Obj34_MoveTowardsTargetPosition */
	Obj34_MoveTowardsTargetPosition();
}

/* loc_14568: */
void Obj6F_DeleteIfNotEmerald(void)
{
	if (r8(Got_Emerald) == 0) {
		DeleteObject();
		return;
	}
	Obj34_MoveTowardsTargetPosition(); /* BranchTo3_Obj34_MoveTowardsTargetPosition */
}

/* loc_14572: */
void Obj6F_TimedDisplay(void)
{
	w16(a0 + anim_frame_duration, r16(a0 + anim_frame_duration) - 1);
	if (r16(a0 + anim_frame_duration) == 0)
		w8(a0 + routine, r8(a0 + routine) + 2);

	/* BranchTo19_DisplaySprite */
	DisplaySprite();
}

/* loc_14580: */
void Obj6F_TallyScore(void)
{
	DisplaySprite();
	w8(Update_Bonus_score, 1);
	d0 = 0;
	if (r16(Bonus_Countdown_1) != 0) {
		SETW(d0, W(d0) + 10);
		w16(Bonus_Countdown_1, r16(Bonus_Countdown_1) - 1);
	}
	if (r16(Bonus_Countdown_2) != 0) {
		SETW(d0, W(d0) + 10);
		w16(Bonus_Countdown_2, r16(Bonus_Countdown_2) - 1);
	}
	if (r16(Total_Bonus_Countdown) != 0) {
		SETW(d0, W(d0) + 10);
		w16(Total_Bonus_Countdown, r16(Total_Bonus_Countdown) - 10);
	}
	if (W(d0) != 0) {
		AddPoints();
		SETB(d0, r8(Vint_runcount + 3));
		SETB(d0, B(d0) & 3);
		if (B(d0) != 0)
			return; /* rts */
		SETW(d0, SndID_Blip);
		PlaySound();
		return;
	}
	SETW(d0, SndID_TallyEnd);
	PlaySound();
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj6F_TimedDisplay */
	w16(a0 + anim_frame_duration, 0x78);
	if (r16(Perfect_rings_flag) != 0) {
		w8(a0 + routine, 0x24); /* => Obj6F_TimedDisplay */
		w16(a0 + anim_frame_duration, 0x5A);
		return;
	}
	if (r16(Player_mode) == 2)
		return; /* rts */
	if (r8(Got_Emerald) == 0)
		return; /* rts */
	if (r8(Emerald_count) != 7)
		return; /* rts */
	w8(a0 + routine, 0x30); /* => Obj6F_InitAndMoveSuperMsg */
}

/* loc_1461C: */
void Obj6F_DisplayOnly(void)
{
	w16(Level_Inactive_flag, 1);
	DisplaySprite();
}

/* loc_14626: */
void Obj6F_TallyPerfect(void)
{
	DisplaySprite();
	w8(Update_Bonus_score, 1);
	d0 = 0;
	if (r16(Bonus_Countdown_1) != 0) {
		SETW(d0, W(d0) + 20);
		w16(Bonus_Countdown_1, r16(Bonus_Countdown_1) - 20);
	}
	if (W(d0) != 0) {
		AddPoints();
		SETB(d0, r8(Vint_runcount + 3));
		SETB(d0, B(d0) & 3);
		if (B(d0) != 0)
			return; /* rts */
		SETW(d0, SndID_Blip);
		PlaySound();
		return;
	}
	SETW(d0, SndID_TallyEnd);
	PlaySound();
	w8(a0 + routine, r8(a0 + routine) + 4);
	w16(a0 + anim_frame_duration, 0x78);
	if (r16(Player_mode) == 2)
		return; /* rts */
	if (r8(Got_Emerald) == 0)
		return; /* rts */
	if (r8(Emerald_count) != 7)
		return; /* rts */
	w8(a0 + routine, 0x30); /* => Obj6F_InitAndMoveSuperMsg */
}

/* loc_14692: */
void Obj6F_PerfectBonus(void)
{
	d0 = 0x11; /* "Perfect bonus" */
	if (r8(Vint_runcount + 3) & (1 << 3))
		d0 = 0x15; /* null text */
	w8(a0 + mapping_frame, B(d0));
	DisplaySprite();
}

/* loc_146A6: */
void Obj6F_InitAndMoveSuperMsg(void)
{
	w8(a0 + next_object + routine, 0x32); /* => Obj6F_MoveTowardsSourcePosition */
	SETW(d0, r16(a0 + x_pixel));
	if (W(d0) != r16(a0 + titlecard_x_source)) {
		Obj6F_MoveTowardsSourcePosition();
		return;
	}
	w8(a0 + next_object + routine, 0x14);                                    /* => BranchTo3_Obj34_MoveTowardsTargetPosition */
	w16(a0 + next_object + y_pixel, r16(a0 + next_object + y_pixel) - 8);
	w8(a0 + next_object + mapping_frame, 0x1A);                              /* "Now Sonic can" */
	w8(a0 + routine, 0x34);                                                  /* => Obj6F_MoveAndDisplay */
	w16(a0 + y_pixel, r16(a0 + y_pixel) - 8);
	w8(a0 + mapping_frame, 0x1B);                                            /* "Change into" */
	a1 = SpecialStageResults2;
	w8(a1 + id, r8(a0 + id)); /* load obj6F; (uses screen-space) */
	w16(a1 + x_pixel, 0);
	w16(a1 + titlecard_x_target, spriteScreenPositionXCentered(0));
	w16(a1 + y_pixel, spriteScreenPositionYCentered(-60));
	w8(a1 + routine, 0x14);                                                  /* => BranchTo3_Obj34_MoveTowardsTargetPosition */
	w8(a1 + mapping_frame, 0x1C);                                            /* "Super Sonic" */
	w32(a1 + mappings, Obj6F_MapUnc_14ED0);
	w8(a1 + width_pixels, 240 / 2);
	w8(a1 + render_flags, 0);
	DisplaySprite();
}

/* Modified copy of `Obj34_MoveTowardsTargetPosition`. It has a higher speed
 * and moves the object toward its source instead of its destination.
 * loc_14714 Obj6F_MoveToTargetPos */
void Obj6F_MoveTowardsSourcePosition(void)
{
	d0 = 0x20; /* Movement speed */
	SETW(d1, r16(a0 + x_pixel));
	if (W(d1) != r16(a0 + titlecard_x_source)) {
		if (!(W(d1) > r16(a0 + titlecard_x_source)))
			SETW(d0, -W(d0));
		w16(a0 + x_pixel, r16(a0 + x_pixel) - W(d0));
		/* If target lies very far off-screen, then don't bother trying to display it.
		 * This is because the sprite coordinates are prone to overflow and underflow. */
		if (r16(a0 + x_pixel) > 0x200)
			return; /* .return */
	}
	/* .display: BranchTo20_DisplaySprite */
	DisplaySprite();
}

/* loc_14736: */
void Obj6F_MoveAndDisplay(void)
{
	SETW(d0, r16(a0 + x_pixel));
	if (W(d0) != r16(a0 + titlecard_x_target)) {
		Obj34_MoveTowardsTargetPosition();
		return;
	}
	w16(a0 + anim_frame_duration, 0xB4);
	w8(a0 + routine, 0x20); /* => Obj6F_TimedDisplay */
	DisplaySprite();
}

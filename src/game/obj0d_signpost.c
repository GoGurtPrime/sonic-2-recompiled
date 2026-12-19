/*
 * Object 0D - End of level sign post, and the end of act results setup.
 * s2.asm: Obj0D .. Obj0D_Main_State4, Load_EndOfAct, PLCLoad_Signpost
 * (with its inner entry loc_19564). The sparkle positions, time bonus table,
 * animation script, mappings and DPLCs stay in ROM.
 *
 * obj0D_spinframe = objoff_30
 * obj0D_sparkleframe = objoff_34
 * obj0D_finalanim = objoff_36 (4 if Tails only, 3 otherwise)
 */
#include "s2.h"

/* FIX: signpost_control_lock - jumping at the right edge as the tally appears can leave the controls unlocked */

#define BTST(v, n) (((v) >> (n)) & 1)

/* Obj0D: */
void Obj0D(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj0D_Index + EXT16(W(d0))));
	/* off_191D8: Obj0D_Index */
	switch (W(d0)) {
	case 0x0: Obj0D_Init(); break;
	case 0x2: Obj0D_Main(); break;
	default:  not_yet_fatal("Obj0D: routine outside Obj0D_Index");
	}
	a1 = Ani_obj0D;
	AnimateSprite();
	PLCLoad_Signpost();
	MarkObjGone();
}

/* loc_191DC: Obj_0D_sub_0: */
void Obj0D_Init(void)
{
	if (r16(Two_player_mode) != 0) {
		w32(a0 + mappings, Obj0D_MapUnc_19656);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_2p_Signpost, 0, 0));
		w8(Signpost_prev_frame, 0xFF);
		d1 = 0;
		SETW(d1, 0x1020);
		SETW(d4, -0x80);
		d5 = 0;
		loc_19564();
		goto loc_1922C;
	}

	/* loc_19208: */
	if (r16(Current_ZoneAndAct) != metropolis_zone_act_2) {
		if (r8(Current_Act) != 0) {
			w16(a0 + x_pos, 0);
			return;
		}
	}
	/* loc_1921E: */
	w32(a0 + mappings, Obj0D_MapUnc_195BE);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Signpost, 0, 0));

loc_1922C:
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj0D_Main */
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 48 / 2);
	w8(a0 + priority, 4);
	w16(Loser_Time_Left, 0x3C3C);
	Obj0D_Main();
}

/* loc_1924C: Obj_0D_sub_2: */
void Obj0D_Main(void)
{
	bool borrow;
	u16 index;

	if (r8(Update_HUD_timer) == 0)
		goto loc_192D6;
	a1 = MainCharacter; /* a1=character */
	SETW(d0, r16(a1 + x_pos));
	borrow = W(d0) < r16(a0 + x_pos);
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if (borrow)
		goto loc_192D6;
	if (W(d0) >= 0x20)
		goto loc_192D6;
	SETW(d0, SndID_Signpost);
	PlayMusic(); /* play spinning sound */
	w8(Update_HUD_timer, 0);
	w16(a0 + anim, (0 << 8) | (1 << 0));
	w16(a0 + objoff_30, 0); /* obj0D_spinframe */
	w16(Camera_Min_X_pos, r16(Camera_Max_X_pos)); /* lock screen */
	w8(a0 + routine_secondary, 2); /* => Obj0D_Main_State2 */
	if (r8(Loser_Time_Left) <= 0xC) {
		SETW(d0, r16(Level_Music));
		PlayMusic(); /* play zone music */
	}
	/* loc_192A0: */
	if (r8(a0 + objoff_36) != 0) /* obj0D_finalanim */
		goto loc_19350;
	w8(a0 + objoff_36, 3);
	if (r16(Player_mode) == 2)
		w8(a0 + objoff_36, 4);
	/* loc_192BC: */
	if (r16(Two_player_mode) == 0)
		goto loc_19350;
	w16(Loser_Time_Left, 0x3C3C);
	SETW(d0, SndID_Signpost2P); /* play different spinning sound */
	PlaySound();
	goto loc_19350;

loc_192D6:
	if (r16(Two_player_mode) == 0)
		goto loc_19350;
	if (r8(Update_HUD_timer_2P) == 0)
		goto loc_19350;
	a1 = Sidekick; /* a1=character */
	SETW(d0, r16(a1 + x_pos));
	borrow = W(d0) < r16(a0 + x_pos);
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if (borrow)
		goto loc_19350;
	if (W(d0) >= 0x20)
		goto loc_19350;
	SETW(d0, SndID_Signpost);
	PlayMusic();
	w8(Update_HUD_timer_2P, 0);
	w16(a0 + anim, (0 << 8) | (1 << 0));
	w16(a0 + objoff_30, 0); /* obj0D_spinframe */
	w16(Tails_Min_X_pos, r16(Tails_Max_X_pos));
	w8(a0 + routine_secondary, 2); /* => Obj0D_Main_State2 */
	if (r8(Loser_Time_Left) <= 0xC) {
		SETW(d0, r16(Level_Music));
		PlayMusic();
	}
	/* loc_1932E: */
	if (r8(a0 + objoff_36) != 0) /* obj0D_finalanim */
		goto loc_19350;
	w8(a0 + objoff_36, 4);
	if (r16(Two_player_mode) == 0)
		goto loc_19350;
	w16(Loser_Time_Left, 0x3C3C);
	SETW(d0, SndID_Signpost2P);
	PlaySound();

loc_19350:
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(Obj0D_Main_States + EXT16(W(d0))));
	switch (index) {
	case 0x0: return; /* Obj0D_Main_StateNull */
	case 0x2: Obj0D_Main_State2(); return;
	case 0x4: Obj0D_Main_State3(); return;
	case 0x6: Obj0D_Main_State4(); return;
	default:  not_yet_fatal("Obj0D_Main: routine_secondary outside Obj0D_Main_States");
	}
}

/* loc_19368: */
void Obj0D_Main_State2(void)
{
	w16(a0 + objoff_30, r16(a0 + objoff_30) - 1); /* obj0D_spinframe */
	if ((s16)r16(a0 + objoff_30) < 0) {
		w16(a0 + objoff_30, 60);
		w8(a0 + anim, r8(a0 + anim) + 1);
		if (r8(a0 + anim) == 3) {
			w8(a0 + routine_secondary, 4); /* => Obj0D_Main_State3 */
			w8(a0 + anim, r8(a0 + objoff_36)); /* obj0D_finalanim */
			if (r16(Two_player_mode) != 0)
				w8(a0 + routine_secondary, 6); /* => Obj0D_Main_State4 */
		}
	}

	/* loc_19398: */
	w16(a0 + objoff_32, r16(a0 + objoff_32) - 1);
	if ((s16)r16(a0 + objoff_32) >= 0)
		return;
	w16(a0 + objoff_32, 0xB);
	d0 = 0;
	SETB(d0, r8(a0 + objoff_34)); /* obj0D_sparkleframe */
	w8(a0 + objoff_34, r8(a0 + objoff_34) + 2);
	w8(a0 + objoff_34, r8(a0 + objoff_34) & 0xE);
	a2 = Obj0D_RingSparklePositions + EXT16(W(d0));
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_Ring); /* load obj25 (a ring) for the sparkly effects over the signpost */
	w8(a1 + routine, 6); /* => Obj_25_sub_6 */
	SETB(d0, r8(a2));
	a2 += 1;
	SETW(d0, EXT8(B(d0)));
	SETW(d0, W(d0) + r16(a0 + x_pos));
	w16(a1 + x_pos, W(d0));
	SETB(d0, r8(a2));
	a2 += 1;
	SETW(d0, EXT8(B(d0)));
	SETW(d0, W(d0) + r16(a0 + y_pos));
	w16(a1 + y_pos, W(d0));
	w32(a1 + mappings, Obj25_MapUnc_12382);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Ring, 1, 0));
	Adjust2PArtPointer2();
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 2);
	w8(a1 + width_pixels, 16 / 2);
	/* return_19406: */
}

/* loc_19418: */
void Obj0D_Main_State3(void)
{
	if (r16(Debug_placement_mode) != 0)
		return; /* return_194D0 */
	if (fix.signpost_control_lock) {
		/* This function's checks are a mess, creating an edgecase where it's
		 * possible for the player to avoid having their controls locked by
		 * jumping at the right side of the screen just as the score tally
		 * appears. */
		if (r8(MainCharacter + id) == 0)
			goto loc_1944C;
		if (BTST(r8(MainCharacter + status), status_player_in_air))
			return; /* return_194D0 */
		w8(Control_Locked, 1);
		w16(Ctrl_1_Logical, (button_right_mask << 8) | 0);
	} else {
		if (!BTST(r8(MainCharacter + status), status_player_in_air)) {
			w8(Control_Locked, 1);
			w16(Ctrl_1_Logical, (button_right_mask << 8) | 0);
		}
		/* loc_19434: */
		/* This check here is for S1's Big Ring, which would set Sonic's
		 * Object ID to 0 */
		if (r8(MainCharacter + id) == 0)
			goto loc_1944C;
	}
	SETW(d0, r16(MainCharacter + x_pos));
	SETW(d1, r16(Camera_Max_X_pos));
	SETW(d1, W(d1) + 0x128);
	if (W(d0) < W(d1))
		return; /* return_194D0 */

loc_1944C:
	w8(a0 + routine_secondary, 0); /* => Obj0D_Main_StateNull */
	Load_EndOfAct();
}

/* loc_19452: */
void Load_EndOfAct(void)
{
	a1 = MainCharacter; /* a1=character */
	w8(a1 + status_secondary, 0);
	w8(Update_HUD_timer, 0);
	if (AllocateObject())
		w8(a1 + id, ObjID_Results); /* load obj3A (end of level results screen) */
	d0 = PLCID_Results;
	if (r16(Player_mode) == 2)
		d0 = PLCID_ResultsTails;
	LoadPLC2();
	w8(Update_Bonus_score, 1);
	d0 = 0;
	SETB(d0, r8(Timer_minute));
	d0 = (u32)W(d0) * 60; /* mulu.w */
	d1 = 0;
	SETB(d1, r8(Timer_second));
	SETW(d0, W(d0) + W(d1));
	{
		/* divu.w #15,d0: quotient in the low word, remainder in the high */
		u32 quotient = d0 / 15, remainder = d0 % 15;
		d0 = remainder << 16 | (quotient & 0xFFFF);
	}
	d1 = (TimeBonuses_End - TimeBonuses) / 2 - 1;
	if (W(d0) >= W(d1))
		SETW(d0, W(d1));
	SETW(d0, W(d0) + W(d0));
	w16(Bonus_Countdown_1, r16(TimeBonuses + EXT16(W(d0))));
	SETW(d0, r16(Ring_count));
	d0 = (u32)W(d0) * 0xA; /* mulu.w */
	w16(Bonus_Countdown_2, W(d0));
	w16(Total_Bonus_Countdown, 0);
	w16(Bonus_Countdown_3, 0);
	if (r16(Perfect_rings_left) == 0)
		w16(Bonus_Countdown_3, 5000);
	SETW(d0, MusID_EndLevel);
	PlayMusic();
	/* return_194D0: */
}

/* loc_194FC: */
void Obj0D_Main_State4(void)
{
	w16(a0 + objoff_30, r16(a0 + objoff_30) - 1); /* obj0D_spinframe */
	if ((s16)r16(a0 + objoff_30) >= 0)
		return;
	if (r8(Time_Over_flag) != 0)
		return;
	if (r8(Time_Over_flag_2P) != 0)
		return;
	if (r8(Update_HUD_timer) != 0)
		return;
	if (r8(Update_HUD_timer_2P) != 0)
		return;
	w8(Last_star_pole_hit, 0);
	w8(Last_star_pole_hit_2P, 0);
	w8(Game_Mode, GameModeID_2PResults); /* => TwoPlayerResults */
	w16(Results_Screen_2P, VsRSID_Act);
	/* return_19532: */
}

void PLCLoad_Signpost(void)
{
	if (r16(Two_player_mode) == 0)
		return;
	d0 = 0;
	SETB(d0, r8(a0 + mapping_frame));
	if (B(d0) == r8(Signpost_prev_frame))
		return;
	w8(Signpost_prev_frame, B(d0));
	a2 = Obj0D_MapRUnc_196EE;
	SETW(d0, W(d0) + W(d0));
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d5, W(d5) - 1);
	if ((s16)W(d5) < 0)
		return;
	SETW(d4, tiles_to_bytes(ArtTile_ArtUnc_Signpost));

	/* loc_19560: */
	d1 = 0;
	SETW(d1, r16(a2));
	a2 += 2;
	loc_19564();
}

/* The body of PLCLoad_Signpost's loop, which Obj0D_Init also enters
 * directly; it runs the loop (dbf d5,loc_19560) to the end. */
void loc_19564(void)
{
	for (;;) {
		SETW(d3, W(d1));
		SETW(d3, W(d3) >> 8);
		SETW(d3, W(d3) & 0xF0);
		SETW(d3, W(d3) + 0x10);
		SETW(d1, W(d1) & 0xFFF);
		d1 <<= 5;
		d1 += ArtUnc_Signpost;
		SETW(d2, W(d4));
		SETW(d4, W(d4) + W(d3));
		SETW(d4, W(d4) + W(d3));
		QueueDMATransfer();
		if (!dbf(&d5))
			return; /* return_1958C */
		/* loc_19560: */
		d1 = 0;
		SETW(d1, r16(a2));
		a2 += 2;
	}
}

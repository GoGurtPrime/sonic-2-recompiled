/*
 * The two-player results screens (after an act, a zone, the whole game, and
 * the special stage versions), and the "1P/2P wins" object shown on them.
 * s2.asm: TwoPlayerResults (loc_7D50) .. sub_86F6, including Obj21 and the
 * Setup2PResults_* routines that fill in each screen's numbers.
 */
#include "s2.h"

static void sub_8652(bool zero, bool carry);

/* loc_7D50: */
void TwoPlayerResults(void)
{
	Pal_FadeToBlack();
	/* move #$2700,sr */
	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) & 0xBF);
	w16(VDP_control_port, W(d0));
	ClearScreen();
	a6 = VDP_control_port;
	w16(a6, 0x8004); /* H-INT disabled */
	w16(a6, 0x8200 | (VRAM_Menu_Plane_A_Name_Table / 0x400));  /* PNT A base: $C000 */
	w16(a6, 0x8400 | (VRAM_Menu_Plane_B_Name_Table / 0x2000)); /* PNT B base: $E000 */
	w16(a6, 0x8200 | (VRAM_Menu_Plane_A_Name_Table / 0x400));  /* PNT A base: $C000 */
	w16(a6, 0x8700); /* Background palette/color: 0/0 */
	w16(a6, 0x8C81); /* H res 40 cells, no interlace, S/H disabled */
	w16(a6, 0x9001); /* Scroll table size: 64x32 */

	clearRAM(Object_Display_Lists, Object_Display_Lists_End);
	clearRAM(Object_RAM, Object_RAM_End);

	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_FontStuff), VRAM, WRITE));
	a0 = ArtNem_FontStuff;
	NemDec();
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_1P2PWins), VRAM, WRITE));
	a0 = ArtNem_1P2PWins;
	NemDec();
	a1 = Chunk_Table;
	a0 = MapEng_MenuBack;
	SETW(d0, make_art_tile(ArtTile_VRAM_Start, 3, 0));
	EniDec();
	a1 = Chunk_Table;
	d0 = vdpComm(VRAM_Plane_B_Name_Table, VRAM, WRITE);
	d1 = 40 - 1;
	d2 = 28 - 1;
	PlaneMapToVRAM_H40();
	SETW(d0, r16(Results_Screen_2P));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d0));
	a2 = TwoPlayerResultsPointers;
	a0 = r32(a2 + EXT16(W(d0)));
	a2 = r32(a2 + 4 + EXT16(W(d0)));
	a1 = Chunk_Table;
	SETW(d0, make_art_tile(ArtTile_VRAM_Start, 0, 0));
	EniDec();
	/* dynamic call! to Setup2PResults_Act, Setup2PResults_Zone, Setup2PResults_Game,
	 * Setup2PResults_SpecialAct, or Setup2PResults_SpecialZone, assuming the pointers
	 * in TwoPlayerResultsPointers have not been changed */
	call_rom(a2);
	a1 = Chunk_Table;
	d0 = vdpComm(tiles_to_bytes(ArtTile_TwoPlayerResults), VRAM, WRITE);
	d1 = 40 - 1;
	d2 = 28 - 1;
	PlaneMapToVRAM_H40();
	w16(VDP_Command_Buffer, 0);
	w32(VDP_Command_Buffer_Slot, VDP_Command_Buffer);
	w8(Level_started_flag, 0);
	w16(Anim_Counters, 0);
	a2 = Anim_SonicMilesBG;
	Dynamic_Normal();
	d0 = PLCID_Std1;
	LoadPLC2();
	d0 = PalID_Menu;
	PalLoad_ForFade();
	d0 = 0;
	SETB(d0, MusID_2PResult);
	if (W(d0) != r16(Level_Music)) {
		w16(Level_Music, W(d0));
		PlayMusic();
	}
	w16(Demo_Time_left, (30 * 60) - 1); /* 30 seconds */
	w16(Two_player_mode, 0);
	w32(Camera_X_pos, 0);
	w32(Camera_Y_pos, 0);
	w32(Vscroll_Factor, 0);
	w32(Vscroll_Factor_P2, 0);
	w32(Vscroll_Factor_P2_HInt, 0);
	w8(VSResults_HUD + id, ObjID_2PResults);
	w8(Vint_routine, VintID_Menu);
	WaitForVint();
	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) | 0x40);
	w16(VDP_control_port, W(d0));
	Pal_FadeFromBlack();

	for (;;) {
		w8(Vint_routine, VintID_Menu);
		WaitForVint();
		a2 = Anim_SonicMilesBG;
		Dynamic_Normal();
		RunObjects();
		BuildSprites();
		RunPLC_RAM();
		if (r32(Plc_Buffer) != 0)
			continue;
		SETB(d0, r8(Ctrl_1_Press));
		SETB(d0, B(d0) | r8(Ctrl_2_Press));
		SETB(d0, B(d0) & button_start_mask);
		if (B(d0) != 0)
			break; /* stay on that screen until either player presses start */
	}

	SETW(d0, r16(Results_Screen_2P)); /* were we at the act results screen? (VsRSID_Act) */
	if (W(d0) != 0)
		goto TwoPlayerResultsDone_Zone; /* if not, branch */
	if (r8(Current_Act) == 0) {       /* did we just finish act 1? */
		w8(Current_Act, r8(Current_Act) + 1); /* go to the next act */
		w8(Current_Act_2P, 1);
		w8(Game_Mode, GameModeID_Level); /* => Level (Zone play mode) */
		w8(Last_star_pole_hit, 0);
		w8(Last_star_pole_hit_2P, 0);
		d0 = 1;
		w16(Two_player_mode, W(d0));
		w16(Two_player_mode_copy, W(d0));
		d0 = 0;
		w32(Score, d0);
		w32(Score_2P, d0);
		w32(Next_Extra_life_score, 5000);
		w32(Next_Extra_life_score_2P, 5000);
		return;
	}
	/* Displays results for the zone */
	w8(Current_Act_2P, 2);
	sub_84A4();
	a4 = SS_Total_Won;
	w16(a4, 0);
	sub_7F9A();
	sub_7F9A();
	SETB(d1, r8(a4));
	SETB(d1, B(d1) - r8(a4 + 1));
	if (B(d1) != 0) { /* if there's a tie, branch */
		w16(Results_Screen_2P, VsRSID_Zone);
		w8(Game_Mode, GameModeID_2PResults); /* => TwoPlayerResults */
		return;
	}
	/* There's a tie, play a special stage */
	SETB(d0, r8(Current_Zone_2P));
	SETB(d0, B(d0) + 1);
	w8(Current_Special_Stage, B(d0));
	w16(Results_Screen_2P, VsRSID_SS);
	w8(f_bigring, 1);
	w8(Game_Mode, GameModeID_SpecialStage); /* => SpecialStage */
	d0 = 1;
	w16(Two_player_mode, W(d0));
	w16(Two_player_mode_copy, W(d0));
	w8(Last_star_pole_hit, 0);
	w8(Last_star_pole_hit_2P, 0);
	return;

/* loc_7FB2: */
TwoPlayerResultsDone_Zone:
	SETW(d0, W(d0) - 1); /* were we at the zone results screen? (VsRSID_Zone) */
	if (W(d0) != 0)
		goto TwoPlayerResultsDone_Game; /* if not, branch */

/* loc_7FB6: */
TwoPlayerResultsDone_ZoneOrSpecialStages:
	a4 = Results_Data_2P;
	d0 = 0;
	d1 = 0;
	for (int i = 0; i < 3; i++) {
		SETW(d0, r16(a4)); a4 += 2;
		d1 += d0;
		SETW(d0, r16(a4)); a4 += 2;
		d1 += d0;
		a4 += 2;
	}
	SETW(d0, r16(a4)); a4 += 2;
	d1 += d0;
	SETW(d0, r16(a4)); a4 += 2;
	d1 += d0;
	d1 = d1 << 16 | d1 >> 16;
	if (W(d1) == 0) { /* have all levels been completed? */
		w16(Results_Screen_2P, VsRSID_Game);
		w8(Game_Mode, GameModeID_2PResults); /* => TwoPlayerResults */
		return;
	}
	if (r16(Game_Over_2P) != 0) { /* if there's a Game Over, clear the results */
		a1 = Results_Data_2P;

		d0 = bytesToWcnt(Results_Data_2P_End - Results_Data_2P);
		do {
			w16(a1, 0xFFFF);
			a1 += 2;
		} while (dbf(&d0));

		w8(Life_count, 3);
		w8(Life_count_2P, 3);
	}
	w8(Game_Mode, GameModeID_2PLevelSelect); /* => LevelSelectMenu2P */
	return;

/* loc_8020: */
TwoPlayerResultsDone_Game:
	SETW(d0, W(d0) - 1); /* were we at the game results screen? (VsRSID_Game) */
	if (W(d0) != 0)
		goto TwoPlayerResultsDone_SpecialStage; /* if not, branch */
	w8(Game_Mode, GameModeID_SegaScreen); /* => SegaScreen */
	return;

/* loc_802C: */
TwoPlayerResultsDone_SpecialStage:
	SETW(d0, W(d0) - 1); /* were we at the special stage results screen? (VsRSID_SS) */
	if (W(d0) != 0)
		/* loc_80BA: BranchTo_loc_7FB6: TwoPlayerResultsDone_SpecialStages:
		 * we were at the special stages results screen (VsRSID_SSZone) */
		goto TwoPlayerResultsDone_ZoneOrSpecialStages;
	if (r8(Current_Zone_2P) != 3) { /* do we come from the special stage "zone"? */
		w16(Results_Screen_2P, VsRSID_Zone); /* show zone results after tiebreaker special stage */
		w8(Game_Mode, GameModeID_2PResults); /* => TwoPlayerResults */
		return;
	}
	if (r8(Current_Act_2P) != 0) {
		if (r8(Current_Act_2P) == 2)
			goto loc_80AC;
		sub_84A4();
		a4 = SS_Total_Won;
		w16(a4, 0);
		sub_8094();
		sub_8094();
		SETB(d1, r8(a4));
		SETB(d1, B(d1) - r8(a4 + 1));
		if (B(d1) != 0)
			goto loc_80AC;
	}
	w8(Current_Act_2P, r8(Current_Act_2P) + 1);
	w8(Current_Special_Stage, r8(Current_Special_Stage) + 1);
	w16(Results_Screen_2P, VsRSID_SS);
	w8(f_bigring, 1);
	w8(Game_Mode, GameModeID_SpecialStage); /* => SpecialStage */
	w16(Two_player_mode, 1);
	w16(Level_Music, 0);
	return;

loc_80AC:
	w16(Results_Screen_2P, VsRSID_SSZone);
	w8(Game_Mode, GameModeID_2PResults); /* => TwoPlayerResults */
}

void sub_7F9A(void)
{
	bool carry;

	d1 = 0;
	SETB(d1, r8(a5));
	carry = B(d1) < r8(a5 + 1);
	SETB(d1, B(d1) - r8(a5 + 1));
	if (B(d1) != 0) {
		if (carry)
			w8(a4 + 1, r8(a4 + 1) + 1);
		else
			w8(a4, r8(a4) + 1);
	}
	a5 += 2;
}

void sub_8094(void)
{
	bool carry;

	d1 = 0;
	SETB(d1, r8(a5));
	carry = B(d1) < r8(a5 + 1);
	SETB(d1, B(d1) - r8(a5 + 1));
	if (B(d1) != 0) {
		if (carry)
			w8(a4 + 1, r8(a4 + 1) + 1);
		else
			w8(a4, r8(a4) + 1);
	}
	a5 += 2;
}

/* ----------------------------------------------------------------------------
 * Object 21 - Score/Rings/Time display (in 2P results)
 * ----------------------------------------------------------------------------
 * Sprite_80BE: */
void Obj21(void) /* (screen-space obj) */
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj21_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj21_Init(); break;
	case 2: Obj21_Main(); break;
	default: not_yet_fatal("Obj21: routine outside Obj21_Index"); break;
	}
}

/* loc_80E4: */
void Obj21_Init(void)
{
	bool carry;

	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj21_Main */
	SETW(d0, r16(Results_Screen_2P));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d0));
	w32(a0 + x_pixel, r32(Obj21_PositionTable + EXT16(W(d0)))); /* and y_pixel(a0) */
	w32(a0 + mappings, Obj21_MapUnc_8146);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_1P2PWins, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 0);
	w8(a0 + priority, 0);
	d1 = 2;
	SETB(d0, r8(SS_Total_Won));      /* d0 = SS_Total_Won_1P */
	carry = B(d0) < r8(SS_Total_Won + 1);
	SETB(d0, B(d0) - r8(SS_Total_Won + 1)); /*    - SS_Total_Won_2P */
	if (B(d0) != 0) {
		if (carry)
			d1 = 1;
		else
			d1 = 0;
	}
	w8(a0 + mapping_frame, B(d1));

	Obj21_Main();
}

/* loc_812C: */
void Obj21_Main(void)
{
	w16(a0 + art_tile, r16(a0 + art_tile) & tile_mask);
	if (r8(Vint_runcount + 3) & (1 << 3))
		w16(a0 + art_tile, r16(a0 + art_tile) | palette_line_1);

	/* JmpTo4_DisplaySprite */
	DisplaySprite();
}

/* loc_819A: */
void Setup2PResults_Act(void)
{
	bool zero, carry;

	SETW(d2, 0x1F2);
	d0 = 0;
	sub_8672();
	SETW(d2, 0x216);
	d1 = 0;
	SETB(d1, r8(Current_Act_2P));
	SETB(d1, B(d1) + 1);
	sub_86B0();
	SETW(d2, 0x33E);
	d1 = r32(Score);
	sub_86F6();
	SETW(d2, 0x352);
	d1 = r32(Score_2P);
	sub_86F6();
	SETW(d2, 0x3DA);
	d0 = 0;
	SETW(d1, r16(Timer_minute_word));
	sub_86B0();
	SETW(d2, 0x3E0);
	d1 = 0;
	SETB(d1, r8(Timer_second));
	sub_86B0();
	SETW(d2, 0x3E6);
	d1 = 0;
	SETB(d1, r8(Timer_frame));
	d1 = (u32)W(d1) * 0x1B0;
	d1 >>= 8;
	sub_86B0();
	SETW(d2, 0x3EE);
	d0 = 0;
	SETW(d1, r16(Timer_minute_word_2P));
	sub_86B0();
	SETW(d2, 0x3F4);
	d1 = 0;
	SETB(d1, r8(Timer_second_2P));
	sub_86B0();
	SETW(d2, 0x3FA);
	d1 = 0;
	SETB(d1, r8(Timer_frame_2P));
	d1 = (u32)W(d1) * 0x1B0;
	d1 >>= 8;
	sub_86B0();
	SETW(d2, 0x486);
	d0 = 0;
	SETW(d1, r16(Ring_count));
	sub_86B0();
	SETW(d2, 0x49A);
	SETW(d1, r16(Ring_count_2P));
	sub_86B0();
	SETW(d2, 0x526);
	d0 = 0;
	SETW(d1, r16(Rings_Collected));
	sub_86B0();
	SETW(d2, 0x53A);
	SETW(d1, r16(Rings_Collected_2P));
	sub_86B0();
	SETW(d2, 0x5C6);
	d0 = 0;
	SETW(d1, r16(Monitors_Broken));
	sub_86B0();
	SETW(d2, 0x5DA);
	SETW(d1, r16(Monitors_Broken_2P));
	sub_86B0();
	sub_8476();
	SETW(d2, 0x364);
	SETW(d0, 0x6000);
	d1 = r32(Score);
	carry = d1 < r32(Score_2P);
	d1 -= r32(Score_2P);
	zero = d1 == 0;
	sub_8652(zero, carry);
	SETW(d2, 0x404);
	d1 = r32(Timer_2P);
	carry = d1 < r32(Timer);
	d1 -= r32(Timer);
	zero = d1 == 0;
	sub_8652(zero, carry);
	SETW(d2, 0x4A4);
	d1 = 0;
	SETW(d1, r16(Ring_count));
	carry = W(d1) < r16(Ring_count_2P);
	SETW(d1, W(d1) - r16(Ring_count_2P));
	zero = W(d1) == 0;
	sub_8652(zero, carry);
	SETW(d2, 0x544);
	d1 = 0;
	SETW(d1, r16(Rings_Collected));
	carry = W(d1) < r16(Rings_Collected_2P);
	SETW(d1, W(d1) - r16(Rings_Collected_2P));
	zero = W(d1) == 0;
	sub_8652(zero, carry);
	SETW(d2, 0x5E4);
	d1 = 0;
	SETW(d1, r16(Monitors_Broken));
	carry = W(d1) < r16(Monitors_Broken_2P);
	SETW(d1, W(d1) - r16(Monitors_Broken_2P));
	zero = W(d1) == 0;
	sub_8652(zero, carry);
	SETW(d2, 0x706);
	d0 = 0;
	d1 = 0;
	SETB(d1, r8(a4));
	sub_86B0();
	SETW(d2, 0x70E);
	d1 = 0;
	SETB(d1, r8(a4 + 1));
	sub_86B0();
	w16(SS_Total_Won, r16(a4));
}

/* loc_82FA: */
void Setup2PResults_Zone(void)
{
	SETW(d2, 0x242);
	d0 = 0;
	sub_8672();
	sub_84A4();
	a4 = SS_Total_Won;
	w16(a4, 0);
	SETW(d6, 0x398);
	sub_854A();
	SETW(d6, 0x488);
	sub_854A();
	SETW(d6, 0x618);
	sub_854A();
}

/* loc_8328: */
void Setup2PResults_Game(void)
{
	a5 = Results_Data_2P;
	a4 = SS_Total_Won;
	w16(a4, 0);
	SETW(d6, 0x208);
	sub_84C4();
	SETW(d6, 0x258);
	sub_84C4();
	SETW(d6, 0x2A8);
	sub_84C4();
	SETW(d6, 0x348);
	sub_84C4();
	SETW(d6, 0x398);
	sub_84C4();
	SETW(d6, 0x3E8);
	sub_84C4();
	SETW(d6, 0x488);
	sub_84C4();
	SETW(d6, 0x4D8);
	sub_84C4();
	SETW(d6, 0x528);
	sub_84C4();
	SETW(d6, 0x5C8);
	sub_84C4();
	SETW(d6, 0x618);
	sub_84C4();
	SETW(d6, 0x668);
	sub_84C4();
	SETW(d2, 0x70A);
	d0 = 0;
	d1 = 0;
	SETB(d1, r8(a4));
	sub_86B0();
	SETW(d2, 0x710);
	d1 = 0;
	SETB(d1, r8(a4 + 1));
	sub_86B0();
}

/* loc_83B0: */
void Setup2PResults_SpecialAct(void)
{
	bool zero, carry;

	SETW(d2, 0x266);
	d1 = 0;
	SETB(d1, r8(Current_Act_2P));
	SETB(d1, B(d1) + 1);
	sub_86B0();
	SETW(d2, 0x4D6);
	d0 = 0;
	SETW(d1, r16(SS2p_RingBuffer));      /* P1 SS act 1 rings */
	sub_86B0();
	SETW(d2, 0x4E6);
	SETW(d1, r16(SS2p_RingBuffer + 2));  /* P2 SS act 1 rings */
	sub_86B0();
	SETW(d2, 0x576);
	d0 = 0;
	SETW(d1, r16(SS2p_RingBuffer + 4));  /* P1 SS act 2 rings */
	sub_86B0();
	SETW(d2, 0x586);
	SETW(d1, r16(SS2p_RingBuffer + 6));  /* P2 SS act 2 rings */
	sub_86B0();
	SETW(d2, 0x616);
	d0 = 0;
	SETW(d1, r16(SS2p_RingBuffer + 8));  /* P1 SS act 3 rings */
	sub_86B0();
	SETW(d2, 0x626);
	SETW(d1, r16(SS2p_RingBuffer + 0xA)); /* P2 SS act 3 rings */
	sub_86B0();
	sub_8476();
	SETW(d0, 0x6000);
	SETW(d2, 0x4F0);
	d1 = 0;
	SETW(d1, r16(SS2p_RingBuffer));      /* P1 SS act 1 rings */
	carry = W(d1) < r16(SS2p_RingBuffer + 2);
	SETW(d1, W(d1) - r16(SS2p_RingBuffer + 2)); /* P2 SS act 1 rings */
	zero = W(d1) == 0;
	sub_8652(zero, carry);
	SETW(d2, 0x590);
	d1 = 0;
	SETW(d1, r16(SS2p_RingBuffer + 4));  /* P1 SS act 2 rings */
	carry = W(d1) < r16(SS2p_RingBuffer + 6);
	SETW(d1, W(d1) - r16(SS2p_RingBuffer + 6)); /* P2 SS act 2 rings */
	zero = W(d1) == 0;
	sub_8652(zero, carry);
	SETW(d2, 0x630);
	d1 = 0;
	SETW(d1, r16(SS2p_RingBuffer + 8));  /* P1 SS act 3 rings */
	carry = W(d1) < r16(SS2p_RingBuffer + 0xA);
	SETW(d1, W(d1) - r16(SS2p_RingBuffer + 0xA)); /* P2 SS act 3 rings */
	zero = W(d1) == 0;
	sub_8652(zero, carry);
	w16(SS_Total_Won, r16(a4));
}

/* loc_8452: */
void Setup2PResults_SpecialZone(void)
{
	sub_84A4();
	a4 = SS_Total_Won;
	w16(a4, 0);
	SETW(d6, 0x4D4);
	sub_85CE();
	SETW(d6, 0x574);
	sub_85CE();
	SETW(d6, 0x614);
	sub_85CE();
}

void sub_8476(void)
{
	a4 = EHZ_Results_2P;
	SETB(d0, r8(Current_Zone_2P));
	if (B(d0) != 0) {
		a4 = MCZ_Results_2P;
		SETB(d0, B(d0) - 1);
		if (B(d0) != 0) {
			a4 = CNZ_Results_2P;
			SETB(d0, B(d0) - 1);
			if (B(d0) != 0)
				a4 = SS_Results_2P;
		}
	}
	d0 = 0;
	SETB(d0, r8(Current_Act_2P));
	SETW(d0, W(d0) + W(d0));
	a4 = a4 + EXT16(W(d0));
	w16(a4, 0);
}

void sub_84A4(void)
{
	a5 = EHZ_Results_2P;
	SETB(d0, r8(Current_Zone_2P));
	if (B(d0) == 0)
		return;
	a5 = MCZ_Results_2P;
	SETB(d0, B(d0) - 1);
	if (B(d0) == 0)
		return;
	a5 = CNZ_Results_2P;
	SETB(d0, B(d0) - 1);
	if (B(d0) == 0)
		return;
	a5 = SS_Results_2P;
}

/* The three routines below draw one line of a results table: both players'
 * numbers and who won, or "NO GAME" / "GAME OVER". They differ only in the
 * spacing of the columns, which is given here; the code is otherwise the
 * same in the original. */
static void results_line(u16 pre_text, u16 second_number, u16 winner, u16 no_game_extra, u16 after_text)
{
	bool zero, carry;

	SETW(d0, r16(a5));
	if ((s16)W(d0) < 0)
		goto no_numbers;
	SETW(d2, W(d6));
	d0 = 0;
	d1 = 0;
	SETB(d1, r8(a5));
	sub_86B0();
	SETW(d6, W(d6) + second_number);
	SETW(d2, W(d6));
	d1 = 0;
	SETB(d1, r8(a5 + 1));
	sub_86B0();
	SETW(d6, W(d6) + winner);
	SETW(d2, W(d6));
	SETW(d0, 0x6000);
	d1 = 0;
	SETB(d1, r8(a5));
	carry = B(d1) < r8(a5 + 1);
	SETB(d1, B(d1) - r8(a5 + 1));
	zero = B(d1) == 0;
	sub_8652(zero, carry);
	a5 += 2;
	return;

no_numbers:
	SETW(d6, W(d6) + pre_text);
	SETW(d0, ~W(d0));
	if (W(d0) != 0)
		goto game_over;
	a1 = Text2P_NoGame;
	SETW(d2, W(d6));
	SETW(d2, W(d2) + no_game_extra);
	loc_8698();
	SETW(d6, W(d6) + after_text);
	SETW(d2, W(d6));
	a1 = Text2P_Blank;
	loc_8698();
	a5 += 2;
	return;

game_over:
	d0 = 0;
	a1 = Text2P_GameOver;
	SETW(d2, W(d6));
	loc_8698();
	SETW(d6, W(d6) + after_text);
	SETW(d2, W(d6));
	SETW(d0, 0x6000);
	d1 = 0;
	SETB(d1, r8(a5));
	carry = B(d1) < r8(a5 + 1);
	SETB(d1, B(d1) - r8(a5 + 1));
	zero = B(d1) == 0;
	sub_8652(zero, carry);
	a5 += 2;
}

void sub_84C4(void)
{
	/* addq.w #8,d6 / addi.w #$12,d6; text: addq.w #4,d6 first, then addi.w #$16,d6 */
	results_line(4, 8, 0x12, 0, 0x16);
}

void sub_854A(void)
{
	/* addq.w #8,d6 / addi.w #$C,d6; text (loc_8582, loc_85A6): addi.w #$14,d6 */
	results_line(0, 8, 0xC, 0, 0x14);
}

void sub_85CE(void)
{
	/* addi.w #$C,d6 / addi.w #$10,d6; text (loc_862C): "NO GAME" is drawn 4
	 * further along (addq.w #4,d2), then addi.w #$14,d6 */
	results_line(0, 0xC, 0x10, 4, 0x14);
}

/* sub_8652: called with the flags of the subtraction that the caller has
 * just done (player 1's value minus player 2's). */
static void sub_8652(bool zero, bool carry)
{
	a1 = Text2P_Tied;
	if (!zero) {
		if (carry) {
			a1 = Text2P_2P;
			w8(a4 + 1, r8(a4 + 1) + 1);
		} else {
			a1 = Text2P_1P;
			w8(a4, r8(a4) + 1);
		}
	}
	loc_8698();
}

void sub_8672(void)
{
	a1 = Text2P_EmeraldHill;
	SETB(d1, r8(Current_Zone_2P));
	if (B(d1) != 0) {
		a1 = Text2P_MysticCave;
		SETB(d1, B(d1) - 1);
		if (B(d1) != 0) {
			a1 = Text2P_CasinoNight;
			SETB(d1, B(d1) - 1);
			if (B(d1) != 0)
				a1 = Text2P_SpecialStage;
		}
	}
	loc_8698();
}

void loc_8698(void)
{
	a2 = Chunk_Table;
	a2 = a2 + EXT16(W(d2));
	d1 = 0;

	SETB(d1, r8(a1)); a1 += 1;
	do {
		SETB(d0, r8(a1)); a1 += 1;
		w16(a2, W(d0)); a2 += 2;
	} while (dbf(&d1));
}

void sub_86B0(void)
{
	a2 = Chunk_Table;
	a2 = a2 + EXT16(W(d2));
	a3 = word_86F0;
	d2 = 0;

	d5 = 2;
	do {
		d3 = 0;
		SETW(d4, r16(a3)); a3 += 2;

		for (;;) {
			bool carry = W(d1) < W(d4);
			SETW(d1, W(d1) - W(d4));
			if (carry)
				break;
			SETW(d3, W(d3) + 1);
		}
		SETW(d1, W(d1) + W(d4));
		if (W(d5) != 0) {
			if (W(d3) != 0)
				d2 = 1;
			if (W(d2) == 0)
				goto skip;
		}
		SETB(d3, B(d3) + 0x10);
		SETB(d0, B(d3));
		w16(a2, W(d0));
	skip:
		a2 += 2;
	} while (dbf(&d5));
}

void sub_86F6(void)
{
	a2 = Chunk_Table;
	a2 = a2 + EXT16(W(d2));
	a3 = dword_8732;
	d2 = 0;

	d5 = 5;
	do {
		d3 = 0;
		d4 = r32(a3); a3 += 4;

		for (;;) {
			bool carry = d1 < d4;
			d1 -= d4;
			if (carry)
				break;
			SETW(d3, W(d3) + 1);
		}
		d1 += d4;
		if (W(d3) != 0)
			d2 = 1;
		if (W(d2) != 0) {
			SETB(d3, B(d3) + 0x10);
			SETB(d0, B(d3));
			w16(a2, W(d0));
		}
		a2 += 2;
	} while (dbf(&d5));
}

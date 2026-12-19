/*
 * The menu screens: the 2P level select, the options screen and the level
 * select (with its sound test, zone icons and cheat codes).
 * s2.asm: MenuScreen (loc_8BD4) .. CheckCheats.
 */
#include "s2.h"

/* FIX: options_1p_keeps_emeralds - Starting a 1P game from the options screen keeps the emeralds and special stage number, so soft resets can farm emeralds */
/* FIX: options_2p_keeps_emeralds - Starting a 2P game from the options screen keeps the emeralds, allowing Super Sonic in 2P mode */
/* FIX: options_a_button_step - Button A adds $10 to every option on the options screen, not just the sound test, and wraps wrongly */
/* FIX: levsel_icon_palette_delay - The level select icon shows the old colours for a frame when it changes */
/* FIX: continues_cheat_wrong_sound - The continues cheat plays the Oil Ocean music instead of the continue jingle */

/* static in aniart.c when this was written; it has to be callable from here */
void Dynamic_Normal(void);

void MenuScreen_Options(void);
void MenuScreen_LevelSelect(void);
void LevelSelect2P_Controls(void);
void Update2PLevSelSelection(void);
bool Chk2PZoneCompletion(void);
void ClearOld2PLevSelSelection(void);
void MenuScreenTextToRAM(void);
void OptionScreen_Controls(void);
void OptionScreen_DrawSelected(void);
void OptionScreen_DrawUnselected(void);
void OptionScreen_SelectTextPtr(void);
void OptionScreen_HexDumpSoundTest(void);
void LevelSelect_PressStart(void);
void LevSelControls(void);
void LevSelControls_CheckLR(void);
void LevSelControls_SwitchSide(void);
void LevelSelect_MarkFields(void);
void LevelSelect_DrawSoundNumber(void);
void LevelSelect_DrawIcon(void);
void CheckCheats(void);

/* loc_8BD4: */
void MenuScreen(void)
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

	/* load background + graphics of font/LevSelPics */
	w16(VDP_Command_Buffer, 0);
	w32(VDP_Command_Buffer_Slot, VDP_Command_Buffer);
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_FontStuff), VRAM, WRITE));
	a0 = ArtNem_FontStuff;
	NemDec();
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_MenuBox), VRAM, WRITE));
	a0 = ArtNem_MenuBox;
	NemDec();
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_LevelSelectPics), VRAM, WRITE));
	a0 = ArtNem_LevelSelectPics;
	NemDec();
	a1 = Chunk_Table;
	a0 = MapEng_MenuBack;
	SETW(d0, make_art_tile(ArtTile_VRAM_Start, 3, 0));
	EniDec();
	a1 = Chunk_Table;
	d0 = vdpComm(VRAM_Plane_B_Name_Table, VRAM, WRITE);
	d1 = 40 - 1;
	d2 = 28 - 1;
	PlaneMapToVRAM_H40(); /* fullscreen background */

	if (r8(Game_Mode) == GameModeID_OptionsMenu) { /* options menu? */
		MenuScreen_Options(); /* if yes, branch */
		return;
	}

	if (r8(Game_Mode) == GameModeID_LevelSelect) { /* level select menu? */
		MenuScreen_LevelSelect(); /* if yes, branch */
		return;
	}

	/* MenuScreen_LevSel2P: */
	a1 = Chunk_Table;
	a0 = MapEng_LevSel2P;
	SETW(d0, make_art_tile(ArtTile_ArtNem_MenuBox, 0, 0));
	EniDec();
	a1 = Chunk_Table + 0x198;
	a0 = MapEng_LevSel2P;
	SETW(d0, make_art_tile(ArtTile_ArtNem_MenuBox, 1, 0));
	EniDec();
	a1 = Chunk_Table + 0x330;
	a0 = MapEng_LevSelIcon;
	SETW(d0, make_art_tile(ArtTile_ArtNem_LevelSelectPics, 0, 0));
	EniDec();
	a2 = Chunk_Table + 0x498;

	d1 = bytesToWcnt(tiles_to_bytes(1));
	do {
		w16(a2, make_art_tile(ArtTile_ArtNem_MenuBox + 11, 1, 0));
		a2 += 2;
	} while (dbf(&d1));

	Update2PLevSelSelection();
	w8(Current_Zone_2P, r8(Current_Zone_2P) + 1);
	w8(Current_Zone_2P, r8(Current_Zone_2P) & 3);
	ClearOld2PLevSelSelection();
	w8(Current_Zone_2P, r8(Current_Zone_2P) + 1);
	w8(Current_Zone_2P, r8(Current_Zone_2P) & 3);
	ClearOld2PLevSelSelection();
	w8(Current_Zone_2P, r8(Current_Zone_2P) + 1);
	w8(Current_Zone_2P, r8(Current_Zone_2P) & 3);
	ClearOld2PLevSelSelection();
	w8(Current_Zone_2P, r8(Current_Zone_2P) + 1);
	w8(Current_Zone_2P, r8(Current_Zone_2P) & 3);
	w16(Player_mode, 0);
	w8(Current_Act_2P, 0);
	w16(Results_Screen_2P, 0); /* VsRSID_Act */
	w8(Level_started_flag, 0);
	w16(Anim_Counters, 0);
	w16(Game_Over_2P, 0);
	a2 = Anim_SonicMilesBG;
	Dynamic_Normal();
	d0 = PalID_Menu;
	PalLoad_ForFade();
	a1 = Normal_palette_line3;
	a2 = Target_palette_line3;

	d1 = bytesToLcnt(tiles_to_bytes(1));
	do {
		w32(a2, r32(a1));
		a2 += 4;
		w32(a1, 0);
		a1 += 4;
	} while (dbf(&d1));

	SETB(d0, MusID_Options);
	PlayMusic();
	w16(Demo_Time_left, (30 * 60) - 1); /* 30 seconds */
	w16(Two_player_mode, 0);
	w32(Camera_X_pos, 0);
	w32(Camera_Y_pos, 0);
	w8(Vint_routine, VintID_Menu);
	WaitForVint();
	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) | 0x40);
	w16(VDP_control_port, W(d0));
	Pal_FadeFromBlack();

	/* loc_8DA8: LevelSelect2P_Main: */
	for (;;) {
		w8(Vint_routine, VintID_Menu);
		WaitForVint();
		/* move #$2700,sr */
		ClearOld2PLevSelSelection();
		LevelSelect2P_Controls();
		Update2PLevSelSelection();
		/* move #$2300,sr */
		a2 = Anim_SonicMilesBG;
		Dynamic_Normal();
		SETB(d0, r8(Ctrl_1_Press));
		SETB(d0, B(d0) | r8(Ctrl_2_Press));
		SETB(d0, B(d0) & button_start_mask);
		if (B(d0) == 0)
			continue;

		/* loc_8DE2: LevelSelect2P_PressStart: */
		if (Chk2PZoneCompletion())
			break;
		SETW(d0, SndID_Error);
		PlaySound();
	}

	/* loc_8DF4: */
	d0 = 0;
	SETB(d0, r8(Current_Zone_2P));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, r16(LevelSelect2P_LevelOrder + W(d0)));
	if (!(W(d0) & 0x8000)) {
		w16(Current_ZoneAndAct, W(d0));
		w16(Two_player_mode, 1);
		w8(Game_Mode, GameModeID_Level); /* => Level (Zone play mode) */
		w8(Last_star_pole_hit, 0);
		w8(Last_star_pole_hit_2P, 0);
		d0 = 0;
		w32(Score, d0);
		w32(Score_2P, d0);
		w32(Next_Extra_life_score, 5000);
		w32(Next_Extra_life_score_2P, 5000);
		return;
	}

	/* loc_8E3A: */
	w8(Current_Special_Stage, 4);
	w8(Game_Mode, GameModeID_SpecialStage); /* => SpecialStage */
	d0 = 1;
	w16(Two_player_mode, W(d0));
	w16(Two_player_mode_copy, W(d0));
}

/* sub_8E5A: */
void LevelSelect2P_Controls(void)
{
	SETB(d0, r8(Ctrl_1_Press));
	SETB(d0, B(d0) | r8(Ctrl_2_Press));
	SETB(d1, B(d0));
	SETB(d0, B(d0) & (button_up_mask | button_down_mask));
	if (B(d0) != 0)
		w8(Current_Zone_2P, r8(Current_Zone_2P) ^ 2);

	SETB(d1, B(d1) & (button_left_mask | button_right_mask));
	if (B(d1) != 0)
		w8(Current_Zone_2P, r8(Current_Zone_2P) ^ 1);
}

/* ---------------------------------------------------------------------------
 * Subroutine to update the 2P level select selection graphically
 * --------------------------------------------------------------------------- */
/* sub_8E7E: */
void Update2PLevSelSelection(void)
{
	d0 = 0;
	SETB(d0, r8(Current_Zone_2P));
	SETW(d0, W(d0) << 4); /* 16 bytes per entry */
	a3 = LevSel2PIconData;
	a3 = a3 + EXT16(W(d0));
	SETW(d0, palette_line_3); /* highlight text */
	a2 = Chunk_Table + 0x48;
	a1 = r32(a3);
	a3 += 4;
	MenuScreenTextToRAM();
	a2 = Chunk_Table + 0x94;
	a1 = r32(a3);
	a3 += 4;
	MenuScreenTextToRAM();
	a2 = Chunk_Table + 0xD8;
	a1 = r32(a3 + 4);
	if (!Chk2PZoneCompletion())    /* has the zone been completed? */
		a1 = Chunk_Table + 0x468; /* display large X instead of icon */
	d1 = 2;
	do {
		w32(a2, r32(a1));
		a1 += 4;
		a2 += 4;
		w32(a2, r32(a1));
		a1 += 4;
		a2 += 4;
		a2 += 0x1A;
	} while (dbf(&d1));

	a1 = Chunk_Table;
	d0 = r32(a3);
	a3 += 4;
	d1 = 17 - 1;
	d2 = 12 - 1;
	PlaneMapToVRAM_H40();
	a1 = Pal_LevelIcons;
	d0 = 0;
	SETB(d0, r8(a3));
	SETW(d0, W(d0) << 5);
	a1 = a1 + EXT16(W(d0));
	a2 = Normal_palette_line3;

	d1 = bytesToLcnt(palette_line_size);
	do {
		w32(a2, r32(a1));
		a1 += 4;
		a2 += 4;
	} while (dbf(&d1));
}

/* ---------------------------------------------------------------------------
 * Subroutine to check if a 2P zone has been completed
 * Returns true when the result is negative (the caller's bmi is taken),
 * which means the zone has not been completed.
 * --------------------------------------------------------------------------- */
/* sub_8EFE: */
bool Chk2PZoneCompletion(void)
{
	d0 = 0;
	SETB(d0, r8(Current_Zone_2P));
	/* multiply d0 by 6 */
	SETW(d1, W(d0));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d1));
	SETW(d0, W(d0) + W(d0));
	a5 = Results_Data_2P;
	a5 = a5 + EXT16(W(d0));
	SETW(d0, r16(a5));
	SETW(d0, W(d0) + r16(a5 + 2));
	return (W(d0) & 0x8000) != 0;
}

/* ---------------------------------------------------------------------------
 * Subroutine to clear the old 2P level select selection
 * --------------------------------------------------------------------------- */
/* sub_8F1C: */
void ClearOld2PLevSelSelection(void)
{
	d0 = 0;
	SETB(d0, r8(Current_Zone_2P));
	SETW(d0, W(d0) << 4);
	a3 = LevSel2PIconData;
	a3 = a3 + EXT16(W(d0));
	d0 = palette_line_0;
	a2 = Chunk_Table + 0x1E0;
	a1 = r32(a3);
	a3 += 4;
	MenuScreenTextToRAM();
	a2 = Chunk_Table + 0x22C;
	a1 = r32(a3);
	a3 += 4;
	MenuScreenTextToRAM();
	a2 = Chunk_Table + 0x270;
	a1 = Chunk_Table + 0x498;
	if (!Chk2PZoneCompletion())
		a1 = Chunk_Table + 0x468;
	d1 = 2;
	do {
		w32(a2, r32(a1));
		a1 += 4;
		a2 += 4;
		w32(a2, r32(a1));
		a1 += 4;
		a2 += 4;
		a2 += 0x1A;
	} while (dbf(&d1));

	a1 = Chunk_Table + 0x198;
	d0 = r32(a3);
	a3 += 4;
	d1 = 17 - 1;
	d2 = 12 - 1;
	PlaneMapToVRAM_H40();
}

/* ---------------------------------------------------------------------------
 * Common menu screen subroutine for transferring text to RAM
 *
 * ARGUMENTS:
 * d0 = starting art tile
 * a1 = data source
 * a2 = destination
 * --------------------------------------------------------------------------- */
/* sub_8FBE: */
void MenuScreenTextToRAM(void)
{
	d1 = 0;
	SETB(d1, r8(a1));
	a1 += 1;
	do {
		SETB(d0, r8(a1));
		a1 += 1;
		w16(a2, W(d0));
		a2 += 2;
	} while (dbf(&d1));
}

/* loc_8FCC: */
void MenuScreen_Options(void)
{
	a1 = Chunk_Table;
	a0 = MapEng_Options;
	SETW(d0, make_art_tile(ArtTile_ArtNem_MenuBox, 0, 0));
	EniDec();
	a1 = Chunk_Table + 0x160;
	a0 = MapEng_Options;
	SETW(d0, make_art_tile(ArtTile_ArtNem_MenuBox, 1, 0));
	EniDec();
	w8(Options_menu_box, 0);
	OptionScreen_DrawSelected();
	w8(Options_menu_box, r8(Options_menu_box) + 1);
	OptionScreen_DrawUnselected();
	w8(Options_menu_box, r8(Options_menu_box) + 1);
	OptionScreen_DrawUnselected();
	w8(Options_menu_box, 0);
	w8(Level_started_flag, 0);
	w16(Anim_Counters, 0);
	a2 = Anim_SonicMilesBG;
	Dynamic_Normal();
	d0 = PalID_Menu;
	PalLoad_ForFade();
	SETB(d0, MusID_Options);
	PlayMusic();
	w16(Two_player_mode, 0);
	w32(Camera_X_pos, 0);
	w32(Camera_Y_pos, 0);
	w16(Correct_cheat_entries, 0);
	w16(Correct_cheat_entries_2, 0);
	w8(Vint_routine, VintID_Menu);
	WaitForVint();
	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) | 0x40);
	w16(VDP_control_port, W(d0));
	Pal_FadeFromBlack();

	/* loc_9060: OptionScreen_Main: */
	for (;;) {
		w8(Vint_routine, VintID_Menu);
		WaitForVint();
		/* move #$2700,sr */
		OptionScreen_DrawUnselected();
		OptionScreen_Controls();
		OptionScreen_DrawSelected();
		/* move #$2300,sr */
		a2 = Anim_SonicMilesBG;
		Dynamic_Normal();
		SETB(d0, r8(Ctrl_1_Press));
		SETB(d0, B(d0) | r8(Ctrl_2_Press));
		SETB(d0, B(d0) & button_start_mask);
		if (B(d0) != 0)
			break;
	}

	/* loc_909A: OptionScreen_Select: */
	SETB(d0, r8(Options_menu_box));
	if (B(d0) == 0) {
		/* Start a single player game */
		d0 = 0;
		w16(Two_player_mode, W(d0));
		w16(Two_player_mode_copy, W(d0));
		w16(Current_ZoneAndAct, W(d0)); /* emerald_hill_zone_act_1 */
		if (fix.options_1p_keeps_emeralds) {
			/* The game forgets to reset these variables here, making it possible
			 * for the player to repeatedly soft-reset and play Emerald Hill Zone
			 * over and over again, collecting all of the emeralds within the
			 * first act. This code is borrowed from similar logic in the title
			 * screen, which doesn't make this mistake. */
			w16(Current_Special_StageAndAct, W(d0));
			w16(Got_Emerald, W(d0));
			w32(Got_Emeralds_array, d0);
			w32(Got_Emeralds_array + 4, d0);
		}
		w8(Game_Mode, GameModeID_Level); /* => Level (Zone play mode) */
		return;
	}

	/* loc_90B6: OptionScreen_Select_Not1P: */
	SETB(d0, B(d0) - 1);
	if (B(d0) == 0) {
		/* Start a 2P VS game */
		d0 = 1;
		w16(Two_player_mode, W(d0));
		w16(Two_player_mode_copy, W(d0));
		if (fix.options_2p_keeps_emeralds) {
			/* The game forgets to reset these variables here, making it possible
			 * for the player to play two player mode with all emeralds collected,
			 * allowing them to use Super Sonic. This code is borrowed from
			 * similar logic in the title screen, which doesn't make this mistake. */
			d0 = 0;
			w16(Got_Emerald, W(d0));
			w32(Got_Emeralds_array, d0);
			w32(Got_Emeralds_array + 4, d0);
		}
		w8(Game_Mode, GameModeID_2PLevelSelect); /* => LevelSelectMenu2P */
		w8(Current_Zone_2P, 0);
		w16(Player_mode, 0);
		return;
	}

	/* loc_90D8: OptionScreen_Select_Other: */
	/* When pressing START on the sound test option, return to the SEGA screen */
	w8(Game_Mode, GameModeID_SegaScreen); /* => SegaScreen */
}

/* sub_90E0: */
void OptionScreen_Controls(void)
{
	d2 = 0;
	SETB(d2, r8(Options_menu_box));
	SETB(d0, r8(Ctrl_1_Press));
	SETB(d0, B(d0) | r8(Ctrl_2_Press));
	if (d0 & (1u << button_up)) {
		bool carry = B(d2) < 1;
		SETB(d2, B(d2) - 1);
		if (carry)
			SETB(d2, 2);
	}

	if (d0 & (1u << button_down)) {
		SETB(d2, B(d2) + 1);
		if (B(d2) >= 3)
			d2 = 0;
	}

	w8(Options_menu_box, B(d2));
	SETW(d2, W(d2) << 2);
	SETB(d3, r8(OptionScreen_Choices + EXT16(W(d2)))); /* number of choices for the option */
	a1 = r32(OptionScreen_Choices + EXT16(W(d2)));     /* location where the choice is stored (in RAM) */
	SETW(d2, r16(a1));
	if (d0 & (1u << button_left)) {
		bool carry = B(d2) < 1;
		SETB(d2, B(d2) - 1);
		if (carry)
			SETB(d2, B(d3));
	}

	if (d0 & (1u << button_right)) {
		SETB(d2, B(d2) + 1);
		if (B(d2) > B(d3))
			d2 = 0;
	}

	if (fix.options_a_button_step) {
		/* Based on code from the Level Select. */
		if (r8(Options_menu_box) == 2 && (d0 & (1u << button_A))) {
			SETB(d2, B(d2) + 0x10);
			SETB(d2, B(d2) & 0x7F);
		}
	} else {
		/* This code appears to have been carelessly created from a copy of the
		 * above block of code. It makes no sense to advance by $10 on options
		 * that have only 2 or 3 values. Likewise, the logic for setting the
		 * value to 0 when exceeding the maximum bound only makes sense for
		 * incrementing by 1, not $10. */
		if (d0 & (1u << button_A)) {
			SETB(d2, B(d2) + 0x10);
			if (B(d2) > B(d3))
				d2 = 0;
		}
	}

	w16(a1, W(d2));
	if (r8(Options_menu_box) != 2)
		return;
	SETW(d0, W(d0) & (button_B_mask | button_C_mask));
	if (W(d0) == 0)
		return;
	SETW(d0, r16(Sound_test_sound));
	SETW(d0, W(d0) + 0x80);
	PlayMusic();
	a0 = level_select_cheat;
	a2 = continues_cheat;
	a1 = Level_select_flag; /* Also Slow_motion_flag */
	d2 = 0; /* flag to tell the routine to enable the continues cheat */
	CheckCheats();
}

/* sub_9186 */
void OptionScreen_DrawSelected(void)
{
	OptionScreen_SelectTextPtr();
	d1 = 0;
	SETB(d1, r8(Options_menu_box));
	SETW(d1, W(d1) << 3);
	a3 = OptScrBoxData;
	a3 = a3 + EXT16(W(d1));
	SETW(d0, palette_line_3);
	a2 = Chunk_Table + 0x30;
	a1 = r32(a3);
	a3 += 4;
	MenuScreenTextToRAM();
	a2 = Chunk_Table + 0xB6;
	d1 = 0;
	if (r8(Options_menu_box) != 2) {
		SETB(d1, r8(Options_menu_box));
		SETW(d1, W(d1) << 2);
		a1 = OptionScreen_Choices;
		a1 = r32(a1 + EXT16(W(d1)));
		SETW(d1, r16(a1));
		SETW(d1, W(d1) << 2);
	}
	a1 = r32(a4 + EXT16(W(d1)));
	MenuScreenTextToRAM();
	if (r8(Options_menu_box) == 2) {
		a2 = Chunk_Table + 0xC2;
		OptionScreen_HexDumpSoundTest();
	}
	a1 = Chunk_Table;
	d0 = r32(a3);
	a3 += 4;
	d1 = 22 - 1;
	d2 = 8 - 1;
	PlaneMapToVRAM_H40();
}

/* loc_91F8 */
void OptionScreen_DrawUnselected(void)
{
	OptionScreen_SelectTextPtr();
	d1 = 0;
	SETB(d1, r8(Options_menu_box));
	SETW(d1, W(d1) << 3);
	a3 = OptScrBoxData;
	a3 = a3 + EXT16(W(d1));
	d0 = palette_line_0;
	a2 = Chunk_Table + 0x190;
	a1 = r32(a3);
	a3 += 4;
	MenuScreenTextToRAM();
	a2 = Chunk_Table + 0x216;
	d1 = 0;
	if (r8(Options_menu_box) != 2) {
		SETB(d1, r8(Options_menu_box));
		SETW(d1, W(d1) << 2);
		a1 = OptionScreen_Choices;
		a1 = r32(a1 + EXT16(W(d1)));
		SETW(d1, r16(a1));
		SETW(d1, W(d1) << 2);
	}

	a1 = r32(a4 + EXT16(W(d1)));
	MenuScreenTextToRAM();
	if (r8(Options_menu_box) == 2) {
		a2 = Chunk_Table + 0x222;
		OptionScreen_HexDumpSoundTest();
	}

	a1 = Chunk_Table + 0x160;
	d0 = r32(a3);
	a3 += 4;
	d1 = 22 - 1;
	d2 = 8 - 1;
	PlaneMapToVRAM_H40();
}

/* loc_9268 */
void OptionScreen_SelectTextPtr(void)
{
	a4 = off_92D2;
	if (r8(Graphics_Flags) & 0x80)
		a4 = off_92DE;

	if (r8(Options_menu_box) != 0)
		a4 = off_92EA;

	if (r8(Options_menu_box) == 2)
		a4 = off_92F2;
}

/* The digit half of OptionScreen_HexDumpSoundTest (its anonymous `+` label,
 * which the routine both calls and falls into). */
static void OptionScreen_HexDumpDigit(void)
{
	SETW(d1, W(d1) & 0xF);
	if (B(d1) >= 0xA)
		SETB(d1, B(d1) + 4);

	SETB(d1, B(d1) + 0x10);
	SETB(d0, B(d1));
	w16(a2, W(d0));
	a2 += 2;
}

/* loc_9296 */
void OptionScreen_HexDumpSoundTest(void)
{
	SETW(d1, r16(Sound_test_sound));
	SETB(d2, B(d1));
	SETB(d1, B(d1) >> 4);
	OptionScreen_HexDumpDigit();
	SETB(d1, B(d2));
	OptionScreen_HexDumpDigit();
}

/* loc_92F6: */
void MenuScreen_LevelSelect(void)
{
	/* Load foreground (sans zone icon) */
	a1 = Chunk_Table;
	a0 = MapEng_LevSel; /* 2 bytes per 8x8 tile, compressed */
	SETW(d0, make_art_tile(ArtTile_VRAM_Start, 0, 0));
	EniDec();

	a1 = Chunk_Table;
	d0 = vdpComm(VRAM_Plane_A_Name_Table, VRAM, WRITE);
	d1 = 40 - 1;
	d2 = 28 - 1; /* 40x28 = whole screen */
	PlaneMapToVRAM_H40(); /* display patterns */

	/* Draw sound test number */
	d3 = palette_line_0;
	LevelSelect_DrawSoundNumber();

	/* Load zone icon */
	a1 = Chunk_Table + planeLoc(40, 0, 28);
	a0 = MapEng_LevSelIcon;
	SETW(d0, make_art_tile(ArtTile_ArtNem_LevelSelectPics, 0, 0));
	EniDec();

	LevelSelect_DrawIcon();

	w16(Player_mode, 0);
	w16(Results_Screen_2P, 0); /* VsRSID_Act */
	w8(Level_started_flag, 0);
	w16(Anim_Counters, 0);

	/* Animate background (loaded back in MenuScreen) */
	a2 = Anim_SonicMilesBG;
	Dynamic_Normal(); /* background */

	d0 = PalID_Menu;
	PalLoad_ForFade();

	a1 = Normal_palette_line3;
	a2 = Target_palette_line3;

	d1 = bytesToLcnt(palette_line_size);
	do {
		w32(a2, r32(a1));
		a2 += 4;
		w32(a1, 0);
		a1 += 4;
	} while (dbf(&d1));

	SETB(d0, MusID_Options);
	PlayMusic();

	w16(Demo_Time_left, (30 * 60) - 1); /* 30 seconds */
	w16(Two_player_mode, 0);
	w32(Camera_X_pos, 0);
	w32(Camera_Y_pos, 0);
	w16(Correct_cheat_entries, 0);
	w16(Correct_cheat_entries_2, 0);

	w8(Vint_routine, VintID_Menu);
	WaitForVint();

	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) | 0x40);
	w16(VDP_control_port, W(d0));

	Pal_FadeFromBlack();

	/* loc_93AC: LevelSelect_Main: routine running during level select */
	for (;;) {
		w8(Vint_routine, VintID_Menu);
		WaitForVint();

		/* move #$2700,sr */

		d3 = palette_line_0;
		LevelSelect_MarkFields(); /* unmark fields */
		LevSelControls();         /* possible change selected fields */
		SETW(d3, palette_line_3);
		LevelSelect_MarkFields(); /* mark fields */

		LevelSelect_DrawIcon();

		/* move #$2300,sr */

		a2 = Anim_SonicMilesBG;
		Dynamic_Normal();

		SETB(d0, r8(Ctrl_1_Press));
		SETB(d0, B(d0) | r8(Ctrl_2_Press));
		SETB(d0, B(d0) & button_start_mask); /* start pressed? */
		if (B(d0) != 0)
			break; /* yes */
	}
	LevelSelect_PressStart();
}

/* loc_93F0: */
void LevelSelect_PressStart(void)
{
	SETW(d0, r16(Level_select_zone));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, r16(LevelSelect_Order + EXT16(W(d0))));
	if (W(d0) & 0x8000) {
		/* loc_944C: LevelSelect_Return: sound test */
		w8(Game_Mode, GameModeID_SegaScreen); /* => SegaScreen */
		return;
	}
	if (W(d0) == 0x4000) {
		/* LevelSelect_SpecialStage: */
		w8(Game_Mode, GameModeID_SpecialStage); /* => SpecialStage */
		w16(Current_ZoneAndAct, 0); /* emerald_hill_zone_act_1 */
		w8(Life_count, 3);
		w8(Life_count_2P, 3);
		d0 = 0;
		w16(Ring_count, W(d0));
		w32(Timer, d0);
		w32(Score, d0);
		w16(Ring_count_2P, W(d0));
		w32(Timer_2P, d0);
		w32(Score_2P, d0);
		w32(Next_Extra_life_score, 5000);
		w32(Next_Extra_life_score_2P, 5000);
		w16(Player_mode, r16(Player_option));
		return;
	}

	/* loc_9480: LevelSelect_StartZone: */
	SETW(d0, W(d0) & 0x3FFF);
	w16(Current_ZoneAndAct, W(d0));
	w8(Game_Mode, GameModeID_Level); /* => Level (Zone play mode) */
	w8(Life_count, 3);
	w8(Life_count_2P, 3);
	d0 = 0;
	w16(Ring_count, W(d0));
	w32(Timer, d0);
	w32(Score, d0);
	w16(Ring_count_2P, W(d0));
	w32(Timer_2P, d0);
	w32(Score_2P, d0);
	w8(Continue_count, B(d0));
	w32(Next_Extra_life_score, 5000);
	w32(Next_Extra_life_score_2P, 5000);
	SETB(d0, MusID_FadeOut);
	PlaySound();
	d0 = 0;
	w16(Two_player_mode_copy, W(d0));
	w16(Two_player_mode, W(d0));
}

/* ---------------------------------------------------------------------------
 * Change what you're selecting in the level select
 * --------------------------------------------------------------------------- */
/* loc_94DC: */
void LevSelControls(void)
{
	SETB(d1, r8(Ctrl_1_Press));
	SETB(d1, B(d1) & (button_up_mask | button_down_mask));
	if (B(d1) == 0) { /* up/down pressed */
		w16(LevSel_HoldTimer, r16(LevSel_HoldTimer) - 1);
		if (!(r16(LevSel_HoldTimer) & 0x8000)) {
			LevSelControls_CheckLR();
			return;
		}
	}

	w16(LevSel_HoldTimer, 0xB);
	SETB(d1, r8(Ctrl_1_Held));
	SETB(d1, B(d1) & (button_up_mask | button_down_mask));
	if (B(d1) == 0) { /* up/down not pressed, check for left & right */
		LevSelControls_CheckLR();
		return;
	}
	SETW(d0, r16(Level_select_zone));
	if (d1 & (1u << button_up)) {
		bool carry = W(d0) < 1;
		SETW(d0, W(d0) - 1); /* decrease by 1 */
		if (carry)           /* >= 0? */
			d0 = 0x15;       /* set to $15 */
	}

	if (d1 & (1u << button_down)) {
		SETW(d0, W(d0) + 1); /* yes, add 1 */
		if (W(d0) >= 0x16)   /* smaller than $16? */
			d0 = 0;          /* if not, set to 0 */
	}

	w16(Level_select_zone, W(d0));
}

/* loc_9522: */
void LevSelControls_CheckLR(void)
{
	if (r16(Level_select_zone) != 0x15) { /* are we in the sound test? */
		LevSelControls_SwitchSide();      /* no */
		return;
	}
	SETW(d0, r16(Sound_test_sound));
	SETB(d1, r8(Ctrl_1_Press));
	if (d1 & (1u << button_left)) {
		bool carry = B(d0) < 1;
		SETB(d0, B(d0) - 1);
		if (carry)
			d0 = 0x7F;
	}

	if (d1 & (1u << button_right)) {
		SETB(d0, B(d0) + 1);
		if (W(d0) >= 0x80)
			d0 = 0;
	}

	if (d1 & (1u << button_A)) {
		SETB(d0, B(d0) + 0x10);
		SETB(d0, B(d0) & 0x7F);
	}

	w16(Sound_test_sound, W(d0));
	SETW(d1, W(d1) & (button_B_mask | button_C_mask));
	if (W(d1) == 0)
		return;
	SETW(d0, r16(Sound_test_sound));
	SETW(d0, W(d0) + 0x80);
	PlayMusic();
	a0 = debug_cheat;
	a2 = super_sonic_cheat;
	a1 = Debug_options_flag; /* Also S1_hidden_credits_flag */
	d2 = 1; /* flag to tell the routine to enable the Super Sonic cheat */
	CheckCheats();
}

/* loc_958A: */
void LevSelControls_SwitchSide(void) /* not in soundtest, not up/down pressed */
{
	SETB(d1, r8(Ctrl_1_Press));
	SETB(d1, B(d1) & (button_left_mask | button_right_mask));
	if (B(d1) != 0) {                      /* no direction key pressed */
		SETW(d0, r16(Level_select_zone));  /* left or right pressed */
		SETB(d0, r8(LevelSelect_SwitchTable + EXT16(W(d0)))); /* set selected zone according to table */
		w16(Level_select_zone, W(d0));
	}
}

/* The VDP command for one cell of LevelSelect_MarkFields: row (a3), column
 * 1(a3) of plane A. Not a routine of its own in the original (the code is
 * written out twice). */
static void LevelSelect_MarkFields_SetAddress(void)
{
	d1 = 0;
	SETB(d1, r8(a3));
	SETW(d1, W(d1) << 7);
	SETB(d1, B(d1) + r8(a3 + 1));
	SETW(d1, W(d1) + VRAM_Plane_A_Name_Table);
	d1 <<= 2;
	SETW(d1, W(d1) >> 2);
	SETW(d1, W(d1) | (vdpComm(0x0000, VRAM, WRITE) >> 16));
	d1 = d1 << 16 | d1 >> 16;
	w32(a6 + 4, d1);
}

/* loc_95B8: */
void LevelSelect_MarkFields(void)
{
	a4 = Chunk_Table;
	a5 = LevSel_MarkTable;
	a6 = VDP_data_port;
	d0 = 0;
	SETW(d0, r16(Level_select_zone));
	SETW(d0, W(d0) << 2);
	a3 = a5 + EXT16(W(d0));
	d0 = 0;
	SETB(d0, r8(a3));
	d0 = (u32)W(d0) * 0x50;
	d1 = 0;
	SETB(d1, r8(a3 + 1));
	SETW(d0, W(d0) + W(d1));
	a1 = a4 + EXT16(W(d0));
	LevelSelect_MarkFields_SetAddress();

	d2 = 0xD;
	do {
		SETW(d0, r16(a1));
		a1 += 2;
		SETW(d0, W(d0) + W(d3));
		w16(a6, W(d0));
	} while (dbf(&d2));

	a3 += 2;
	d0 = 0;
	SETB(d0, r8(a3));
	if (B(d0) != 0) {
		d0 = (u32)W(d0) * 0x50;
		d1 = 0;
		SETB(d1, r8(a3 + 1));
		SETW(d0, W(d0) + W(d1));
		a1 = a4 + EXT16(W(d0));
		LevelSelect_MarkFields_SetAddress();
		SETW(d0, r16(a1));
		a1 += 2;
		SETW(d0, W(d0) + W(d3));
		w16(a6, W(d0));
	}

	if (r16(Level_select_zone) != 0x15)
		return;
	LevelSelect_DrawSoundNumber();
}

/* The digit half of LevelSelect_DrawSoundNumber (its anonymous `+` label,
 * which the routine both calls and falls into). */
static void LevelSelect_DrawSoundDigit(void)
{
	SETW(d0, W(d0) & 0xF);
	if (B(d0) >= 0xA)
		SETB(d0, B(d0) + 4);

	SETB(d0, B(d0) + 0x10);
	SETW(d0, W(d0) + W(d3));
	w16(a6, W(d0));
}

/* loc_965A: */
void LevelSelect_DrawSoundNumber(void)
{
	w32(VDP_control_port, vdpComm(VRAM_Plane_A_Name_Table + planeLoc(64, 34, 18), VRAM, WRITE));
	SETW(d0, r16(Sound_test_sound));
	SETB(d2, B(d0));
	SETB(d0, B(d0) >> 4);
	LevelSelect_DrawSoundDigit();
	SETB(d0, B(d2));
	LevelSelect_DrawSoundDigit();
}

/* loc_9688: */
void LevelSelect_DrawIcon(void)
{
	SETW(d0, r16(Level_select_zone));
	a3 = LevSel_IconTable;
	a3 = a3 + EXT16(W(d0));
	a1 = Chunk_Table + planeLoc(40, 0, 28);
	d0 = 0;
	SETB(d0, r8(a3));
	SETW(d0, W(d0) << 3);
	SETW(d1, W(d0));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d1));
	a1 = a1 + EXT16(W(d0));
	d0 = vdpComm(VRAM_Plane_A_Name_Table + planeLoc(64, 27, 22), VRAM, WRITE);
	d1 = 4 - 1;
	d2 = 3 - 1;
	PlaneMapToVRAM_H40();
	a1 = Pal_LevelIcons;
	d0 = 0;
	SETB(d0, r8(a3));
	SETW(d0, W(d0) << 5);
	a1 = a1 + EXT16(W(d0));
	a2 = Normal_palette_line3;

	if (fix.levsel_icon_palette_delay) {
		/* When the icon changes, the colours are briefly incorrect. This is
		 * because there's a delay between the icon being updated and the
		 * colours being updated, due to the colours being uploaded to the VDP
		 * during V-Int. To avoid this we can upload the colours ourselves right
		 * here.
		 * Prepare the VDP for data transfer. */
		w32(a6 + (VDP_control_port - VDP_data_port), vdpComm(2 * 16 * 2, CRAM, WRITE));
	}

	d1 = bytesToLcnt(palette_line_size);
	do {
		if (fix.levsel_icon_palette_delay) {
			/* Upload colours to the VDP. */
			w32(a6, r32(a1));
		}
		w32(a2, r32(a1));
		a1 += 4;
		a2 += 4;
	} while (dbf(&d1));
}

/* loc_9746: */
void CheckCheats(void) /* This is called from 2 places: the options screen and the level select screen */
{
	SETW(d0, r16(Correct_cheat_entries)); /* Get the number of correct sound IDs entered so far */
	a0 += EXT16(W(d0));                   /* Skip to the next entry */
	SETW(d0, r16(Sound_test_sound));      /* Get the current sound test sound */
	if (B(d0) == r8(a0)) {                /* Compare it to the cheat; if they're different, branch */
		w16(Correct_cheat_entries, r16(Correct_cheat_entries) + 1); /* Add 1 to the number of correct entries */
		if (r8(a0 + 1) != 0)              /* Is the next entry 0? */
			goto second_cheat;            /* If not, branch */
		w16(a1, 0x101);                   /* Enable the cheat */
		SETB(d0, SndID_Ring);             /* Play the ring sound */
		PlaySound();
	}
	w16(Correct_cheat_entries, 0); /* Clear the number of correct entries */
second_cheat:
	SETW(d0, r16(Correct_cheat_entries_2)); /* Do the same procedure with the other cheat */
	a2 += EXT16(W(d0));
	SETW(d0, r16(Sound_test_sound));
	if (B(d0) == r8(a2)) {
		w16(Correct_cheat_entries_2, r16(Correct_cheat_entries_2) + 1);
		if (r8(a2 + 1) != 0)
			return;
		if (W(d2) == 0) {              /* Test this to determine which cheat to enable */
			w8(Continue_count, 0xF);   /* Give 15 continues */
			if (fix.continues_cheat_wrong_sound) {
				/* Fun fact: this was fixed in the version of Sonic 2 included in
				 * Sonic Mega Collection. */
				SETB(d0, SndID_ContinueJingle); /* Play the continue jingle */
			} else {
				/* The next line causes the bug where the OOZ music plays until reset.
				 * Remove "&$7F" to fix the bug. */
				SETB(d0, SndID_ContinueJingle & 0x7F); /* Play the continue jingle */
			}
			PlayMusic();
		} else {
			w16(Got_Emerald, 7);       /* Give 7 emeralds to the player */
			SETB(d0, MusID_Emerald);   /* Play the emerald jingle */
			PlayMusic();
		}
	}
	w16(Correct_cheat_entries_2, 0); /* Clear the number of correct entries */
}

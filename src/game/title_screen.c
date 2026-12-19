/*
 * The title screen. s2.asm: TitleScreen (loc_3998) .. TailsNameCheat, the
 * intro text loader (loc_B272) and the title screen's background scrolling
 * (SwScrl_Title).
 */
#include "s2.h"

static void TitleScreen_Demo(void);
static void TailsNameCheat(void);
static void sub_B29E(void);

/* loc_3998: */
void TitleScreen(void)
{
	/* Stop music. */
	SETB(d0, MusID_Stop);
	PlayMusic();

	/* Clear the PLC queue, preventing any PLCs from before loading after this point. */
	ClearPLC();

	/* Fade out. */
	Pal_FadeToBlack();

	/* Disable interrupts, so that we can have exclusive access to the VDP. */

	/* Configure the VDP for this screen mode. */
	a6 = VDP_control_port;
	w16(a6, 0x8004); /* H-INT disabled */
	w16(a6, 0x8200 | (VRAM_TtlScr_Plane_A_Name_Table / 0x400));  /* PNT A base: $C000 */
	w16(a6, 0x8400 | (VRAM_TtlScr_Plane_B_Name_Table / 0x2000)); /* PNT B base: $E000 */
	w16(a6, 0x9001); /* Scroll table size: 64x32 */
	w16(a6, 0x9200); /* Disable window */
	w16(a6, 0x8B03); /* EXT-INT disabled, V scroll by screen, H scroll by line */
	w16(a6, 0x8720); /* Background palette/color: 2/0 */

	w8(Water_fullscreen_flag, 0);

	w16(a6, 0x8C81); /* H res 40 cells, no interlace, S/H disabled */

	/* Reset plane maps, sprite table, and scroll tables. */
	ClearScreen();

	/* Reset a bunch of engine state. */
	clearRAM(Object_Display_Lists, Object_Display_Lists_End); /* fill $AC00-$AFFF with $0 */
	clearRAM(Object_RAM, Object_RAM_End);                     /* fill object RAM ($B000-$D5FF) with $0 */
	clearRAM(Misc_Variables, Misc_Variables_End);             /* clear CPU player RAM and following variables */
	clearRAM(Camera_RAM, Camera_RAM_End);                     /* clear camera RAM and following variables */

	/* Load the credit font for the following text. */
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_CreditText), VRAM, WRITE));
	a0 = ArtNem_CreditText;
	NemDec();

	/* Load the 'Sonic and Miles 'Tails' Prower in' text. */
	a1 = off_B2B0;
	loc_B272();

	/* Fade-in, showing the text that was just loaded. */
	clearRAM(Target_palette, Target_palette_End); /* fill palette with 0 (black) */
	d0 = PalID_BGND;
	PalLoad_ForFade();
	Pal_FadeFromBlack();

	/* 'Pal_FadeFromBlack' enabled the interrupts, so disable them again
	 * so that we have exclusive access to the VDP for the following calls
	 * to the Nemesis decompressor. */

	/* Load assets while the above text is being displayed. */
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_Title), VRAM, WRITE));
	a0 = ArtNem_Title;
	NemDec();

	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_TitleSprites), VRAM, WRITE));
	a0 = ArtNem_TitleSprites;
	NemDec();

	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_MenuJunk), VRAM, WRITE));
	a0 = ArtNem_MenuJunk;
	NemDec();

	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_Player1VS2), VRAM, WRITE));
	a0 = ArtNem_Player1VS2;
	NemDec();

	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_FontStuff_TtlScr), VRAM, WRITE));
	a0 = ArtNem_FontStuff;
	NemDec();

	/* Clear some variables. */
	w8(Last_star_pole_hit, 0);
	w8(Last_star_pole_hit_2P, 0);
	w16(Debug_placement_mode, 0);
	w16(Demo_mode_flag, 0);
	w16(unk_FFDA, 0);
	w16(PalCycle_Timer, 0);
	w16(Two_player_mode, 0);
	w8(Level_started_flag, 0);

	/* And finally fade out. */
	Pal_FadeToBlack();

	/* 'Pal_FadeToBlack' enabled the interrupts, so disable them again
	 * so that we have exclusive access to the VDP for the following calls
	 * to the plane map loader. */

	/* Decompress the first part of the title screen background plane map... */
	a1 = Chunk_Table;
	a0 = MapEng_TitleScreen;
	SETW(d0, make_art_tile(ArtTile_ArtNem_Title, 2, 0));
	EniDec();

	/* ...and send it to VRAM. */
	a1 = Chunk_Table;
	d0 = vdpComm(VRAM_TtlScr_Plane_B_Name_Table, VRAM, WRITE);
	d1 = 40 - 1; /* Width */
	d2 = 28 - 1; /* Height */
	PlaneMapToVRAM_H40();

	/* Decompress the second part of the title screen background plane map... */
	a1 = Chunk_Table;
	a0 = MapEng_TitleBack;
	SETW(d0, make_art_tile(ArtTile_ArtNem_Title, 2, 0));
	EniDec();

	/* ...and send it to VRAM. */
	a1 = Chunk_Table;
	d0 = vdpComm(VRAM_TtlScr_Plane_B_Name_Table + planeLoc(64, 40, 0), VRAM, WRITE);
	d1 = 24 - 1; /* Width */
	d2 = 28 - 1; /* Height */
	PlaneMapToVRAM_H40();

	/* Decompress the title screen emblem plane map... */
	a1 = Chunk_Table;
	a0 = MapEng_TitleLogo;
	SETW(d0, make_art_tile(ArtTile_ArtNem_Title, 3, 1));
	EniDec();

	/* ...add the copyright text to it... */
	a1 = Chunk_Table + planeLoc(40, 28, 26);
	a2 = CopyrightText;
	d6 = bytesToWcnt(CopyrightText_End - CopyrightText);
	do {
		w16(a1, r16(a2));
		a1 += 2; a2 += 2;
	} while (dbf(&d6));

	/* ...and send it to VRAM. */
	a1 = Chunk_Table;
	d0 = vdpComm(VRAM_TtlScr_Plane_A_Name_Table, VRAM, WRITE);
	d1 = 40 - 1; /* Width */
	d2 = 28 - 1; /* Height */
	PlaneMapToVRAM_H40();

	/* Clear the palette. */
	clearRAM(Normal_palette, Target_palette_End);

	/* Load the title screen palette, so we can fade into it later. */
	d0 = PalID_Title;
	PalLoad_ForFade();

	/* Reset some variables. */
	w8(Debug_mode_flag, 0);
	w16(Two_player_mode, 0);

	/* Set the time that the title screen lasts (little over ten seconds). */
	w16(Demo_Time_left, 60 * 10 + 40);

	/* Clear the player's inputs, to prevent a leftover input from
	 * skipping the intro. */
	w16(Ctrl_1, 0);

	if (fix.title_sonic_armless) {
		/* Ani_obj0E_Sonic ends with frame 8, which appears to be a leftover
		 * prototype frame: it's a duplicate of frame $12, except Sonic is
		 * missing his right arm. The old frame being in the animation script
		 * causes Sonic to appear with both of his arms missing for a single
		 * frame. The script is data in the ROM image, so the fix ends the
		 * script one entry early. */
		rom[Ani_obj0E_Sonic + 4] = 0xFA;
	}

	/* Load the object responsible for the intro animation. */
	w8(IntroSonic + id, ObjID_TitleIntro);
	w8(IntroSonic + subtype, 2);

	/* Run it for a frame, so that it initialises. */
	RunObjects();
	BuildSprites();

	/* Load some standard sprites. */
	d0 = PLCID_Std1;
	LoadPLC2();

	/* Reset the cheat input state. */
	w16(Correct_cheat_entries, 0);
	w16(Correct_cheat_entries_2, 0);

	/* Sonic 2 Beta 4 reveals that these were the original instructions.
	 * The original source code may have been able to produce debug builds with this enabled.
	 *	move.w	#$101,(Level_select_flag).w
	 *	move.w	#$101,(Debug_mode_flag).w
	 */

	/* Reset Sonic's position record buffer. */
	w16(Sonic_Pos_Record_Index, 4);
	w16(Sonic_Pos_Record_Buf, 0);

	/* Reset the two player mode results data. */
	a1 = Results_Data_2P;
	d0 = bytesToWcnt(Results_Data_2P_End - Results_Data_2P);
	do {
		w16(a1, (u16)-1);
		a1 += 2;
	} while (dbf(&d0));

	/* Initialise the camera's X position. */
	w16(Camera_X_pos, (u16)-0x280);

	/* Enable the VDP's display. */
	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) | 0x40);
	w16(VDP_control_port, W(d0));

	/* Fade into the palette that was loaded earlier. */
	Pal_FadeFromBlack();

/* loc_3C14: */
TitleScreen_Loop:
	w8(Vint_routine, VintID_Title);
	WaitForVint();

	RunObjects();
	SwScrl_Title();
	BuildSprites();

	/* Find the masking sprite, and move it to the proper location. The
	 * sprite is normally at X 128+128, but in order to perform masking,
	 * it must be at X 0.
	 * The masking sprite is used to stop Sonic and Tails from overlapping
	 * the emblem.
	 * You might be wondering why it alternates between 0 and 4 for the X
	 * position. That's because masking sprites only work if another
	 * sprite rendered before them (or if the previous scanline reached
	 * its pixel limit). Because of this, a sprite is placed at X 4 before
	 * a second one is placed at X 0. */
	a1 = Sprite_Table + 4;
	d0 = 0;

	d6 = (Sprite_Table_End - Sprite_Table) / 8 - 1;
	do {
		if (r16(a1) == 0) { /* The masking sprite has its art-tile set to $0000. */
			d0 ^= 1 << 2;   /* Alternate between X positions of 0 and 4. */
			w16(a1 + 2, W(d0));
		}
		a1 += 8;
	} while (dbf(&d6));

	RunPLC_RAM();
	TailsNameCheat();

	/* If the timer has run out, go play a demo. */
	if (r16(Demo_Time_left) == 0) {
		TitleScreen_Demo();
		return;
	}

	/* If the intro is still playing, then don't let the start button
	 * begin the game. */
	if (r8(IntroSonic + obj0e_intro_complete) == 0)
		goto TitleScreen_Loop;

	/* If the start button has not been pressed, then loop back and keep
	 * running the title screen. */
	SETB(d0, r8(Ctrl_1_Press));
	SETB(d0, B(d0) | r8(Ctrl_2_Press));
	SETB(d0, B(d0) & button_start_mask);
	if (B(d0) == 0)
		goto TitleScreen_Loop; /* loop until Start is pressed */

	/* At this point, the start button has been pressed and it's time to
	 * enter one player mode, two player mode, or the options menu. */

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

	SETB(d0, MusID_FadeOut); /* prepare to stop music (fade out) */
	PlaySound();

	d0 = 0;
	SETB(d0, r8(Title_screen_option));
	if (B(d0) != 0)
		goto TitleScreen_CheckIfChose2P; /* branch if not a 1-player game */

	d0 = 0;
	w16(Two_player_mode_copy, W(d0));
	w16(Two_player_mode, W(d0));
	w16(Current_ZoneAndAct, W(d0)); /* emerald_hill_zone_act_1 */
	if (r8(Level_select_flag) != 0                   /* has level select cheat been entered? */
	    && (r8(Ctrl_1_Held) & (1 << button_A))) {    /* is A held down? */
		w8(Game_Mode, GameModeID_LevelSelect);       /* => LevelSelectMenu */
		return;
	}
	w16(Current_Special_StageAndAct, W(d0));
	w16(Got_Emerald, W(d0));
	w32(Got_Emeralds_array, d0);
	w32(Got_Emeralds_array + 4, d0);
	return;

/* loc_3CF6: */
TitleScreen_CheckIfChose2P:
	SETB(d0, B(d0) - 1);
	if (B(d0) != 0)
		goto TitleScreen_ChoseOptions;

	d1 = 1;
	w16(Two_player_mode_copy, W(d1));
	w16(Two_player_mode, W(d1));

	d0 = 0;
	w16(Got_Emerald, W(d0));
	w32(Got_Emeralds_array, d0);
	w32(Got_Emeralds_array + 4, d0);

	w8(Game_Mode, GameModeID_2PLevelSelect); /* => LevelSelectMenu2P */
	w8(Current_Zone_2P, 0);
	return;

/* loc_3D20: */
TitleScreen_ChoseOptions:
	w8(Game_Mode, GameModeID_OptionsMenu); /* => OptionsMenu */
	w8(Options_menu_box, 0);
}

/* loc_3D2E: */
static void TitleScreen_Demo(void)
{
	SETB(d0, MusID_FadeOut);
	PlaySound();

	SETW(d0, r16(Demo_number));
	SETW(d0, W(d0) & 7);
	SETW(d0, W(d0) + W(d0));
	SETW(d0, r16(DemoLevels + EXT16(W(d0))));
	w16(Current_ZoneAndAct, W(d0));

	w16(Demo_number, r16(Demo_number) + 1);
	if (r16(Demo_number) >= (DemoLevels_End - DemoLevels) / 2)
		w16(Demo_number, 0);
	w16(Demo_mode_flag, 1);
	w8(Game_Mode, GameModeID_Demo); /* => Level (Demo mode) */
	if (r16(Current_ZoneAndAct) == emerald_hill_zone_act_1)
		w16(Two_player_mode, 1);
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
}

/* sub_3DB4: */
static void TailsNameCheat(void)
{
	a0 = TailsNameCheat_Buttons;
	SETW(d0, r16(Correct_cheat_entries));
	a0 += EXT16(W(d0));
	SETB(d0, r8(Ctrl_1_Press));
	SETB(d0, B(d0) & (button_up_mask | button_down_mask | button_left_mask | button_right_mask));
	if (B(d0) == 0)
		return;
	if (B(d0) == r8(a0)) {
		w16(Correct_cheat_entries, r16(Correct_cheat_entries) + 1);
		if (r8(a0 + 1) != 0) /* read the next entry */
			return;          /* if it's not zero, return */

		/* Switch the detected console's region between Japanese and
		 * international. This affects the presence of trademark symbols, and
		 * causes Tails' name to swap between 'Tails' and 'Miles'. */
		w8(Graphics_Flags, r8(Graphics_Flags) ^ 0x80);

		SETB(d0, SndID_Ring); /* play the ring sound for a successfully entered cheat */
		PlaySound();
	}
	w16(Correct_cheat_entries, 0);
}

/* Draws a list of text strings onto plane A. a1 points at a list of
 * (text pointer, VRAM address) pairs ending in a negative value. Each text
 * starts with the high byte for all of its tiles and ends at a byte with
 * bit 7 set. Also the tail end of ShowCreditsScreen. */
void loc_B272(void)
{
	a6 = VDP_data_port;
	for (;;) {
		d0 = r32(a1);
		a1 += 4;
		if ((s32)d0 < 0)
			break;
		a2 = d0;
		SETW(d0, r16(a1));
		a1 += 2;
		sub_B29E();
		w32(a6 + 4, d0);
		SETB(d0, r8(a2));
		a2 += 1;
		SETW(d0, W(d0) << 8);
		for (;;) {
			SETB(d0, r8(a2));
			a2 += 1;
			if ((s8)B(d0) < 0)
				break;
			w16(a6, W(d0));
		}
	}
}

/* ---------------------------------------------------------------------------
 * Subroutine to convert a VRAM address into a 32-bit VRAM write command word
 * Input:
 *	d0	VRAM address (word)
 * Output:
 *	d0	32-bit VDP command word for a VRAM write to specified address.
 * --------------------------------------------------------------------------- */
static void sub_B29E(void)
{
	d0 &= 0xFFFF;
	d0 <<= 2;
	SETW(d0, W(d0) >> 2);
	SETW(d0, W(d0) | (vdpComm(0x0000, VRAM, WRITE) >> 16));
	d0 = d0 << 16 | d0 >> 16;
}

/* loc_C51E: */
void SwScrl_Title(void)
{
	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Automatically scroll the background. */
	w16(Camera_X_pos, r16(Camera_X_pos) + 1);

	/* Calculate the background X position from the foreground X position. */
	SETW(d2, r16(Camera_X_pos));
	SETW(d2, -W(d2));
	SETW(d2, (s16)W(d2) >> 2);

	/* Update the background's (and foreground's) horizontal scrolling. */
	a1 = Horiz_Scroll_Buf;

	/* Do 160 lines that don't move. */
	d0 = 0;
	SETW(d1, 160 - 1);
	do {
		w32(a1, d0);
		a1 += 4;
	} while (dbf(&d1));

	/* Do 32 lines that scroll with the camera. */
	SETW(d0, W(d2));
	SETW(d1, 32 - 1);
	do {
		w32(a1, d0);
		a1 += 4;
	} while (dbf(&d1));

	SETW(d3, W(d0));
	/* Make the 'ripple' animate every 8 frames. */
	SETB(d1, r8(Vint_runcount + 3));
	SETW(d1, W(d1) & 7);
	if (W(d1) == 0)
		w16(TempArray_LayerDef, r16(TempArray_LayerDef) - 1);
	SETW(d1, r16(TempArray_LayerDef));
	SETW(d1, W(d1) & 0x1F);
	a2 = SwScrl_RippleData;
	a2 = a2 + EXT16(W(d1));

	/* Do 16 lines that scroll with the camera and 'ripple'. */
	SETW(d1, 16 - 1);
	do {
		SETB(d0, r8(a2));
		a2 += 1;
		SETW(d0, EXT8(B(d0)));
		SETW(d0, W(d0) + W(d3));
		w32(a1, d0);
		a1 += 4;
	} while (dbf(&d1));

	/* The remaining 16 lines are not set. */
}

/*
 * The special stage game mode. s2.asm: SpecialStage .. SpecialStage_Unpause,
 * PalCycle_SS (SSCheckpoint_rainbow), SSLoadCurrentPerspective,
 * SSObjectsManager, ssInitTableBuffers, ssLdComprsdData,
 * SSDecompressPlayerArt, SSAllocateObject, SSAllocateObjectAfterCurrent.
 *
 * The half-pipe itself is drawn by ss_track.c.
 */
#include "s2.h"

/* FIX: ss_clear_overrun - Starting a special stage clears 4 bytes too many after three RAM areas (which happens to hide a second bug: the DMA queue is never reset) */

/* ---------------------------------------------------------------------------
 * Special Stage
 * --------------------------------------------------------------------------- */
void SpecialStage(void)
{
	if (r8(Current_Special_Stage) >= 7)
		w8(Current_Special_Stage, 0);

	SETW(d0, SndID_SpecStageEntry); /* play that funky special stage entry sound */
	PlaySound();
	SETB(d0, MusID_FadeOut); /* fade out the music */
	PlayMusic();
	Pal_FadeToWhite();
	if (r16(Two_player_mode) != 0) {
		w16(Two_player_mode, 0);
		w8(SS_2p_Flag, 0xFF); /* set to -1 */
	} else {
		w8(SS_2p_Flag, 0); /* set to 0 */
	}
	/* (!) */
	/* move #$2700,sr ; Mask all interrupts */
	a6 = VDP_control_port;
	w16(a6, 0x8B03); /* EXT-INT disabled, V scroll by screen, H scroll by line */
	w16(a6, 0x8004); /* H-INT disabled */
	w16(Hint_counter_reserve, 0x8ADF); /* H-INT every 224th scanline */
	w16(a6, 0x8200 | (VRAM_SS_Plane_A_Name_Table1 / 0x400));  /* PNT A base: $C000 */
	w16(a6, 0x8400 | (VRAM_SS_Plane_B_Name_Table / 0x2000));  /* PNT B base: $A000 */
	w16(a6, 0x8C08); /* H res 32 cells, no interlace, S/H enabled */
	w16(a6, 0x9003); /* Scroll table size: 128x32 */
	w16(a6, 0x8700); /* Background palette/color: 0/0 */
	w16(a6, 0x8D00 | (VRAM_Horiz_Scroll_Table / 0x400));      /* H scroll table base: $FC00 */
	w16(a6, 0x8500 | (VRAM_Sprite_Attribute_Table / 0x200));  /* Sprite attribute table base: $F800 */
	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) & 0xBF);
	w16(VDP_control_port, W(d0));

	/* We're gonna zero-fill a bunch of VRAM regions. This was done by macro,
	 * so there's gonna be a lot of wasted cycles. */
	dmaFillVRAM(0, VRAM_SS_Plane_A_Name_Table2, VRAM_SS_Plane_Table_Size); /* clear Plane A pattern name table 1 */
	dmaFillVRAM(0, VRAM_SS_Plane_A_Name_Table1, VRAM_SS_Plane_Table_Size); /* clear Plane A pattern name table 2 */
	dmaFillVRAM(0, VRAM_SS_Plane_B_Name_Table, VRAM_SS_Plane_Table_Size);  /* clear Plane B pattern name table */
	dmaFillVRAM(0, VRAM_Horiz_Scroll_Table, VRAM_Horiz_Scroll_Table_Size); /* clear Horizontal scroll table */

	w32(Vscroll_Factor, 0);
	w32(unk_F61A, 0);
	w8(SpecialStage_Started, 0);

	/* Now we clear out some regions in main RAM where we want to store some
	 * of our data structures. */
	if (fix.ss_clear_overrun) {
		clearRAM(Sprite_Table, Sprite_Table_End);
		clearRAM(SS_Horiz_Scroll_Buf_1, SS_Horiz_Scroll_Buf_1 + HorizontalScrollBuffer_len);
		clearRAM(SS_Shared_RAM, SS_Shared_RAM_End);
	} else {
		/* These '+4's shouldn't be here; 'clearRAM' accidentally clears an additional 4 bytes. */
		clearRAM(Sprite_Table, Sprite_Table_End + 4);
		clearRAM(SS_Horiz_Scroll_Buf_1, SS_Horiz_Scroll_Buf_1 + HorizontalScrollBuffer_len + 4);
		clearRAM(SS_Shared_RAM, SS_Shared_RAM_End + 4);
	}
	clearRAM(Object_Display_Lists, Object_Display_Lists_End);
	clearRAM(Object_RAM, Object_RAM_End);

	if (fix.ss_clear_overrun) {
		/* The DMA queue needs to be reset here, to prevent the remaining queued DMA transfers from
		 * overwriting the special stage's graphics.
		 * In a bizarre twice of luck, the above bug actually nullifies this bug: the excessive
		 * SS_Shared_RAM clear sets VDP_Command_Buffer to 0, just like the below code. */
		w16(VDP_Command_Buffer, 0);
		w32(VDP_Command_Buffer_Slot, VDP_Command_Buffer);
	}

	/* move #$2300,sr */
	a6 = VDP_control_port;
	w16(a6, 0x8F02); /* VRAM pointer increment: $0002 */
	ssInitTableBuffers();
	ssLdComprsdData();
	w16(SpecialStage_CurrentSegment, 0);
	d0 = PLCID_SpecialStage;
	RunPLC_ROM();
	w8(Level_started_flag, 0);
	w32(Camera_X_pos, 0); /* probably means something else in this context */
	w32(Camera_Y_pos, 0);
	w32(Camera_X_pos_copy, 0);
	w32(Camera_Y_pos_copy, 0);
	if ((s16)r16(Player_mode) > 1) { /* is this a Tails alone game? */
		w8(Sidekick + id, ObjID_TailsSS); /* load Obj10 (special stage Tails) */
	} else {
		w8(MainCharacter + id, ObjID_SonicSS); /* load Obj09 (special stage Sonic) */
		if (r16(Player_mode) == 0) /* is this a Sonic and Tails game? */
			w8(Sidekick + id, ObjID_TailsSS); /* load Obj10 (special stage Tails) */
	}
	w8(SpecialStageHUD + id, ObjID_SSHUD);                       /* load Obj5E (special stage HUD) */
	w8(SpecialStageStartBanner + id, ObjID_StartBanner);         /* load Obj5F (special stage banner) */
	w8(SpecialStageNumberOfRings + id, ObjID_SSNumberOfRings);   /* load Obj87 (special stage ring count) */
	w16(SS_Offset_X, 0x80);
	w16(SS_Offset_Y, 0x36);
	SSPlaneB_Background();
	SSDecompressPlayerArt();
	SSInitPalAndData();
	w32(SS_New_Speed_Factor, 0xC0000);
	w16(Ctrl_1_Logical, 0);
	w16(Ctrl_2_Logical, 0);

	do {
		w8(Vint_routine, VintID_S2SS);
		WaitForVint();
		SETB(d0, r8(SSTrack_drawing_index));
	} while (B(d0) != 0);

	SSTrack_Draw();

	do {
		w8(Vint_routine, VintID_S2SS);
		WaitForVint();
		SSTrack_Draw();
		SSLoadCurrentPerspective();
		SSObjectsManager();
		SETB(d0, r8(SSTrack_duration_timer));
		SETW(d0, W(d0) - 1);
	} while (W(d0) != 0);

	Obj5A_CreateRingsToGoText();
	SS_ScrollBG();
	RunObjects();
	BuildSprites();
	RunPLC_RAM();
	w8(Vint_routine, VintID_CtrlDMA);
	WaitForVint();
	SETW(d0, MusID_SpecStage);
	PlayMusic();
	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) | 0x40);
	w16(VDP_control_port, W(d0));
	Pal_FadeFromWhite();

	do {
		PauseGame();
		w16(Ctrl_1_Logical, r16(Ctrl_1));
		w16(Ctrl_2_Logical, r16(Ctrl_2));
		if (r8(Game_Mode) != GameModeID_SpecialStage) { /* special stage mode? */
			SpecialStage_Unpause(); /* if not, branch */
			return;
		}
		w8(Vint_routine, VintID_S2SS);
		WaitForVint();
		SSTrack_Draw();
		SSSetGeometryOffsets();
		SSLoadCurrentPerspective();
		SSObjectsManager();
		SS_ScrollBG();
		RunObjects();
		BuildSprites();
		RunPLC_RAM();
	} while (r8(SpecialStage_Started) == 0);

	d0 = PLCID_SpecStageBombs;
	LoadPLC();

	for (;;) {
		PauseGame();
		if (r8(Game_Mode) != GameModeID_SpecialStage) { /* special stage mode? */
			SpecialStage_Unpause(); /* if not, branch */
			return;
		}
		w8(Vint_routine, VintID_S2SS);
		WaitForVint();
		SSTrack_Draw();
		SSSetGeometryOffsets();
		SSLoadCurrentPerspective();
		SSObjectsManager();
		SS_ScrollBG();
		PalCycle_SS();
		if (r8(SS_Pause_Only_flag) != 0) {
			SETW(d0, r16(Ctrl_1));
			SETW(d0, W(d0) & ((button_start_mask << 8) | button_start_mask));
			w16(Ctrl_1_Logical, W(d0));
			SETW(d0, r16(Ctrl_2));
			SETW(d0, W(d0) & ((button_start_mask << 8) | button_start_mask));
			w16(Ctrl_2_Logical, W(d0));
		} else {
			w16(Ctrl_1_Logical, r16(Ctrl_1));
			w16(Ctrl_2_Logical, r16(Ctrl_2));
		}
		RunObjects();
		if (r8(SS_Check_Rings_flag) != 0)
			break;
		BuildSprites();
		RunPLC_RAM();
	}

	w8(Emerald_count, r8(Emerald_count) & 7);
	if (r8(SS_2p_Flag) != 0) {
		a0 = SS2p_RingBuffer;
		SETW(d0, r16(a0)); a0 += 2;
		SETW(d0, W(d0) + r16(a0)); a0 += 2;
		SETW(d0, W(d0) + r16(a0)); a0 += 2;
		SETW(d0, W(d0) + r16(a0)); a0 += 2;
		SETW(d0, W(d0) + r16(a0)); a0 += 2;
		SETW(d0, W(d0) + r16(a0)); a0 += 2;
	} else {
		SETW(d0, r16(Ring_count));
		SETW(d0, W(d0) + r16(Ring_count_2P));
	}
	if (W(d0) == r16(SS_Perfect_rings_left))
		w8(Perfect_rings_flag, 0xFF);

	Pal_FadeToWhite();
	if (r16(Two_player_mode_copy) != 0)
		goto loc_540C;
	/* move #$2700,sr */
	a6 = VDP_control_port;
	w16(a6, 0x8200 | (VRAM_Menu_Plane_A_Name_Table / 0x400));  /* PNT A base: $C000 */
	w16(a6, 0x8400 | (VRAM_Menu_Plane_B_Name_Table / 0x2000)); /* PNT B base: $E000 */
	w16(a6, 0x9001); /* Scroll table size: 64x32 */
	w16(a6, 0x8C81); /* H res 40 cells, no interlace, S/H disabled */
	ClearScreen();
	Hud_Base();
	w16(VDP_Command_Buffer, 0);
	w32(VDP_Command_Buffer_Slot, VDP_Command_Buffer);
	/* move #$2300,sr */
	d0 = PalID_Result;
	PalLoad_Now();
	d0 = PLCID_Std1;
	LoadPLC2();
	d0 = vdpComm(tiles_to_bytes(ArtTile_VRAM_Start + 2), VRAM, WRITE);
	a0 = SpecialStage_ResultsLetters;
	LoadTitleCardSS();
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_SpecialStageResults), VRAM, WRITE));
	a0 = ArtNem_SpecialStageResults;
	NemDec();
	SETW(d0, r16(Player_mode));
	if (W(d0) != 0) {
		SETW(d0, W(d0) - 1);
		if (W(d0) == 0)
			w16(Ring_count_2P, 0);
		else
			w16(Ring_count, 0);
	}
	w16(Bonus_Countdown_1, r16(Ring_count));
	w16(Bonus_Countdown_2, r16(Ring_count_2P));
	w16(Total_Bonus_Countdown, 0);
	if (r8(Got_Emerald) != 0)
		w16(Total_Bonus_Countdown, 1000);
	w8(Update_HUD_score, 1);
	w8(Update_Bonus_score, 1);
	SETW(d0, MusID_EndLevel);
	PlaySound();

	clearRAM(Object_Display_Lists, Object_Display_Lists_End);
	clearRAM(Object_RAM, Object_RAM_End);

	w8(SpecialStageResults + id, ObjID_SSResults); /* load Obj6F (special stage results) at $FFFFB800 */
	do {
		do {
			w8(Vint_routine, VintID_Level);
			WaitForVint();
			RunObjects();
			BuildSprites();
			RunPLC_RAM();
		} while (r16(Level_Inactive_flag) == 0);
	} while (r32(Plc_Buffer) != 0);
	SETW(d0, SndID_SpecStageEntry);
	PlaySound();
	Pal_FadeToWhite();
	if (r16(Two_player_mode_copy) != 0)
		goto loc_540C;
	w8(Game_Mode, GameModeID_Level); /* => Level (Zone play mode) */
	return;

loc_540C:
	w16(Results_Screen_2P, VsRSID_SS);
	w8(Game_Mode, GameModeID_2PResults); /* => TwoPlayerResults */
}

/* loc_541A: */
void SpecialStage_Unpause(void)
{
	w8(Sound_Queue_Music0, MusID_Unpause);
	w8(Vint_routine, VintID_Level);
	WaitForVint();
}

/* ---------------------------------------------------------------------------
 * Animated color of the twinkling stars in the special stage background
 * (Pal_SpecialStageStars), and the rainbow blinking sprite palettes
 * --------------------------------------------------------------------------- */
/* sub_543A */
void PalCycle_SS(void)
{
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 3);
	if (B(d0) == 0) {
		SETB(d0, r8(SS_Star_color_1));
		w8(SS_Star_color_1, r8(SS_Star_color_1) + 1);
		SETW(d0, W(d0) & 7);
		SETW(d0, W(d0) + W(d0));
		w16(Normal_palette + 0x1C, r16(Pal_SpecialStageStars + EXT16(W(d0))));
		SETB(d0, r8(SS_Star_color_2));
		w8(SS_Star_color_2, r8(SS_Star_color_2) + 1);
		SETW(d0, W(d0) & 7);
		SETW(d0, W(d0) + W(d0));
		w16(Normal_palette + 0x1E, r16(Pal_SpecialStageStars + EXT16(W(d0))));
	}
	if (r8(Current_Special_Stage) == 6 && r8(Current_Special_Act) == 3) {
		/* loc_54DC SSCheckpoint_rainbow: */
		if (r8(SS_Pause_Only_flag) == 0)
			goto rainbow;
		d0 = 0;
		SETB(d0, r8(Vint_runcount + 3));
		SETB(d0, B(d0) & 1);
		if (B(d0) != 0)
			goto rainbow;
		SETW(d2, r16(Ring_count));
		SETW(d2, W(d2) + r16(Ring_count_2P));
		if ((s16)W(d2) < (s16)r16(SS_Ring_Requirement))
			goto rainbow;
		a0 = Normal_palette + 2;
		a1 = a0;
		SETW(d0, r16(a0)); a0 += 2;

		d1 = 0xB;
		do {
			w16(a1, r16(a0)); a0 += 2; a1 += 2;
		} while (dbf(&d1));

		w16(a1, W(d0));
		return;
	}
rainbow:
	if (r8(SS_Checkpoint_Rainbow_flag) == 0)
		return;
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 7);
	if (B(d0) != 0)
		return;
	SETB(d0, r8(SS_Rainbow_palette));
	w8(SS_Rainbow_palette, r8(SS_Rainbow_palette) + 1);
	SETB(d0, B(d0) & 3);
	SETW(d0, W(d0) + W(d0));
	SETW(d1, W(d0));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d1));
	/* special stage rainbow blinking sprite palettes... (Chaos Emerald colors?) */
	w16(Normal_palette_line4 + 0x16, r16(word_54C4 + EXT16(W(d0))));
	w16(Normal_palette_line4 + 0x18, r16(word_54C6 + EXT16(W(d0))));
	w16(Normal_palette_line4 + 0x1A, r16(word_54C8 + EXT16(W(d0))));
}

/* sub_5514 */
void SSLoadCurrentPerspective(void)
{
	if (r8(SSTrack_drawing_index) != 4)
		return;
	a0 = SSRAM_MiscKoz_SpecialPerspective;
	d0 = 0;
	SETB(d0, r8(SSTrack_mapping_frame));
	SETW(d0, W(d0) + W(d0));
	a0 += EXT16(r16(a0 + EXT16(W(d0))));
	w32(SS_CurrentPerspective, a0);
}

/* sub_5534 */
void SSObjectsManager(void)
{
	if (r8(SSTrack_drawing_index) != 4)
		return;
	d0 = 0;
	SETB(d0, r8(SpecialStage_CurrentSegment));
	if (B(d0) == r8(SpecialStage_LastSegment2))
		return;
	w8(SpecialStage_LastSegment2, B(d0));
	a1 = r32(SS_CurrentLevelLayout);
	SETB(d3, r8(a1 + EXT16(W(d0))));
	SETW(d3, W(d3) & 0x7F);
	a0 = Ani_SSTrack_Len;
	SETB(d3, r8(a0 + EXT16(W(d3))));
	SETW(d3, W(d3) + W(d3));
	SETW(d3, W(d3) + W(d3));
	a0 = r32(SS_CurrentLevelObjectLocations);
	for (;;) {
		if (!SSAllocateObject())
			return;
		d0 = 0;
		SETB(d0, r8(a0)); a0 += 1;
		if ((s8)B(d0) < 0)
			break;
		SETB(d1, B(d0));
		SETB(d1, B(d1) & 0x40);
		if (B(d1) == 0) {
			w16(SS_Perfect_rings_left, r16(SS_Perfect_rings_left) + 1);
			w8(a1 + id, ObjID_SSRing);
			SETW(d0, W(d0) + W(d0));
			SETW(d0, W(d0) + W(d0));
			SETW(d0, W(d0) + W(d3));
			w16(a1 + objoff_30, W(d0));
			w8(a1 + angle, r8(a0)); a0 += 1;
		} else {
			SETW(d0, W(d0) & 0x3F);
			w8(a1 + id, ObjID_SSBomb);
			SETW(d0, W(d0) + W(d0));
			SETW(d0, W(d0) + W(d0));
			SETW(d0, W(d0) + W(d3));
			w16(a1 + objoff_30, W(d0));
			w8(a1 + angle, r8(a0)); a0 += 1;
		}
	}

	w32(SS_CurrentLevelObjectLocations, a0);
	SETB(d0, B(d0) + 1);
	if (B(d0) == 0)
		return;
	SETB(d0, B(d0) + 1);
	if (B(d0) != 0) {
		SETB(d0, B(d0) + 1);
		if (B(d0) == 0) {
			if (r8(SS_2p_Flag) == 0) {
				w8(a1 + id, ObjID_SSEmerald);
				return;
			}
			/* falls into the message below */
		} else {
			w8(SS_NoCheckpoint_flag, 0xFF);
			w8(SS_NoCheckpointMsg_flag, 0);
		}
	}
	w8(a1 + id, ObjID_SSMessage);
}

/* ---------------------------------------------------------------------------
 * Initialise the two horizontal scroll buffers of the special stage
 * --------------------------------------------------------------------------- */
/* sub_6C9C */
void ssInitTableBuffers(void)
{
	a1 = SS_Horiz_Scroll_Buf_1;
	a2 = SS_Horiz_Scroll_Buf_2;
	d0 = 0; /* Scroll of 0 for PNTA and PNTB on lines 0 and 1 (normal) or lines 6 and 7 (flipped) */
	d1 = 0; /* Scroll of 0 for PNTB on lines 2 and 3 (normal) or lines 4 and 5 (flipped) */
	d2 = 0; /* Scroll of 0 for PNTB on lines 4 and 5 (normal) or lines 2 and 3 (flipped) */
	d3 = 0; /* Scroll of 0 for PNTB on lines 6 and 7 (normal) or lines 0 and 1 (flipped) */
	SETW(d1, -0x100); /* Scroll of 3 screens for PNTA on lines 2 and 3 (normal) or lines 4 and 5 (flipped) */
	SETW(d2, -0x200); /* Scroll of 2 screens for PNTA on lines 4 and 5 (normal) or lines 2 and 3 (flipped) */
	SETW(d3, -0x300); /* Scroll of 1 screen for PNTA on lines 6 and 7 (normal) or lines 0 and 1 (flipped) */
	d1 = d1 << 16 | d1 >> 16;
	d2 = d2 << 16 | d2 >> 16;
	d3 = d3 << 16 | d3 >> 16;
	d4 = HorizontalScrollBuffer_len / (4 * 8) - 1;

	do {
		w32(a1, d0); a1 += 4;
		w32(a1, d0); a1 += 4;
		w32(a1, d1); a1 += 4;
		w32(a1, d1); a1 += 4;
		w32(a1, d2); a1 += 4;
		w32(a1, d2); a1 += 4;
		w32(a1, d3); a1 += 4;
		w32(a1, d3); a1 += 4;
		w32(a2, d3); a2 += 4;
		w32(a2, d3); a2 += 4;
		w32(a2, d2); a2 += 4;
		w32(a2, d2); a2 += 4;
		w32(a2, d1); a2 += 4;
		w32(a2, d1); a2 += 4;
		w32(a2, d0); a2 += 4;
		w32(a2, d0); a2 += 4;
	} while (dbf(&d4));
}

/* ---------------------------------------------------------------------------
 * Load the compressed data of the special stage: the track's art (each
 * tile is one row of pixels repeated 8 times), the perspective data, the
 * level layouts and the object locations
 * --------------------------------------------------------------------------- */
/* sub_6D52 */
void ssLdComprsdData(void)
{
	a0 = ArtKos_Special;
	a1 = Chunk_Table;
	KosDec();
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_VRAM_Start), VRAM, WRITE));
	a1 = VDP_data_port;
	a0 = Chunk_Table;
	SETW(d0, r16(a0)); a0 += 2;
	SETW(d0, W(d0) - 1);

	do {
		/* rept tiles_to_longwords(1)-1 */
		for (int i = 0; i < 7; i++)
			w32(a1, r32(a0));
		w32(a1, r32(a0)); a0 += 4;
	} while (dbf(&d0));

	a0 = MiscKoz_SpecialPerspective;
	a1 = SSRAM_MiscKoz_SpecialPerspective;
	KosDec();
	a0 = MiscNem_SpecialLevelLayout;
	a4 = SSRAM_MiscNem_SpecialLevelLayout;
	NemDecToRAM();
	a0 = MiscKoz_SpecialObjectLocations;
	a1 = SSRAM_MiscKoz_SpecialObjectLocations;
	KosDec();
}

/* sub_6DD4 */
void SSDecompressPlayerArt(void)
{
	a0 = ArtNem_SpecialSonicAndTails;
	a4 = SSRAM_ArtNem_SpecialSonicAndTails & 0xFFFFFF;
	NemDecToRAM();
}

/* ---------------------------------------------------------------------------
 * Finds a free slot in the special stage's object RAM.
 * Returns true if one was found (a1 = the slot), like the zero flag of the
 * original.
 * --------------------------------------------------------------------------- */
/* sub_6F8E */
bool SSAllocateObject(void)
{
	a1 = SS_Dynamic_Object_RAM;
	SETW(d5, (SS_Dynamic_Object_RAM_End - SS_Dynamic_Object_RAM) / object_size - 1);

	do {
		if (r8(a1 + id) == 0)
			return true;
		a1 += next_object; /* a1=object */
	} while (dbf(&d5));
	return false;
}

/* sub_6FA4 */
bool SSAllocateObjectAfterCurrent(void)
{
	a1 = a0;
	SETW(d5, SS_Dynamic_Object_RAM_End);
	SETW(d5, W(d5) - W(a0));

	SETW(d5, W(d5) >> object_size_bits);
	bool carry = W(d5) < 1;
	SETW(d5, W(d5) - 1);
	if (carry)
		return false;

	do {
		if (r8(a1 + id) == 0)
			return true;
		a1 += next_object;
	} while (dbf(&d5));
	return false;
}

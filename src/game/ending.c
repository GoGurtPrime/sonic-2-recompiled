/*
 * The ending sequence and the credits. s2.asm: EndingSequence, EndgameCredits,
 * EndgameLogoFlash, ObjCA (cut scene), ObjCC (rescue plane trigger), ObjCE
 * (Sonic and Tails jumping off the plane), ObjCF (plane's helixes), ObjCB
 * (background clouds), ObjCD (birds), EndingSequence_LoadCharacterArt,
 * EndingSequence_LoadFlickyArt and ShowCreditsScreen. The tail of
 * ShowCreditsScreen (loc_B272, sub_B29E) is in title_screen.c.
 */
#include "s2.h"

/* FIX: ending_hscroll_clear_overrun - The ending and the credits clear 4 bytes past the end of the horizontal scroll buffer */
/* FIX: ending_birds_priority - The ending's birds overlap the Tornado but appear behind Sonic */

/* endingbird_delay (= objoff_3C): delay before doing the next action */

static bool ObjCD_Main_States_Run(void);

/* ===========================================================================
 * loc_9C7C: */
void EndingSequence(void)
{
	clearRAM(Object_RAM, Object_RAM_End);
	clearRAM(Misc_Variables, Misc_Variables_End);
	clearRAM(Camera_RAM, Camera_RAM_End);

	/* move #$2700,sr */
	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) & 0xBF);
	w16(VDP_control_port, W(d0));

	stopZ80();
	dmaFillVRAM(0, VRAM_Plane_A_Name_Table, VRAM_Plane_Table_Size); /* clear Plane A pattern name table */
	w32(Vscroll_Factor, 0);
	w32(unk_F61A, 0);
	startZ80();

	a6 = VDP_control_port;
	w16(a6, 0x8B03); /* EXT-INT disabled, V scroll by screen, H scroll by line */
	w16(a6, 0x8200 | (VRAM_EndSeq_Plane_A_Name_Table / 0x400));   /* PNT A base: $C000 */
	w16(a6, 0x8400 | (VRAM_EndSeq_Plane_B_Name_Table1 / 0x2000)); /* PNT B base: $E000 */
	w16(a6, 0x8500 | (VRAM_Sprite_Attribute_Table / 0x200));      /* Sprite attribute table base: $F800 */
	w16(a6, 0x9001); /* Scroll table size: 64x32 */
	w16(a6, 0x8004); /* H-INT disabled */
	w16(a6, 0x8720); /* Background palette/color: 2/0 */
	w16(Hint_counter_reserve, 0x8ADF); /* H-INT every 224th scanline */
	w16(a6, r16(Hint_counter_reserve));
	w8(Super_Sonic_flag, 0);
	if (r8(Emerald_count) == 7 && r16(Player_mode) != 2) {
		w8(Super_Sonic_flag, 0xFF);
		w8(Super_Sonic_palette, 0xFF);
		w8(Palette_timer, 0xF);
		w16(Palette_frame, 0x30);
	}
	d0 = 0;
	if (r16(Player_mode) == 2) {
		SETW(d0, W(d0) + 2);
		SETW(d0, W(d0) + 2);
	} else if (r8(Super_Sonic_flag) != 0) {
		SETW(d0, W(d0) + 2);
	}
	w16(Ending_Routine, W(d0));
	EndingSequence_LoadCharacterArt();
	EndingSequence_LoadFlickyArt();
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_EndingFinalTornado), VRAM, WRITE));
	a0 = ArtNem_EndingFinalTornado;
	NemDec();
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_EndingPics), VRAM, WRITE));
	a0 = ArtNem_EndingPics;
	NemDec();
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_EndingMiniTornado), VRAM, WRITE));
	a0 = ArtNem_EndingMiniTornado;
	NemDec();
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_Tornado), VRAM, WRITE));
	a0 = ArtNem_Tornado;
	NemDec();
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_Clouds), VRAM, WRITE));
	a0 = ArtNem_Clouds;
	NemDec();
	w16(Current_ZoneAndAct, death_egg_zone_act_1);
	/* move #$2300,sr */
	d0 = (u32)(s32)(s8)MusID_Ending;
	PlayMusic();
	d1 = 0x0EEE0EEE;
	a1 = Normal_palette;

	d0 = bytesToLcnt(palette_line_size * 4);
	do {
		w32(a1, d1);
		a1 += 4;
	} while (dbf(&d0));

	a1 = Pal_AC7E;
	a2 = Target_palette;

	d0 = bytesToLcnt(palette_line_size * 4);
	do {
		w32(a2, r32(a1));
		a1 += 4;
		a2 += 4;
	} while (dbf(&d0));

	w8(Screen_Shaking_Flag, 0);
	d0 = 0;
	w16(Debug_placement_mode, W(d0));
	w16(Level_Inactive_flag, W(d0));
	w16(Level_frame_counter, W(d0));
	w16(Camera_X_pos, W(d0));
	w16(Camera_Y_pos, W(d0));
	w16(Camera_X_pos_copy, W(d0));
	w16(Camera_Y_pos_copy, W(d0));
	w16(Camera_BG_X_pos, W(d0));
	w16(Camera_BG_Y_pos, 0xC8);
	w32(Vscroll_Factor, d0);
	w8(Horiz_block_crossed_flag_BG, B(d0));
	w8(Verti_block_crossed_flag_BG, B(d0));
	w16(Ending_VInt_Subrout, W(d0));
	w16(Credits_Trigger, W(d0));

	if (fix.ending_hscroll_clear_overrun) {
		clearRAM(Horiz_Scroll_Buf, Horiz_Scroll_Buf + HorizontalScrollBuffer_len);
	} else {
		/* The '+4' shouldn't be here; clearRAM accidentally clears an additional 4 bytes */
		clearRAM(Horiz_Scroll_Buf, Horiz_Scroll_Buf + HorizontalScrollBuffer_len + 4);
	}

	w16(PalCycle_Timer, 0x7FFF);
	a1 = CutScene;
	w8(a1 + id, ObjID_CutScene); /* load objCA (end of game cutscene) at $FFFFB100 */
	w8(a1 + routine, 6);
	w16(a1 + objoff_3C, 0x60);
	w16(a1 + objoff_30, 1);
	if (r16(Ending_Routine) == 4) {
		w16(a1 + objoff_2E, 0x10);
		w16(a1 + objoff_3C, 0x100);
	}
	w8(Vint_routine, VintID_Ending);
	WaitForVint();
	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) | 0x40);
	w16(VDP_control_port, W(d0));
	do {
		w8(Vint_routine, VintID_Ending);
		WaitForVint();
		w16(Level_frame_counter, r16(Level_frame_counter) + 1);
		RandomNumber();
		RunObjects();
		BuildSprites();
		if (r8(Ending_PalCycle_flag) != 0)
			PalCycle_Load();
		EndgameCredits();
	} while (r16(Level_Inactive_flag) == 0);
}

/* sub_9EF4: */
void EndgameCredits(void)
{
	if (r8(Credits_Trigger) == 0)
		return;
	Pal_FadeToBlack();
	a6 = VDP_control_port;
	w16(a6, 0x8004); /* H-INT disabled */
	w16(a6, 0x8200 | (VRAM_EndSeq_Plane_A_Name_Table / 0x400));   /* PNT A base: $C000 */
	w16(a6, 0x8400 | (VRAM_EndSeq_Plane_B_Name_Table1 / 0x2000)); /* PNT B base: $E000 */
	w16(a6, 0x9001); /* Scroll table size: 64x32 */
	w16(a6, 0x9200); /* Disable window */
	w16(a6, 0x8B03); /* EXT-INT disabled, V scroll by screen, H scroll by line */
	w16(a6, 0x8700); /* Background palette/color: 0/0 */
	w8(Water_fullscreen_flag, 0);
	w16(a6, 0x8C81); /* H res 40 cells, no interlace, S/H disabled */
	ClearScreen();

	clearRAM(Object_Display_Lists, Object_Display_Lists_End);
	clearRAM(Object_RAM, Object_RAM_End);
	clearRAM(Misc_Variables, Misc_Variables_End);
	clearRAM(Camera_RAM, Camera_RAM_End);

	w8(Screen_Shaking_Flag, 0);
	d0 = 0;
	w16(Level_Inactive_flag, W(d0));
	w16(Level_frame_counter, W(d0));
	w16(Camera_X_pos, W(d0));
	w16(Camera_Y_pos, W(d0));
	w16(Camera_X_pos_copy, W(d0));
	w16(Camera_Y_pos_copy, W(d0));
	w16(Camera_BG_X_pos, W(d0));
	w16(Camera_BG_Y_pos, W(d0));
	w32(Vscroll_Factor, d0);
	w8(Horiz_block_crossed_flag_BG, B(d0));
	w8(Verti_block_crossed_flag_BG, B(d0));
	w16(Ending_VInt_Subrout, W(d0));
	w16(Credits_Trigger, W(d0));

	if (fix.ending_hscroll_clear_overrun) {
		clearRAM(Horiz_Scroll_Buf, Horiz_Scroll_Buf + HorizontalScrollBuffer_len);
	} else {
		/* The '+4' shouldn't be here; clearRAM accidentally clears an additional 4 bytes */
		clearRAM(Horiz_Scroll_Buf, Horiz_Scroll_Buf + HorizontalScrollBuffer_len + 4);
	}

	d0 = (u32)(s32)(s8)MusID_Credits;
	PlaySound();
	w16(Target_palette, 0);
	w16(Target_palette + 0xC, 0xEEE);
	w16(Target_palette_line2 + 0xC, 0xEE);
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_CreditText_CredScr), VRAM, WRITE));
	a0 = ArtNem_CreditText;
	NemDec();
	w16(CreditsScreenIndex, 0);
	do {
		ClearScreen();
		ShowCreditsScreen();
		Pal_FadeFromBlack();

		/* Each slide of the credits is displayed for $18E frames at 60 FPS,
		 * or $144 frames at 50 FPS. (See the disassembly for how to
		 * calculate new duration values.) */
		SETW(d0, 0x18E);
		if (r8(Graphics_Flags) & (1 << 6))
			SETW(d0, 0x144);

		do {
			w8(Vint_routine, VintID_Ending);
			WaitForVint();
		} while (dbf(&d0));

		Pal_FadeToBlack();
		a1 = off_B2CA;
		w16(CreditsScreenIndex, r16(CreditsScreenIndex) + 1);
		SETW(d0, r16(CreditsScreenIndex));
		SETW(d0, W(d0) << 2);
		d0 = r32(a1 + EXT16(W(d0)));
	} while ((s32)d0 >= 0);
	Pal_FadeToBlack();
	ClearScreen();
	w32(VDP_control_port, vdpComm(0x0000, VRAM, WRITE));
	a0 = ArtNem_EndingTitle;
	NemDec();
	a0 = MapEng_EndGameLogo;
	a1 = Chunk_Table;
	SETW(d0, 0);
	EniDec();
	a1 = Chunk_Table;
	d0 = vdpComm(VRAM_Plane_A_Name_Table + planeLoc(64, 12, 11), VRAM, WRITE);
	d1 = 16 - 1;
	d2 = 6 - 1;
	PlaneMapToVRAM_H40();
	w16(CreditsScreenIndex, 0);
	EndgameLogoFlash();

	SETW(d0, 0x3B);
	do {
		w8(Vint_routine, VintID_Ending);
		WaitForVint();
	} while (dbf(&d0));

	SETW(d6, 0x257);
	do {
		w8(Vint_routine, VintID_Ending);
		WaitForVint();
		w16(CreditsScreenIndex, r16(CreditsScreenIndex) + 1);
		EndgameLogoFlash();
		if (r16(CreditsScreenIndex) < 0x5E)
			continue; /* the dbf is skipped: d6 does not count down */
		SETB(d1, r8(Ctrl_1_Press));
		SETB(d1, B(d1) & (button_B_mask | button_C_mask | button_A_mask | button_start_mask));
		if (B(d1) != 0)
			break;
		if (!dbf(&d6))
			break;
	} while (1);
	w8(Level_Inactive_flag, 0xFF);
	w8(Game_Mode, GameModeID_SegaScreen); /* => SegaScreen */
}

/* sub_A0C0: */
void EndgameLogoFlash(void)
{
	a2 = Normal_palette + 2;
	SETW(d0, r16(CreditsScreenIndex));
	if (W(d0) >= 0x24)
		return;
	if (d0 & 1)
		return;
	SETW(d0, W(d0) >> 1);
	SETB(d0, r8(byte_A0EC + EXT16(W(d0))));
	d0 = (u32)W(d0) * 0x18;
	a1 = pal_A0FE + EXT16(W(d0));

	d0 = 5;
	do {
		w32(a2, r32(a1));
		a1 += 4;
		a2 += 4;
	} while (dbf(&d0));
}

/* ===========================================================================
 * ----------------------------------------------------------------------------
 * Object CA - Cut scene at end of game
 * ----------------------------------------------------------------------------
 * Sprite_A1D6: */
void ObjCA(void)
{
	w16(a0 + objoff_32, r16(a0 + objoff_32) + 1);
	/* Branch if Tails... */
	if (r16(Ending_Routine) != 4) {
		/* ...and branch if not Super Sonic, making the first check redundant.
		 * Was Sonic's ending originally *always* going to feature Super Sonic? */
		if (r16(Ending_Routine) == 2) {
			w8(Super_Sonic_flag, 0xFF);
			w16(Ring_count, 0x100);
			w8(Super_Sonic_palette, 0xFF);
		}
	}
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjCA_Index + W(d0)));
	switch (W(d0)) {
	case 0x0: ObjCA_Init(); break;
	case 0x2: loc_A240(); break;
	case 0x4: loc_A24E(); break;
	case 0x6: loc_A240(); break;
	case 0x8: loc_A256(); break;
	case 0xA: loc_A30A(); break;
	case 0xC: loc_A34C(); break;
	case 0xE: loc_A38E(); break;
	default: not_yet_fatal("ObjCA: bad routine"); break;
	}
}

/* loc_A218: */
void ObjCA_Init(void)
{
	d0 = 4;
	SETW(d1, 0x180);
	if (r8(Graphics_Flags) & (1 << 6))
		SETW(d1, 0x100);
	sub_A22A();
}

void sub_A22A(void)
{
	a1 = EndSeqPaletteChanger;
	w8(a1 + id, ObjID_TtlScrPalChanger); /* load objC9 (palette change handler) at $FFFFB0C0 */
	w8(a1 + subtype, B(d0));
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + objoff_3C, W(d1));
}

void loc_A240(void)
{
	w16(a0 + objoff_3C, r16(a0 + objoff_3C) - 1);
	if ((s16)r16(a0 + objoff_3C) >= 0)
		return;
	w8(a0 + routine, r8(a0 + routine) + 2);
}

void loc_A24E(void)
{
	d0 = 6;
	SETW(d1, 0x80);
	sub_A22A();
}

void loc_A256(void)
{
	SETW(d0, r16(a0 + objoff_2E));
	if (W(d0) < 0x10) {
		u32 saved_a0;

		w16(a0 + objoff_2E, r16(a0 + objoff_2E) + 4);
		w8(a0 + routine, 0);
		saved_a0 = a0;
		a0 = r32(off_A29C + EXT16(W(d0)));
		a1 = Chunk_Table;
		SETW(d0, make_art_tile(ArtTile_ArtNem_EndingPics, 0, 0));
		EniDec();
		/* move #$2700,sr */
		a1 = Chunk_Table;
		d0 = vdpComm(VRAM_Plane_A_Name_Table + planeLoc(64, 14, 8), VRAM, WRITE);
		d1 = 12 - 1;
		d2 = 9 - 1;
		PlaneMapToVRAM_H40();
		/* move #$2300,sr */
		a0 = saved_a0; /* load 0bj address */
		return;
	}

	w16(Ending_VInt_Subrout, 2);
	w8(Control_Locked, 0xFF);
	w8(Ending_PalCycle_flag, 0xFF);
	a1 = MainCharacter; /* a1=character */
	SETW(d0, r16(Ending_Routine));
	{
		u16 state = W(d0);
		SETW(d0, r16(ObjCA_State5_States + EXT16(state)));
		switch (state) {
		case 0: loc_A2E0(); break;
		case 2: loc_A2EE(); break;
		case 4: loc_A2F2(); break;
		default: not_yet_fatal("ObjCA_State5_States: bad Ending_Routine"); break;
		}
	}
	SETW(d1, 0x80);
	sub_A22A();
	w16(a0 + objoff_3C, 0x40);
}

void loc_A2E0(void)
{
	d0 = 8;
	w8(a1 + id, ObjID_Sonic); /* load Sonic object */
	w8(a1 + obj_control, 0x81);
}

void loc_A2EE(void)
{
	d0 = 0xC;
	w8(a1 + id, ObjID_Sonic); /* load Sonic object */
	w8(a1 + obj_control, 0x81);
}

void loc_A2F2(void)
{
	d0 = 0xE;
	w8(a1 + id, ObjID_Tails); /* load Tails object */
	w8(a1 + obj_control, 0x81);
	w8(Tails_Tails_Cutscene + id, ObjID_TailsTails); /* load Obj05 (Tails' tails) at $FFFFB080 */
	w16(Tails_Tails_Cutscene + parent, (u16)a1);
}

void loc_A30A(void)
{
	w16(a0 + objoff_3C, r16(a0 + objoff_3C) - 1);
	if ((s16)r16(a0 + objoff_3C) < 0) {
		d0 = 0xA;
		SETW(d1, 0x80);
		sub_A22A();
		w16(a0 + objoff_3C, 0xC0);
	}
	a1 = MainCharacter; /* a1=character */
	w8(a1 + anim, AniIDSonAni_Float2);
	w16(a1 + x_pos, 0xA0);
	w16(a1 + y_pos, 0x50);
	if (r16(Ending_Routine) != 2)
		return;
	w8(a1 + anim, AniIDSonAni_Walk);
	w16(a1 + inertia, 0x1000);
}

void loc_A34C(void)
{
	w16(a0 + objoff_3C, r16(a0 + objoff_3C) - 1);
	if ((s16)r16(a0 + objoff_3C) >= 0) {
		d4 = 0;
		d5 = 0;
		w16(Camera_X_pos_diff, 0);
		w16(Camera_Y_pos_diff, 0x100);
		SwScrl_DEZ();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + objoff_3C, 0x100);
	if (r16(Ending_Routine) != 4)
		return;
	w16(a0 + objoff_3C, 0x880);
	if (!(r8(Graphics_Flags) & (1 << 6)))
		return;
	w16(a0 + objoff_3C, 0x660);
	/* return_A38C: */
}

void loc_A38E(void)
{
	if (r8(Graphics_Flags) & (1 << 6)) {
		if (r16(a0 + objoff_32) == 0xE40) {
			loc_A3BE();
			return;
		}
	} else {
		if (r16(a0 + objoff_32) == 0x1140) {
			loc_A3BE();
			return;
		}
	}
	w16(a0 + objoff_3C, r16(a0 + objoff_3C) - 1);
	if (r16(a0 + objoff_3C) == 0) {
		a2 = ChildObject_AD62;
		LoadChildObject();
	}
	loc_AB9C();
}

void loc_A3BE(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(Credits_Trigger, 0xFF);
}

/* ===========================================================================
 * ----------------------------------------------------------------------------
 * Object CC - Trigger for rescue plane and birds from ending sequence
 * ----------------------------------------------------------------------------
 * Sprite_A3C8: */
void ObjCC(void)
{
	ObjB2_Animate_Pilot();
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjCC_Index + W(d0)));
	switch (W(d0)) {
	case 0: ObjCC_Init(); break;
	case 2: ObjCC_Main(); break;
	default: not_yet_fatal("ObjCC: bad routine"); break;
	}
}

/* loc_A3DE: */
void ObjCC_Init(void)
{
	u32 saved_a0;

	a1 = ObjB2_SubObjData;
	LoadSubObject_Part3();
	if (r16(Player_mode) == 2) {
		w8(a0 + mapping_frame, 4);
		w8(a0 + anim, 1);
	}
	w16(a0 + x_pos, (u16)-0x10);
	w16(a0 + y_pos, 0xC0);
	w16(a0 + x_vel, 0x100);
	w16(a0 + y_vel, (u16)-0x80);
	w8(a0 + objoff_35, 0x14);
	w8(a0 + priority, 3);
	w16(Ending_VInt_Subrout, 4);
	saved_a0 = a0;
	a0 = MapEng_EndingTailsPlane;
	if (r16(Ending_Routine) == 4)
		a0 = MapEng_EndingSonicPlane;
	a1 = Chunk_Table;
	SETW(d0, make_art_tile(ArtTile_ArtNem_EndingFinalTornado, 0, 1));
	EniDec();
	a0 = saved_a0; /* load 0bj address */
	w16(Normal_palette_line3, 0xC00);
	DisplaySprite();
}

/* loc_A456: */
void ObjCC_Main(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(ObjCC_State2_States + W(d0)));
	switch (W(d0)) {
	case 0x0: loc_A474(); break;
	case 0x2: loc_A4B6(); break;
	case 0x4: loc_A5A6(); break;
	case 0x6: loc_A6C6(); break;
	case 0x8: loc_A7DE(); break;
	case 0xA: loc_A83E(); break;
	default: not_yet_fatal("ObjCC_Main: bad routine_secondary"); break;
	}
	DisplaySprite();
}

/* The anonymous '-' label inside loc_A474 that the plane's states end at. */
static void ObjCC_AnimatePlane(void)
{
	a1 = Ani_objB2_a;
	AnimateSprite();
}

void loc_A474(void)
{
	if (r16(a0 + x_pos) != 0xA0) {
		ObjectMove();
		ObjCC_AnimatePlane();
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_3C, 0x480);
	if (r8(Graphics_Flags) & (1 << 6))
		w16(a0 + objoff_3C, 0x3D0);
	w16(a0 + objoff_32, 0x40);
	w8(CutScene + objoff_34, 0xFF);
	w16(a0 + x_vel, 0);
	w16(a0 + y_vel, 0);
	ObjCC_AnimatePlane();
}

void loc_A4B6(void)
{
	sub_ABBA();
	sub_A524();
	w16(a0 + objoff_3C, r16(a0 + objoff_3C) - 1);
	if ((s16)r16(a0 + objoff_3C) >= 0) {
		ObjCC_AnimatePlane();
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_3C, 2);
	w16(a0 + objoff_32, 0);
	w8(a0 + mapping_frame, 0);
	if (r16(Ending_Routine) != 2) {
		w8(a0 + mapping_frame, 7);
		if (r16(Ending_Routine) == 4)
			w8(a0 + mapping_frame, 0x18);
	}
	w8(a0 + anim, 0);
	w8(a0 + anim_frame, 0);
	w8(a0 + anim_frame_duration, 0);
	w32(a0 + mappings, ObjCF_MapUnc_ADA2);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 0, 0));
	Adjust2PArtPointer();
	w16(a0 + x_pos, r16(a0 + x_pos) - 0x14);
	w16(a0 + y_pos, r16(a0 + y_pos) + 0x14);
	sub_A58C();
}

void sub_A524(void)
{
	u16 state;

	a1 = MainCharacter; /* a1=character */
	SETW(d0, r16(Ending_Routine));
	state = W(d0);
	SETW(d0, r16(off_A534 + EXT16(state)));
	switch (state) {
	case 0: loc_A53A(); break;
	case 2: loc_A55C(); break;
	case 4: loc_A582(); break;
	default: not_yet_fatal("sub_A524: bad Ending_Routine"); break;
	}
}

/* The anonymous '-' label inside loc_A53A, shared with loc_A582. */
static void loc_A53A_SetCharacter(void)
{
	w16(a1 + y_pos, W(d0));
	w16(a1 + x_pos, r16(a0 + x_pos));
	w32(a1 + mapping_frame, (1u << 24) | (0 << 16) | (AniIDSonAni_Wait << 8) | (AniIDSonAni_Wait << 0));
	w16(a1 + anim_frame_duration, 0x100);
}

void loc_A53A(void)
{
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - 0x1C);
	loc_A53A_SetCharacter();
}

void loc_A55C(void)
{
	if (r16(a0 + objoff_32) != 0) {
		w16(a0 + objoff_32, r16(a0 + objoff_32) - 1);
		w32(a1 + x_pos, r32(a1 + x_pos) + 0x8000);
		w16(a1 + y_pos, r16(a1 + y_pos) + 1);
		return;
	}
	w16(a1 + x_pos, 0xC0);
	w16(a1 + y_pos, 0x90);
}

void loc_A582(void)
{
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - 0x18);
	loc_A53A_SetCharacter();
}

void sub_A58C(void)
{
	if (r8(Super_Sonic_flag) != 0)
		return; /* return_A38C */
	loc_A594();
}

void loc_A594(void)
{
	a1 = MainCharacter; /* a1=character */
	w16(a1 + x_pos, 0x200);
	w16(a1 + y_pos, 0);
}

void loc_A5A6(void)
{
	sub_A58C();
	w16(a0 + objoff_3C, r16(a0 + objoff_3C) - 1);
	if ((s16)r16(a0 + objoff_3C) >= 0)
		return;
	w16(a0 + objoff_3C, 2);
	SETW(d0, r16(a0 + objoff_32));
	if (W(d0) < 0x1C) {
		w16(a0 + objoff_32, r16(a0 + objoff_32) + 1);
		SETW(d1, r16(Ending_Routine));
		SETW(d1, r16(off_A5FC + EXT16(W(d1))));
		a1 = off_A5FC + EXT16(W(d1));
		w8(a0 + mapping_frame, r8(a1 + EXT16(W(d0))));
		SETW(d0, W(d0) + W(d0));
		SETW(d0, W(d0) + W(d0));
		d1 = r32(word_A656 + EXT16(W(d0)));
		w16(a0 + y_pos, W(d1));
		d1 = d1 << 16 | d1 >> 16;
		w16(a0 + x_pos, W(d1));
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_3C, 0x60);
	w8(a0 + objoff_31, 0);
	w16(a0 + objoff_32, 0);
}

void loc_A6C6(void)
{
	w16(a0 + objoff_3C, r16(a0 + objoff_3C) - 1);
	if ((s16)r16(a0 + objoff_3C) < 0) {
		loc_A720();
		return;
	}
	if (r8(Super_Sonic_flag) == 0)
		return;
	w8(a0 + objoff_31, r8(a0 + objoff_31) - 1);
	if ((s8)r8(a0 + objoff_31) >= 0)
		return;
	w8(a0 + objoff_31, r8(a0 + objoff_31) + 3);
	SETW(d0, r16(a0 + objoff_32));
	w16(a0 + objoff_32, r16(a0 + objoff_32) + 4);
	if (W(d0) >= 0x78)
		return;
	if (W(d0) >= 0xC) {
		loc_A594();
		d1 = r32(word_A766 + EXT16(W(d0)));
		w16(a0 + y_pos, W(d1));
		d1 = d1 << 16 | d1 >> 16;
		w16(a0 + x_pos, W(d1));
		SETW(d0, W(d0) >> 2);
		w8(a0 + mapping_frame, r8(byte_A748 + EXT16(W(d0))));
		return;
	}
	d0 = r32(word_A766 + EXT16(W(d0)));
	a1 = MainCharacter; /* a1=character */
	w16(a1 + y_pos, W(d0));
	d0 = d0 << 16 | d0 >> 16;
	w16(a1 + x_pos, W(d0));
}

void loc_A720(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_3C, 0);
	w16(a0 + objoff_32, 0);
	a2 = ChildObject_AD6E;
	LoadChildObject();
	if (r8(Super_Sonic_flag) != 0)
		return; /* return_A38C */
	a2 = ChildObject_AD6A;
	LoadChildObject();
}

void loc_A7DE(void)
{
	loc_A594();
	w16(a0 + objoff_3C, r16(a0 + objoff_3C) - 1);
	if ((s16)r16(a0 + objoff_3C) >= 0)
		return;
	w16(a0 + objoff_3C, 2);
	SETW(d0, r16(a0 + objoff_32));
	if (W(d0) < 0x1C) {
		w16(a0 + objoff_32, r16(a0 + objoff_32) + 4);
		a1 = word_A822 + EXT16(W(d0));
		SETW(d0, r16(a1));
		a1 += 2;
		w16(Horiz_Scroll_Buf, r16(Horiz_Scroll_Buf) + W(d0));
		SETW(d0, r16(a1));
		a1 += 2;
		w16(Vscroll_Factor_FG, r16(Vscroll_Factor_FG) + W(d0));
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + status, r8(a0 + status) | (1 << status_npc_p1_standing));
	w8(a0 + objoff_31, 0);
	w16(a0 + objoff_32, 0);
}

void loc_A83E(void)
{
	if (r8(Super_Sonic_flag) == 0)
		return; /* return_A38C */
	w8(a0 + mapping_frame, 0x17);
	w8(a0 + objoff_31, r8(a0 + objoff_31) - 1);
	if ((s8)r8(a0 + objoff_31) >= 0)
		return;
	w8(a0 + objoff_31, r8(a0 + objoff_31) + 3);
	SETW(d0, r16(a0 + objoff_32));
	if (W(d0) >= 0x20)
		return;
	w16(a0 + objoff_32, r16(a0 + objoff_32) + 4);
	d1 = r32(word_A874 + EXT16(W(d0)));
	w16(a0 + y_pos, W(d1));
	d1 = d1 << 16 | d1 >> 16;
	w16(a0 + x_pos, W(d1));
}

/* ===========================================================================
 * ----------------------------------------------------------------------------
 * Object CE - Sonic and Tails jumping off the plane from ending sequence
 * ----------------------------------------------------------------------------
 * Sprite_A894: */
void ObjCE(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjCE_Index + W(d0)));
	switch (W(d0)) {
	case 0: ObjCE_Init(); break;
	case 2: loc_A902(); break;
	case 4: loc_A936(); break;
	case 6: DisplaySprite(); break; /* BranchTo_JmpTo5_DisplaySprite */
	default: not_yet_fatal("ObjCE: bad routine"); break;
	}
}

/* loc_A8AA: */
void ObjCE_Init(void)
{
	a1 = ObjB3_SubObjData;
	LoadSubObject_Part3();
	w32(a0 + mappings, ObjCF_MapUnc_ADA2);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 0, 1));
	w8(a0 + priority, 1);
	Adjust2PArtPointer();
	w8(a0 + mapping_frame, 0xC);
	if (r16(Ending_Routine) == 4) {
		w8(a0 + mapping_frame, 0xF);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 1, 1));
	}
	SETW(d0, 0xE8);
	w16(a0 + x_pos, W(d0));
	w16(a0 + objoff_30, W(d0));
	SETW(d0, 0x118);
	w16(a0 + y_pos, W(d0));
	w16(a0 + objoff_32, W(d0));
}

void loc_A902(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (!(r8(a1 + status) & (1 << status_npc_p1_standing))) {
		loc_A90E();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + objoff_3C, 0);
	DisplaySprite();
}

void loc_A90E(void)
{
	SETW(d0, r16(a0 + objoff_30));
	SETW(d0, W(d0) + r16(Horiz_Scroll_Buf));
	w16(a0 + x_pos, W(d0));
	SETW(d0, r16(a0 + objoff_32));
	SETW(d0, W(d0) - r16(Vscroll_Factor_FG));
	w16(a0 + y_pos, W(d0));

	/* BranchTo_JmpTo5_DisplaySprite */
	DisplaySprite();
}

void loc_A936(void)
{
	w16(a0 + objoff_3C, r16(a0 + objoff_3C) - 1);
	if ((s16)r16(a0 + objoff_3C) >= 0) {
		DisplaySprite(); /* BranchTo2_JmpTo5_DisplaySprite */
		return;
	}
	w16(a0 + objoff_3C, 4);
	SETW(d0, r16(a0 + objoff_34));
	if (W(d0) < 4) {
		w16(a0 + objoff_34, r16(a0 + objoff_34) + 2);
		a1 = byte_A980 + EXT16(W(d0));
		if (r16(Ending_Routine) == 2)
			a1 = byte_A984 + EXT16(W(d0));
		SETB(d0, r8(a1));
		a1 += 1;
		SETW(d0, EXT8(B(d0)));
		w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
		SETB(d0, r8(a1));
		a1 += 1;
		SETW(d0, EXT8(B(d0)));
		w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);

		/* BranchTo2_JmpTo5_DisplaySprite */
		DisplaySprite();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	DisplaySprite();
}

/* ===========================================================================
 * ----------------------------------------------------------------------------
 * Object CF - "Plane's helixes" from ending sequence
 * ----------------------------------------------------------------------------
 * Sprite_A988: */
void ObjCF(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjCF_Index + W(d0)));
	switch (W(d0)) {
	case 0: ObjCF_Init(); break;
	case 2: ObjCF_Animate(); break;
	default: not_yet_fatal("ObjCF: bad routine"); break;
	}
}

/* loc_A99A: */
void ObjCF_Init(void)
{
	a1 = ObjB3_SubObjData;
	LoadSubObject_Part3();
	w32(a0 + mappings, ObjCF_MapUnc_ADA2);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 0, 1));
	w8(a0 + priority, 3);
	Adjust2PArtPointer();
	w8(a0 + mapping_frame, 5);
	w8(a0 + anim, 2);
	SETW(d0, 0x10F);
	w16(a0 + x_pos, W(d0));
	w16(a0 + objoff_30, W(d0));
	SETW(d0, 0x15E);
	w16(a0 + y_pos, W(d0));
	w16(a0 + objoff_32, W(d0));
}

/* loc_A9E4: */
void ObjCF_Animate(void)
{
	a1 = Ani_objCF;
	AnimateSprite();
	loc_A90E();
}

/* ===========================================================================
 * ----------------------------------------------------------------------------
 * Object CB - Background clouds from ending sequence
 * ----------------------------------------------------------------------------
 * Sprite_A9F2: */
void ObjCB(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjCB_Index + W(d0)));
	switch (W(d0)) {
	case 0: ObjCB_Init(); break;
	case 2: loc_AA76(); break;
	case 4: loc_AA8A(); break;
	default: not_yet_fatal("ObjCB: bad routine"); break;
	}
}

/* loc_AA06: */
void ObjCB_Init(void)
{
	a1 = ObjB3_SubObjData;
	LoadSubObject_Part3();
	SETW(d0, r16(a0 + art_tile));
	SETW(d0, W(d0) & 0x1FFF);
	SETW(d0, W(d0) | palette_mask);
	w16(a0 + art_tile, W(d0));
	w8(a0 + width_pixels, 96 / 2);
	d0 = r32(RNG_seed);
	d0 = d0 >> 1 | d0 << 31;
	w32(RNG_seed, d0);
	SETW(d1, W(d0));
	SETW(d0, W(d0) & 3);
	w8(a0 + mapping_frame, r8(ObjCB_Frames + EXT16(W(d0))));
	SETW(d0, W(d0) + W(d0));
	w16(a0 + y_vel, r16(ObjCB_YSpeeds + EXT16(W(d0))));
	if (r8(CutScene + 0x34) != 0) {
		SETW(d1, W(d1) & 0xFF);
		w16(a0 + y_pos, W(d1));
		w16(a0 + x_pos, 0x150);
		return;
	}
	SETW(d1, W(d1) & 0x1FF);
	w16(a0 + x_pos, W(d1));
	w16(a0 + y_pos, 0x100);
}

void loc_AA76(void)
{
	if (r8(CutScene + objoff_34) != 0) {
		w8(a0 + routine, r8(a0 + routine) + 2);
		w16(a0 + x_vel, r16(a0 + y_vel));
		w16(a0 + y_vel, 0);
	}
	loc_AA8A();
}

void loc_AA8A(void)
{
	ObjectMove();
	if (r8(CutScene + objoff_34) != 0) {
		if ((s16)r16(a0 + x_pos) < -0x20) {
			DeleteObject();
			return;
		}
		DisplaySprite();
		return;
	}
	if ((s16)r16(a0 + y_pos) < 0) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* ===========================================================================
 * ----------------------------------------------------------------------------
 * Object CD - Birds from ending sequence
 * ----------------------------------------------------------------------------
 * Sprite_AAAE: */
void ObjCD(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjCD_Index + W(d0)));
	switch (W(d0)) {
	case 0: ObjCD_Init(); break;
	case 2: ObjCD_Main(); break;
	default: not_yet_fatal("ObjCD: bad routine"); break;
	}
}

/* loc_AAC0: */
void ObjCD_Init(void)
{
	a1 = ObjCD_SubObjData;
	LoadSubObject_Part3();
	if (fix.ending_birds_priority) {
		/* The sub-object data should use priority 1, not 2. As-is, it
		 * causes the birds to overlap the Tornado but appear behind Sonic.
		 * (The data stays in ROM, so the value is corrected here.) */
		w8(a0 + priority, 1);
	}
	d0 = r32(RNG_seed);
	d0 = d0 >> 3 | d0 << 29;
	w32(RNG_seed, d0);
	d1 = d0;
	SETW(d0, W(d0) & 0x7F);
	SETW(d2, (u16)-0xA0);
	SETW(d2, W(d2) + W(d0));
	w16(a0 + x_pos, W(d2));
	d1 = d1 >> 3 | d1 << 29;
	SETW(d1, W(d1) & 0xFF);
	d2 = 8;
	SETW(d2, W(d2) + W(d1));
	w16(a0 + y_pos, W(d2));
	w16(a0 + x_vel, 0x100);
	d0 = 0x20;
	if (W(d1) >= 0x20)
		SETW(d0, -W(d0));
	w16(a0 + y_vel, W(d0));
	w16(a0 + endingbird_delay, 0xC0);
}

/* loc_AB0E: */
void ObjCD_Main(void)
{
	if (ObjCD_Main_States_Run())
		return; /* loc_AB8E popped the return address and deleted the bird */
	ObjectMove();
	a1 = Ani_objCD;
	AnimateSprite();
	DisplaySprite();
}

/* The jump through ObjCD_Main_States. Returns true when the state removed
 * its return address from the stack (addq.w #4,sp in loc_AB8E). */
static bool ObjCD_Main_States_Run(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(ObjCD_Main_States + W(d0)));
	switch (W(d0)) {
	case 0: loc_AB34(); return false;
	case 2: loc_AB5C(); return false;
	case 4: return loc_AB8E();
	default: not_yet_fatal("ObjCD_Main: bad routine_secondary"); return true;
	}
}

void loc_AB34(void)
{
	w16(a0 + endingbird_delay, r16(a0 + endingbird_delay) - 1);
	if ((s16)r16(a0 + endingbird_delay) >= 0)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2E, r16(a0 + y_vel));
	w16(a0 + x_vel, 0);
	w16(a0 + objoff_32, r16(a0 + y_pos));
	w16(a0 + y_vel, 0x80);
	w16(a0 + endingbird_delay, 0x180);
}

void loc_AB5C(void)
{
	w16(a0 + endingbird_delay, r16(a0 + endingbird_delay) - 1);
	if ((s16)r16(a0 + endingbird_delay) >= 0) {
		SETW(d0, r16(a0 + y_pos));
		d1 = (u32)-4;
		if (W(d0) < r16(a0 + objoff_32))
			SETW(d1, -W(d1));
		w16(a0 + y_vel, r16(a0 + y_vel) + W(d1));
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + x_vel, (u16)-0x100);
	w16(a0 + y_vel, r16(a0 + objoff_2E));
	w16(a0 + endingbird_delay, 0xC0);
}

/* Returns true when the bird was deleted: the original removes ObjCD_Main's
 * return address from the stack, so the caller must return at once. */
bool loc_AB8E(void)
{
	w16(a0 + endingbird_delay, r16(a0 + endingbird_delay) - 1);
	if ((s16)r16(a0 + endingbird_delay) >= 0)
		return false;
	/* addq.w #4,sp */
	DeleteObject();
	return true;
}

void loc_AB9C(void)
{
	w16(a0 + objoff_30, r16(a0 + objoff_30) - 1);
	if ((s16)r16(a0 + objoff_30) >= 0)
		return;
	d0 = r32(RNG_seed);
	SETW(d0, W(d0) & 0x1F);
	w16(a0 + objoff_30, W(d0));
	a2 = ChildObject_AD5E;
	LoadChildObject();
}

void sub_ABBA(void)
{
	w16(a0 + objoff_30, r16(a0 + objoff_30) - 1);
	if ((s16)r16(a0 + objoff_30) >= 0)
		return;
	if (r8(a0 + objoff_35) == 0)
		return;
	w8(a0 + objoff_35, r8(a0 + objoff_35) - 1);
	d0 = r32(RNG_seed);
	SETW(d0, W(d0) & 0xF);
	w16(a0 + objoff_30, W(d0));
	a2 = ChildObject_AD66;
	LoadChildObject();
}

/* sub_ABE2: */
void EndingSequence_LoadCharacterArt(void)
{
	u16 state;

	SETW(d0, r16(Ending_Routine));
	state = W(d0);
	SETW(d0, r16(EndingSequence_LoadCharacterArt_Characters + EXT16(state)));
	switch (state) {
	case 0: EndingSequence_LoadCharacterArt_Sonic(); break;
	case 2: EndingSequence_LoadCharacterArt_SuperSonic(); break;
	case 4: EndingSequence_LoadCharacterArt_Tails(); break;
	default: not_yet_fatal("EndingSequence_LoadCharacterArt: bad Ending_Routine"); break;
	}
}

/* loc_ABF4: */
void EndingSequence_LoadCharacterArt_Sonic(void)
{
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_EndingCharacter), VRAM, WRITE));
	a0 = ArtNem_EndingSonic;
	NemDec();
}

/* loc_AC08: */
void EndingSequence_LoadCharacterArt_SuperSonic(void)
{
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_EndingCharacter), VRAM, WRITE));
	a0 = ArtNem_EndingSuperSonic;
	NemDec();
}

/* loc_AC1C: */
void EndingSequence_LoadCharacterArt_Tails(void)
{
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_EndingCharacter), VRAM, WRITE));
	a0 = ArtNem_EndingTails;
	NemDec();
}

/* sub_AC30: */
void EndingSequence_LoadFlickyArt(void)
{
	u16 state;

	SETW(d0, r16(Ending_Routine));
	state = W(d0);
	SETW(d0, r16(EndingSequence_LoadFlickyArt_Flickies + EXT16(state)));
	switch (state) {
	case 0: EndingSequence_LoadFlickyArt_Flicky(); break;
	case 2: EndingSequence_LoadFlickyArt_Eagle(); break;
	case 4: EndingSequence_LoadFlickyArt_Chicken(); break;
	default: not_yet_fatal("EndingSequence_LoadFlickyArt: bad Ending_Routine"); break;
	}
}

/* loc_AC42: */
void EndingSequence_LoadFlickyArt_Flicky(void)
{
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_Animal_2), VRAM, WRITE));
	a0 = ArtNem_Flicky;
	NemDec();
}

/* loc_AC56: */
void EndingSequence_LoadFlickyArt_Eagle(void)
{
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_Animal_2), VRAM, WRITE));
	a0 = ArtNem_Eagle;
	NemDec();
}

/* loc_AC6A: */
void EndingSequence_LoadFlickyArt_Chicken(void)
{
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_Animal_2), VRAM, WRITE));
	a0 = ArtNem_Chicken;
	NemDec();
}

/* sub_B262: */
void ShowCreditsScreen(void)
{
	a1 = off_B2CA;
	SETW(d0, r16(CreditsScreenIndex));
	SETW(d0, W(d0) << 2);
	d0 = r32(a1 + EXT16(W(d0)));
	a1 = d0;
	loc_B272();
}

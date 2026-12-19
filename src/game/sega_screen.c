/*
 * The SEGA logo screen. s2.asm: SegaScreen (loc_37B8) and SegaScr_VInt.
 *
 * Not translated yet: the screen's two objects (ObjB0, Sonic running across
 * and leaving the streaks; ObjB1, the cover over the trademark symbol) and
 * the object system they run on. Until then the screen loads and displays
 * but nothing moves, and it never advances to the title screen.
 */
#include "s2.h"

static void loc_3A710(void);
static void loc_3A742(void);

/* loc_37B8: */
void SegaScreen(void)
{
	SETB(d0, MusID_Stop);
	PlayMusic(); /* stop music */
	ClearPLC();
	Pal_FadeToBlack();

	clearRAM(Misc_Variables, Misc_Variables_End);

	clearRAM(Object_RAM, Object_RAM_End); /* fill object RAM with 0 */

	a6 = VDP_control_port;
	w16(a6, 0x8004); /* H-INT disabled */
	w16(a6, 0x8200 | (VRAM_SegaScr_Plane_A_Name_Table / 0x400));  /* PNT A base: $C000 */
	w16(a6, 0x8400 | (VRAM_SegaScr_Plane_B_Name_Table / 0x2000)); /* PNT B base: $A000 */
	w16(a6, 0x8700); /* Background palette/color: 0/0 */
	w16(a6, 0x8B03); /* EXT-INT disabled, V scroll by screen, H scroll by line */
	w16(a6, 0x8C81); /* H res 40 cells, no interlace, S/H disabled */
	w16(a6, 0x9003); /* Scroll table size: 128x32 ($2000 bytes) */
	w8(Water_fullscreen_flag, 0);
	w16(Two_player_mode, 0);
	/* move #$2700,sr */
	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) & 0xBF);
	w16(VDP_control_port, W(d0));
	ClearScreen();

	dmaFillVRAM(0, VRAM_SegaScr_Plane_A_Name_Table, VRAM_SegaScr_Plane_Table_Size); /* clear Plane A pattern name table */

	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_Sega_Logo), VRAM, WRITE));
	a0 = ArtNem_SEGA;
	NemDec();

	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_Trails), VRAM, WRITE));
	a0 = ArtNem_IntroTrails;
	NemDec();

	/* This gets overwritten by the upscaled Sonic sprite. This may have
	 * been used to test the Sega screen before the sprite upscaling logic
	 * was added. */
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtUnc_Giant_Sonic), VRAM, WRITE));
	a0 = ArtNem_SilverSonic;
	NemDec();

	a1 = Chunk_Table;
	a0 = MapEng_SEGA;
	SETW(d0, make_art_tile(ArtTile_VRAM_Start, 0, 0));
	EniDec();

	a1 = Chunk_Table;
	d0 = vdpComm(VRAM_SegaScr_Plane_B_Name_Table, VRAM, WRITE);
	d1 = 40 - 1; /* 40 cells wide */
	d2 = 28 - 1; /* 28 cells tall */
	PlaneMapToVRAM_H80_Sega();

	if ((s8)r8(Graphics_Flags) >= 0) { /* are we on a Japanese Mega Drive? if not, branch */
		/* load an extra sprite to hide the TM (trademark) symbol on the SEGA screen */
		a1 = SegaHideTM;
		w8(a1 + id, ObjID_SegaHideTM); /* load objB1 at $FFFFB080 */
		w8(a1 + subtype, 0x4E);        /* <== ObjB1_SubObjData */
	}

	/* loc_38CE: SegaScreen_Contin: */
	d0 = PalID_SEGA;
	PalLoad_Now();
	w16(PalCycle_Frame, (u16)-0xA);
	w16(PalCycle_Timer, 0);
	w16(SegaScr_VInt_Subrout, 0);
	w16(SegaScr_PalDone_Flag, 0);
	a1 = SegaScreenObject;
	w8(a1 + id, ObjID_SonicOnSegaScr); /* load objB0 (sega screen?) at $FFFFB040 */
	w8(a1 + subtype, 0x4C);            /* <== ObjB0_SubObjData */
	w16(Demo_Time_left, 4 * 60);       /* 4 seconds */
	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) | 0x40);
	w16(VDP_control_port, W(d0));

	/* loc_390E: Sega_WaitPalette: */
	do {
		w8(Vint_routine, VintID_SEGA);
		WaitForVint();
		RunObjects();
		BuildSprites();
	} while (r8(SegaScr_PalDone_Flag) == 0);

	if (!fix.sega_sound_twice) {
		/* This is a leftover from Sonic 1: ObjB0 plays the Sega sound now.
		 * Normally, you'll only hear one Sega sound, but the game actually
		 * tries to play it twice. The only reason it doesn't is because the
		 * sound queue only has room for one sound per frame. Some custom
		 * sound drivers don't have this limitation, however, and the sound
		 * will indeed play twice in those. */
		SETB(d0, SndID_SegaSound);
		PlaySound(); /* play "SEGA" sound */
	}
	w8(Vint_routine, VintID_SEGA);
	WaitForVint();
	w16(Demo_Time_left, 3 * 60); /* 3 seconds */

	/* loc_3940: Sega_WaitEnd: */
	do {
		w8(Vint_routine, VintID_PCM);
		WaitForVint();
		if (r16(Demo_Time_left) == 0)
			break; /* Sega_GotoTitle */
		SETB(d0, r8(Ctrl_1_Press));          /* is Start button pressed? */
		SETB(d0, B(d0) | r8(Ctrl_2_Press));  /* (either player) */
		SETB(d0, B(d0) & button_start_mask);
	} while (B(d0) == 0);                    /* if not, branch */

	/* loc_395E: Sega_GotoTitle: */
	w16(SegaScr_PalDone_Flag, 0);
	w16(SegaScr_VInt_Subrout, 0);
	w8(Game_Mode, GameModeID_TitleScreen); /* => TitleScreen */
}

/* The part of the SEGA screen that has to happen during vertical blanking:
 * uploading the enlarged Sonic sprite art and drawing the streaks behind him.
 * ObjB0 requests one of the two jobs through SegaScr_VInt_Subrout.
 * loc_3A68A */
void SegaScr_VInt(void)
{
	SETW(d0, r16(SegaScr_VInt_Subrout));
	if (W(d0) == 0)
		return;
	w16(SegaScr_VInt_Subrout, 0);
	/* off_3A69E: offset table, indexed with d0 - 2 */
	switch (W(d0)) {
	case 2: /* loc_3A6A2: */
		dma68kToVDP(SegaScreenScaledSpriteDataStart, tiles_to_bytes(ArtTile_ArtUnc_Giant_Sonic),
		            SegaScreenScaledSpriteDataEnd - SegaScreenScaledSpriteDataStart, VRAM);

		a1 = ObjB1_Streak_fade_to_right;
		/* 9 full lines ($100 bytes each) plus $28 8-pixel cells */
		d0 = vdpComm(VRAM_SegaScr_Plane_A_Name_Table + planeLoc(128, 40, 9), VRAM, WRITE); /* $49500003 */
		loc_3A710();
		break;

	case 4: /* loc_3A6D4: */
		dmaFillVRAM(0, VRAM_SegaScr_Plane_A_Name_Table, VRAM_SegaScr_Plane_Table_Size); /* clear Plane A pattern name table */

		a1 = ObjB1_Streak_fade_to_left;
		/* $49A00003; 9 full lines ($100 bytes each) plus $50 8-pixel cells */
		d0 = vdpComm(VRAM_SegaScr_Plane_A_Name_Table + planeLoc(128, 80, 9), VRAM, WRITE);
		loc_3A710();
		break;

	default:
		not_yet_fatal("SegaScr_VInt: subroutine outside off_3A69E");
	}
}

static void loc_3A710(void)
{
	a6 = VDP_data_port;
	/* This is the line delta; for each line, the code below
	 * writes $30 entries, leaving $50 untouched. */
	d6 = vdpCommDelta(planeLoc(128, 0, 1)); /* $1000000 */
	d1 = 7; /* Inner loop: repeat 8 times */
	d2 = 9; /* Outer loop: repeat $A times */
	do {
		w32(a6 + 4, d0); /* Send command to VDP: set address to write to */
		SETW(d3, W(d1)); /* Reset inner loop counter */
		a2 = a1;         /* Reset data pointer */
		do {
			SETW(d4, r16(a2)); /* Read one pattern name table entry */
			a2 += 2;
			bool was_set = (d4 & (1 << 0xA)) != 0; /* Test bit $A and clear (flag for end of line) */
			d4 &= ~(1u << 0xA);
			if (was_set)
				loc_3A742(); /* Fill rest of line with this set of pixels */
			w16(a6, W(d4));  /* Write PNT entry */
		} while (dbf(&d3));
		d0 += d6; /* Point to the next VRAM area to be written to */
	} while (dbf(&d2));
}

static void loc_3A742(void)
{
	d5 = 0x28; /* Fill next $29 entries... */
	do {
		w16(a6, W(d4)); /* ...using the PNT entry that had bit $A set */
	} while (dbf(&d5));
}

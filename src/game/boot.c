/*
 * Startup and the main game loop. s2.asm: EntryPoint .. LevelSelectMenu.
 */
#include "s2.h"

/* loc_3F0, loc_3F6, loc_3FC, loc_402: jumps to routines further away */
static void LevelSelectMenu2P(void)    { MenuScreen(); }
static void JmpTo_EndingSequence(void) { EndingSequence(); }
static void OptionsMenu(void)          { MenuScreen(); }
static void LevelSelectMenu(void)      { MenuScreen(); }

void EntryPoint(void)
{
	/* Everything from here to just past CheckSumCheck is the standard
	 * "MEGA DRIVE hard initial program", distributed by Sega as a file
	 * called 'ICD_BLK4.PRG'. It satisfies the TMSS, sets up the VDP
	 * registers, starts the Z80 with a do-nothing program, clears RAM,
	 * CRAM and VSRAM and silences the PSG.
	 *
	 * None of that hardware exists here, and the host starts with all of
	 * it cleared, so the only lasting effects are these two VDP writes:
	 * display off with DMA enabled, and an auto-increment of 2. */
	w16(VDP_control_port, 0x8104); /* value for VDP display mode */
	w16(VDP_control_port, 0x8F02); /* value for VDP increment */
	GameProgram();
}

/* loc_300: */
void GameProgram(void)
{
	/* loc_306: CheckSumCheck
	 * The original sums the ROM and paints the screen red if the total does
	 * not match the header (ChecksumError). The ROM is only a data file
	 * here and is not checked, but the time the loop takes is kept: it
	 * holds the black screen for about 1.6 seconds before the SEGA logo.
	 * ChecksumLoop: add.w (a0)+,d1 (8 cycles), cmp.l a0,d0 (6),
	 * bhs.s (10 taken), from EndOfHeader to ROMEndLoc. */
	{
		u32 rom_end = r32(ROMEndLoc);
		if (rom_end >= EndOfHeader)
			work_cycles += ((rom_end - EndOfHeader) / 2 + 1) * 24;
	}

	/* checksum_good:
	 * Clear some RAM only on a coldboot. */
	a6 = CrossResetRAM;
	d7 = 0;

	SETW(d6, bytesToLcnt(CrossResetRAM_End - CrossResetRAM));
	do {
		w32(a6, d7);
		a6 += 4;
	} while (dbf(&d6));

	SETB(d0, r8(HW_Version));
	SETB(d0, B(d0) & 0xC0);
	w8(Graphics_Flags, B(d0));
	w32(Checksum_fourcc, 0x696E6974); /* 'init': set flag so checksum won't be run again */

	/* loc_370: GameInit
	 * Clear some RAM on every boot and reset. */
	a6 = RAM_Start & 0xFFFFFF;
	d7 = 0;
	SETW(d6, bytesToLcnt(CrossResetRAM - RAM_Start));
	/* loc_37C: GameClrRAM */
	do {
		w32(a6, d7);
		a6 += 4;
	} while (dbf(&d6)); /* clear RAM ($0000-$FDFF) */

	VDPSetupGame();
	SoundDriverLoad();
	JoypadInit();
	w8(Game_Mode, GameModeID_SegaScreen); /* set Game Mode to Sega Screen */

	/* loc_394: MainGameLoop */
	for (;;) {
		SETB(d0, r8(Game_Mode)); /* load Game Mode */
		SETW(d0, W(d0) & 0x3C);  /* limit Game Mode value to $3C max (change to a maximum of $7C to add more game modes) */
		/* jump to apt location in ROM (loc_3A2: GameModesArray) */
		switch (W(d0)) {
		case GameModeID_SegaScreen:     SegaScreen(); break;           /* SEGA screen mode */
		case GameModeID_TitleScreen:    TitleScreen(); break;          /* Title screen mode */
		case GameModeID_Demo:           Level(); break;                /* Demo mode */
		case GameModeID_Level:          Level(); break;                /* Zone play mode */
		case GameModeID_SpecialStage:   SpecialStage(); break;         /* Special stage play mode */
		case GameModeID_ContinueScreen: ContinueScreen(); break;       /* Continue mode */
		case GameModeID_2PResults:      TwoPlayerResults(); break;     /* 2P results mode */
		case GameModeID_2PLevelSelect:  LevelSelectMenu2P(); break;    /* 2P level select mode */
		case GameModeID_EndingSequence: JmpTo_EndingSequence(); break; /* End sequence mode */
		case GameModeID_OptionsMenu:    OptionsMenu(); break;          /* Options mode */
		case GameModeID_LevelSelect:    LevelSelectMenu(); break;      /* Level select mode */
		default:
			/* The original would jump past the end of the table. */
			not_yet_fatal("game mode outside GameModesArray");
		}
	}
}

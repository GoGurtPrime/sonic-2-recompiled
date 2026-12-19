/*
 * Vertical and horizontal interrupt handlers. s2.asm: V_Int .. sndDriverInput,
 * and WaitForVint.
 *
 * On the Mega Drive these interrupt the main program. Here V_Int is called
 * from WaitForVint, once per frame, which is the only point the main program
 * expects it. Because of that the port never drops a frame: Vint_routine is
 * always set when V_Int runs, so Vint_Lag is not normally reached.
 *
 * The horizontal interrupt is called by the renderer at the line where it
 * fires. In two-player mode it is what splits the screen: see H_Int and
 * WaitForHInt.
 */
#include "s2.h"

/* FIX: sprite_table_page_flip - In two-player mode a half-built sprite table can be shown on a lag frame */

/* RAM that only exists with the page-flipping fix (see sprites.c). */
#define Sprite_Table_Alternate         (Underwater_palette + palette_line_size * 4)
#define Sprite_Table_P2_Alternate      (Sprite_Table_Alternate + 0x280)
#define Current_sprite_table_page      (Sprite_Table_End)
#define Sprite_table_page_flip_pending (Sprite_Table_End + 1)

/* What the two-player horizontal interrupt sends to the VDP, taken early by
 * WaitForHInt. */
static bool hint_taken;
static u8 hint_sprite_table[VRAM_Sprite_Attribute_Table_Size];
static u32 hint_vscroll;
static u16 hint_reg1;

static void Vint_Lag(void);
static void Vint_S2SS(void);
static void Vint_UnusedE(void);
static void Vint_Menu(void);
static void Vint_Ending(void);
static void Vint_CtrlDMA(void);
static void Vint_Pause_specialStage(void);
static void UploadSpriteTable(void);
static void Vint_SEGA(void);
static void Vint_PCM(void);
static void Vint_Title(void);
static void Vint_Unused6(void);
static void Vint_Fade(void);
static void Vint_Level(void);
static void Vint_Pause(void);
static void Vint_TitleCard(void);
static void PalToCRAM(void);

/* 68000 cycles of slow work done since the last frame ended, as reported by
 * the routines that are slow enough on the original to span several frames
 * (so far only the Nemesis decompressor). */
u32 work_cycles;

/* 488 cycles a line, 262 lines (NTSC) */
#define CYCLES_PER_FRAME (488 * 262)

/* sub_3384: DelayProgram: */
void WaitForVint(void)
{
	/* The translated code runs in no time, but on the original, loading a
	 * screen's art takes many frames, during which the last picture stays
	 * up and V_Int does not run (interrupts are disabled while loading).
	 * Show the picture for the frames that the work would have taken. */
	while (work_cycles >= CYCLES_PER_FRAME) {
		work_cycles -= CYCLES_PER_FRAME;
		sys_end_frame(NULL);
	}
	work_cycles = 0;

	/* move #$2300,sr: enable interrupts, then wait for V_Int to clear
	 * Vint_routine. */
	do {
		sys_end_frame(H_Int);
		V_Int();
	} while (r8(Vint_routine) != 0);
}

/* VERTICAL INTERRUPT HANDLER: */
void V_Int(void)
{
	SAVE_REGS();
	/* Whatever WaitForHInt took was for the frame that has just been drawn. */
	hint_taken = false;
	if (r8(Vint_routine) == 0) {
		Vint_Lag();
		goto VintRet;
	}

	/* waits until vertical blanking is taking place (always true here) */

	w32(VDP_control_port, vdpComm(0x0000, VSRAM, WRITE));
	w32(VDP_data_port, r32(Vscroll_Factor)); /* send screen y-axis pos. to VSRAM */
	/* is Megadrive PAL? if so, the original waits here in a loop doing
	 * nothing for a while... */

	SETB(d0, r8(Vint_routine));
	w8(Vint_routine, VintID_Lag);
	w16(Hint_flag, 1); /* allows horizontal interrupt code to run */
	SETW(d0, W(d0) & 0x3E);
	/* Vint_SwitchTbl */
	switch (W(d0)) {
	case VintID_Lag:       Vint_Lag(); break;
	case VintID_SEGA:      Vint_SEGA(); break;
	case VintID_Title:     Vint_Title(); break;
	case VintID_Unused6:   Vint_Unused6(); break;
	case VintID_Level:     Vint_Level(); break;
	case VintID_S2SS:      Vint_S2SS(); break;
	case VintID_TitleCard: Vint_TitleCard(); break;
	case VintID_UnusedE:   Vint_UnusedE(); break;
	case VintID_Pause:     Vint_Pause(); break;
	case VintID_Fade:      Vint_Fade(); break;
	case VintID_PCM:       Vint_PCM(); break;
	case VintID_Menu:      Vint_Menu(); break;
	case VintID_Ending:    Vint_Ending(); break;
	case VintID_CtrlDMA:   Vint_CtrlDMA(); break;
	default:               not_yet_fatal("Vint routine outside Vint_SwitchTbl"); break;
	}

VintRet:
	w32(Vint_runcount, r32(Vint_runcount) + 1);
	RESTORE_ALL_REGS();
}

/* VintSub0 */
static void Vint_Lag(void)
{
	if (r8(Game_Mode) == (GameModeID_TitleCard | GameModeID_Demo)     /* pre-level Demo Mode? */
	    || r8(Game_Mode) == (GameModeID_TitleCard | GameModeID_Level) /* pre-level Zone play mode? */
	    || r8(Game_Mode) == GameModeID_Demo                           /* Demo Mode? */
	    || r8(Game_Mode) == GameModeID_Level)                         /* Zone play mode? */
		goto isInLevelMode;

	stopZ80();        /* stop the Z80 */
	sndDriverInput(); /* give input to the sound driver */
	startZ80();       /* start the Z80 */

	return;

/* loc_4C4: */
isInLevelMode:
	if (r8(Water_flag) == 0)
		goto Vint0_noWater;
	SETW(d0, r16(VDP_control_port));

	/* is Megadrive PAL? (delay loop) */

	w16(Hint_flag, 1);

	stopZ80();

	if (r8(Water_fullscreen_flag) == 0)
		dma68kToVDP(Normal_palette, 0x0000, palette_line_size * 4, CRAM);
	else /* loc_526: .useUnderwaterPalette */
		dma68kToVDP(Underwater_palette, 0x0000, palette_line_size * 4, CRAM);

	/* loc_54A: .afterSetPalette */
	w16(a5, r16(Hint_counter_reserve));
	w16(VDP_control_port, 0x8200 | (VRAM_Plane_A_Name_Table / 0x400)); /* Set scroll A PNT base to $C000 */
	sndDriverInput();

	startZ80();

	return;

Vint0_noWater:
	SETW(d0, r16(VDP_control_port));
	if (!fix.sprite_table_page_flip) {
		/* As with the sprite table upload, this only needs to be done in two-player mode.
		 *
		 * Update V-Scroll. */
		w32(VDP_control_port, vdpComm(0x0000, VSRAM, WRITE));
		w32(VDP_data_port, r32(Vscroll_Factor));
	}

	/* is Megadrive PAL? (delay loop) */

	w16(Hint_flag, 1);
	w16(VDP_control_port, r16(Hint_counter_reserve));
	w16(VDP_control_port, 0x8200 | (VRAM_Plane_A_Name_Table / 0x400)); /* Set scroll A PNT base to $C000 */
	if (!fix.sprite_table_page_flip) {
		/* Does not need to be done on lag frames. */
		w32(Vscroll_Factor_P2_HInt, r32(Vscroll_Factor_P2));
	}

	stopZ80();
	if (fix.sprite_table_page_flip) {
		/* In two-player mode, we have to update the sprite table
		 * even during a lag frame so that the top half of the screen
		 * shows the correct sprites. */
		if (r16(Two_player_mode) != 0) {
			/* Update V-Scroll. */
			w32(VDP_control_port, vdpComm(0x0000, VSRAM, WRITE));
			w32(VDP_data_port, r32(Vscroll_Factor));

			/* Like in Sonic 3, the sprite tables are page-flipped in two-player mode.
			 * This fixes a race-condition where incomplete sprite tables can be uploaded
			 * to the VDP on lag frames, causing corrupted sprites to appear.
			 *
			 * Upload the front buffer. */
			if (r8(Current_sprite_table_page) != 0)
				dma68kToVDP(Sprite_Table, VRAM_Sprite_Attribute_Table, VRAM_Sprite_Attribute_Table_Size, VRAM);
			else
				dma68kToVDP(Sprite_Table_Alternate, VRAM_Sprite_Attribute_Table, VRAM_Sprite_Attribute_Table_Size, VRAM);
		}
	} else {
		/* In the original game, the sprite table is needlessly updated on lag frames. */
		dma68kToVDP(Sprite_Table, VRAM_Sprite_Attribute_Table, VRAM_Sprite_Attribute_Table_Size, VRAM);
	}
	sndDriverInput();
	startZ80();
}

/* The sprite table upload of Vint_Level and Vint_TitleCard. (Not a routine
 * of the original: the same lines appear in both.) */
static void UploadSpriteTable(void)
{
	if (fix.sprite_table_page_flip && r16(Two_player_mode) != 0) {
		/* Like in Sonic 3, the sprite tables are page-flipped in two-player mode.
		 * This fixes a race-condition where incomplete sprite tables can be uploaded
		 * to the VDP on lag frames, causing corrupted sprites to appear.
		 *
		 * Perform page-flipping. */
		if (r8(Sprite_table_page_flip_pending) != 0) {
			w8(Sprite_table_page_flip_pending, 0);
			w8(Current_sprite_table_page, ~r8(Current_sprite_table_page));
		}
		/* Upload the front buffer. */
		if (r8(Current_sprite_table_page) == 0) {
			dma68kToVDP(Sprite_Table_Alternate, VRAM_Sprite_Attribute_Table, VRAM_Sprite_Attribute_Table_Size, VRAM);
			return;
		}
	}
	dma68kToVDP(Sprite_Table, VRAM_Sprite_Attribute_Table, VRAM_Sprite_Attribute_Table_Size, VRAM);
}

/* This subroutine copies the H scroll table buffer (in main RAM) to the H scroll
 * table (in VRAM).
 * VintSub2 */
static void Vint_SEGA(void)
{
	Do_ControllerPal();

	dma68kToVDP(Horiz_Scroll_Buf, VRAM_Horiz_Scroll_Table, VRAM_Horiz_Scroll_Table_Size, VRAM);
	SegaScr_VInt();
	if (r16(Demo_Time_left) != 0)                     /* is there time left on the demo? */
		w16(Demo_Time_left, r16(Demo_Time_left) - 1); /* subtract 1 from time left in demo */
}

/* VintSub14 */
static void Vint_PCM(void)
{
	SETB(d0, r8(Vint_runcount + 3));

	/* makes it so the joypads are only read once every 16 frames */
	SETW(d0, W(d0) & 0xF);
	if (W(d0) == 0) {
		stopZ80();
		ReadJoypads();
		startZ80();
	}

	if (r16(Demo_Time_left) != 0)                     /* is there time left on the demo? */
		w16(Demo_Time_left, r16(Demo_Time_left) - 1); /* subtract 1 from time left in demo */
}

/* VintSub4 */
static void Vint_Title(void)
{
	Do_ControllerPal();
	ProcessDPLC();
	if (r16(Demo_Time_left) != 0)                     /* is there time left on the demo? */
		w16(Demo_Time_left, r16(Demo_Time_left) - 1); /* subtract 1 from time left in demo */
}

/* VintSub6 */
static void Vint_Unused6(void)
{
	Do_ControllerPal();
}

/* VintSub12 */
static void Vint_Fade(void)
{
	Do_ControllerPal();
	w16(a5, r16(Hint_counter_reserve));
	ProcessDPLC();
}

/* sub_E98 */
void Do_ControllerPal(void)
{
	stopZ80();

	ReadJoypads();
	if (r8(Water_fullscreen_flag) == 0)
		dma68kToVDP(Normal_palette, 0x0000, palette_line_size * 4, CRAM);
	else /* loc_EDA: */
		dma68kToVDP(Underwater_palette, 0x0000, palette_line_size * 4, CRAM);

	/* loc_EFE: */
	dma68kToVDP(Sprite_Table, VRAM_Sprite_Attribute_Table, VRAM_Sprite_Attribute_Table_Size, VRAM);
	dma68kToVDP(Horiz_Scroll_Buf, VRAM_Horiz_Scroll_Table, VRAM_Horiz_Scroll_Table_Size, VRAM);

	sndDriverInput();

	startZ80();
}
/* ||||||||||||||| E N D   O F   V - I N T ||||||||||||||||||||||||||||||||| */

/*
 * HORIZONTAL INTERRUPT HANDLER
 *
 * In two-player mode this fires in the middle of the screen and switches the
 * VDP over to player 2's half. In water levels it fires at the water line
 * and swaps in the underwater palette.
 */
void H_Int(void)
{
	if (hint_taken) {
		/* WaitForHInt already did this interrupt's work on RAM and took
		 * what it sends to the VDP. Send it now, where the picture is
		 * split. The sprite table goes through RAM so that the DMA is the
		 * same as the original's; RAM is put back afterwards. */
		u32 saved_a5 = a5;
		u8 current[VRAM_Sprite_Attribute_Table_Size];
		hint_taken = false;

		w16(VDP_control_port, hint_reg1 & 0xFFBF); /* Display disable */
		w16(VDP_control_port, 0x8200 | (VRAM_Plane_A_Name_Table_2P / 0x400)); /* PNT A base: $A000 */
		w32(VDP_control_port, vdpComm(0x0000, VSRAM, WRITE));
		w32(VDP_data_port, hint_vscroll);
		for (u32 i = 0; i < VRAM_Sprite_Attribute_Table_Size; i++) {
			current[i] = r8(Sprite_Table_P2 + i);
			w8(Sprite_Table_P2 + i, hint_sprite_table[i]);
		}
		dma68kToVDP(Sprite_Table_P2, VRAM_Sprite_Attribute_Table, VRAM_Sprite_Attribute_Table_Size, VRAM);
		for (u32 i = 0; i < VRAM_Sprite_Attribute_Table_Size; i++)
			w8(Sprite_Table_P2 + i, current[i]);
		w16(VDP_control_port, hint_reg1 | 0x40); /* Display enable */
		a5 = saved_a5;
		return;
	}
	if (r16(Hint_flag) == 0)
		return; /* H_Int_Done */
	if (r16(Two_player_mode) == 0) {
		PalToCRAM();
		return;
	}
	w16(Hint_flag, 0);
	u32 saved_a5 = a5;
	u32 saved_d0 = d0;

	/* Wait until we're in the H-blank region */

	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) & 0xBF);
	w16(VDP_control_port, W(d0)); /* Display disable */

	w16(VDP_control_port, 0x8200 | (VRAM_Plane_A_Name_Table_2P / 0x400)); /* PNT A base: $A000 */

	/* Update V-Scroll. */
	w32(VDP_control_port, vdpComm(0x0000, VSRAM, WRITE));
	w32(VDP_data_port, r32(Vscroll_Factor_P2_HInt));

	stopZ80();
	if (fix.sprite_table_page_flip) {
		/* Like in Sonic 3, the sprite tables are page-flipped in two-player mode.
		 * This fixes a race-condition where incomplete sprite tables can be uploaded
		 * to the VDP on lag frames.
		 *
		 * Upload the front buffer. */
		if (r8(Current_sprite_table_page) != 0)
			dma68kToVDP(Sprite_Table_P2, VRAM_Sprite_Attribute_Table, VRAM_Sprite_Attribute_Table_Size, VRAM);
		else
			dma68kToVDP(Sprite_Table_P2_Alternate, VRAM_Sprite_Attribute_Table, VRAM_Sprite_Attribute_Table_Size, VRAM);
	} else {
		dma68kToVDP(Sprite_Table_P2, VRAM_Sprite_Attribute_Table, VRAM_Sprite_Attribute_Table_Size, VRAM);
	}
	startZ80();

	/* Wait until we're in the H-blank region */

	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) | 0x40);
	w16(VDP_control_port, W(d0)); /* Display enable */
	d0 = saved_d0;
	a5 = saved_a5;
}

/*
 * Not a routine of the original. BuildSprites_P2 waits in a loop until the
 * horizontal interrupt has happened (Hint_flag is clear), because the
 * interrupt uploads Sprite_Table_P2 and the loop is about to overwrite it.
 * In the port the interrupt runs only when the frame is drawn, after the main
 * program has finished, so waiting is impossible. Instead this does what the
 * interrupt does to RAM (clears Hint_flag) and keeps a copy of what it sends
 * to the VDP; H_Int sends the copy when the picture reaches the split.
 */
void WaitForHInt(void)
{
	if (r16(Hint_flag) == 0)
		return;
	w16(Hint_flag, 0);
	hint_reg1 = r16(VDP_Reg1_val);
	hint_vscroll = r32(Vscroll_Factor_P2_HInt);
	for (u32 i = 0; i < VRAM_Sprite_Attribute_Table_Size; i++)
		hint_sprite_table[i] = r8(Sprite_Table_P2 + i);
	hint_taken = true;
}

/* loc_1000: */
static void PalToCRAM(void)
{
	w16(Hint_flag, 0);
	u32 saved_a0 = a0;
	u32 saved_a1 = a1;
	a1 = VDP_data_port;
	a0 = Underwater_palette; /* load palette from RAM */
	w32(a1 + (VDP_control_port - VDP_data_port), vdpComm(0x0000, CRAM, WRITE)); /* set VDP to write to CRAM address $00 */
	for (int i = 0; i < 32; i++) {
		w32(a1, r32(a0)); /* move palette to CRAM (all 64 colors at once) */
		a0 += 4;
	}
	w16(a1 + (VDP_control_port - VDP_data_port), 0x8A00 | 223); /* Write %1101 %1111 to register 10 (interrupt every 224th line) */
	a0 = saved_a0;
	a1 = saved_a1;
	if (r8(Do_Updates_in_H_int) == 0)
		return;

	/* loc_1072: */
	w8(Do_Updates_in_H_int, 0);
	SAVE_REGS();
	Do_Updates();
	RESTORE_ALL_REGS();
}

/* Input our music/sound selection to the sound driver. */
void sndDriverInput(void)
{
	a0 = Sound_Queue & 0x00FFFFFF;
	a1 = Z80_RAM + zAbsVar; /* $A01B80 */

	if (r8(a1 + zVar_QueueToPlay) != 0x80) /* If this (zReadyFlag) isn't $80, the driver is processing a previous sound request. */
		goto doSFX;                        /* So we'll wait until at least the next frame before putting anything in there. */

	/* If there's something in the first music queue slot, then play it. */
	SETB(d0, r8(a0 + SoundQueue_Music0));
	if (B(d0) == 0)
		goto checkMusic2;
	w8(a0 + SoundQueue_Music0, 0);
	goto playMusic;

/* loc_10A4: */
checkMusic2:
	/* If there's something in the second music queue slot, then play it. */
	SETB(d0, r8(a0 + SoundQueue_Music1));
	if (B(d0) == 0)
		goto doSFX;
	w8(a0 + SoundQueue_Music1, 0);

/* loc_10AE: */
playMusic:
	/* If this is 'MusID_Pause' or 'MusID_Unpause', then this isn't a real
	 * sound ID, and it shouldn't be passed to the driver. Instead, it
	 * should be used here to manually set the driver's pause flag. */
	SETB(d1, B(d0));
	{
		bool borrow = B(d1) < MusID_Pause;
		SETB(d1, B(d1) - MusID_Pause);
		if (borrow)
			goto isNotPauseCommand;
	}
	SETB(d1, B(d1) + 0x7F);
	w8(a1 + zVar_StopMusic, B(d1));
	goto doSFX;

/* loc_10C0: */
isNotPauseCommand:
	/* Send the music's sound ID to the driver. */
	w8(a1 + zVar_QueueToPlay, B(d0));

/* loc_10C4: */
doSFX:
	/* Process the SFX queue. */
	if (fix.sfx_queue_overrun)
		d1 = 3 - 1;
	else
		/* This is too high: there is only room for three bytes in the
		 * driver's queue. This causes the first byte of 'VoiceTblPtr' to be
		 * overwritten. */
		d1 = 4 - 1;

	do {
		/* If there's no sound queued, skip this slot. */
		SETB(d0, r8(a0 + SoundQueue_SFX0 + EXT16(W(d1))));
		if (B(d0) == 0)
			continue;
		/* If this slot in the driver's queue is occupied, skip this slot. */
		if (r8(a1 + zVar_Queue0 + EXT16(W(d1))) != 0)
			continue;
		/* Remove the sound from this queue, and put it in the driver's queue. */
		w8(a0 + SoundQueue_SFX0 + EXT16(W(d1)), 0);
		w8(a1 + zVar_Queue0 + EXT16(W(d1)), B(d0));
	} while (dbf(&d1));
}

/* VintSub10 */
static void Vint_Pause(void)
{
	if (r8(Game_Mode) == GameModeID_SpecialStage) { /* Special Stage? */
		Vint_Pause_specialStage();
		return;
	}
	Vint_Level();
}

/* VintSub8 */
static void Vint_Level(void)
{
	stopZ80();

	ReadJoypads();
	if (r8(Teleport_timer) == 0)
		goto setNormalOrUnderwaterPalette;
	a5 = VDP_control_port;
	if (r16(Game_paused) != 0) /* is the game paused? */
		goto afterPaletteSetup; /* if yes, branch */
	w8(Teleport_timer, r8(Teleport_timer) - 1);
	if (r8(Teleport_timer) == 0)
		w8(Teleport_flag, 0);
	if (r8(Teleport_timer) < 16)
		goto setNormalOrUnderwaterPalette;
	a6 = VDP_data_port;
	w32(VDP_control_port, vdpComm(0x0000, CRAM, WRITE));
	SETW(d0, 0xEEE); /* White. */
	/* Do two palette lines. */
	SETW(d1, 16 * 2 - 1);
	do {
		w16(a6, W(d0));
	} while (dbf(&d1));
	/* Skip a colour. */
	w32(VDP_control_port, vdpComm(0x0042, CRAM, WRITE));
	/* Do the remaining two palette lines. */
	if (fix.teleport_flash_overrun) {
		SETW(d1, 31 - 1);
	} else {
		/* This does one more colour than necessary: it isn't accounting for
		 * the colour that was skipped earlier! */
		SETW(d1, 32 - 1);
	}
	do {
		w16(a6, W(d0));
	} while (dbf(&d1));
	goto afterPaletteSetup;

/* loc_6F8: */
setNormalOrUnderwaterPalette:
	if (r8(Water_fullscreen_flag) == 0)
		dma68kToVDP(Normal_palette, 0x0000, palette_line_size * 4, CRAM);
	else /* loc_724: .useUnderwaterPalette: */
		dma68kToVDP(Underwater_palette, 0x0000, palette_line_size * 4, CRAM);

/* loc_748: */
afterPaletteSetup:
	w16(a5, r16(Hint_counter_reserve));
	w16(VDP_control_port, 0x8200 | (VRAM_Plane_A_Name_Table / 0x400)); /* Set scroll A PNT base to $C000 */

	dma68kToVDP(Horiz_Scroll_Buf, VRAM_Horiz_Scroll_Table, VRAM_Horiz_Scroll_Table_Size, VRAM);

	UploadSpriteTable();

	ProcessDMAQueue();
	sndDriverInput();

	startZ80();

	/* movem.l (Camera_RAM).w,d0-d7 / movem.l d0-d7,(Camera_RAM_copy).w */
	for (int i = 0; i < 8; i++)
		cpu.d[i] = r32(Camera_RAM + i * 4);
	for (int i = 0; i < 8; i++)
		w32(Camera_RAM_copy + i * 4, cpu.d[i]);
	for (int i = 0; i < 8; i++)
		cpu.d[i] = r32(Camera_X_pos_P2 + i * 4);
	for (int i = 0; i < 8; i++)
		w32(Camera_P2_copy + i * 4, cpu.d[i]);
	for (int i = 0; i < 4; i++)
		cpu.d[i] = r32(Scroll_flags + i * 4);
	for (int i = 0; i < 4; i++)
		w32(Scroll_flags_copy + i * 4, cpu.d[i]);
	w32(Vscroll_Factor_P2_HInt, r32(Vscroll_Factor_P2));
	if (r8(Hint_counter_reserve + 1) >= 0x5C) {
		Do_Updates();
		return;
	}
	w8(Do_Updates_in_H_int, 1);
}

/* ---------------------------------------------------------------------------
 * Subroutine to run a demo for an amount of time
 * ---------------------------------------------------------------------------
 * sub_7E6: Demo_Time: */
void Do_Updates(void)
{
	LoadTilesAsYouMove();
	HudUpdate();
	ProcessDPLC2();
	if (r16(Demo_Time_left) != 0) /* is there time left on the demo? */
		w16(Demo_Time_left, r16(Demo_Time_left) - 1); /* subtract 1 from time left in demo */
}

/* VintSubC */
static void Vint_TitleCard(void)
{
	stopZ80();

	ReadJoypads();
	if (r8(Water_fullscreen_flag) == 0)
		dma68kToVDP(Normal_palette, 0x0000, palette_line_size * 4, CRAM);
	else /* loc_BB2: */
		dma68kToVDP(Underwater_palette, 0x0000, palette_line_size * 4, CRAM);

/* loc_BD6: */
	w16(a5, r16(Hint_counter_reserve));

	dma68kToVDP(Horiz_Scroll_Buf, VRAM_Horiz_Scroll_Table, VRAM_Horiz_Scroll_Table_Size, VRAM);

	UploadSpriteTable();

	ProcessDMAQueue();
	DrawLevelTitleCard();
	sndDriverInput();

	startZ80();

	for (int i = 0; i < 8; i++)
		cpu.d[i] = r32(Camera_RAM + i * 4);
	for (int i = 0; i < 8; i++)
		w32(Camera_RAM_copy + i * 4, cpu.d[i]);
	for (int i = 0; i < 2; i++)
		cpu.d[i] = r32(Scroll_flags + i * 4);
	for (int i = 0; i < 2; i++)
		w32(Scroll_flags_copy + i * 4, cpu.d[i]);
	w32(Vscroll_Factor_P2_HInt, r32(Vscroll_Factor_P2));
	ProcessDPLC();
}

/* Vint10_specialStage */
static void Vint_Pause_specialStage(void)
{
	stopZ80();

	ReadJoypads();
	sndDriverInput();
	if (r8(SS_Last_Alternate_HorizScroll_Buf) != 0)
		dma68kToVDP(SS_Horiz_Scroll_Buf_2, VRAM_Horiz_Scroll_Table, VRAM_Horiz_Scroll_Table_Size, VRAM);
	else /* loc_84A: */
		dma68kToVDP(SS_Horiz_Scroll_Buf_1, VRAM_Horiz_Scroll_Table, VRAM_Horiz_Scroll_Table_Size, VRAM);

	/* loc_86E: */
	startZ80();
}

/* VintSubA */
static void Vint_S2SS(void)
{
	stopZ80();

	ReadJoypads();
	SSSet_VScroll();

	dma68kToVDP(Normal_palette, 0x0000, palette_line_size * 4, CRAM);
	dma68kToVDP(Sprite_Table, VRAM_Sprite_Attribute_Table, VRAM_Sprite_Attribute_Table_Size, VRAM);

	if (r8(SS_Alternate_HorizScroll_Buf) != 0)
		dma68kToVDP(SS_Horiz_Scroll_Buf_2, VRAM_Horiz_Scroll_Table, VRAM_Horiz_Scroll_Table_Size, VRAM);
	else /* loc_906: */
		dma68kToVDP(SS_Horiz_Scroll_Buf_1, VRAM_Horiz_Scroll_Table, VRAM_Horiz_Scroll_Table_Size, VRAM);

	/* loc_92A: */
	if (r8(SSTrack_Orientation) != 0) { /* Is the current track frame flipped? */
		d0 = 0;
		SETB(d0, r8(SSTrack_drawing_index)); /* Get drawing position */
		if ((s8)B(d0) < 4) {                 /* Have we finished drawing and streaming track frame? */
			SETB(d0, B(d0) + B(d0));         /* Convert to index */
			if (r8(SS_Alternate_PNT) != 0)   /* [(SSTrack_drawing_index) * 2] = subroutine */
				SETW(d0, W(d0) + 8);         /* ([(SSTrack_drawing_index) * 2] + 8) = subroutine */
			u16 index = W(d0);
			SETW(d0, r16(SS_PNTA_Transfer_Table + index));
			switch (index) {
			case 0:  loc_A50(); break;
			case 2:  loc_A76(); break;
			case 4:  loc_A9C(); break;
			case 6:  loc_AC2(); break;
			case 8:  loc_9B8(); break;
			case 10: loc_9DE(); break;
			case 12: loc_A04(); break;
			case 14: loc_A2A(); break;
			default: not_yet_fatal("Vint_S2SS: index outside SS_PNTA_Transfer_Table"); break;
			}
		}
	}
	SSRun_Animation_Timers();
	w8(SSTrack_drawing_index, r8(SSTrack_drawing_index) + 1); /* Run track timer */
	SETB(d0, r8(SSTrack_drawing_index));                      /* Get new timer value */
	if ((s8)B(d0) >= (s8)B(d1)) {                             /* Is it less than the player animation timer? */
		w8(SSTrack_drawing_index, 0);                         /* Start drawing new frame */
		a6 = VDP_control_port;
		if (r8(SS_Alternate_PNT) != 0)                        /* Are we using the alternate address for plane A? */
			w16(a6, 0x8200 | (VRAM_SS_Plane_A_Name_Table1 / 0x400)); /* Set PNT A base to $C000 */
		else
			w16(a6, 0x8200 | (VRAM_SS_Plane_A_Name_Table2 / 0x400)); /* Set PNT A base to $8000 */
		w8(SS_Alternate_PNT, r8(SS_Alternate_PNT) ^ 1);       /* Toggle flag */
	}
	ProcessDMAQueue();
	sndDriverInput();

	startZ80();

	ProcessDPLC2();
	if (r16(Demo_Time_left) != 0)
		w16(Demo_Time_left, r16(Demo_Time_left) - 1);
}

/* (!)
 * Each of these functions copies one fourth of pattern name table A into VRAM
 * from a buffer in main RAM. $700 bytes are copied each frame, with the target
 * are in VRAM depending on the current drawing position. */
void loc_9B8(void)
{
	dma68kToVDP(PNT_Buffer, VRAM_SS_Plane_A_Name_Table1 + 0 * (PNT_Buffer_End - PNT_Buffer), PNT_Buffer_End - PNT_Buffer, VRAM);
}

void loc_9DE(void)
{
	dma68kToVDP(PNT_Buffer, VRAM_SS_Plane_A_Name_Table1 + 1 * (PNT_Buffer_End - PNT_Buffer), PNT_Buffer_End - PNT_Buffer, VRAM);
}

void loc_A04(void)
{
	dma68kToVDP(PNT_Buffer, VRAM_SS_Plane_A_Name_Table1 + 2 * (PNT_Buffer_End - PNT_Buffer), PNT_Buffer_End - PNT_Buffer, VRAM);
}

void loc_A2A(void)
{
	dma68kToVDP(PNT_Buffer, VRAM_SS_Plane_A_Name_Table1 + 3 * (PNT_Buffer_End - PNT_Buffer), PNT_Buffer_End - PNT_Buffer, VRAM);
}

void loc_A50(void)
{
	dma68kToVDP(PNT_Buffer, VRAM_SS_Plane_A_Name_Table2 + 0 * (PNT_Buffer_End - PNT_Buffer), PNT_Buffer_End - PNT_Buffer, VRAM);
}

void loc_A76(void)
{
	dma68kToVDP(PNT_Buffer, VRAM_SS_Plane_A_Name_Table2 + 1 * (PNT_Buffer_End - PNT_Buffer), PNT_Buffer_End - PNT_Buffer, VRAM);
}

void loc_A9C(void)
{
	dma68kToVDP(PNT_Buffer, VRAM_SS_Plane_A_Name_Table2 + 2 * (PNT_Buffer_End - PNT_Buffer), PNT_Buffer_End - PNT_Buffer, VRAM);
}

void loc_AC2(void)
{
	dma68kToVDP(PNT_Buffer, VRAM_SS_Plane_A_Name_Table2 + 3 * (PNT_Buffer_End - PNT_Buffer), PNT_Buffer_End - PNT_Buffer, VRAM);
}

/* sub_AE8 */
void SSSet_VScroll(void)
{
	SETW(d0, r16(VDP_control_port));
	w32(VDP_control_port, vdpComm(0x0000, VSRAM, WRITE));
	w32(VDP_data_port, r32(Vscroll_Factor));
}

/* sub_B02 (returns the player animation length in d1) */
void SSRun_Animation_Timers(void)
{
	SETW(d0, r16(SS_Cur_Speed_Factor));               /* Get current speed factor */
	if (W(d0) != r16(SS_New_Speed_Factor)) {          /* Has the speed factor changed? */
		w32(SS_Cur_Speed_Factor, r32(SS_New_Speed_Factor)); /* Save new speed factor */
		w8(SSTrack_duration_timer, 0);                /* Reset timer */
	}
	w8(SSTrack_duration_timer, r8(SSTrack_duration_timer) - 1); /* Run track timer */
	if ((s8)r8(SSTrack_duration_timer) > 0)           /* Branch if not expired yet */
		goto not_expired;
	a0 = SSAnim_Base_Duration;
	SETW(d0, r16(SS_Cur_Speed_Factor));               /* The current speed factor is an index */
	SETW(d0, W(d0) >> 1);
	SETB(d1, r8(a0 + EXT16(W(d0))));
	w8(SS_player_anim_frame_timer, B(d1));            /* New player animation length (later halved) */
	w8(SSTrack_duration_timer, B(d1));                /* New track timer */
	w8(SS_player_anim_frame_timer, r8(SS_player_anim_frame_timer) - 1); /* Subtract one */
	return;

not_expired:
	SETB(d1, r8(SS_player_anim_frame_timer));         /* Get current player animation length */
	SETB(d1, B(d1) + 1);                              /* Increase it */
}

/* VintSub1A */
static void Vint_CtrlDMA(void)
{
	stopZ80();
	ProcessDMAQueue();
	startZ80();
}

/* VintSubE */
static void Vint_UnusedE(void)
{
	Do_ControllerPal();
	w8(VIntSubE_RunCount, r8(VIntSubE_RunCount) + 1);
	w8(Vint_routine, VintID_UnusedE);
}

/* VintSub18 */
static void Vint_Ending(void)
{
	stopZ80();

	ReadJoypads();

	dma68kToVDP(Normal_palette, 0x0000, palette_line_size * 4, CRAM);
	dma68kToVDP(Sprite_Table, VRAM_Sprite_Attribute_Table, VRAM_Sprite_Attribute_Table_Size, VRAM);
	dma68kToVDP(Horiz_Scroll_Buf, VRAM_Horiz_Scroll_Table, VRAM_Horiz_Scroll_Table_Size, VRAM);

	ProcessDMAQueue();
	sndDriverInput();
	for (int i = 0; i < 8; i++)
		cpu.d[i] = r32(Camera_RAM + i * 4);
	for (int i = 0; i < 8; i++)
		w32(Camera_RAM_copy + i * 4, cpu.d[i]);
	for (int i = 0; i < 4; i++)
		cpu.d[i] = r32(Scroll_flags + i * 4);
	for (int i = 0; i < 4; i++)
		w32(Scroll_flags_copy + i * 4, cpu.d[i]);
	LoadTilesAsYouMove();

	startZ80();

	SETW(d0, r16(Ending_VInt_Subrout));
	if (W(d0) == 0)
		return;
	w16(Ending_VInt_Subrout, 0);
	/* off_D3C */
	u16 index = W(d0);
	SETW(d0, r16(off_D3C - 2 + index));
	switch (index) {
	case 2:
		dmaFillVRAM(0, VRAM_EndSeq_Plane_A_Name_Table, VRAM_EndSeq_Plane_Table_Size); /* VRAM Fill $C000 with $2000 zeros */
		break;
	case 4:
		dmaFillVRAM(0, VRAM_EndSeq_Plane_B_Name_Table2, VRAM_EndSeq_Plane_Table_Size);
		dmaFillVRAM(0, VRAM_EndSeq_Plane_A_Name_Table, VRAM_EndSeq_Plane_Table_Size);

		a6 = VDP_control_port;
		w16(a6, 0x8B00); /* EXT-INT off, V scroll by screen, H scroll by screen */
		w16(a6, 0x8400 | (VRAM_EndSeq_Plane_B_Name_Table2 / 0x2000)); /* PNT B base: $4000 */
		w16(a6, 0x9011); /* Scroll table size: 64x64 */
		a1 = Chunk_Table;
		d0 = vdpComm(VRAM_EndSeq_Plane_A_Name_Table + planeLoc(64, 22, 33), VRAM, WRITE); /* $50AC0003 */
		d1 = 23 - 1;
		d2 = 15 - 1;
		PlaneMapToVRAM_H40();
		break;
	default:
		not_yet_fatal("Vint_Ending: index outside off_D3C");
		break;
	}
}

/* VintSub16 */
static void Vint_Menu(void)
{
	stopZ80();

	ReadJoypads();

	dma68kToVDP(Normal_palette, 0x0000, palette_line_size * 4, CRAM);
	dma68kToVDP(Sprite_Table, VRAM_Sprite_Attribute_Table, VRAM_Sprite_Attribute_Table_Size, VRAM);
	dma68kToVDP(Horiz_Scroll_Buf, VRAM_Horiz_Scroll_Table, VRAM_Horiz_Scroll_Table_Size, VRAM);

	ProcessDMAQueue();
	sndDriverInput();

	startZ80();

	ProcessDPLC();
	if (r16(Demo_Time_left) != 0)
		w16(Demo_Time_left, r16(Demo_Time_left) - 1);
}

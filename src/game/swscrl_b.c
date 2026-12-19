/*
 * Background scrolling ("software scroll managers"), second half, and the
 * routines that move the background cameras and flag the rows and columns
 * of the background that need redrawing.
 * s2.asm: SwScrl_CNZ, SwScrl_CNZ_GenerateScrollValues, SwScrl_CNZ_2P,
 * SwScrl_CPZ, SwScrl_DEZ, SwScrl_ARZ, SwScrl_SCZ, SwScrl_Minimal,
 * SwScrl_HPZ_Continued, SetHorizVertiScrollFlagsBG, SetHorizScrollFlagsBG,
 * SetVertiScrollFlagsBG, SetVertiScrollFlagsBG2, SetHorizScrollFlagsBG_ARZ,
 * SetHorizScrollFlagsBG2.
 *
 * FIX: cnz_2p_tails_scroll_rows - In 2P Casino Night, the extra lines of Tails' screen shift every background row to the wrong scroll value
 * FIX: hscroll_buffer_overflow - Chemical Plant's (and Hidden Palace's) background scrolling writes past the end of the scroll buffer
 * FIX: dez_shake_parallax - Death Egg's background parallax distorts while the screen shakes
 * FIX: arz_shake_parallax - Aquatic Ruin's background parallax distorts while the screen shakes
 */
#include "s2.h"

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* move.l d0,(a1)+ */
#define PUT_D0() do { w32(a1, d0); a1 += 4; } while (0)

/* divs.w #divisor,reg (the register is left alone on overflow) */
static void divs_w(u32 *reg, s16 divisor)
{
	s32 quotient = (s32)*reg / divisor, remainder = (s32)*reg % divisor;
	if (quotient >= -0x8000 && quotient <= 0x7FFF)
		*reg = (u32)(u16)remainder << 16 | (u16)quotient;
}

/* bset dn,(address) */
static void bset_mem(u32 address, u32 bit)
{
	w8(address, r8(address) | 1 << (bit & 7));
}

/* loc_D0C6: */
void SwScrl_CNZ(void)
{
	bool carry;

	/* Use different background scrolling code for two player mode. */
	if (r16(Two_player_mode) != 0) {
		SwScrl_CNZ_2P();
		return;
	}

	/* Update 'Camera_BG_Y_pos'. */
	SETW(d0, r16(Camera_Y_pos));
	SETW(d0, W(d0) >> 6);
	w16(Camera_BG_Y_pos, W(d0));

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Populate a list of horizontal scroll values for each row.
	 * The background is broken up into multiple rows of arbitrary
	 * heights, with each row getting its own scroll value.
	 * This is used to create an elaborate parallax effect. */
	SETW(d2, r16(Camera_X_pos));
	SwScrl_CNZ_GenerateScrollValues();

	/* Use the list of row scroll values and a list of row heights to fill
	 * 'Horiz_Scroll_Buf'. */
	a3 = SwScrl_CNZ_RowHeights;
	a2 = TempArray_LayerDef;
	a1 = Horiz_Scroll_Buf;
	SETW(d1, r16(Camera_BG_Y_pos));

	d0 = 0;

	/* Find the first visible scrolling section */
	do { /* .segmentLoop: */
		SETB(d0, r8(a3)); a3 += 1; /* Number of lines in this segment */
		a2 += 2;
		carry = W(d1) < W(d0);
		SETW(d1, W(d1) - W(d0));   /* Does this segment have any visible lines? */
	} while (!carry);              /* Branch if not */

	SETW(d1, -W(d1));              /* d1 = number of lines to draw in this segment */
	a2 -= 2;
	SETW(d2, screen_height - 1);   /* Number of rows in hscroll buffer */
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, -W(d0));
	SWAP(d0);
	SETW(d0, r16(a2)); a2 += 2;    /* Fetch scroll value for this row... */
	SETW(d0, -W(d0));              /* ...and flip sign for VDP */

rowLoop:
	PUT_D0();
	SETW(d1, W(d1) - 1);           /* Has the current segment finished? */
	if (W(d1) != 0)
		goto nextRow;              /* Branch if not */

nextSegment:
	SETW(d0, r16(a2)); a2 += 2;    /* Fetch scroll value for this row... */
	SETW(d0, -W(d0));              /* ...and flip sign for VDP */
	SETB(d1, r8(a3)); a3 += 1;     /* Fetch a new line count */
	if (B(d1) == 0)
		goto isRipplingSegment;    /* Branch if special segment */

nextRow:
	if (dbf(&d2))
		goto rowLoop;

	return;

isRipplingSegment:
	/* This row is 16 pixels tall. */
	SETW(d1, 16 - 1);
	SETW(d3, W(d0));
	/* Animate the rippling effect every 8 frames. */
	SETB(d0, r8(Vint_runcount + 3));
	SETW(d0, W(d0) >> 3);
	SETW(d0, -W(d0));
	SETW(d0, W(d0) & 0x1F);
	a4 = SwScrl_RippleData;
	a4 = a4 + EXT16(W(d0));

	do { /* .rippleLoop: */
		SETB(d0, r8(a4)); a4 += 1;
		SETW(d0, EXT8(B(d0)));
		SETW(d0, W(d0) + W(d3));
		PUT_D0();
	} while (dbf(&d1));

	/* We've done 16 lines, so subtract them from the counter. */
	SETW(d2, W(d2) - 16);
	goto nextSegment;
}

/* sub_D160: */
void SwScrl_CNZ_GenerateScrollValues(void)
{
	/* Populate a list of horizontal scroll values for each row.
	 * The background is broken up into multiple rows of arbitrary
	 * heights, with each row getting its own scroll value.
	 * This is used to create an elaborate parallax effect. */
	a1 = TempArray_LayerDef;
	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 3);
	SETW(d0, W(d0) - W(d2));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 5;
	d0 <<= 8;
	d3 = 0;
	SETW(d3, W(d2));

	SETW(d1, 7 - 1);
	do {
		w16(a1, W(d3)); a1 += 2;
		SWAP(d3);
		d3 += d0;
		SWAP(d3);
	} while (dbf(&d1));

	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 3);
	w16(a1 + 4, W(d0));
	SETW(d0, (s16)W(d0) >> 1);
	w16(a1, W(d0)); a1 += 2;
	w16(a1, W(d0)); a1 += 2;
}

/* sub_D216: (.doBackground of SwScrl_CNZ_2P)
 * With own_segment_size set, this starts at '.useOwnSegmentSize', with the
 * first segment's height already in d3 (and d1 and a2 set up by the caller). */
static void SwScrl_CNZ_2P_doBackground(bool own_segment_size)
{
	bool carry;

	if (own_segment_size)
		goto useOwnSegmentSize;

	SETW(d1, W(d1) >> 1);
	a2 = TempArray_LayerDef;
	d3 = 0;

	/* Find the first visible scrolling section */
	do { /* .segmentLoop: */
		SETB(d3, r8(a3)); a3 += 1; /* Number of lines in this segment */

useOwnSegmentSize:
		a2 += 2;
		carry = W(d1) < W(d3);
		SETW(d1, W(d1) - W(d3));   /* Does this segment have any visible lines? */
	} while (!carry);              /* Branch if not */

	SETW(d1, -W(d1));              /* d1 = number of lines to draw in this segment */
	a2 -= 2;
	SETW(d0, -W(d0));
	SWAP(d0);
	SETW(d0, r16(a2)); a2 += 2;    /* Fetch scroll value for this row... */
	SETW(d0, -W(d0));              /* ...and flip sign for VDP */

rowLoop:
	PUT_D0();
	SETW(d1, W(d1) - 1);           /* Has the current segment finished? */
	if (W(d1) != 0)
		goto nextRow;              /* Branch if not */

nextSegment:
	SETW(d0, r16(a2)); a2 += 2;    /* Fetch scroll value for this row... */
	SETW(d0, -W(d0));              /* ...and flip sign for VDP */
	SETB(d1, r8(a3)); a3 += 1;     /* Fetch a new line count */
	if (B(d1) == 0)
		goto isRipplingSegment;    /* Branch if special segment */

nextRow:
	if (dbf(&d2))
		goto rowLoop;

	return;

isRipplingSegment:
	/* This row is 8 pixels tall. */
	SETW(d1, 8 - 1);
	SETW(d3, W(d0));
	/* Animate the rippling effect every 8 frames. */
	SETB(d0, r8(Vint_runcount + 3));
	SETW(d0, W(d0) >> 3);
	SETW(d0, -W(d0));
	SETW(d0, W(d0) & 0x1F);
	a4 = SwScrl_RippleData;
	a4 = a4 + EXT16(W(d0));

	do { /* .rippleLoop: */
		SETB(d0, r8(a4)); a4 += 1;
		SETW(d0, EXT8(B(d0)));
		SETW(d0, W(d0) + W(d3));
		PUT_D0();
	} while (dbf(&d1));

	/* We've done 8 lines, so subtract them from the counter. */
	SETW(d2, W(d2) - 8);
	goto nextSegment;
}

/* loc_D194: */
void SwScrl_CNZ_2P(void)
{
	/* Do player 1's background. */

	/* Update 'Camera_BG_Y_pos'. */
	SETW(d0, r16(Camera_Y_pos));
	SETW(d0, W(d0) >> 6);
	w16(Camera_BG_Y_pos, W(d0));

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Only allow the screen to vertically scroll two pixels at a time. */
	w32(Vscroll_Factor, r32(Vscroll_Factor) & 0xFFFEFFFE);

	/* Populate a list of horizontal scroll values for each row.
	 * The background is broken up into multiple rows of arbitrary
	 * heights, with each row getting its own scroll value.
	 * This is used to create an elaborate parallax effect. */
	SETW(d2, r16(Camera_X_pos));
	SwScrl_CNZ_GenerateScrollValues();

	/* Use the list of row scroll values and a list of row heights to fill
	 * 'Horiz_Scroll_Buf'. */
	a1 = Horiz_Scroll_Buf;
	SETW(d1, r16(Camera_BG_Y_pos));
	d0 = 0;
	SETW(d0, r16(Camera_X_pos));
	SETW(d2, 112 - 1);
	a3 = SwScrl_CNZ2P_RowHeights_P1;
	SwScrl_CNZ_2P_doBackground(false);

	/* Do player 2's background. */

	/* Update 'Camera_BG_Y_pos'. */
	SETW(d0, r16(Camera_Y_pos_P2));
	SETW(d0, W(d0) >> 6);
	w16(Camera_BG_Y_pos_P2, W(d0));

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_P2_BG, W(d0));
	w16(Vscroll_Factor_P2_BG, r16(Vscroll_Factor_P2_BG) - screen_height);

	/* Update the foreground's vertical scrolling. */
	w16(Vscroll_Factor_P2_FG, r16(Camera_Y_pos_P2));
	w16(Vscroll_Factor_P2_FG, r16(Vscroll_Factor_P2_FG) - screen_height);

	/* Only allow the screen to vertically scroll two pixels at a time. */
	w32(Vscroll_Factor_P2, r32(Vscroll_Factor_P2) & 0xFFFEFFFE);

	/* Populate a list of horizontal scroll values for each row.
	 * The background is broken up into multiple rows of arbitrary
	 * heights, with each row getting its own scroll value.
	 * This is used to create an elaborate parallax effect. */
	SETW(d2, r16(Camera_X_pos_P2));
	SwScrl_CNZ_GenerateScrollValues();

	/* Use the list of row scroll values and a list of row heights to fill
	 * 'Horiz_Scroll_Buf'.
	 * Tails' screen is slightly taller, to fill the gap between the two
	 * screens. */
	a1 = Horiz_Scroll_Buf + (112 - 4) * 2 * 2;
	SETW(d1, r16(Camera_BG_Y_pos_P2));
	d0 = 0;
	SETW(d0, r16(Camera_X_pos_P2));
	SETW(d2, 112 + 4 - 1);

	if (fix.cnz_2p_tails_scroll_rows) {
		/* (In the fixed build SwScrl_CNZ2P_RowHeights_P2 is the entry after
		 * SwScrl_CNZ2P_RowHeights_P1, and the two extra 4s before the table
		 * do not exist.) */
		a3 = SwScrl_CNZ2P_RowHeights_P1 + 1;
		/* Use a similar trick to Mystic Cave Zone: override the first value
		 * in the code here. */
		SETW(d1, W(d1) >> 1);
		a2 = TempArray_LayerDef;
		/* Extend the first segment of 'SwScrl_CNZ2P_RowHeights' by 4 lines. */
		SETW(d3, 8 + 4);
		SwScrl_CNZ_2P_doBackground(true);
	} else {
		/* The table for player 2 starts with two extra segments of 4 lines.
		 * This doesn't have the effect that the developers intended: rather
		 * than just extend the topmost segment, it creates additional
		 * segments which cause the later segments to use the wrong scroll
		 * values. */
		a3 = SwScrl_CNZ2P_RowHeights_P2;
		SwScrl_CNZ_2P_doBackground(false);
	}
}

/* The part of SwScrl_CPZ from '.doLineBlocks' on: outputs d1+1 line blocks,
 * the first one starting d2 lines in. */
static void SwScrl_CPZ_doLineBlocks(void)
{
	int lines;

	/* Behaviour depends on which line block we're processing. */
	SETW(d0, r16(Camera_BG_X_pos));
	if (B(d4) == 18)
		goto doPartialSpecialLineBlock;
	if (B(d4) > 18)
		SETW(d0, r16(Camera_BG2_X_pos));
	SETW(d0, -W(d0));

	SETW(d2, W(d2) + W(d2));
	/* jmp .doPartialLineBlock(pc,d2.w): skip d2/2 of the 16 instructions */
	lines = 16 - (W(d2) >> 1);
	goto doPartialLineBlock;

doFullLineBlock:
	/* Behaviour depends on which line block we're processing. */
	SETW(d0, r16(Camera_BG_X_pos));
	if (B(d4) == 18)
		goto doFullSpecialLineBlock;
	if (B(d4) > 18)
		SETW(d0, r16(Camera_BG2_X_pos));
	SETW(d0, -W(d0));
	lines = 16;

	/* This works like a Duff's Device. */
doPartialLineBlock:
	for (; lines > 0; lines--) /* rept 16 */
		PUT_D0();
	SETB(d4, B(d4) + 1); /* Next line block. */
	if (dbf(&d1))
		goto doFullLineBlock;
	return;

/* loc_D34A: */
doPartialSpecialLineBlock:
	/* Invert the offset into the starting block to obtain the number of
	 * lines to output minus 1. */
	SETW(d0, 0xF);
	SETW(d0, W(d0) - W(d2));
	SETW(d2, W(d0));
	goto doSpecial;

doFullSpecialLineBlock:
	/* A block is 16 lines. */
	SETW(d2, 16 - 1);
doSpecial:
	/* The special block row has a ripple effect applied to it. */
	SETW(d3, r16(Camera_BG_X_pos));
	SETW(d3, -W(d3));
	SETW(d0, r16(TempArray_LayerDef));
	SETW(d0, W(d0) & 0x1F);
	a2 = SwScrl_RippleData;
	a2 = a2 + EXT16(W(d0));

	do { /* .doLine: */
		SETB(d0, r8(a2)); a2 += 1;
		SETW(d0, EXT8(B(d0)));
		SETW(d0, W(d0) + W(d3));
		PUT_D0();
	} while (dbf(&d2));

	SETB(d4, B(d4) + 1); /* Next block. */
	if (dbf(&d1))
		goto doFullLineBlock;
}

/* loc_D27C: */
void SwScrl_CPZ(void)
{
	/* Update scroll flags, to dynamically load more of the background as
	 * the player moves around. */
	SETW(d4, r16(Camera_X_pos_diff));
	d4 = (u32)EXT16(W(d4));
	d4 <<= 5;
	SETW(d5, r16(Camera_Y_pos_diff));
	d5 = (u32)EXT16(W(d5));
	d5 <<= 6;
	SetHorizVertiScrollFlagsBG();

	/* Ditto. */
	SETW(d4, r16(Camera_X_pos_diff));
	d4 = (u32)EXT16(W(d4));
	d4 <<= 7;
	d6 = scroll_flag_advanced_bg2_left;
	SetHorizScrollFlagsBG2();

	/* Update 'Camera_BG2_Y_pos'. */
	SETW(d0, r16(Camera_BG_Y_pos));
	w16(Camera_BG2_Y_pos, W(d0));

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, W(d0));

	/* Merge BG1's and BG2's scroll flags into BG3... */
	SETB(d0, r8(Scroll_flags_BG));
	SETB(d0, B(d0) | r8(Scroll_flags_BG2));
	w8(Scroll_flags_BG3, B(d0));

	/* ...then clear BG1's and BG2's scroll flags.
	 * This zone basically uses its own dynamic background loader. */
	w8(Scroll_flags_BG, 0);
	w8(Scroll_flags_BG2, 0);

	/* Every 8 frames, subtract 1 from 'TempArray_LayerDef'.
	 * This animates the 'special line block'. */
	SETB(d1, r8(Vint_runcount + 3));
	SETW(d1, W(d1) & 7);
	if (W(d1) == 0)
		w16(TempArray_LayerDef, r16(TempArray_LayerDef) - 1);

	a0 = CPZ_CameraSections + 1;
	SETW(d0, r16(Camera_BG_Y_pos));
	SETW(d2, W(d0));
	SETW(d0, W(d0) & 0x3F0);
	SETW(d0, W(d0) >> 4);
	a0 = a0 + EXT16(W(d0)); /* 'a0' goes completely unused after this... */
	SETW(d4, W(d0));
	/* 'd4' now holds the index of the current line block. */

	a1 = Horiz_Scroll_Buf;

	if (fix.hscroll_buffer_overflow) {
		SETW(d1, screen_height / block_height - 1);
	} else {
		/* The '+1' is so that, if one block is partially-offscreen at the
		 * top, then another will fill the gap at the bottom of the screen.
		 * This causes 'Horiz_Scroll_Buf' to overflow due to a lack of
		 * bounds-checking. This was likely a deliberate optimisation. Still,
		 * it's possible to avoid this without any performance penalty with a
		 * little extra code. See below. */
		SETW(d1, screen_height / block_height + 1 - 1);
	}

	/* Set up the foreground part of the horizontal scroll value. */
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, -W(d0));
	SWAP(d0);

	/* Get the offset into the starting block. */
	SETW(d2, W(d2) & 0xF);

	if (fix.hscroll_buffer_overflow) {
		/* See above. */

		/* Back this up, because we'll need it later. */
		SETW(d5, W(d2));
		/* If this is 0, then we won't need to do an extra block, so skip
		 * ahead. */
		if (W(d5) != 0) {
			/* Process the first set of line blocks. */
			SwScrl_CPZ_doLineBlocks();

			/* Do one last line block. */
			d1 = 1 - 1;

			/* Invert 'd2' to get the number of lines in the first block that we
			 * skipped, so that we can do them now. */
			SETW(d2, 0x10);
			SETW(d2, W(d2) - W(d5));
		}
		/* Process the final line block. */
	}

	SwScrl_CPZ_doLineBlocks();
}

/* Handle screen shaking when the final boss explodes (part of SwScrl_DEZ). */
static void SwScrl_DEZ_shake(void)
{
	if (r8(Screen_Shaking_Flag) == 0)
		return;
	w16(DEZ_Shake_Timer, r16(DEZ_Shake_Timer) - 1);
	if ((s16)r16(DEZ_Shake_Timer) < 0)
		w8(Screen_Shaking_Flag, 0);
	SETW(d0, r16(Level_frame_counter));
	SETW(d0, W(d0) & 0x3F);
	a1 = SwScrl_RippleData;
	a1 = a1 + EXT16(W(d0));
	d0 = 0;
	SETB(d0, r8(a1)); a1 += 1;
	w16(Vscroll_Factor_FG, r16(Vscroll_Factor_FG) + W(d0));
	w16(Vscroll_Factor_BG, r16(Vscroll_Factor_BG) + W(d0));
	w16(Camera_Y_pos_copy, r16(Camera_Y_pos_copy) + W(d0));
	if (fix.dez_shake_parallax)
		SETW(d3, W(d0));
	SETB(d2, r8(a1)); a1 += 1;
	w16(Camera_X_pos_copy, r16(Camera_X_pos_copy) + W(d2));
}

/* addq.w #n,(a2)+ */
#define ADDQ_A2(n) do { w16(a2, r16(a2) + (n)); a2 += 2; } while (0)

/* loc_D382: */
void SwScrl_DEZ(void)
{
	bool carry;

	/* Update scroll flags, to dynamically load more of the background as
	 * the player moves around. */
	SETW(d4, r16(Camera_X_pos_diff));
	d4 = (u32)EXT16(W(d4));
	d4 <<= 8;
	SETW(d5, r16(Camera_Y_pos_diff));
	d5 = (u32)EXT16(W(d5));
	d5 <<= 8;
	SetHorizVertiScrollFlagsBG();

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	if (fix.dez_shake_parallax) {
		/* The screen shaking is not applied to the background parallax
		 * scrolling, causing it to distort. This is trivial to fix: just add
		 * the Y component of the shaking to the camera's Y position.
		 * This block of code also has to be moved to the start of this
		 * function. */

		/* Handle screen shaking when the final boss explodes. */
		d2 = 0;
		d3 = 0;
		SwScrl_DEZ_shake();
	}

	/* Populate a list of horizontal scroll values for each row.
	 * The background is broken up into multiple rows of arbitrary
	 * heights, with each row getting its own scroll value.
	 * This is used to create an elaborate parallax effect. */
	SETW(d4, r16(Camera_X_pos));
	a2 = TempArray_LayerDef;

	/* Empty space with no stars. */
	w16(a2, W(d4)); a2 += 2;

	/* These seemingly random numbers control how fast each row of stars
	 * scrolls by. */
	ADDQ_A2(3);
	ADDQ_A2(2);
	ADDQ_A2(4);
	ADDQ_A2(1);
	ADDQ_A2(2);
	ADDQ_A2(4);
	ADDQ_A2(3);
	ADDQ_A2(4);
	ADDQ_A2(2);
	ADDQ_A2(6);
	ADDQ_A2(3);
	ADDQ_A2(4);
	ADDQ_A2(1);
	ADDQ_A2(2);
	ADDQ_A2(4);
	ADDQ_A2(3);
	ADDQ_A2(2);
	ADDQ_A2(3);
	ADDQ_A2(4);
	ADDQ_A2(1);
	ADDQ_A2(3);
	ADDQ_A2(4);
	ADDQ_A2(2);
	w16(a2, r16(a2) + 1);

	/* This is to make one row go at half speed (1 pixel every other
	 * frame). */
	SETW(d0, r16(a2)); a2 += 2;
	d1 = 0;
	SETW(d1, W(d0));
	SETW(d0, W(d0) >> 1);
	w16(a2, W(d0)); a2 += 2;

	/* More star speeds... */
	ADDQ_A2(3);
	ADDQ_A2(2);
	ADDQ_A2(4);

	/* Now do Earth. */
	SWAP(d1);
	d0 = d1;
	d1 >>= 3;
	d0 -= d1;
	SWAP(d0);
	w16(a2 + 4, W(d0));

	SWAP(d0);
	d0 -= d1;
	SWAP(d0);
	w16(a2 + 2, W(d0));

	SWAP(d0);
	d0 -= d1;
	SWAP(d0);
	w16(a2, W(d0)); a2 += 2;

	/* Skip past the rows we just did. */
	a2 += 2 * 2;

	ADDQ_A2(1);

	/* Do the sky. */
	w16(a2, W(d4)); a2 += 2;
	w16(a2, W(d4)); a2 += 2;
	w16(a2, W(d4)); a2 += 2;

	/* Use the list of row scroll values and a list of row heights to fill
	 * 'Horiz_Scroll_Buf'. */
	a3 = SwScrl_DEZ_RowHeights;
	a2 = TempArray_LayerDef;
	a1 = Horiz_Scroll_Buf;
	SETW(d1, r16(Camera_BG_Y_pos));
	if (fix.dez_shake_parallax) {
		/* Apply screen shaking effect to the background parallax scrolling. */
		SETW(d1, W(d1) + W(d3));
	}

	d0 = 0;

	/* Find the first visible scrolling section */
	do { /* .segmentLoop: */
		SETB(d0, r8(a3)); a3 += 1; /* Number of lines in this segment */
		a2 += 2;
		carry = W(d1) < W(d0);
		SETW(d1, W(d1) - W(d0));   /* Does this segment have any visible lines? */
	} while (!carry);              /* Branch if not */

	SETW(d1, -W(d1));              /* d1 = number of lines to draw in this segment */
	a2 -= 2;
	SETW(d2, screen_height - 1);   /* Number of rows in hscroll buffer */
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, -W(d0));
	SWAP(d0);
	SETW(d0, r16(a2)); a2 += 2;    /* Fetch scroll value for this row... */
	SETW(d0, -W(d0));              /* ...and flip sign for VDP */

	do { /* .rowLoop: */
		PUT_D0();
		SETW(d1, W(d1) - 1);       /* Has the current segment finished? */
		if (W(d1) == 0) {          /* Branch if not */
			SETB(d1, r8(a3)); a3 += 1;  /* Fetch a new line count */
			SETW(d0, r16(a2)); a2 += 2; /* Fetch scroll value for this row... */
			SETW(d0, -W(d0));           /* ...and flip sign for VDP */
		}
		/* .nextRow: */
	} while (dbf(&d2));

	if (!fix.dez_shake_parallax) {
		/* The screen shaking is not applied to the background parallax
		 * scrolling, causing it to distort. (See above.) */

		/* Handle screen shaking when the final boss explodes. */
		d2 = 0;
		SwScrl_DEZ_shake();
	}
}

/* loc_D4AE: */
void SwScrl_ARZ(void)
{
	bool carry;

	/* Update scroll flags, to dynamically load more of the background as
	 * the player moves around. */
	SETW(d4, r16(Camera_X_pos_diff));
	d4 = (u32)EXT16(W(d4));
	d4 = (u32)((s32)(s16)W(d4) * 281); /* muls.w #281,d4 */
	d6 = scroll_flag_bg1_left;
	SetHorizScrollFlagsBG_ARZ();

	/* Ditto. */
	SETW(d5, r16(Camera_Y_pos_diff));
	d5 = (u32)EXT16(W(d5));
	d5 <<= 7;
	/* Curiously, the background moves vertically at different speeds
	 * depending on what the current act is. */
	if (r8(Current_Act) == 0)
		d5 <<= 1;
	d6 = scroll_flag_bg1_up_whole_row_2;
	SetVertiScrollFlagsBG();

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Handle the screen shaking during the boss fight. */
	d2 = 0;
	if (fix.arz_shake_parallax) {
		/* The screen shaking is not applied to the background parallax
		 * scrolling, causing it to distort. This is trivial to fix: just add
		 * the Y component of the shaking to the camera's Y position. */
		d3 = 0;
	}
	if (r8(Screen_Shaking_Flag) != 0) {
		SETW(d0, r16(Level_frame_counter));
		SETW(d0, W(d0) & 0x3F);
		a1 = SwScrl_RippleData;
		a1 = a1 + EXT16(W(d0));
		d0 = 0;
		/* Shake camera Y-pos */
		SETB(d0, r8(a1)); a1 += 1;
		w16(Vscroll_Factor_FG, r16(Vscroll_Factor_FG) + W(d0));
		w16(Vscroll_Factor_BG, r16(Vscroll_Factor_BG) + W(d0));
		w16(Camera_Y_pos_copy, r16(Camera_Y_pos_copy) + W(d0));
		if (fix.arz_shake_parallax)
			SETW(d3, W(d0)); /* Ditto */
		/* Shake camera X-pos */
		SETB(d2, r8(a1)); a1 += 1;
		w16(Camera_X_pos_copy, r16(Camera_X_pos_copy) + W(d2));
	}

	/* .screenNotShaking: */
	/* Populate a list of horizontal scroll values for each row.
	 * The background is broken up into multiple rows of arbitrary
	 * heights, with each row getting its own scroll value.
	 * This is used to create an elaborate parallax effect. */
	a2 = TempArray_LayerDef; /* Starts at BG scroll row 1 */
	a3 = a2 + 3 * 2;         /* Starts at BG scroll row 4 */

	/* Set up the speed of each row (there are 16 rows in total) */
	SETW(d0, r16(Camera_X_pos));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 4;
	divs_w(&d0, 10);
	d0 = (u32)EXT16(W(d0));
	d0 <<= 4;
	d0 <<= 8;
	d1 = d0;

	/* Set row 4's speed */
	SWAP(d1);
	w16(a3, W(d1)); a3 += 2; /* Top row of background moves 10 times slower than foreground */
	SWAP(d1);
	d1 += d1;
	d1 += d0;
	/* Set rows 5-10's speed */
	for (int i = 0; i < 6; i++) { /* rept 6 */
		SWAP(d1);
		w16(a3, W(d1)); a3 += 2; /* Next row moves 3 times faster than top row, then next row is 4 times faster, then 5, etc. */
		SWAP(d1);
		d1 += d0;
	}
	/* Set row 11's speed */
	SWAP(d1);
	w16(a3, W(d1)); a3 += 2;

	/* These instructions reveal that ARZ had slightly different scrolling,
	 * at one point:
	 * Above the background's mountains is a row of leaves, which is actually
	 * composed of three separately-scrolling rows. According to this code,
	 * the first and third rows were meant to scroll at a different speed to the
	 * second. Possibly due to how bad it looks, the speed values are overwritten
	 * a few instructions later, so all three move at the same speed.
	 * This code seems to pre-date the Simon Wai build, which uses the same
	 * scrolling as the final game. */
	w16(a2, W(d1));     /* Set row 1's speed */
	w16(a2 + 4, W(d1)); /* Set row 3's speed */

	SETW(d0, r16(Camera_BG_X_pos));
	w16(a2 + 2, W(d0));      /* Set row 2's speed */
	w16(a2 + 0x16, W(d0));   /* Set row 12's speed */
	w16(a2 + 0, W(d0));      /* Overwrite row 1's speed (now same as row 2's) */
	w16(a2 + 4, W(d0));      /* Overwrite row 3's speed (now same as row 2's) */
	w16(a2 + 12 * 2, W(d0)); /* Set row 13's speed */
	w16(a2 + 13 * 2, W(d0)); /* Set row 14's speed */
	w16(a2 + 14 * 2, W(d0)); /* Set row 15's speed */
	w16(a2 + 15 * 2, W(d0)); /* Set row 16's speed */

	/* Use the list of row scroll values and a list of row heights to fill
	 * 'Horiz_Scroll_Buf'. */
	a3 = SwScrl_ARZ_RowHeights;
	a2 = TempArray_LayerDef;
	a1 = Horiz_Scroll_Buf;
	SETW(d1, r16(Camera_BG_Y_pos));
	if (fix.arz_shake_parallax)
		SETW(d1, W(d1) + W(d3)); /* Ditto */
	d0 = 0;

	/* Find which row of background is visible at the top of the screen */
	do { /* .findTopRowLoop: */
		SETB(d0, r8(a3)); a3 += 1; /* Get row height */
		a2 += 2;                   /* Next row speed (note: is off by 2. This is fixed below) */
		carry = W(d1) < W(d0);
		SETW(d1, W(d1) - W(d0));
	} while (!carry);              /* If current row is above the screen, loop and do next row */

	SETW(d1, -W(d1));              /* d1 now contains how many pixels of the row is currently on-screen */
	a2 -= 2;                       /* Get correct row speed */

	SETW(d2, screen_height - 1);   /* Height of screen */
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, -W(d0));
	SWAP(d0);                      /* Store FG X-pos in upper 16-bits... */
	SETW(d0, r16(a2)); a2 += 2;    /* ...and BG X-pos in lower 16 bits, as Horiz_Scroll_Buf expects it */
	SETW(d0, -W(d0));

	do {
		PUT_D0();                  /* Write 1 FG Horizontal Scroll value, and 1 BG Horizontal Scroll value */
		SETW(d1, W(d1) - 1);       /* Loop until row at top of screen is done */
		if (W(d1) == 0) {
			SETB(d1, r8(a3)); a3 += 1;  /* Once that row is done, go to next row... */
			SETW(d0, r16(a2)); a2 += 2; /* ...and use next speed */
			SETW(d0, -W(d0));
		}
	} while (dbf(&d2));            /* Loop until Horiz_Scroll_Buf is full */
}

/* loc_D5DE: */
void SwScrl_SCZ(void)
{
	if (r16(Debug_placement_mode) != 0) {
		SwScrl_Minimal();
		return;
	}

	/* Set the flags to dynamically load the foreground manually. This is
	 * normally done in 'DeformBgLayer'. */
	a1 = Camera_X_pos;
	a3 = Scroll_flags;
	a4 = Camera_X_pos_diff;
	SETW(d0, r16(Tornado_Velocity_X));
	SETW(d4, r16(a1));
	SETW(d0, W(d0) + r16(a1));
	SETW(d1, W(d0));
	SETW(d1, W(d1) - r16(a1));
	SETW(d1, W(d1) << 8);
	w16(a1, W(d0));
	w16(a4, W(d1));
	a2 = Horiz_block_crossed_flag;
	SetHorizScrollFlags();

	/* Ditto. */
	a1 = Camera_Y_pos;
	a4 = Camera_Y_pos_diff;
	SETW(d0, r16(Tornado_Velocity_Y));
	SETW(d4, r16(a1));
	SETW(d0, W(d0) + r16(a1));
	SETW(d1, W(d0));
	SETW(d1, W(d1) - r16(a1));
	SETW(d1, W(d1) << 8);
	w16(a1, W(d0));
	w16(a4, W(d1));
	a2 = Verti_block_crossed_flag;
	SetVertiScrollFlags();

	/* Update scroll flags, to dynamically load more of the background as
	 * the player moves around. */
	SETW(d4, r16(Camera_X_pos_diff));
	if (W(d4) != 0)
		SETW(d4, 0x100);
	d4 = (u32)EXT16(W(d4));
	d4 <<= 7;
	d5 = 0;
	SetHorizVertiScrollFlagsBG();

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Update the background's (and foreground's) horizontal scrolling.
	 * This is very basic: there is no parallax effect here. */
	a1 = Horiz_Scroll_Buf;
	SETW(d1, screen_height - 1);
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, -W(d0));
	SWAP(d0);
	SETW(d0, r16(Camera_BG_X_pos));
	SETW(d0, -W(d0));

	do {
		PUT_D0();
	} while (dbf(&d1));
}

/* loc_D666: */
void SwScrl_Minimal(void)
{
	/* Set the flags to dynamically load the background as it moves. */
	SETW(d4, r16(Camera_X_pos_diff));
	d4 = (u32)EXT16(W(d4));
	d4 <<= 5;
	SETW(d5, r16(Camera_Y_pos_diff));
	d5 = (u32)EXT16(W(d5));
	d5 <<= 6;
	SetHorizVertiScrollFlagsBG();

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Update the background's (and foreground's) horizontal scrolling.
	 * This is very basic: there is no parallax effect here. */
	a1 = Horiz_Scroll_Buf;
	SETW(d1, screen_height - 1);
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, -W(d0));
	SWAP(d0);
	SETW(d0, r16(Camera_BG_X_pos));
	SETW(d0, -W(d0));

	do {
		PUT_D0();
	} while (dbf(&d1));
}

/* The part of SwScrl_HPZ_Continued from '.doLineBlocks' on: outputs d1+1
 * line blocks, the first one starting d2 lines in. */
static void SwScrl_HPZ_doLineBlocks(void)
{
	int lines;

	/* Turn d2 into an offset into '.doPartialLineBlock' (each instruction
	 * is 2 bytes long). */
	SETW(d2, W(d2) + W(d2));
	/* Get line block scroll value. */
	SETW(d0, r16(a2)); a2 += 2;
	/* Output the first line block. */
	lines = 16 - (W(d2) >> 1);

	for (;;) {
		/* This works like a Duff's Device. */
		for (; lines > 0; lines--) /* rept 16 */
			PUT_D0();
		if (!dbf(&d1))
			break;
		/* .doFullLineBlock: */
		/* Get next line block scroll value. */
		SETW(d0, r16(a2)); a2 += 2;
		lines = 16;
	}
}

/* unused...
 * loc_D69E: */
void SwScrl_HPZ_Continued(void)
{
	a1 = Horiz_Scroll_Buf;

	if (fix.hscroll_buffer_overflow) {
		SETW(d1, screen_height / block_height - 1);
	} else {
		/* The '+1' is so that, if one block is partially-offscreen at the
		 * top, then another will fill the gap at the bottom of the screen.
		 * This causes 'Horiz_Scroll_Buf' to overflow due to a lack of
		 * bounds-checking. This was likely a deliberate optimisation. Still,
		 * it's possible to avoid this without any performance penalty with a
		 * little extra code. See below. */
		SETW(d1, screen_height / block_height + 1 - 1);
	}

	/* Set up the foreground part of the horizontal scroll value. */
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, -W(d0));
	SWAP(d0);

	SETW(d2, W(d2) & 0xF);

	if (fix.hscroll_buffer_overflow) {
		/* See above. */

		/* Back this up, because we'll need it later. */
		SETW(d5, W(d2));
		/* If this is 0, then we won't need to do an extra block, so skip
		 * ahead. */
		if (W(d5) != 0) {
			/* Process the first set of line blocks. */
			SwScrl_HPZ_doLineBlocks();

			/* Do one last line block. */
			d1 = 1 - 1;

			/* Invert 'd2' to get the number of lines in the first block that we
			 * skipped, so that we can do them now. */
			SETW(d2, 0x10);
			SETW(d2, W(d2) - W(d5));
		}
		/* Process the final line block. */
	}

	SwScrl_HPZ_doLineBlocks();
}

/* ---------------------------------------------------------------------------
 * d4 is horizontal, d5 vertical, derived from $FFFFEEB0 & $FFFFEEB2 respectively
 * sub_D89A: Hztl_Vrtc_Bg_Deformation:
 * used by lev2, MTZ, HTZ, CPZ, DEZ, SCZ, Minimal
 * --------------------------------------------------------------------------- */
void SetHorizVertiScrollFlagsBG(void)
{
	d2 = r32(Camera_BG_X_pos);
	d0 = d2;
	d0 += d4; /* add x-shift for this frame */
	w32(Camera_BG_X_pos, d0);
	d1 = d0;
	SWAP(d1);
	SETW(d1, W(d1) & 0x10);
	SETB(d3, r8(Horiz_block_crossed_flag_BG));
	SETB(d1, B(d1) ^ B(d3));
	if (B(d1) == 0) {
		w8(Horiz_block_crossed_flag_BG, r8(Horiz_block_crossed_flag_BG) ^ 0x10);
		d0 -= d2;
		if ((s32)d0 < 0)
			w8(Scroll_flags_BG, r8(Scroll_flags_BG) | 1 << scroll_flag_bg1_left);
		else
			w8(Scroll_flags_BG, r8(Scroll_flags_BG) | 1 << scroll_flag_bg1_right);
	}
	d3 = r32(Camera_BG_Y_pos);
	d0 = d3;
	d0 += d5; /* add y-shift for this frame */
	w32(Camera_BG_Y_pos, d0);
	d1 = d0;
	SWAP(d1);
	SETW(d1, W(d1) & 0x10);
	SETB(d2, r8(Verti_block_crossed_flag_BG));
	SETB(d1, B(d1) ^ B(d2));
	if (B(d1) != 0)
		return;
	w8(Verti_block_crossed_flag_BG, r8(Verti_block_crossed_flag_BG) ^ 0x10);
	d0 -= d3;
	if ((s32)d0 < 0)
		w8(Scroll_flags_BG, r8(Scroll_flags_BG) | 1 << scroll_flag_bg1_up);
	else
		w8(Scroll_flags_BG, r8(Scroll_flags_BG) | 1 << scroll_flag_bg1_down);
}

/* sub_D904: Horizontal_Bg_Deformation:
 * used by WFZ, HTZ, HPZ */
void SetHorizScrollFlagsBG(void)
{
	d2 = r32(Camera_BG_X_pos);
	d0 = d2;
	d0 += d4; /* add x-shift for this frame */
	w32(Camera_BG_X_pos, d0);
	d1 = d0;
	SWAP(d1);
	SETW(d1, W(d1) & 0x10);
	SETB(d3, r8(Horiz_block_crossed_flag_BG));
	SETB(d1, B(d1) ^ B(d3));
	if (B(d1) != 0)
		return;
	w8(Horiz_block_crossed_flag_BG, r8(Horiz_block_crossed_flag_BG) ^ 0x10);
	d0 -= d2;
	if ((s32)d0 < 0) {
		bset_mem(Scroll_flags_BG, d6);
		return;
	}
	SETB(d6, B(d6) + 1);
	bset_mem(Scroll_flags_BG, d6);
}

/* sub_D938: Vertical_Bg_Deformation1:
 * used by WFZ, HTZ, HPZ, ARZ */
void SetVertiScrollFlagsBG(void)
{
	d3 = r32(Camera_BG_Y_pos);
	d0 = d3;
	d0 += d5; /* add y-shift for this frame */
	SetVertiScrollFlagsBG2();
}

/* loc_D940: Vertical_Bg_Deformation2: */
void SetVertiScrollFlagsBG2(void)
{
	w32(Camera_BG_Y_pos, d0);
	/* What this does is set a specific bit in `Scroll_flags_BG`
	 * every time the background crosses a vertical 16-pixel boundary */
	d1 = d0;
	SWAP(d1);
	SETW(d1, W(d1) & 0x10);
	SETB(d2, r8(Verti_block_crossed_flag_BG));
	SETB(d1, B(d1) ^ B(d2));
	if (B(d1) != 0)
		return;

	w8(Verti_block_crossed_flag_BG, r8(Verti_block_crossed_flag_BG) ^ 0x10);
	d0 -= d3;
	if ((s32)d0 < 0) {
		/* Background has moved down */
		bset_mem(Scroll_flags_BG, d6);
		return;
	}
	/* Background has moved up */
	SETB(d6, B(d6) + 1);
	bset_mem(Scroll_flags_BG, d6);
}

/* sub_D96C: ARZ_Bg_Deformation:
 * only used by ARZ */
void SetHorizScrollFlagsBG_ARZ(void)
{
	bool carry;

	d0 = r32(Camera_ARZ_BG_X_pos);
	d0 += d4;
	w32(Camera_ARZ_BG_X_pos, d0);
	a1 = Camera_BG_X_pos;
	SETW(d2, r16(a1));
	SETW(d0, r16(Camera_ARZ_BG_X_pos));
	carry = W(d0) < W(d2);
	SETW(d0, W(d0) - W(d2));
	if (carry) {
		/* Background has moved to the right */
		/* Limit the background's scrolling speed (my guess is that
		 * the game can't load more than one column of blocks per frame) */
		if ((s16)W(d0) <= -16)
			SETW(d0, (u16)-16);
	} else if (W(d0) != 0) {
		/* Background has moved to the left */
		if (W(d0) >= 16)
			SETW(d0, 16);
	} else {
		return;
	}
	SETW(d0, W(d0) + r16(a1));
	w16(a1, W(d0));
	SETW(d1, W(d0));
	SETW(d1, W(d1) & 0x10);
	SETB(d3, r8(Horiz_block_crossed_flag_BG));
	SETB(d1, B(d1) ^ B(d3));
	if (B(d1) != 0)
		return;
	w8(Horiz_block_crossed_flag_BG, r8(Horiz_block_crossed_flag_BG) ^ 0x10);
	SETW(d0, W(d0) - W(d2));
	if ((s16)W(d0) < 0) {
		bset_mem(Scroll_flags_BG, d6);
		return;
	}
	SETB(d6, B(d6) + 1);
	bset_mem(Scroll_flags_BG, d6);
}

/* sub_D9C8: CPZ_Bg_Deformation:
 * only used by CPZ */
void SetHorizScrollFlagsBG2(void)
{
	d2 = r32(Camera_BG2_X_pos);
	d0 = d2;
	d0 += d4;
	w32(Camera_BG2_X_pos, d0);
	d1 = d0;
	SWAP(d1);
	SETW(d1, W(d1) & 0x10);
	SETB(d3, r8(Horiz_block_crossed_flag_BG2));
	SETB(d1, B(d1) ^ B(d3));
	if (B(d1) != 0)
		return;
	w8(Horiz_block_crossed_flag_BG2, r8(Horiz_block_crossed_flag_BG2) ^ 0x10);
	d0 -= d2;
	if ((s32)d0 < 0) {
		bset_mem(Scroll_flags_BG2, d6);
		return;
	}
	SETB(d6, B(d6) + 1);
	bset_mem(Scroll_flags_BG2, d6);
}

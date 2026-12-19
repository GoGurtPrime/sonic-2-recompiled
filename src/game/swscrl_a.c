/*
 * Background scrolling ("software scroll managers"), first half.
 * s2.asm: SwScrl_EHZ_2P, SwScrl_WZ, SwScrl_MTZ, SwScrl_WFZ, SwScrl_HTZ,
 * HTZ_Screen_Shake, SwScrl_HTZ_2P, SwScrl_HPZ, SwScrl_OOZ, SwScrl_MCZ,
 * SwScrl_MCZ_2P. (SwScrl_EHZ is in camera.c, the rest in swscrl_b.c.)
 *
 * FIX: wfz_cloud_scroll_direction - Wing Fortress clouds speed up when going right and slow down when going left
 * FIX: wfz_missing_cloud_rows - Wing Fortress's lower clouds read their scroll data from past the end of a table
 * FIX: htz_cloud_jerk - Hill Top's clouds scroll jerkily because a fraction is thrown away
 * FIX: mcz_shake_parallax - Mystic Cave's background parallax distorts while the screen shakes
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

/* divu.w #divisor,reg */
static void divu_w(u32 *reg, u16 divisor)
{
	u32 quotient = *reg / divisor, remainder = *reg % divisor;
	if (quotient <= 0xFFFF)
		*reg = remainder << 16 | quotient;
}

/* ---------------------------------------------------------------------------
 * sub_C71A: (.doBackground of SwScrl_EHZ_2P)
 * --------------------------------------------------------------------------- */
static void SwScrl_EHZ_2P_doBackground(void)
{
	SETW(d0, -W(d0));
	SETW(d2, W(d0));
	SWAP(d0);
	SETW(d0, 0);

	do {
		PUT_D0();
	} while (dbf(&d1));

	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 6);

	/* Do 29 lines. */
	SETW(d1, 29 - 1);
	do {
		PUT_D0();
	} while (dbf(&d1));

	SETW(d3, W(d0));
	SETW(d1, r16(TempArray_LayerDef));
	SETW(d1, W(d1) & 0x1F);
	a2 = SwScrl_RippleData;
	a2 = a2 + EXT16(W(d1));

	/* Do 11 lines. */
	SETW(d1, 11 - 1);
	do {
		SETB(d0, r8(a2));
		a2 += 1;
		SETW(d0, EXT8(B(d0)));
		SETW(d0, W(d0) + W(d3));
		PUT_D0();
	} while (dbf(&d1));

	SETW(d0, 0);

	/* Do 5 lines. */
	SETW(d1, 5 - 1);
	do {
		PUT_D0();
	} while (dbf(&d1));

	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 4);

	/* Do 8 lines. */
	SETW(d1, 8 - 1);
	do {
		PUT_D0();
	} while (dbf(&d1));

	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 4);
	SETW(d1, W(d0));
	SETW(d1, (s16)W(d1) >> 1);
	SETW(d0, W(d0) + W(d1));

	/* Do 8 lines. */
	SETW(d1, 8 - 1);
	do {
		PUT_D0();
	} while (dbf(&d1));

	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 1);
	SETW(d1, W(d2));
	SETW(d1, (s16)W(d1) >> 3);
	SETW(d0, W(d0) - W(d1));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 8;
	divs_w(&d0, 0x30);
	d0 = (u32)EXT16(W(d0));
	d0 <<= 8;
	d3 = 0;
	SETW(d3, W(d2));
	SETW(d3, (s16)W(d3) >> 3);

	/* Do 40 lines. */
	SETW(d1, 40 - 1);
	do {
		w16(a1, W(d2));
		w16(a1 + 2, W(d3));
		a1 += 4;
		SWAP(d3);
		d3 += d0;
		SWAP(d3);
	} while (dbf(&d1));

	/* 11+29+11+5+8+8+40=112.
	 * No missing lines here. */
}

/* loc_C6C4: */
void SwScrl_EHZ_2P(void)
{
	/* Make the 'ripple' animate every 8 frames. */
	SETB(d1, r8(Vint_runcount + 3));
	SETW(d1, W(d1) & 7);
	if (W(d1) == 0)
		w16(TempArray_LayerDef, r16(TempArray_LayerDef) - 1);

	/* Do Player 1's screen. */

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Only allow the screen to vertically scroll two pixels at a time. */
	w32(Vscroll_Factor, r32(Vscroll_Factor) & 0xFFFEFFFE);

	/* Update the background's (and foreground's) horizontal scrolling.
	 * This creates an elaborate parallax effect. */
	a1 = Horiz_Scroll_Buf;
	SETW(d0, r16(Camera_X_pos));
	/* Do 11 lines. */
	SETW(d1, 11 - 1);
	SwScrl_EHZ_2P_doBackground();

	/* Do Player 2's screen. */

	/* Update the background's vertical scrolling. */
	d0 = 0;
	w16(Vscroll_Factor_P2_BG, W(d0));
	w16(Vscroll_Factor_P2_BG, r16(Vscroll_Factor_P2_BG) - screen_height);

	/* Update the foregrounds's vertical scrolling. */
	w16(Vscroll_Factor_P2_FG, r16(Camera_Y_pos_P2));
	w16(Vscroll_Factor_P2_FG, r16(Vscroll_Factor_P2_FG) - screen_height);

	/* Only allow the screen to vertically scroll two pixels at a time. */
	w32(Vscroll_Factor_P2, r32(Vscroll_Factor_P2) & 0xFFFEFFFE);

	/* Update the background's (and foreground's) horizontal scrolling.
	 * This creates an elaborate parallax effect.
	 * Tails' screen is slightly taller, to fill the gap between the two
	 * screens. */
	a1 = Horiz_Scroll_Buf + (screen_height / 2 - 4) * 2 * 2;
	SETW(d0, r16(Camera_X_pos_P2));
	/* Do 11+4 lines. */
	SETW(d1, 11 + 4 - 1);
	SwScrl_EHZ_2P_doBackground();
}

/* The body that SwScrl_WZ, SwScrl_MTZ and SwScrl_Minimal each have a copy of. */
static void minimal_scroll(void)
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

/* unused...
 * loc_C7BA: SwScrl_Lev2: */
void SwScrl_WZ(void)
{
	/* Just a duplicate of 'SwScrl_Minimal' (the code is there up to REV01). */
	minimal_scroll();
}

/* loc_C7F2: */
void SwScrl_MTZ(void)
{
	/* Just a duplicate of 'SwScrl_Minimal'. */
	minimal_scroll();
}

/* The entries that SwScrl_WFZ_Normal_Array is missing (see below). */
static const u8 wfz_missing_rows[6] = { 0x20, 8, 0x30, 0xC, 0x30, 0x10 };

/* A byte of the WFZ scrolling arrays. With the fix, the normal array gets the
 * three entries it lacks compared to the transition array. */
static u8 wfz_array_byte(u32 address)
{
	u32 end = SwScrl_WFZ_Normal_Array + 39 * 2;
	if (fix.wfz_missing_cloud_rows && address >= end && address < end + sizeof wfz_missing_rows)
		return wfz_missing_rows[address - end];
	return r8(address);
}

/* loc_C82A: */
void SwScrl_WFZ(void)
{
	bool carry;

	/* Set the flags to dynamically load the background as it moves. */
	SETW(d4, r16(Camera_BG_X_pos_diff));
	d4 = (u32)EXT16(W(d4));
	d4 <<= 8;
	d6 = scroll_flag_bg1_left;
	SetHorizScrollFlagsBG();

	/* Ditto. */
	SETW(d5, r16(Camera_BG_Y_pos_diff));
	d5 = (u32)EXT16(W(d5));
	d5 <<= 8;
	d6 = scroll_flag_bg1_up_whole_row_2;
	SetVertiScrollFlagsBG();

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Update the background's (and foreground's) horizontal scrolling. */
	d0 = r32(Camera_BG_X_pos);
	/* This can be removed if the getaway ship's entry uses d0 instead. */
	d1 = d0;
	a2 = TempArray_LayerDef;
	w32(a2, d0); a2 += 4; /* Static parts of BG (generally no clouds in them) */
	w32(a2, d1); a2 += 4; /* Eggman's getaway ship */
	if (fix.wfz_cloud_scroll_direction) {
		d5 = 0;
		SETW(d5, r16(Camera_X_pos_diff)); /* get camera x-diff */
		d5 = (u32)EXT16(W(d5));
		d5 <<= 5;
		w32(a2, r32(a2) + d5);            /* add to high word of accumulation */
		w32(a2, r32(a2) + 0x8000); a2 += 4; /* larger clouds */
		w32(a2, r32(a2) + d5);
		w32(a2, r32(a2) + 0x4000); a2 += 4; /* medium clouds */
		w32(a2, r32(a2) + d5);
		w32(a2, r32(a2) + 0x2000); a2 += 4; /* small clouds */
	} else {
		/* This tallies only the cloud speeds. It works fine if you are standing
		 * still, but makes the clouds move faster when going right and slower when
		 * going left. This is exactly the opposite of what should happen. */
		w32(a2, r32(a2) + 0x8000); a2 += 4; /* larger clouds */
		w32(a2, r32(a2) + 0x4000); a2 += 4; /* medium clouds */
		w32(a2, r32(a2) + 0x2000); a2 += 4; /* small clouds */
	}
	a3 = SwScrl_WFZ_Transition_Array;
	if (r16(Camera_X_pos) < 0x2700)
		a3 = SwScrl_WFZ_Normal_Array;
	/* (The normal array is missing data for the last $80 lines compared to
	 * the transition array. This causes the lower clouds to read data from
	 * the start of SwScrl_HTZ.) */

	/* .got_array: */
	a2 = TempArray_LayerDef;
	a1 = Horiz_Scroll_Buf;
	SETW(d1, r16(Camera_BG_Y_pos));
	SETW(d1, W(d1) & 0x7FF);
	d0 = 0;
	d3 = 0;

	/* Find the first visible scrolling section */
	do { /* .seg_loop: */
		SETB(d0, wfz_array_byte(a3)); /* Number of lines in this segment */
		a3 += 1;
		a3 += 1;                      /* Skip index */
		carry = W(d1) < W(d0);
		SETW(d1, W(d1) - W(d0));      /* Does this segment have any visible lines? */
	} while (!carry);                 /* Branch if not */

	SETW(d1, -W(d1));                 /* d1 = number of lines to draw in this segment */
	SETW(d2, screen_height - 1);      /* Number of rows in hscroll buffer */
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, -W(d0));
	SWAP(d0);
	SETB(d3, wfz_array_byte(a3 - 1)); /* Fetch TempArray_LayerDef index */
	SETW(d0, r16(a2 + EXT16(W(d3)))); /* Fetch scroll value for this row... */
	SETW(d0, -W(d0));                 /* ...and flip sign for VDP */

	do { /* .row_loop: */
		PUT_D0();
		SETW(d1, W(d1) - 1);          /* Has the current segment finished? */
		if (W(d1) == 0) {             /* Branch if not */
			SETB(d1, wfz_array_byte(a3)); a3 += 1; /* Fetch a new line count */
			SETB(d3, wfz_array_byte(a3)); a3 += 1; /* Fetch TempArray_LayerDef index */
			SETW(d0, r16(a2 + EXT16(W(d3))));      /* Fetch scroll value for this row... */
			SETW(d0, -W(d0));                      /* ...and flip sign for VDP */
		}
		/* .next_row: */
	} while (dbf(&d2));
}

/* loc_C964: */
void SwScrl_HTZ(void)
{
	/* Use different background scrolling code for two player mode...
	 * despite the fact that Hill Top Zone is not normally playable in
	 * two-player mode. */
	if (r16(Two_player_mode) != 0) {
		SwScrl_HTZ_2P();
		return;
	}

	if (r8(Screen_Shaking_Flag_HTZ) != 0) {
		HTZ_Screen_Shake();
		return;
	}

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Update the background's (and foreground's) horizontal scrolling.
	 * This creates an elaborate parallax effect. */
	a1 = Horiz_Scroll_Buf;
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, -W(d0));
	SETW(d2, W(d0));
	SWAP(d0);
	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 3);

	/* Do 128 lines that move together with the camera. */
	SETW(d1, 128 - 1);
	do {
		PUT_D0();
	} while (dbf(&d1));

	/* The remaining lines of code in this function compose the animating clouds. */
	d4 = d0;
	SETW(d0, r16(TempArray_LayerDef + 0x22));
	w16(TempArray_LayerDef + 0x22, r16(TempArray_LayerDef + 0x22) + 4);

	/* Get delta between camera X and the cloud scroll value. */
	SETW(d2, W(d2) - W(d0));

	/* This big block of code divides and then multiplies the delta by roughly 2.28,
	 * effectively subtracting 'delta modulo 2.28' from the delta.
	 * I have no idea why this is necessary. */

	/* Start by reducing to 44% (100% divided by 2.28)... */
	SETW(d0, W(d2));
	if (fix.htz_cloud_jerk)
		d1 = 0; /* See below. */
	SETW(d1, W(d0));
	SETW(d0, (s16)W(d0) >> 1); /* Divide d0 by 2 */
	if (fix.htz_cloud_jerk) {
		/* See below. */
		SWAP(d1);
		d1 = (u32)((s32)d1 >> 4); /* Divide d1 by 16, preserving the remainder in the lower 16 bits */
		SWAP(d1);
	} else {
		SETW(d1, (s16)W(d1) >> 4); /* Divide d1 by 16, discarding the remainder */
	}
	SETW(d0, W(d0) - W(d1)); /* 100 / 2 - 100 / 16 = 44 */
	d0 = (u32)EXT16(W(d0));
	/* ...then increase the result to 228%, effectively undoing the reduction to 44% from earlier (0.44 x 2.28 = 1). */
	d0 <<= 8;                       /* Multiply by 256 */
	divs_w(&d0, 256 * 44 / 100);    /* Divide by 112, which is 44% of 256 */
	d0 = (u32)EXT16(W(d0));

	/* We are done subtracting 'delta modulo 2.28' from the delta. */

	/* Multiply the delta by 256. */
	d0 <<= 8;

	a2 = TempArray_LayerDef; /* See 'Dynamic_HTZ.doCloudArt'. */

	if (fix.htz_cloud_jerk) {
		d3 = d1; /* d1 holds the original, pre-modulo delta divided by 16. */
	} else {
		/* d3 is used as a fixed-point accumulator here, with the upper 16 bits
		 * holding the integer part, and the lower 16 bits holding the decimal
		 * part. This accumulator is initialised to the value of the delta
		 * divided by 16, however, the decimal part of this division was not
		 * preserved. This loss of precision causes the clouds to scroll with a
		 * visible jerkiness. */
		d3 = 0;
		SETW(d3, W(d1)); /* d1 holds the original, pre-modulo delta divided by 16. */
	}

	for (int i = 0; i < 3; i++) { /* rept 3 */
		SWAP(d3);
		d3 += d0;
		SWAP(d3);
		w16(a2, W(d3)); a2 += 2;
	}
	w16(a2, W(d3)); a2 += 2;
	SWAP(d3);
	d3 += d0;
	d3 += d0;
	SWAP(d3);

	d1 = 4 - 1;
	do {
		w16(a2, W(d3)); a2 += 2;
		w16(a2, W(d3)); a2 += 2;
		w16(a2, W(d3)); a2 += 2;
		SWAP(d3);
		d3 += d0;
		d3 += d0;
		d3 += d0;
		SWAP(d3);
	} while (dbf(&d1));

	/* Do 8 lines. */
	d0 += d0;
	d0 += d0;
	SETW(d4, W(d3));
	w32(a1, d4); a1 += 4;
	w32(a1, d4); a1 += 4;
	w32(a1, d4); a1 += 4;
	SWAP(d3);
	d3 += d0;
	SWAP(d3);
	SETW(d4, W(d3));
	w32(a1, d4); a1 += 4;
	w32(a1, d4); a1 += 4;
	w32(a1, d4); a1 += 4;
	w32(a1, d4); a1 += 4;
	w32(a1, d4); a1 += 4;

	/* Do 7 lines. */
	SWAP(d3);
	d3 += d0;
	SWAP(d3);
	SETW(d4, W(d3));

	SETW(d1, 7 - 1);
	do {
		w32(a1, d4); a1 += 4;
	} while (dbf(&d1));

	/* Do 8 lines. */
	SWAP(d3);
	d3 += d0;
	d3 += d0;
	SWAP(d3);
	SETW(d4, W(d3));

	SETW(d1, 8 - 1);
	do {
		w32(a1, d4); a1 += 4;
	} while (dbf(&d1));

	/* Do 10 lines. */
	SWAP(d3);
	d3 += d0;
	d3 += d0;
	SWAP(d3);
	SETW(d4, W(d3));

	SETW(d1, 10 - 1);
	do {
		w32(a1, d4); a1 += 4;
	} while (dbf(&d1));

	/* Do 15 lines. */
	SWAP(d3);
	d3 += d0;
	d3 += d0;
	d3 += d0;
	SWAP(d3);
	SETW(d4, W(d3));

	SETW(d1, 15 - 1);
	do {
		w32(a1, d4); a1 += 4;
	} while (dbf(&d1));

	/* Do 48 lines. */
	SWAP(d3);
	d3 += d0;
	d3 += d0;
	d3 += d0;
	SWAP(d3);

	SETW(d2, 3 - 1);
	do {
		SETW(d4, W(d3));

		SETW(d1, 16 - 1);
		do {
			w32(a1, d4); a1 += 4;
		} while (dbf(&d1));

		SWAP(d3);
		d3 += d0;
		d3 += d0;
		d3 += d0;
		d3 += d0;
		SWAP(d3);
	} while (dbf(&d2));

	/* 128 + 8 + 7 + 8 + 10 + 15 + 48 = 224
	 * All lines have been written. */
}

/* loc_CA92: */
void HTZ_Screen_Shake(void)
{
	/* Set the flags to dynamically load the background as it moves. */
	SETW(d4, r16(Camera_BG_X_pos_diff));
	d4 = (u32)EXT16(W(d4));
	d4 <<= 8;
	d6 = scroll_flag_bg1_left;
	SetHorizScrollFlagsBG();

	/* Ditto. */
	SETW(d5, r16(Camera_BG_Y_pos_diff));
	d5 = (u32)EXT16(W(d5));
	d5 <<= 8;
	d6 = scroll_flag_bg1_up;
	SetVertiScrollFlagsBG();

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos)); /* Redundant. */
	/* Update the foreground's vertical scrolling. */
	w16(Vscroll_Factor_FG, r16(Camera_Y_pos));
	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	d2 = 0;
	if (r8(Screen_Shaking_Flag) != 0) {
		/* Make the screen shake. */
		SETW(d0, r16(Level_frame_counter));
		SETW(d0, W(d0) & 0x3F);
		a1 = SwScrl_RippleData;
		a1 = a1 + EXT16(W(d0));
		d0 = 0;
		SETB(d0, r8(a1)); a1 += 1;
		w16(Vscroll_Factor_FG, r16(Vscroll_Factor_FG) + W(d0));
		w16(Vscroll_Factor_BG, r16(Vscroll_Factor_BG) + W(d0));
		w16(Camera_Y_pos_copy, r16(Camera_Y_pos_copy) + W(d0));
		SETB(d2, r8(a1)); a1 += 1;
		w16(Camera_X_pos_copy, r16(Camera_X_pos_copy) + W(d2));
	}

	/* Update the background's (and foreground's) horizontal scrolling.
	 * This is very basic: there is no parallax effect here. */
	a1 = Horiz_Scroll_Buf;
	SETW(d1, screen_height - 1);
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, W(d0) + W(d2));
	SETW(d0, -W(d0));
	SWAP(d0);
	SETW(d0, r16(Camera_BG_X_pos));
	SETW(d0, W(d0) + W(d2));
	SETW(d0, -W(d0));

	do {
		PUT_D0();
	} while (dbf(&d1));
}

/* Unused background code for Hill Top Zone in two player mode!
 * Unfortunately, it doesn't do anything very interesting: it's just a basic,
 * flat background with no parallax effect.
 * loc_CB10: */
void SwScrl_HTZ_2P(void)
{
	/* Set the flags to dynamically load the background as it moves. */
	SETW(d4, r16(Camera_X_pos_diff));
	d4 = (u32)EXT16(W(d4));
	d4 <<= 6;
	SETW(d5, r16(Camera_Y_pos_diff));
	d5 = (u32)EXT16(W(d5));
	d5 <<= 2;
	d5 = 0;
	SetHorizVertiScrollFlagsBG();

	/* ...But then immediately wipe them. Strange.
	 * I guess the only reason 'SetHorizVertiScrollFlagsBG' is called is
	 * so that 'Camera_BG_X_pos' and 'Camera_BG_Y_pos' are updated? */
	w8(Scroll_flags_BG, 0);

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Only allow the screen to vertically scroll two pixels at a time. */
	w32(Vscroll_Factor, r32(Vscroll_Factor) & 0xFFFEFFFE);

	/* Update the background's (and foreground's) horizontal scrolling.
	 * This is very basic: there is no parallax effect here. */
	a1 = Horiz_Scroll_Buf;
	SETW(d1, 112 - 1);
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, -W(d0));
	SWAP(d0);
	SETW(d0, r16(Camera_BG_X_pos));
	SETW(d0, -W(d0));

	do {
		PUT_D0();
	} while (dbf(&d1));

	/* Update 'Camera_BG_X_pos_P2'. */
	SETW(d4, r16(Camera_X_pos_diff_P2));
	d4 = (u32)EXT16(W(d4));
	d4 <<= 6;
	w32(Camera_BG_X_pos_P2, r32(Camera_BG_X_pos_P2) + d4);

	/* Update the background's vertical scrolling. */
	d0 = 0;
	w16(Vscroll_Factor_P2_BG, W(d0));
	w16(Vscroll_Factor_P2_BG, r16(Vscroll_Factor_P2_BG) - screen_height);

	/* Update the foreground's vertical scrolling. */
	w16(Vscroll_Factor_P2_FG, r16(Camera_Y_pos_P2));
	w16(Vscroll_Factor_P2_FG, r16(Vscroll_Factor_P2_FG) - screen_height);

	/* Only allow the screen to vertically scroll two pixels at a time. */
	w32(Vscroll_Factor_P2, r32(Vscroll_Factor_P2) & 0xFFFEFFFE);

	/* Update the background's (and foreground's) horizontal scrolling.
	 * This is very basic: there is no parallax effect here.
	 * Tails' screen is slightly taller, to fill the gap between the two
	 * screens. */
	a1 = Horiz_Scroll_Buf + (112 - 4) * 2 * 2;
	SETW(d1, 112 + 4 - 1);
	SETW(d0, r16(Camera_X_pos_P2));
	SETW(d0, -W(d0));
	SWAP(d0);
	SETW(d0, r16(Camera_BG_X_pos_P2));
	SETW(d0, -W(d0));

	do {
		PUT_D0();
	} while (dbf(&d1));
}

/* unused...
 * loc_CBA0: */
void SwScrl_HPZ(void)
{
	/* Set the flags to dynamically load the background as it moves. */
	SETW(d4, r16(Camera_X_pos_diff));
	d4 = (u32)EXT16(W(d4));
	d4 <<= 6;
	d6 = scroll_flag_bg1_left;
	SetHorizScrollFlagsBG();

	/* Ditto. */
	SETW(d5, r16(Camera_Y_pos_diff));
	d5 = (u32)EXT16(W(d5));
	d5 <<= 7;
	d6 = scroll_flag_bg1_up_whole_row_2;
	SetVertiScrollFlagsBG();

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Rather than scroll each individual line of the background, this
	 * zone scrolls entire blocks of lines (16 lines) at once. The scroll
	 * value of each row is written to 'TempArray_LayerDef', before it is
	 * applied to 'Horiz_Scroll_Buf' in 'SwScrl_HPZ_Continued'. This is
	 * vaguely similar to how Chemical Plant Zone scrolls its background,
	 * even overflowing 'Horiz_Scroll_Buf' in the same way. */
	a1 = TempArray_LayerDef;
	SETW(d2, r16(Camera_X_pos));
	SETW(d2, -W(d2));

	/* Do 8 line blocks. */
	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 1);

	SETW(d1, 8 - 1);
	do {
		w16(a1, W(d0)); a1 += 2;
	} while (dbf(&d1));

	/* Do 7 line blocks.
	 * This also does the 7 line blocks that get skipped later. */
	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 3);
	SETW(d0, W(d0) - W(d2));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 3;
	divs_w(&d0, 8);
	d0 = (u32)EXT16(W(d0));
	d0 <<= 4;
	d0 <<= 8;
	d3 = 0;
	SETW(d3, W(d2));
	SETW(d3, (s16)W(d3) >> 1);
	a2 = TempArray_LayerDef + (8 + 7 + 26 + 7) * 2;
	SWAP(d3);
	d3 += d0;
	SWAP(d3);
	w16(a1, W(d3)); a1 += 2;
	w16(a1, W(d3)); a1 += 2;
	w16(a1, W(d3)); a1 += 2;
	a2 -= 2; w16(a2, W(d3));
	a2 -= 2; w16(a2, W(d3));
	a2 -= 2; w16(a2, W(d3));
	SWAP(d3);
	d3 += d0;
	SWAP(d3);
	w16(a1, W(d3)); a1 += 2;
	w16(a1, W(d3)); a1 += 2;
	a2 -= 2; w16(a2, W(d3));
	a2 -= 2; w16(a2, W(d3));
	SWAP(d3);
	d3 += d0;
	SWAP(d3);
	w16(a1, W(d3)); a1 += 2;
	a2 -= 2; w16(a2, W(d3));
	SWAP(d3);
	d3 += d0;
	SWAP(d3);
	w16(a1, W(d3)); a1 += 2;
	a2 -= 2; w16(a2, W(d3));

	/* Do 26 line blocks. */
	SETW(d0, r16(Camera_BG_X_pos));
	SETW(d0, -W(d0));

	SETW(d1, 26 - 1);
	do {
		w16(a1, W(d0)); a1 += 2;
	} while (dbf(&d1));

	/* Skip 7 line blocks which were done earlier. */
	a1 += 7 * 2;

	/* Do 24 line blocks. */
	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 1);

	SETW(d1, 24 - 1);
	do {
		w16(a1, W(d0)); a1 += 2;
	} while (dbf(&d1));

	/* We're done creating the line block scroll values: now to apply them
	 * to 'Horiz_Scroll_Buf'. */

	/* Take the background's Y position, and use it to select a line block
	 * in 'TempArray_LayerDef'. Since each line block is 16 lines long,
	 * this code essentially divides the Y position by 16, and then
	 * multiples it by 2 to turn it into an offset into
	 * 'TempArray_LayerDef'. */
	a2 = TempArray_LayerDef;
	SETW(d0, r16(Camera_BG_Y_pos));
	SETW(d2, W(d0));
	SETW(d0, W(d0) & 0x3F0);
	SETW(d0, W(d0) >> 3);
	a2 = a2 + EXT16(W(d0));

	/* Begin filling 'Horiz_Scroll_Buf' starting with the line block
	 * scroll data pointed to by 'a2'. */
	SwScrl_HPZ_Continued();
}

/* ---------------------------------------------------------------------------
 * Scrolls min(d6,d1+1) lines by an (constant) amount specified in d0
 * Returns true when 224 lines have been done: the original then does not
 * return to 'SwScrl_OOZ' (addq.l #4,sp).
 * sub_CD1C: OOZ_BGScroll_Lines: (.doLines)
 * --------------------------------------------------------------------------- */
static bool SwScrl_OOZ_doLines(void)
{
	do {
		/* Output a line. */
		a1 -= 4;
		w32(a1, d0);

		/* If we've reach 224 lines, bail. */
		SETW(d6, W(d6) - 1);
		if ((s16)W(d6) < 0)
			return true;

		/* Do the next line. */
	} while (dbf(&d1));
	return false;
}

/* sub_CD0A: OOZ_BGScroll_FastClouds: */
static bool SwScrl_OOZ_doFastClouds(void)
{
	SETW(d0, W(d7));
	SETW(d0, (s16)W(d0) >> 2);
	/* Each 'layer' of cloud is 8 lines thick. */
	d1 = 8 - 1;
	return SwScrl_OOZ_doLines();
}

/* sub_CD10: OOZ_BGScroll_MediumClouds: */
static bool SwScrl_OOZ_doMediumClouds(void)
{
	SETW(d0, W(d7));
	SETW(d0, (s16)W(d0) >> 3);
	d1 = 8 - 1;
	return SwScrl_OOZ_doLines();
}

/* sub_CD16: OOZ_BGScroll_SlowClouds: */
static bool SwScrl_OOZ_doSlowClouds(void)
{
	SETW(d0, W(d7));
	SETW(d0, (s16)W(d0) >> 4);
	d1 = 8 - 1;
	return SwScrl_OOZ_doLines();
}

/* loc_CC66: */
void SwScrl_OOZ(void)
{
	bool carry;

	/* (The disassembly's fixBugs version of the next block makes the unused
	 * part of this zone's background visible. It needs a matching change in
	 * the background drawing code, Draw_BG3, so it is not offered here on
	 * its own.) */

	/* Update 'Camera_BG_X_pos', since there's no call to
	 * 'SetHorizScrollFlagsBG' or 'SetHorizVertiScrollFlagsBG' to do it
	 * for us. */
	SETW(d0, r16(Camera_X_pos_diff));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 5;
	w32(Camera_BG_X_pos, r32(Camera_BG_X_pos) + d0);

	/* Set the flags to dynamically load the background as it moves.
	 * Note that this is only done vertically: Oil Ocean Zone does have
	 * extra background art that can only be seen with horizontal dynamic
	 * loading, but, because of this, it is never seen. */
	SETW(d0, r16(Camera_Y_pos_diff));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 5;
	d3 = r32(Camera_BG_Y_pos);
	d0 += d3;
	d6 = scroll_flag_bg1_up_whole_row;
	SetVertiScrollFlagsBG2();

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Update the background's (and foreground's) horizontal scrolling.
	 * Curiously, Oil Ocean Zone fills 'Horiz_Scroll_Buf' starting from
	 * the end and working backwards towards the beginning, unlike other
	 * zones. */
	a1 = Horiz_Scroll_Buf + screen_height * 2 * 2;

	/* Set up the foreground part of the horizontal scroll value. */
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, -W(d0));
	SWAP(d0);

	/* Set up the background part of the horizontal scroll value. */
	SETW(d7, r16(Camera_BG_X_pos));
	SETW(d7, -W(d7));

	/* Figure out how many lines to do for the bottom (factory) part the
	 * background. */
	SETW(d1, r16(Camera_BG_Y_pos));
	carry = W(d1) < 80;
	SETW(d1, W(d1) - 80);
	if (carry)
		d1 = 0;
	carry = W(d1) < 176;
	SETW(d1, W(d1) - 176);
	if (!carry)
		d1 = 0;

	/* This will keep track of how many lines we have left to output. */
	SETW(d6, screen_height - 1);

	/* Do the factory part of the background. */
	SETW(d1, W(d1) + W(d6));
	SETW(d0, W(d7));
	if (SwScrl_OOZ_doLines())
		return;

	/* Now do some clouds. */
	if (SwScrl_OOZ_doMediumClouds())
		return;
	if (SwScrl_OOZ_doSlowClouds())
		return;
	if (SwScrl_OOZ_doFastClouds())
		return;

	/* Do another slow cloud layer, except 7 lines tall instead of 8. */
	SETW(d0, W(d7));
	SETW(d0, (s16)W(d0) >> 4);
	d1 = 7 - 1;
	if (SwScrl_OOZ_doLines())
		return;

	/* Make the sun's heat haze effect animate every 8 frames. */
	SETB(d1, r8(Vint_runcount + 3));
	SETW(d1, W(d1) & 7);
	if (W(d1) == 0)
		w16(TempArray_LayerDef, r16(TempArray_LayerDef) - 1);

	/* Do the sun. */
	SETW(d1, r16(TempArray_LayerDef));
	SETW(d1, W(d1) & 0x1F);
	a2 = SwScrl_RippleData;
	a2 = a2 + EXT16(W(d1));

	d1 = 33 - 1;
	do {
		SETB(d0, r8(a2)); a2 += 1;
		SETW(d0, EXT8(B(d0)));
		a1 -= 4;
		w32(a1, d0);
		SETW(d6, W(d6) - 1);
		if ((s16)W(d6) < 0)
			return;
	} while (dbf(&d1));

	/* Do some more clouds. */
	if (SwScrl_OOZ_doMediumClouds())
		return;
	if (SwScrl_OOZ_doSlowClouds())
		return;
	if (SwScrl_OOZ_doFastClouds())
		return;
	if (SwScrl_OOZ_doSlowClouds())
		return;
	if (SwScrl_OOZ_doMediumClouds())
		return;

	/* Do the final, empty part of the sky. */
	SETW(d0, W(d7));
	d1 = 72 - 1;
	SwScrl_OOZ_doLines();
}

/* Populate a list of horizontal scroll values for each row, from the camera
 * X position in d0. The original has this block three times: once in
 * 'SwScrl_MCZ' and twice in 'SwScrl_MCZ_2P'. */
static void mcz_row_scroll_values(void)
{
	a2 = TempArray_LayerDef;
	a3 = a2 + 15 * 2;

	d0 = (u32)EXT16(W(d0));
	d0 <<= 4;
	divs_w(&d0, 10);
	d0 = (u32)EXT16(W(d0));
	d0 <<= 4;
	d0 <<= 8;
	d1 = d0;
	SWAP(d1);

	w16(a3, W(d1)); a3 += 2;
	w16(a2 + 7 * 2, W(d1));

	SWAP(d1);
	d1 += d0;
	SWAP(d1);
	w16(a3, W(d1)); a3 += 2;
	w16(a2 + 6 * 2, W(d1));

	SWAP(d1);
	d1 += d0;
	SWAP(d1);
	w16(a3, W(d1)); a3 += 2;
	w16(a2 + 5 * 2, W(d1));

	SWAP(d1);
	d1 += d0;
	SWAP(d1);
	w16(a3, W(d1)); a3 += 2;
	w16(a2 + 4 * 2, W(d1));

	SWAP(d1);
	d1 += d0;
	SWAP(d1);
	w16(a3, W(d1)); a3 += 2;
	w16(a2 + 3 * 2, W(d1));
	w16(a2 + 8 * 2, W(d1));
	w16(a2 + 14 * 2, W(d1));

	SWAP(d1);
	d1 += d0;
	SWAP(d1);
	w16(a3, W(d1)); a3 += 2;

	SWAP(d1);
	d1 += d0;
	SWAP(d1);
	w16(a3, W(d1)); a3 += 2;
	w16(a2 + 2 * 2, W(d1));
	w16(a2 + 9 * 2, W(d1));
	w16(a2 + 13 * 2, W(d1));

	SWAP(d1);
	d1 += d0;
	SWAP(d1);
	w16(a3, W(d1)); a3 += 2;
	w16(a2 + 1 * 2, W(d1));
	w16(a2 + 10 * 2, W(d1));
	w16(a2 + 12 * 2, W(d1));

	SWAP(d1);
	d1 += d0;
	SWAP(d1);
	w16(a3, W(d1)); a3 += 2;
	w16(a2 + 0 * 2, W(d1));
	w16(a2 + 11 * 2, W(d1));
}

/* loc_CD2C: */
void SwScrl_MCZ(void)
{
	bool carry;

	/* Use different background scrolling code for two player mode. */
	if (r16(Two_player_mode) != 0) {
		SwScrl_MCZ_2P();
		return;
	}

	/* Set the flags to dynamically load the background as it moves.
	 * Note that this is only done vertically: Mystic Cave Zone's
	 * background repeats horizontally, so dynamic horizontal loading is
	 * not needed. */
	SETW(d0, r16(Camera_Y_pos));
	d3 = r32(Camera_BG_Y_pos);
	/* Curiously, the background moves vertically at different speeds
	 * depending on what the current act is. */
	if (r8(Current_Act) == 0) {
		divu_w(&d0, 3);
		SETW(d0, W(d0) - 320);
	} else {
		divu_w(&d0, 6);
		SETW(d0, W(d0) - 16);
	}
	SWAP(d0);
	d6 = scroll_flag_bg1_up_whole_row_2;
	SetVertiScrollFlagsBG2();

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Handle the screen shaking during the boss fight. */
	d2 = 0;
	if (fix.mcz_shake_parallax) {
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
		SETB(d0, r8(a1)); a1 += 1;
		w16(Vscroll_Factor_FG, r16(Vscroll_Factor_FG) + W(d0));
		w16(Vscroll_Factor_BG, r16(Vscroll_Factor_BG) + W(d0));
		w16(Camera_Y_pos_copy, r16(Camera_Y_pos_copy) + W(d0));
		if (fix.mcz_shake_parallax)
			SETW(d3, W(d0)); /* Ditto. */
		SETB(d2, r8(a1)); a1 += 1;
		w16(Camera_X_pos_copy, r16(Camera_X_pos_copy) + W(d2));
	}

	/* Populate a list of horizontal scroll values for each row.
	 * The background is broken up into multiple rows of arbitrary
	 * heights, with each row getting its own scroll value.
	 * This is used to create an elaborate parallax effect. */
	SETW(d0, r16(Camera_X_pos));
	mcz_row_scroll_values();

	/* Use the list of row scroll values and a list of row heights to fill
	 * 'Horiz_Scroll_Buf'. */
	a3 = SwScrl_MCZ_RowHeights;
	a2 = TempArray_LayerDef;
	a1 = Horiz_Scroll_Buf;
	SETW(d1, r16(Camera_BG_Y_pos));
	if (fix.mcz_shake_parallax)
		SETW(d1, W(d1) + W(d3)); /* Ditto. */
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
}

/* loc_CE84: */
void SwScrl_MCZ_2P(void)
{
	bool carry;

	/* Note that the flags to dynamically load the background as it moves
	 * aren't set here. This is because the background is not dynamically
	 * loaded in two player mode: instead, the whole background is
	 * pre-loaded into Plane B. This is possible because Plane B is larger
	 * in two player mode (able to hold 512x512 pixels instead of 512x256). */
	d0 = 0;
	SETW(d0, r16(Camera_Y_pos));
	/* Curiously, the background moves vertically at different speeds
	 * depending on what the current act is. */
	if (r8(Current_Act) == 0) {
		divu_w(&d0, 3);
		SETW(d0, W(d0) - 320);
	} else {
		divu_w(&d0, 6);
		SETW(d0, W(d0) - 16);
	}
	/* Update 'Camera_BG_Y_pos'. */
	w16(Camera_BG_Y_pos, W(d0));

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, W(d0));

	/* Only allow the screen to vertically scroll two pixels at a time. */
	w32(Vscroll_Factor, r32(Vscroll_Factor) & 0xFFFEFFFE);

	/* Populate a list of horizontal scroll values for each row.
	 * The background is broken up into multiple rows of arbitrary
	 * heights, with each row getting its own scroll value.
	 * This is used to create an elaborate parallax effect. */
	SETW(d0, r16(Camera_X_pos));
	mcz_row_scroll_values();

	/* Use the list of row scroll values and a list of row heights to fill
	 * 'Horiz_Scroll_Buf'. */
	a3 = SwScrl_MCZ2P_RowHeights;
	a2 = TempArray_LayerDef;
	a1 = Horiz_Scroll_Buf;
	SETW(d1, r16(Camera_BG_Y_pos));
	SETW(d1, W(d1) >> 1);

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
	SETW(d2, 112 - 1);             /* Number of rows in hscroll buffer */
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

	/* Note that the flags to dynamically load the background as it moves
	 * aren't set here. This is because the background is not dynamically
	 * loaded in two player mode: instead, the whole background is
	 * pre-loaded into Plane B. This is possible because Plane B is larger
	 * in two player mode (able to hold 512x512 pixels instead of 512x256). */
	d0 = 0;
	SETW(d0, r16(Camera_Y_pos_P2));
	/* Curiously, the background moves vertically at different speeds
	 * depending on what the current act is. */
	if (r8(Current_Act) == 0) {
		divu_w(&d0, 3);
		SETW(d0, W(d0) - 320);
	} else {
		divu_w(&d0, 6);
		SETW(d0, W(d0) - 16);
	}
	/* Update 'Camera_BG_Y_pos_P2'. */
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
	SETW(d0, r16(Camera_X_pos_P2));
	mcz_row_scroll_values();

	/* Use the list of row scroll values and a list of row heights to fill
	 * 'Horiz_Scroll_Buf'.
	 * Tails' screen is slightly taller, to fill the gap between the two
	 * screens. */
	a3 = SwScrl_MCZ2P_RowHeights + 1;
	a2 = TempArray_LayerDef;
	a1 = Horiz_Scroll_Buf + (112 - 4) * 2 * 2;
	SETW(d1, r16(Camera_BG_Y_pos_P2));
	SETW(d1, W(d1) >> 1);
	/* Extend the first segment of 'SwScrl_MCZ2P_RowHeights' by 4 lines. */
	d0 = 19 + 4;
	goto useOwnSegmentSize;

	do { /* .segmentLoop: */
		/* Find the first visible scrolling section */
		SETB(d0, r8(a3)); a3 += 1; /* Number of lines in this segment */

useOwnSegmentSize:
		a2 += 2;
		carry = W(d1) < W(d0);
		SETW(d1, W(d1) - W(d0));   /* Does this segment have any visible lines? */
	} while (!carry);              /* Branch if not */

	SETW(d1, -W(d1));              /* d1 = number of lines to draw in this segment */
	a2 -= 2;
	SETW(d2, 112 + 4 - 1);         /* Number of rows in hscroll buffer */
	SETW(d0, r16(Camera_X_pos_P2));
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
}

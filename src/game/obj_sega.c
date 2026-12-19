/*
 * The SEGA screen's objects, and the routine that doubles the size of
 * Sonic's sprite for it. s2.asm: ObjB0, ObjB1 (Sprite_3A1DC ..), Scale_2x.
 */
#include "s2.h"

static void ObjB0_Init(void);
static void ObjB0_RunLeft(void);
static void ObjB0_MidWipe(void);
static void ObjB0_RunRight(void);
static void ObjB0_EndWipe(void);
static void ObjB0_Move_Streaks_Left(void);
static void ObjB0_Move_Streaks_Right(void);
static bool loc_3A44E(void);
static void Scale_2x(void);

/* ----------------------------------------------------------------------------
 * Object B0 - Sonic on the Sega screen
 * ----------------------------------------------------------------------------
 * Sprite_3A1DC: */
void ObjB0(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3A1EA: ObjB0_Index */
	SETW(d1, r16(ObjB0_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjB0_Init(); break;
	case 0x2: ObjB0_RunLeft(); break;
	case 0x4: ObjB0_MidWipe(); break;
	case 0x6: ObjB0_RunRight(); break;
	case 0x8: ObjB0_EndWipe(); break;
	case 0xA: break; /* return_3A3F6 */
	default:  not_yet_fatal("ObjB0: routine outside ObjB0_Index");
	}
}

static void ObjB0_Init(void)
{
	LoadSubObject();
	w16(a0 + x_pixel, spriteScreenPositionX(screen_width + 40));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(0));
	w16(a0 + objoff_2A, 0xB);
	w16(SegaScr_VInt_Subrout, 2);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
	w8(a0 + status, r8(a0 + status) | 1 << status_npc_x_flip);

	/* Initialize streak horizontal offsets for Sonic going left.
	 * 9 full lines (8 pixels) + 6 pixels, 2-byte interleaved entries for PNT A and PNT B */
	a1 = Horiz_Scroll_Buf + 2 * 2 * (9 * 8 + 6);
	a2 = Streak_Horizontal_offsets;
	d0 = 0;
	d6 = 35 - 1; /* Number of streaks-1 */
	do {
		SETB(d0, r8(a2));
		a2 += 1;
		w16(a1, r16(a1) + W(d0));
		a1 += 2 * 2 * 2; /* Advance to next streak 2 pixels down */
	} while (dbf(&d6));

	a1 = off_3A294; /* pointers to mapping DPLC data */
	a3 = ArtUnc_Sonic;
	a5 = Chunk_Table;
	d5 = 4 - 1; /* there are 4 mapping frames to loop over */

	/* this copies the tiles that we want to scale up from ROM to RAM
	 * loc_3A246: CopySpriteTilesToRAMForSegaScreen: */
	do {
		a2 = r32(a1);
		a1 += 4;
		SETW(d6, r16(a2)); /* get the number of pieces in this mapping frame */
		a2 += 2;
		SETW(d6, W(d6) - 1);
		do {
			SETW(d0, r16(a2));
			a2 += 2;
			SETW(d1, W(d0));
			/* Depending on the exact location (and size) of the art being used,
			 * you may encounter an overflow in the original code which garbles
			 * the enlarged Sonic. The following code fixes this: */
			if (fix.sega_sonic_art_offset) {
				d0 &= 0xFFF;
				d0 <<= 5;
				a4 = a3 + d0; /* source ROM address of tiles to copy */
			} else {
				SETW(d0, W(d0) & 0xFFF);
				SETW(d0, W(d0) << 5);
				a4 = a3 + EXT16(W(d0)); /* source ROM address of tiles to copy */
			}
			SETW(d1, W(d1) & 0xF000);                  /* abcd000000000000 */
			SETW(d1, (u16)(W(d1) << 4 | W(d1) >> 12)); /* (this calculation can be done smaller and faster */
			SETW(d1, W(d1) + 1);                       /* by doing rol.w #7,d1 addq.w #7,d1 */
			SETW(d1, W(d1) << 3);                      /* instead of these 4 lines) */
			SETW(d1, W(d1) - 1);                       /* 000000000abcd111 ; number of dwords to copy minus 1 */
			do {
				w32(a5, r32(a4));
				a4 += 4; a5 += 4;
			} while (dbf(&d1)); /* copy all of the pixels in this piece into the temp buffer */
		} while (dbf(&d6));     /* loop per piece in the frame */
	} while (dbf(&d5));         /* loop per mapping frame */

	/* this scales up the tiles by 2
	 * ScaleUpSpriteTiles: */
	u16 saved_d7 = W(d7);
	d0 = 0;
	d1 = 0;
	a6 = SonicRunningSpriteScaleData;
	d7 = 4 * 2 - 1; /* there are 4 sprite mapping frames with 2 pieces each */
	do {
		a1 = r32(a6); /* source in RAM of tile graphics to enlarge */
		a6 += 4;
		a2 = r32(a6); /* destination in RAM of enlarged graphics */
		a6 += 4;
		SETB(d0, r8(a6)); /* width of the sprite piece to enlarge (minus 1) */
		a6 += 1;
		SETB(d1, r8(a6)); /* height of the sprite piece to enlarge (minus 1) */
		a6 += 1;
		Scale_2x();
	} while (dbf(&d7)); /* loop over each piece */
	SETW(d7, saved_d7);
}

static void ObjB0_RunLeft(void)
{
	w16(a0 + x_pos, r16(a0 + x_pos) - 0x20);
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0)
		goto loc_3A312;
	ObjB0_Move_Streaks_Left();
	a1 = Ani_objB0;
	AnimateSprite();
	DisplaySprite();
	return;

loc_3A312:
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + objoff_2A, 0xC);
	w8(a0 + objoff_2C, 1);
	w8(a0 + objoff_2D, (u8)-1);
	DisplaySprite();
}

static void ObjB0_MidWipe(void)
{
	if (r16(a0 + objoff_2A) != 0) {
		w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
		ObjB0_Move_Streaks_Left();
	}

	/* loc_3A33A: */
	a1 = word_3A49E;
	if (!loc_3A44E())
		return;

	/* loc_3A346: */
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + render_flags, r8(a0 + render_flags) ^ 1 << render_flags_x_flip);
	w16(a0 + objoff_2A, 0xB);
	w16(SegaScr_VInt_Subrout, 4);
	w16(a0 + x_pos, r16(a0 + x_pos) - 0x28);
	w8(a0 + render_flags, r8(a0 + render_flags) ^ 1 << render_flags_x_flip);
	w8(a0 + status, r8(a0 + status) ^ 1 << status_npc_x_flip);

	if (fix.sega_scroll_clear_overrun) {
		clearRAM(Horiz_Scroll_Buf, Horiz_Scroll_Buf + HorizontalScrollBuffer_len);
	} else {
		/* This clears a lot more than the horizontal scroll buffer, which is $400 bytes.
		 * This is because the loop counter is erroneously set to $400, instead of ($400/4)-1. */
		clearRAM(Horiz_Scroll_Buf, Horiz_Scroll_Buf + (HorizontalScrollBuffer_len * 4 + 4));
	}

	/* Initialize streak horizontal offsets for Sonic going right.
	 * 9 full lines (8 pixels) + 7 pixels, 2-byte interleaved entries for PNT A and PNT B */
	a1 = Horiz_Scroll_Buf + 2 * 2 * (9 * 8 + 7);
	a2 = Streak_Horizontal_offsets;
	d0 = 0;
	d6 = 35 - 1; /* Number of streaks-1 */

	/* loc_3A38A: */
	do {
		SETB(d0, r8(a2));
		a2 += 1;
		w16(a1, r16(a1) - W(d0));
		a1 += 2 * 2 * 2; /* Advance to next streak 2 pixels down */
	} while (dbf(&d6));
}

static void ObjB0_RunRight(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0)
		goto loc_3A3B4;
	w16(a0 + x_pos, r16(a0 + x_pos) + 0x20);
	ObjB0_Move_Streaks_Right();
	a1 = Ani_objB0;
	AnimateSprite();
	DisplaySprite();
	return;

loc_3A3B4:
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + objoff_2A, 0xC);
	w8(a0 + objoff_2C, 1);
	w8(a0 + objoff_2D, (u8)-1);
}

static void ObjB0_EndWipe(void)
{
	if (r16(a0 + objoff_2A) != 0) {
		w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
		ObjB0_Move_Streaks_Right();
	}

	/* loc_3A3DA: */
	a1 = word_3A514;
	if (!loc_3A44E())
		return;

	/* loc_3A3E6: */
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(SegaScr_PalDone_Flag, 0xFF);
	SETB(d0, SndID_SegaSound);
	PlaySound();
}

/* ----------------------------------------------------------------------------
 * Object B1 - Object that hides TM symbol on JP region
 * ----------------------------------------------------------------------------
 * Sprite_3A3F8: */
void ObjB1(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3A406: ObjB1_Index */
	SETW(d1, r16(ObjB1_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: /* loc_3A40A: ObjB1_Init: */
		LoadSubObject();
		w8(a0 + mapping_frame, 4);
		w16(a0 + x_pixel, spriteScreenPositionXCentered(84));
		w16(a0 + y_pixel, spriteScreenPositionYCentered(-24));
		break;
	case 2: /* ObjB1_Main: */
		DisplaySprite();
		break;
	default:
		not_yet_fatal("ObjB1: routine outside ObjB1_Index");
	}
}

static void ObjB0_Move_Streaks_Left(void)
{
	/* 9 full lines (8 pixels) + 6 pixels, 2-byte interleaved entries for PNT A and PNT B */
	a1 = Horiz_Scroll_Buf + 2 * 2 * (9 * 8 + 6);

	SETW(d6, 35 - 1); /* Number of streaks-1 */
	do {
		w16(a1, r16(a1) - 0x20);
		a1 += 2 * 2 * 2; /* Advance to next streak 2 pixels down */
	} while (dbf(&d6));
}

static void ObjB0_Move_Streaks_Right(void)
{
	/* 9 full lines (8 pixels) + 7 pixels, 2-byte interleaved entries for PNT A and PNT B */
	a1 = Horiz_Scroll_Buf + 2 * 2 * (9 * 8 + 7);

	SETW(d6, 35 - 1); /* Number of streaks-1 */
	do {
		w16(a1, r16(a1) + 0x20);
		a1 += 2 * 2 * 2; /* Advance to next streak 2 pixels down */
	} while (dbf(&d6));
}

/* Steps one of the SEGA screen's palette sequences (a1 points at its header,
 * word_3A49E or word_3A514). Returns true, with d0 = 1, once the sequence
 * has finished; otherwise false with d0 = 0. */
static bool loc_3A44E(void)
{
	w8(a0 + objoff_2C, r8(a0 + objoff_2C) - 1);
	if (r8(a0 + objoff_2C) != 0)
		goto loc_3A496;
	d0 = 0;
	SETB(d0, r8(a0 + objoff_2D));
	SETB(d0, B(d0) + 1);
	if (B(d0) < r8(a1 + 1))
		goto loc_3A468;
	if (r8(a1 + 3) != 0)
		goto loc_3A49A;

loc_3A468:
	w8(a0 + objoff_2D, B(d0));
	w8(a0 + objoff_2C, r8(a1 + 0));
	a2 = a1 + 6; /* This loads a palette: Sega Screen 2.bin or Sega Screen 3.bin */
	d1 = 0;
	SETB(d1, r8(a1 + 2));
	SETW(d2, W(d1));
	if (W(d0) == 0)
		goto loc_3A48C;

loc_3A482:
	SETB(d0, B(d0) - 1);
	if (B(d0) == 0)
		goto loc_3A48A;
	SETW(d1, W(d1) + W(d2));
	goto loc_3A482;

loc_3A48A:
	a2 += EXT16(W(d1));

loc_3A48C:
	a3 = EXT16(r16(a1 + 4));

	/* loc_3A490: */
	do {
		w16(a3, r16(a2));
		a2 += 2; a3 += 2;
		SETW(d2, W(d2) - 2);
	} while (W(d2) != 0);

loc_3A496:
	d0 = 0;
	return false;

loc_3A49A:
	d0 = 1;
	return true;
}

/* ---------------------------------------------------------------------------
 * Scale_2x: doubles the size of a sprite piece's tiles.
 *
 * (From the disassembly:) this code fails if there is a 3x3 or a 3x4 sprite
 * piece in the source mappings. Sadly, this issue is basically unfixable
 * without rewriting the code entirely.
 *
 * Input:
 * 	a1	Location of tiles to be enlarged
 * 	a2	Destination buffer for enlarged tiles
 * 	d0	Width-1 of sprite piece
 * 	d1	Height-1 of sprite piece
 * --------------------------------------------------------------------------- */

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* Upscales two pixels (one byte) of the source row into two bytes on the
 * output row and the same two bytes on the row below it. The four copies of
 * this in the original differ only in which address register they write
 * through. */
static void upscale_pixel_pair(u32 *dest)
{
	SETB(d2, r8(a1));        /* Read two pixels */
	a1 += 1;
	SETB(d3, B(d2));         /* Save them */
	SETB(d2, B(d2) & 0xF0);  /* Get left pixel */
	SETB(d4, B(d2));         /* Copy it... */
	SETB(d4, B(d4) >> 4);    /* ...shift it down into place... */
	SETB(d4, B(d4) | B(d2)); /* ...and make it into two pixels of the same color */
	w8(*dest, B(d4));        /* Save to the tile, both on one row... */
	*dest += 1;
	w8(*dest + 3, B(d4));    /* ...and on the row below */
	SETB(d3, B(d3) & 0xF);   /* Get saved right pixel */
	SETB(d4, B(d3));         /* Copy it... */
	SETB(d4, B(d4) << 4);    /* ...shift it up into place... */
	SETB(d4, B(d4) | B(d3)); /* ...and make it into two pixels of the same color */
	w8(*dest, B(d4));        /* Save to the tile, both on one row... */
	*dest += 1;
	w8(*dest + 3, B(d4));    /* ...and on the row below */
}

/* Upscales the leftmost / rightmost 4 pixels on the current row into the
 * corresponding two rows of the output tile.
 * loc_3E974, loc_3E99E, loc_3E9C8, loc_3E9F2 */
static void Scale_2x_LeftPixels(void)   { upscale_pixel_pair(&a2); upscale_pixel_pair(&a2); }
static void Scale_2x_RightPixels(void)  { upscale_pixel_pair(&a3); upscale_pixel_pair(&a3); }
static void Scale_2x_LeftPixels2(void)  { upscale_pixel_pair(&a4); upscale_pixel_pair(&a4); }
static void Scale_2x_RightPixels2(void) { upscale_pixel_pair(&a5); upscale_pixel_pair(&a5); }

/* Upscales the given tile to the pair of tiles on the output pointers.
 *
 * Input:
 * 	a1	Pixel source
 * 	d5	Number of tiles-1 to upscale
 * 	a2	Location of output tiles for left pixels
 * 	a3	Location of output tiles for right pixels
 * Output:
 * 	a1	Pixel source after processed tiles
 * 	a2	Location of output tiles for left pixels after scaled tiles
 * 	a3	Location of output tiles for right pixels after scaled tiles
 * loc_3E944 */
static void Scale2x_SingleTile(void)
{
	do {
		d6 = 7; /* 8 rows per tile */
		do {
			Scale_2x_LeftPixels();  /* Upscale pixels 0-3 of current row */
			a2 += 4;                /* Advance write destination by one row (8 pixels) */
			Scale_2x_RightPixels(); /* Upscale pixels 4-7 of current row */
			a3 += 4;                /* Advance write destination by one row (8 pixels) */
		} while (dbf(&d6));
	} while (dbf(&d5));
}

/* The same, writing through a4 and a5.
 * loc_3E95C */
static void Scale2x_SingleTile2(void)
{
	do {
		d6 = 7; /* 8 rows per tile */
		do {
			Scale_2x_LeftPixels2();  /* Upscale pixels 0-3 of current row */
			a4 += 4;                 /* Advance write destination by one row (8 pixels) */
			Scale_2x_RightPixels2(); /* Upscale pixels 4-7 of current row */
			a5 += 4;                 /* Advance write destination by one row (8 pixels) */
		} while (dbf(&d6));
	} while (dbf(&d5));
}

/* Scale_2x.upscale_part1 */
static void Scale_2x_upscale_part1(void)
{
	a4 = a2;                 /* Copy destination to a4 */
	SWAP(d2);                /* Get height offset */
	a3 = a2 + EXT16(W(d2));  /* Output location for next tile */
	SWAP(d2);                /* Save height offset again */
	SETW(d5, W(d1));         /* Copy height-1 */
	SETW(d5, W(d5) & 1);     /* How many tiles we want to do-1 -- this is 1 for Wx2 or Wx4 pieces, 0 otherwise */
	Scale2x_SingleTile();
	if (d1 & 2) {            /* Are we upscaling a Wx3 or Wx4 piece? */
		SWAP(d2);            /* Get height offset */
		SETW(d4, W(d2));     /* Copy it to d4 */
		SWAP(d2);            /* Save height offset again */
		SETW(d4, W(d4) + W(d4)); /* This is now $100 (8 tiles) for Wx4 pieces, $80 (4 tiles) for Wx3 pieces */
		SETW(d3, W(d0));     /* Copy piece width-1 */
		SETW(d3, W(d3) & 1); /* Want only low bit -- this is 1 for 2xH or 4xH pieces, 0 otherwise */
		SETW(d4, lsl_w(W(d4), d3)); /* This is now: $200 (16 tiles) for 2x4 or 4x4 pieces; $100 (8 tiles) for 2x3, 4x3, 1x4 or 3x4 pieces; $80 (4 tiles) for 1x3 or 3x3 pieces */
		a4 += EXT16(W(d4));  /* Advance to this location */
		SETW(d5, W(d1));     /* Copy height-1 */
		SETW(d5, W(d5) >> 1); /* How many tiles we want to do-1 -- this is 1 for Wx4 pieces, 0 for Wx3 pieces */
		SWAP(d3);            /* Get height offset */
		a5 = a4 + EXT16(W(d3)); /* Output location for next tile */
		SWAP(d3);            /* Save height offset again */
		Scale2x_SingleTile2();
	}

	/* .done_cols: */
	if (!(d0 & 1)            /* Is this a 1xH or 3xH piece? */
	    && !(d0 & 2))        /* Was this a single column piece? */
		return;              /* Return if so */

	/* .keep_upscaling: */
	SWAP(d2);                /* Get height offset */
	a2 = a2 + EXT16(W(d2));  /* Output location for next tile */
	a3 = a2 + EXT16(W(d2));  /* Output location for next tile */
	SWAP(d2);                /* Save height offset again */
	SETW(d5, W(d1));         /* Copy height-1 */
	SETW(d5, W(d5) & 1);     /* How many tiles we want to do -- this is 1 for Wx2 or Wx4 pieces, 0 otherwise */
	Scale2x_SingleTile();
	if (!(d1 & 2))           /* Are we upscaling a Wx3 or Wx4 piece? */
		return;              /* Branch if not */
	SETW(d5, W(d1));         /* Copy height-1 */
	SETW(d5, W(d5) >> 1);    /* How many tiles we want to do-1 -- this is 1 for Wx4 or Wx3 pieces, 0 otherwise */
	SWAP(d3);                /* Get height offset */
	a4 = a4 + EXT16(W(d3));  /* Output location for next tile */
	a5 = a4 + EXT16(W(d3));  /* Output location for next tile */
	SWAP(d3);                /* Save height offset again */
	Scale2x_SingleTile2();
}

/* loc_3E89E */
static void Scale_2x(void)
{
	SETW(d2, W(d1));      /* Copy piece height-1 */
	SETW(d2, W(d2) & 1);  /* Want only low bit -- this is 1 for Wx2 or Wx4 pieces, 0 otherwise */
	SETW(d2, W(d2) + 1);  /* Make it into 2 for Wx2 or Wx4 pieces, 1 otherwise */
	SETW(d2, W(d2) << 6); /* This is now $80 (4 tiles) for Wx2 or Wx4 pieces, $40 (2 tiles) otherwise */
	SWAP(d2);             /* Save it to high word */
	SETW(d3, W(d1));      /* Copy piece height-1 again */
	SETW(d3, W(d3) >> 1); /* This time, want high bit (1 for Wx3 or Wx4, 0 for Wx2 or Wx1) */
	SETW(d3, W(d3) + 1);  /* Make it into 2 for Wx3 or Wx4 pieces, 1 otherwise */
	SETW(d3, W(d3) << 6); /* This is now $80 (4 tiles) for Wx3 or Wx4 pieces, $40 (2 tiles) otherwise */
	SWAP(d3);             /* Save it to high word */
	Scale_2x_upscale_part1(); /* Scale the first line???; sets a3 = ???, a5 = ??? */
	if (!(d0 & 2))        /* Is this a 1xH or a 2xH piece? */
		return;           /* Return if yes */
	if (!(d1 & 2))        /* Is this a Wx3 or a Wx4 piece? */
		a5 = a3;          /* Advance to next column instead */

	/* .set_dest: */
	a2 = a5;              /* Set new output location */
	Scale_2x_upscale_part1();
}

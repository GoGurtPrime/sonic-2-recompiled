/*
 * The special stage's half-pipe: decoding the track's mappings into plane A
 * (a quarter of a frame per video frame), and scrolling the background.
 * s2.asm: SSTrack_Draw .. SSTrackDraw_return (all the SSTrackDraw* labels),
 * SSTrackSetOrientation, SSPlaneB_Background, SS_ScrollBG,
 * SSPlaneB_SetHorizOffset, SSTrack_SetVscroll, SSTrack_ApplyVscroll.
 *
 * The original has the drawing loop twice, once for normal segments
 * (SSTrackDrawLineLoop, writing to the VDP) and once for flipped ones
 * (SSTrackDrawLineFlipLoop, writing backwards into PNT_Buffer). The two are
 * the same instruction for instruction except for the handful of places
 * marked "flipped" below, so here they are one loop.
 */
#include "s2.h"

static inline u8 rol_b(u8 value, int count)
{
	return (u8)(value << count | value >> (8 - count));
}

static inline u8 ror_b(u8 value, int count)
{
	return (u8)(value >> count | value << (8 - count));
}

/* The tables after the code of loc_6F0A, loc_6F2A and loc_6F4C (anonymous
 * labels in the disassembly): vertical scroll offset per animation frame. */
#define SSTrack_VscrollRise     (loc_6F0A + 8)
#define SSTrack_VscrollDrop     (loc_6F2A + 10)
#define SSTrack_VscrollStraight (loc_6F4C + 14)

/* ---- pieces of the drawing loop ---------------------------------------- */

/* moveq #n,d0 in the normal loop; move.w #n,d0 in the flipped one, which
 * keeps the line offset in the high word of d0 */
#define LOAD_D0(n) do { if (flipped) SETW(d0, (n)); else d0 = (n); } while (0)

/* ori.w #palette_line_3,d0 / move.w d0,(a6)      (normal)
 * eori.w #flip_x|palette_line_3,d0 / move.w d0,-(a6) (flipped) */
#define EMIT_UNC() do { \
		if (flipped) { \
			SETW(d0, W(d0) ^ (flip_x | palette_line_3)); \
			a6 -= 2; \
			w16(a6, W(d0)); \
		} else { \
			SETW(d0, W(d0) | palette_line_3); \
			w16(a6, W(d0)); \
		} \
	} while (0)

/* -	move.w d1,(a6) [or -(a6)] / dbf d0,- */
#define EMIT_RUN() do { \
		do { \
			if (flipped) \
				a6 -= 2; \
			w16(a6, W(d1)); \
		} while (dbf(&d0)); \
	} while (0)

#define LOOKUP_UNC10() do { \
		SETW(d0, W(d0) + (SSPNT_UncLUT_Part2 - SSPNT_UncLUT) / 2); \
		SETW(d0, W(d0) + W(d0)); \
		SETW(d0, r16(a3 + EXT16(W(d0)))); \
	} while (0)

#define LOOKUP_UNC6() do { \
		SETW(d0, W(d0) + W(d0)); \
		SETW(d0, r16(a3 + EXT16(W(d0)))); \
	} while (0)

/* Reads 10 bits from uncompressed mappings, 3 to 7 bits in bit buffer */
#define UNC10(mask, ROT, count, low_mask, bits_left) do { \
		SETB(d0, B(d4)); \
		SETW(d0, W(d0) << 2); \
		SETW(d0, W(d0) & (mask)); \
		SETB(d4, r8(a1)); a1 += 1; \
		SETB(d4, ROT(B(d4), count)); \
		SETB(d1, B(d4)); \
		SETB(d1, B(d1) & (low_mask)); \
		SETB(d0, B(d0) | B(d1)); \
		LOOKUP_UNC10(); \
		EMIT_UNC(); \
		d5 = (bits_left); \
	} while (0)

/* Reads 6 bits from uncompressed mappings, 1 to 5 bits in bit buffer */
#define UNC6(mask, ROT, count, low_mask, bits_left) do { \
		SETB(d0, B(d4)); \
		SETB(d0, B(d0) >> 2); \
		SETW(d0, W(d0) & (mask)); \
		SETB(d4, r8(a1)); a1 += 1; \
		SETB(d4, ROT(B(d4), count)); \
		SETB(d1, B(d4)); \
		SETB(d1, B(d1) & (low_mask)); \
		SETB(d0, B(d0) | B(d1)); \
		LOOKUP_UNC6(); \
		EMIT_UNC(); \
		d5 = (bits_left); \
	} while (0)

/* the end of every RLE case: d0 = index into SSPNT_RLELUT */
#define RLE_TAIL() do { \
		SETW(d0, W(d0) + W(d0)); \
		SETW(d0, W(d0) + W(d0)); \
		SETW(d1, r16(a4 + EXT16(W(d0)))); \
		SETW(d0, r16(a4 + 2 + EXT16(W(d0)))); \
		SETW(d1, W(d1) | palette_line_3 | high_priority); \
		EMIT_RUN(); \
	} while (0)

/* Reads 7 bits from RLE-compressed mappings, 1 to 6 bits in bit buffer.
 * A value of $7F ends the line. */
#define RLE7(high_mask, ROT, count, low_mask, bits_left) do { \
		SETB(d1, B(d2)); \
		SETB(d1, B(d1) >> 1); \
		SETB(d1, B(d1) & (high_mask)); \
		SETB(d2, r8(a2)); a2 += 1; \
		SETB(d2, ROT(B(d2), count)); \
		SETB(d0, B(d2)); \
		SETW(d0, W(d0) & (low_mask)); \
		SETB(d0, B(d0) | B(d1)); \
		d3 = (bits_left); \
		if (B(d0) == 0x7F) \
			goto next_line; \
		SETW(d0, W(d0) + (SSPNT_RLELUT_Part2 - SSPNT_RLELUT) / 4); \
		RLE_TAIL(); \
	} while (0)

/* Reads 6 bits from RLE-compressed mappings, 1 to 5 bits in bit buffer */
#define RLE6(mask, ROT, count, low_mask, bits_left) do { \
		SETB(d0, B(d2)); \
		SETB(d0, B(d0) >> 2); \
		SETW(d0, W(d0) & (mask)); \
		SETB(d2, r8(a2)); a2 += 1; \
		SETB(d2, ROT(B(d2), count)); \
		SETB(d1, B(d2)); \
		SETB(d1, B(d1) & (low_mask)); \
		SETB(d0, B(d0) | B(d1)); \
		d3 = (bits_left); \
		RLE_TAIL(); \
	} while (0)

/* loc_5722 SSTrackDrawLineLoop / loc_5D8A SSTrackDrawLineFlipLoop, and
 * everything they jump to. Returns where the original reaches
 * SSTrackDraw_return. */
static void SSTrackDrawLines(bool flipped)
{
	u16 entry;

next_line:
	/* SSTrackDrawLineLoop: / SSTrackDrawLineFlipLoop: */
	a5 += 1;     /* Increment loop counter */
	if (a5 == 0) /* Have all 7 lines been drawn? */
		return;  /* If yes, return */
	if (flipped) {
		a6 = PNT_Buffer;             /* Destination buffer */
		d0 = d0 << 16 | d0 >> 16;    /* High word starts at 0 */
		SETW(d0, W(d0) + 0x100);     /* Adding $100 means seek to end of current line/start of next line */
		SETW(d0, W(d0) & 0xF00);     /* Keep to confines */
		a6 += EXT16(W(d0));          /* Seek to end of current line */
		d0 = d0 << 16 | d0 >> 16;    /* Leaves the low word of d0 free for use */
	}

	/* SSTrackDrawLoop_Inner: / SSTrackDrawFlipLoop_Inner: */
	for (;;) {
		d1 = 0;
		SETW(d7, W(d7) - 1);            /* Subtract 1 from bit counter */
		if ((s16)W(d7) < 0) {           /* Branch if we still have bits we can use */
			SETB(d6, r8(a0)); a0 += 1;  /* Get a new byte from bit flags */
			d7 = 7;                     /* We now have 8 fresh new bits */
		}
		bool carry = (B(d6) & 0x80) != 0;
		SETB(d6, B(d6) + B(d6));        /* Do we have to use RLE compression? */
		if (carry) {
			SETB(d5, B(d5) - 1);            /* Subtract 1 from bit counter */
			if ((s8)B(d5) < 0) {            /* Branch if we still have bits we can use */
				SETB(d4, r8(a1)); a1 += 1;  /* Get a new byte from uncompressed mappings pointer */
				d5 = 7;                     /* We now have 8 fresh new bits */
			}
			carry = (B(d4) & 0x80) != 0;
			SETB(d4, B(d4) + B(d4));        /* Do we need a 10-bit index? */
			if (carry) {
				LOAD_D0(0xA);               /* d0 = 10 bits */
				SETB(d0, B(d0) - B(d5));    /* d0 = 10 - d5 */
				SETB(d0, B(d0) - 3);        /* d0 =  7 - d5 */
				SETW(d0, W(d0) + W(d0));    /* Convert into table index */
				entry = W(d0);
				SETW(d0, r16((flipped ? SSTrackDrawFlipUnc_Read10LUT : SSTrackDrawUnc_Read10LUT) + entry));
				switch (entry >> 1) {
				case 7: /* SSTrackDrawUnc_Read10_Got0: 0 bits in bit buffer */
					LOAD_D0(0);
					SETB(d0, r8(a1)); a1 += 1;
					SETW(d0, W(d0) << 2);
					SETB(d4, r8(a1)); a1 += 1;
					SETB(d4, rol_b(B(d4), 2));
					SETB(d1, B(d4));
					SETB(d1, B(d1) & 3);
					SETB(d0, B(d0) | B(d1));
					LOOKUP_UNC10();
					EMIT_UNC();
					d5 = 6;
					continue;
				case 6: /* SSTrackDrawUnc_Read10_Got1: 1 bit in bit buffer */
					SETB(d0, B(d4));
					SETW(d0, W(d0) << 2);
					SETW(d0, W(d0) & 0x200);
					SETB(d1, r8(a1)); a1 += 1;
					SETW(d1, W(d1) << 1);
					SETW(d0, W(d0) | W(d1));
					SETB(d4, r8(a1)); a1 += 1;
					SETB(d4, rol_b(B(d4), 1));
					SETB(d1, B(d4));
					SETB(d1, B(d1) & 1);
					SETB(d0, B(d0) | B(d1));
					LOOKUP_UNC10();
					EMIT_UNC();
					d5 = 7;
					continue;
				case 5: /* SSTrackDrawUnc_Read10_Got2: 2 bits in bit buffer */
					SETB(d0, B(d4));
					SETW(d0, W(d0) << 2);
					SETW(d0, W(d0) & 0x300);
					SETB(d0, r8(a1)); a1 += 1;
					LOOKUP_UNC10();
					EMIT_UNC();
					d5 = 0; /* Bit buffer now empty */
					continue;
				case 4: UNC10(0x380, ror_b, 1, 0x7F, 1); continue; /* SSTrackDrawUnc_Read10_Got3 */
				case 3: UNC10(0x3C0, ror_b, 2, 0x3F, 2); continue; /* SSTrackDrawUnc_Read10_Got4 */
				case 2: UNC10(0x3E0, ror_b, 3, 0x1F, 3); continue; /* SSTrackDrawUnc_Read10_Got5 */
				case 1: UNC10(0x3F0, ror_b, 4, 0x0F, 4); continue; /* SSTrackDrawUnc_Read10_Got6 */
				case 0: UNC10(0x3F8, rol_b, 3, 0x07, 5); continue; /* SSTrackDrawUnc_Read10_Got7 */
				default:
					not_yet_fatal("SSTrackDrawUnc_Read10LUT");
					return;
				}
			}
			LOAD_D0(6);                 /* d0 = 6 */
			SETB(d0, B(d0) - B(d5));    /* d0 = 6 - d5 */
			SETB(d0, B(d0) + 1);        /* d0 = 7 - d5 */
			SETW(d0, W(d0) + W(d0));    /* Convert into table index */
			entry = W(d0);
			SETW(d0, r16((flipped ? SSTrackDrawFlipUnc_Read6LUT : SSTrackDrawUnc_Read6LUT) + entry));
			switch (entry >> 1) {
			case 7: /* SSTrackDrawUnc_Read6_Got0: 0 bits in bit buffer */
				SETB(d4, r8(a1)); a1 += 1;
				SETB(d4, ror_b(B(d4), 2));
				SETB(d0, B(d4));
				SETW(d0, W(d0) & 0x3F);
				LOOKUP_UNC6();
				EMIT_UNC();
				d5 = 2;
				continue;
			case 6: UNC6(0x20, ror_b, 3, 0x1F, 3); continue; /* SSTrackDrawUnc_Read6_Got1 */
			case 5: UNC6(0x30, ror_b, 4, 0x0F, 4); continue; /* SSTrackDrawUnc_Read6_Got2 */
			case 4: UNC6(0x38, rol_b, 3, 0x07, 5); continue; /* SSTrackDrawUnc_Read6_Got3 */
			case 3: UNC6(0x3C, rol_b, 2, 0x03, 6); continue; /* SSTrackDrawUnc_Read6_Got4 */
			case 2: UNC6(0x3E, rol_b, 1, 0x01, 7); continue; /* SSTrackDrawUnc_Read6_Got5 */
			case 1: /* SSTrackDrawUnc_Read6_Got6: 6 bits in bit buffer */
				SETB(d4, B(d4) >> 2);
				SETW(d4, W(d4) & 0x3F);
				SETW(d4, W(d4) + W(d4));
				if (flipped) {
					SETW(d0, r16(a3 + EXT16(W(d4))));
					EMIT_UNC();
				} else {
					SETW(d4, r16(a3 + EXT16(W(d4))));
					SETW(d4, W(d4) | palette_line_3);
					w16(a6, W(d4));
				}
				d5 = 0; /* Bit buffer now empty */
				continue;
			case 0: /* SSTrackDrawUnc_Read6_Got7: 7 bits in bit buffer */
				SETB(d4, ror_b(B(d4), 2));
				SETB(d0, B(d4));
				SETW(d0, W(d0) & 0x3F);
				LOOKUP_UNC6();
				EMIT_UNC();
				d5 = 1;
				continue;
			default:
				not_yet_fatal("SSTrackDrawUnc_Read6LUT");
				return;
			}
		}

		/* SSTrackDrawRLE: / SSTrackDrawFlipRLE: */
		SETB(d3, B(d3) - 1);                /* Subtract 1 from bit counter */
		if ((s8)B(d3) < 0) {                /* Branch if we still have bits we can use */
			SETB(d2, r8(a2)); a2 += 1;      /* Get a new byte from RLE mappings pointer */
			if (B(d2) == 0xFF) {            /* Is d2 equal to -1? */
				d3 = 0;                     /* Set bit counter to zero */
				goto next_line;
			}
			d3 = 7;                         /* We now have 8 fresh new bits */
		}
		carry = (B(d2) & 0x80) != 0;
		SETB(d2, B(d2) + B(d2));            /* Do we need a 7-bit index? */
		if (carry) {
			LOAD_D0(7);                     /* d0 = 7 */
			SETB(d0, B(d0) - B(d3));        /* d0 = 7 - d3 */
			SETB(d0, B(d0) + B(d0));        /* Convert into table index */
			entry = W(d0);
			SETW(d0, r16((flipped ? SSTrackDrawFlipRLE_Read7LUT : SSTrackDrawRLE_Read7LUT) + entry));
			switch (entry >> 1) {
			case 7: /* SSTrackDrawRLE_Read7_Got0: 0 bits in bit buffer */
				SETB(d2, r8(a2)); a2 += 1;
				SETB(d2, ror_b(B(d2), 1));
				SETB(d0, B(d2));
				SETW(d0, W(d0) & 0x7F);
				d3 = 1;
				if (B(d0) == 0x7F)
					goto next_line;
				SETW(d0, W(d0) + (SSPNT_RLELUT_Part2 - SSPNT_RLELUT) / 4);
				RLE_TAIL();
				continue;
			case 6: RLE7(0x40, ror_b, 2, 0x3F, 2); continue; /* SSTrackDrawRLE_Read7_Got1 */
			case 5: RLE7(0x60, ror_b, 3, 0x1F, 3); continue; /* SSTrackDrawRLE_Read7_Got2 */
			case 4: RLE7(0x70, ror_b, 4, 0x0F, 4); continue; /* SSTrackDrawRLE_Read7_Got3 */
			case 3: RLE7(0x78, rol_b, 3, 0x07, 5); continue; /* SSTrackDrawRLE_Read7_Got4 */
			case 2: RLE7(0x7C, rol_b, 2, 0x03, 6); continue; /* SSTrackDrawRLE_Read7_Got5 */
			case 1: RLE7(0x7E, rol_b, 1, 0x01, 7); continue; /* SSTrackDrawRLE_Read7_Got6 */
			case 0: /* SSTrackDrawRLE_Read7_Got7: 7 bits in bit buffer */
				SETB(d2, B(d2) >> 1);
				SETW(d2, W(d2) & 0x7F);
				d3 = 0; /* Bit buffer now empty */
				if (B(d2) == 0x7F)
					goto next_line;
				SETW(d2, W(d2) + (SSPNT_RLELUT_Part2 - SSPNT_RLELUT) / 4);
				SETW(d2, W(d2) + W(d2));
				SETW(d2, W(d2) + W(d2));
				SETW(d1, r16(a4 + EXT16(W(d2))));
				SETW(d0, r16(a4 + 2 + EXT16(W(d2))));
				SETW(d1, W(d1) | palette_line_3 | high_priority);
				EMIT_RUN();
				continue;
			default:
				not_yet_fatal("SSTrackDrawRLE_Read7LUT");
				return;
			}
		}
		LOAD_D0(6);                     /* d0 = 6 */
		SETB(d0, B(d0) - B(d3));        /* d0 = 6 - d3 */
		SETB(d0, B(d0) + 1);            /* d0 = 7 - d3 */
		SETB(d0, B(d0) + B(d0));        /* Convert into table index */
		entry = W(d0);
		SETW(d0, r16((flipped ? SSTrackDrawFlipRLE_Read6LUT : SSTrackDrawRLE_Read6LUT) + entry));
		switch (entry >> 1) {
		case 7: /* SSTrackDrawRLE_Read6_Got0: 0 bits in bit buffer */
			SETB(d2, r8(a2)); a2 += 1;
			SETB(d2, ror_b(B(d2), 2));
			SETB(d0, B(d2));
			SETW(d0, W(d0) & 0x3F);
			d3 = 2;
			RLE_TAIL();
			continue;
		case 6: RLE6(0x20, ror_b, 3, 0x1F, 3); continue; /* SSTrackDrawRLE_Read6_Got1 */
		case 5: RLE6(0x30, ror_b, 4, 0x0F, 4); continue; /* SSTrackDrawRLE_Read6_Got2 */
		case 4: RLE6(0x38, rol_b, 3, 0x07, 5); continue; /* SSTrackDrawRLE_Read6_Got3 */
		case 3: RLE6(0x3C, rol_b, 2, 0x03, 6); continue; /* SSTrackDrawRLE_Read6_Got4 */
		case 2: RLE6(0x3E, rol_b, 1, 0x01, 7); continue; /* SSTrackDrawRLE_Read6_Got5 */
		case 1: /* SSTrackDrawRLE_Read6_Got6: 6 bits in bit buffer */
			SETB(d2, B(d2) >> 2);
			SETW(d2, W(d2) & 0x3F);
			SETW(d2, W(d2) + W(d2));
			SETW(d2, W(d2) + W(d2));
			d3 = 0; /* Bit buffer now empty */
			SETW(d1, r16(a4 + EXT16(W(d2))));
			SETW(d0, r16(a4 + 2 + EXT16(W(d2))));
			SETW(d1, W(d1) | palette_line_3 | high_priority);
			EMIT_RUN();
			continue;
		case 0: /* SSTrackDrawRLE_Read6_Got7: 7 bits in bit buffer */
			SETB(d2, ror_b(B(d2), 2));
			SETB(d0, B(d2));
			SETW(d0, W(d0) & 0x3F);
			d3 = 1;
			RLE_TAIL();
			continue;
		default:
			not_yet_fatal("SSTrackDrawRLE_Read6LUT");
			return;
		}
	}
}

/* sub_5604 */
void SSTrack_Draw(void)
{
	d0 = 0;
	SETB(d0, r8(SSTrack_drawing_index)); /* Get drawing position */
	if ((s8)B(d0) >= 4) {                /* Is it time to draw a new frame? */
		SSTrackSetOrientation();         /* Branch if not */
		return;
	}
	SETW(d0, W(d0) + W(d0)); /* Multiply by 4 */
	SETW(d0, W(d0) + W(d0));
	if (W(d0) == 0) { /* Branch if we don't need to start a new segment */
		w32(SSTrack_last_mappings_copy, r32(SSTrack_last_mappings));   /* Save last mappings */
		w8(SSTrack_last_mapping_frame, r8(SSTrack_mapping_frame));     /* Save last frame */
		d1 = 0;
		d2 = 0;
		d3 = 0;
		d4 = 0;
		SETB(d1, r8(SpecialStage_CurrentSegment)); /* Get current segment ID */
		SETB(d2, r8(SSTrack_anim_frame));          /* Get current frame */
		a1 = r32(SS_CurrentLevelLayout);           /* Pointer to level layout */
		SETB(d3, r8(a1 + EXT16(W(d1))));           /* Get segment geometry type */
		SETB(d3, B(d3) & 0x7F);                    /* Strip flip flag */
		w8(SSTrack_anim, B(d3));                   /* Set this as new animation */
		SETW(d1, W(d3));                           /* Copy to d1 */
		SETW(d3, W(d3) + W(d3));                   /* Turn it into an index */
		a1 = Ani_SpecialStageTrack;                /* Animation table */
		a1 += EXT16(r16(a1 + EXT16(W(d3))));       /* Add offset so a1 points to animation data */
		a1 += EXT16(W(d2));                        /* Offset into current animation frame */
		d4 = 0;
		SETB(d4, r8(a1));                          /* d4 = animation frame to draw */
		w8(SSTrack_mapping_frame, B(d4));          /* Save to RAM */
		SETW(d4, W(d4) << 2);
		a1 = Map_SpecialStageTrack;                /* Mappings table */
		a0 = r32(a1 + EXT16(W(d4)));               /* a0 = pointer to mappings for current track frame */
		a1 = a0;                                   /* Copy to a1 */
		d2 = 0;
		SETB(d2, r8(a0)); a0 += 1;                 /* Skip the first 2 bytes */
		SETB(d2, r8(a0)); a0 += 1;                 /* Why not 'addq.l #2,a0'? */
		SETB(d2, r8(a0)); a0 += 1;                 /* Get byte */
		SETW(d2, W(d2) << 8);                      /* Shift it up to be the high byte of a word */
		SETB(d2, r8(a0)); a0 += 1;                 /* Read another byte; why not 'move.w (a0)+,d2'? */
		SETW(d2, W(d2) + 4);                       /* Add 4 */
		a1 += EXT16(W(d2));                        /* Use as offset from start of file */
		a2 = a1;                                   /* Save to a2 */
		d2 = 0;
		SETB(d2, r8(a1)); a1 += 1;                 /* Skip the first 2 bytes */
		SETB(d2, r8(a1)); a1 += 1;                 /* Why not 'addq.l #2,a1'? */
		SETB(d2, r8(a1)); a1 += 1;                 /* Get byte */
		SETW(d2, W(d2) << 8);                      /* Shift it up to be the high byte of a word */
		SETB(d2, r8(a1)); a1 += 1;                 /* Read another byte; why not 'move.w (a1)+,d2'? */
		SETW(d2, W(d2) + 4);                       /* Add 4 */
		a2 += EXT16(W(d2));                        /* Use as offset from previous offset */
		SETB(d2, r8(a2)); a2 += 1;                 /* Ignore the first 3 bytes */
		SETB(d2, r8(a2)); a2 += 1;                 /* Why not 'addq.l #3,a2'? */
		SETB(d2, r8(a2)); a2 += 1;
		SETB(d2, r8(a2)); a2 += 1;                 /* Get byte (unused) */
		w32(SSTrack_mappings_bitflags, a0);        /* Save pointer to bit flags mappings */
		w32(SSTrack_last_mappings, a0);            /* ...twice */
		w32(SSTrack_mappings_uncompressed, a1);    /* Save pointer to uncompressed mappings */
		w32(SSTrack_mappings_RLE, a2);             /* Save pointer to RLE mappings */
		a4 = Ani_SSTrack_Len;                      /* Pointer to animation lengths */
		SETB(d2, r8(a4 + EXT16(W(d1))));           /* Get length of current animation */
		w8(SSTrack_last_anim_frame, r8(SSTrack_anim_frame)); /* Save old frame */
		w8(SSTrack_anim_frame, r8(SSTrack_anim_frame) + 1);  /* Increment current frame */
		if (B(d2) == r8(SSTrack_anim_frame)) {     /* Compare with animation length */
			w8(SSTrack_anim_frame, 0);             /* Reset to start */
			w8(SpecialStage_LastSegment, r8(SpecialStage_CurrentSegment));      /* Save old segment */
			w8(SpecialStage_CurrentSegment, r8(SpecialStage_CurrentSegment) + 1); /* Increment current segment */
		}
	}

	/* loc_56D2 SSTrack_BeginDraw: */
	if (r8(SS_Alternate_PNT) != 0)   /* Are we using the alternate PNT? */
		SETW(d0, W(d0) + 0x10);      /* Change where we will be drawing */
	a3 = SSTrackPNTCommands;         /* Table of VRAM commands */
	a3 = r32(a3 + EXT16(W(d0)));     /* Get command to set destination in VRAM for current frame */
	w32(VDP_control_port, a3);       /* Send it to VDP */
	a6 = VDP_data_port;
	SSTrackSetOrientation();                   /* Set oriantation flags */
	a0 = r32(SSTrack_mappings_bitflags);       /* Get pointer to bit flags mappings */
	a1 = r32(SSTrack_mappings_uncompressed);   /* Get pointer to uncompressed mappings */
	a2 = r32(SSTrack_mappings_RLE);            /* Get pointer to RLE mappings */
	a3 = SSDrawRegBuffer;                      /* Pointer to register buffer from last draw */
	/* movem.w (a3)+,d2-d7: Restore registers from previous call (or set them to zero) */
	d2 = EXT16(r16(a3)); a3 += 2;
	d3 = EXT16(r16(a3)); a3 += 2;
	d4 = EXT16(r16(a3)); a3 += 2;
	d5 = EXT16(r16(a3)); a3 += 2;
	d6 = EXT16(r16(a3)); a3 += 2;
	d7 = EXT16(r16(a3)); a3 += 2;
	a3 = SSPNT_UncLUT;   /* Pattern name list for drawing routines */
	a4 = SSPNT_RLELUT;   /* RLE-encoded pattern name list for drawing routines */
	a5 = EXT16(-8);      /* Initialize loop counter: draws 7 lines */
	d0 = 0;
	SSTrackDrawLines(r8(SSTrack_Orientation) != 0); /* Is the current segment flipped? */

	/* loc_5D58 SSTrackDraw_return: */
	if (r8(SSTrack_drawing_index) != 3) {          /* Have we drawn a full frame? */
		w32(SSTrack_mappings_bitflags, a0);        /* Save pointer */
		w32(SSTrack_mappings_uncompressed, a1);    /* Save pointer */
		w32(SSTrack_mappings_RLE, a2);             /* Save pointer */
		a3 = SSDrawRegBuffer_End;                  /* Pointer to end of registry buffer */
		/* movem.w d2-d7,-(a3): Save the bit buffers and bit counters */
		a3 -= 2; w16(a3, W(d7));
		a3 -= 2; w16(a3, W(d6));
		a3 -= 2; w16(a3, W(d5));
		a3 -= 2; w16(a3, W(d4));
		a3 -= 2; w16(a3, W(d3));
		a3 -= 2; w16(a3, W(d2));
		return;
	}
	a2 = SSDrawRegBuffer; /* Pointer to registry buffer */
	d0 = 0;
	for (int i = 0; i < 6; i++) { /* rept 6 */
		w16(a2, W(d0)); a2 += 2;  /* Clear bit buffers and bit counters */
	}
}

/* (!)
 * loc_6C0A */
void SSTrackSetOrientation(void)
{
	w8(SS_Last_Alternate_HorizScroll_Buf, r8(SS_Alternate_HorizScroll_Buf));
	d1 = 0;
	a0 = r32(SSTrack_mappings_bitflags); /* Get frame mappings pointer */
	if ((s32)a0 < (s32)MapSpec_Straight2)  /* Is the track rising or one of the first straight frame? */
		goto check_rise;                   /* Branch if yes */
	if ((s32)a0 >= (s32)MapSpec_Straight3) /* Is it straight path frame 3 or higher? */
		goto check_rise;                   /* Branch if yes */
	a5 = r32(SS_CurrentLevelLayout);            /* Get current level layout */
	SETB(d1, r8(SpecialStage_CurrentSegment));  /* Get current segment */
	SETB(d1, r8(a5 + EXT16(W(d1))));            /* Get segment geometry */
	if ((s8)B(d1) >= 0)
		goto unflipped; /* Branch if not flipped */
is_flipped:
	w8(SSTrack_Orientation, 0xFF);          /* Mark as being flipped */
	SETB(d0, r8(SSTrack_drawing_index));    /* Get drawing position */
	if ((s8)B(d0) < (s8)r8(SS_player_anim_frame_timer)) /* Is it lower than the player's frame? */
		return;                             /* Return if yes */
	w8(SS_Alternate_HorizScroll_Buf, 0xFF); /* Use the alternate horizontal scroll buffer */
	return;

check_rise:
	if ((s32)a0 < (s32)MapSpec_Rise14)  /* Is the track one of the first 13 rising frames? */
		goto check_drop;                /* Branch if yes */
	if ((s32)a0 >= (s32)MapSpec_Rise15) /* Is it rising frame 15 or higher? */
		goto check_drop;                /* Branch if yes */
	a5 = r32(SS_CurrentLevelLayout);            /* Get current level layout */
	SETB(d1, r8(SpecialStage_CurrentSegment));  /* Get current segment */
	SETB(d1, r8(a5 + EXT16(W(d1))));            /* Get segment geometry */
	if ((s8)B(d1) >= 0)
		goto unflipped; /* Branch if not flipped */
	goto is_flipped;

check_drop:
	if ((s32)a0 < (s32)MapSpec_Drop6)  /* Is the track before drop frame 6? */
		return;                        /* Return is yes */
	if ((s32)a0 >= (s32)MapSpec_Drop7) /* Is it drop frame 7 or higher? */
		return;                        /* Return if yes */
	a5 = r32(SS_CurrentLevelLayout);            /* Get current level layout */
	SETB(d1, r8(SpecialStage_CurrentSegment));  /* Get current segment */
	SETB(d1, r8(a5 + EXT16(W(d1))));            /* Get segment geometry */
	if ((s8)B(d1) < 0)
		goto is_flipped; /* Branch if flipped */
unflipped:
	w8(SSTrack_Orientation, 0);             /* Mark as being unflipped */
	SETB(d0, r8(SSTrack_drawing_index));    /* Get drawing position */
	if ((s8)B(d0) < (s8)r8(SS_player_anim_frame_timer)) /* Is it lower than the player's frame? */
		return;                             /* Return if yes */
	w8(SS_Alternate_HorizScroll_Buf, 0);    /* Don't use the alternate horizontal scroll buffer */
}

/* ---------------------------------------------------------------------------
 * Draw the special stage's background on plane B
 * --------------------------------------------------------------------------- */
/* sub_6D9A */
void SSPlaneB_Background(void)
{
	/* move #$2700,sr */
	a1 = Chunk_Table + planeLoc(32, 0, 0);
	a0 = MapEng_SpecialBackBottom;
	SETW(d0, make_art_tile(ArtTile_ArtNem_SpecialBack, 0, 0));
	EniDec();

	a1 = Chunk_Table + planeLoc(32, 0, 16);
	a0 = MapEng_SpecialBack;
	SETW(d0, make_art_tile(ArtTile_ArtNem_SpecialBack, 0, 0));
	EniDec();

	for (int column = 0; column < 128 / 32; column++) { /* rept 128/32 */
		a1 = Chunk_Table;
		d0 = vdpComm(VRAM_SS_Plane_B_Name_Table + planeLoc(128, 32 * column, 0), VRAM, WRITE);
		d1 = 32 - 1;
		d2 = 32 - 1;
		PlaneMapToVRAM_H80_SpecialStage();
	}

	/* move #$2300,sr */
}

/* sub_6DE4 */
void SS_ScrollBG(void)
{
	SSPlaneB_SetHorizOffset();
	SSTrack_SetVscroll();
}

/* sub_6E3C */
void SSPlaneB_SetHorizOffset(void)
{
	d7 = 0;
	d6 = 0;
	d0 = 0;
	SETB(d2, r8(SSTrack_last_anim_frame)); /* Get last track animation frame */
	SETB(d0, r8(SSTrack_anim));            /* Get current track animation */
	SETW(d0, W(d0) + W(d0));               /* Convert it to an index */
	u16 entry = W(d0);
	SETW(d0, r16(off_6E54 + entry));
	switch (entry >> 1) {
	case 0: /* Turn, then rise */
	case 1: /* Turn, then drop */
	case 2: /* Turn, then straight */
		break;
	case 3: /* Straight */
	case 4: /* Straight, then turn */
		return;
	default:
		not_yet_fatal("SSPlaneB_SetHorizOffset: off_6E54");
		return;
	}

	d1 = 0;
	if ((s8)B(d2) >= 1) {     /* Was the last frame the first in this segment? */
		d1 = 2;
		if ((s8)B(d2) >= 2) { /* Was the last frame frame 1? */
			d1 = 4;
			if ((s8)B(d2) >= 0xA) { /* Was the last frame less than $A? */
				d1 = 2;
				if ((s8)B(d2) >= 0xB) { /* Was the last frame $A? */
					d1 = 0;
					if ((s8)B(d2) >= 0xC) /* Was the last frame $B? */
						return;
				}
			}
		}
	}

	d0 = 0;
	d2 = 0;
	SETB(d0, r8(SSTrack_drawing_index));     /* Get drawing position */
	a0 = off_6DEE;                           /* a0 = pointer to background scroll data */
	a0 += EXT16(r16(a0 + EXT16(W(d1))));     /* a0 = pointer to background scroll data for current animation frame */
	SETB(d2, r8(a0 + EXT16(W(d0))));         /* Get background offset for current frame duration */
	if (r8(SS_Last_Alternate_HorizScroll_Buf) != 0) { /* Was the alternate horizontal scroll buffer used last time? */
		if (r8(SS_Alternate_HorizScroll_Buf) != 0)    /* Is the alternate horizontal scroll buffer still being used? */
			goto check_now;                           /* Branch if yes */
		a1 = SS_Horiz_Scroll_Buf_1 + 2;      /* Load horizontal scroll buffer for PNT B */
		goto apply;
	}
	if (r8(SS_Alternate_HorizScroll_Buf) == 0) /* Is the alternate horizontal scroll buffer being used now? */
		goto check_now;                        /* Branch if not */
	a1 = SS_Horiz_Scroll_Buf_2 + 2;          /* Load alternate horizontal scroll buffer for PNT B */
	SETW(d2, -W(d2));                        /* Change the sign of the background offset */
	goto apply;

check_now:
	a1 = SS_Horiz_Scroll_Buf_1 + 2;          /* Load horizontal scroll buffer for PNT B */
	if (r8(SS_Alternate_HorizScroll_Buf) != 0) { /* Is the alternate horizontal scroll buffer being used now? */
		a1 = SS_Horiz_Scroll_Buf_2 + 2;      /* Load alternate horizontal scroll buffer for PNT B */
		SETW(d2, -W(d2));                    /* Change the sign of the background offset */
	}
apply:
	SETW(d0, bytesToLcnt(HorizontalScrollBuffer_len)); /* 256 lines */
	do {
		w16(a1, r16(a1) - W(d2)); a1 += 2;   /* Change current line's offset */
		a1 += 2;                             /* Skip PNTA entry */
	} while (dbf(&d0));
}

/* sub_6EE0 */
void SSTrack_SetVscroll(void)
{
	w16(SSTrack_LastVScroll, r16(Vscroll_Factor_BG)); /* Save last vertical scroll value */
	d7 = 0; /* Set flag to decrease vertical scroll */
	d0 = 0;
	d2 = 0;
	SETB(d2, r8(SSTrack_last_anim_frame)); /* Get last track animation frame */
	SETB(d0, r8(SSTrack_anim));            /* Get current track animation */
	SETW(d0, W(d0) + W(d0));               /* Convert it to index */
	u16 entry = W(d0);
	SETW(d0, r16(off_6EFE + entry));
	switch (entry >> 1) {
	case 0: /* loc_6F0A: Turn, then rise */
		SETB(d1, r8(SSTrack_VscrollRise + EXT16(W(d2)))); /* Get current frame's vertical scroll offset */
		if ((s8)B(d1) >= 0)                               /* Branch if positive */
			SSTrack_ApplyVscroll();
		return;
	case 1: /* loc_6F2A: Turn, then drop */
		SETB(d7, 0xFF);                                   /* Set flag to increase vertical scroll */
		SETB(d1, r8(SSTrack_VscrollDrop + EXT16(W(d2)))); /* Get current frame's vertical scroll offset */
		if ((s8)B(d1) >= 0)                               /* Branch if positive */
			SSTrack_ApplyVscroll();
		return;
	case 2: /* Turn, then straight */
	case 4: /* Straight, then turn */
		return;
	case 3: /* loc_6F4C: Straight */
		if (r8(SS_Pause_Only_flag) != 0)                      /* Is the game paused? */
			return;                                           /* Return if yes */
		SETB(d1, r8(SSTrack_VscrollStraight + EXT16(W(d2)))); /* Get current frame's vertical scroll offset */
		if ((s8)B(d1) >= 0)                                   /* Branch if positive */
			SSTrack_ApplyVscroll();
		return;
	default:
		not_yet_fatal("SSTrack_SetVscroll: off_6EFE");
		return;
	}
}

/* loc_6F6A */
void SSTrack_ApplyVscroll(void)
{
	d0 = 0;
	d2 = 0;
	SETB(d0, r8(SSTrack_drawing_index));     /* Get drawing position */
	a0 = off_6DEE;                           /* a0 = pointer to background scroll data */
	a0 += EXT16(r16(a0 + EXT16(W(d1))));     /* a0 = pointer to background scroll data for current animation frame */
	SETB(d2, r8(a0 + EXT16(W(d0))));         /* Get background offset for current frame duration */
	if ((s8)B(d7) < 0) {                     /* Are we supposed to increase the vertical scroll? */
		w16(Vscroll_Factor_BG, r16(Vscroll_Factor_BG) + W(d2)); /* Increase vertical scroll */
		return;
	}
	w16(Vscroll_Factor_BG, r16(Vscroll_Factor_BG) - W(d2));     /* Decrease vertical scroll */
}

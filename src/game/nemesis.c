/*
 * START OF NEMESIS DECOMPRESSOR
 *
 * For format explanation see http://info.sonicretro.org/Nemesis_compression
 *
 * s2.asm: NemDec .. NemDecPrepare.
 *
 * The decompressor writes each finished row of 8 pixels through one of four
 * small routines, chosen once at the start and reached with `jmp (a3)`. The
 * pattern load queue saves a3 in RAM between frames, so a3 keeps the
 * routine's original ROM address here and the jump is a switch on it.
 */
#include "s2.h"

static void NemDecMain(void);
static void NemDecRun_from(bool at_writePixelLoopEntry);

/* Rough count of the 68000 cycles the decompressor would have used, from the
 * instruction timings of its loops. NemDec and NemDecToRAM report it through
 * work_cycles so that the picture is held for as long as the original spent
 * decompressing (see WaitForVint). */
static u32 nem_cycles;

/* Nemesis decompression to VRAM
 * sub_14DE: NemDecA: */
void NemDec(void)
{
	SAVE_REGS(); /* movem.l d0-a1/a3-a5,-(sp) */
	a3 = NemDec_WriteAndStay; /* write all data to the same location */
	a4 = VDP_data_port;       /* specifically, to the VDP data port */
	NemDecMain();
	u32 kept_a2 = a2, kept_a6 = a6;
	RESTORE_ALL_REGS();
	a2 = kept_a2;
	a6 = kept_a6;
}

/* Nemesis decompression to RAM
 * input: a0 = art address, a4 = starting address of destination
 * sub_14F0: NemDecB: */
void NemDecToRAM(void)
{
	SAVE_REGS(); /* movem.l d0-a1/a3-a5,-(sp) */
	a3 = NemDec_WriteAndAdvance; /* advance to the next location after each write */
	NemDecMain();
	u32 kept_a2 = a2, kept_a6 = a6;
	RESTORE_ALL_REGS();
	a2 = kept_a2;
	a6 = kept_a6;
}

/* sub_14FA: */
static void NemDecMain(void)
{
	nem_cycles = 0;
	a1 = Decomp_Buffer;
	SETW(d2, r16(a0)); /* get number of patterns */
	a0 += 2;

	{
		bool carry = (W(d2) & 0x8000) != 0;
		SETW(d2, W(d2) << 1);
		if (carry)
			a3 += NemDec_WriteAndStay_XOR - NemDec_WriteAndStay; /* file uses XOR mode if sign bit is set */
	}

	/* .noXORMode: */
	SETW(d2, W(d2) << 2); /* get number of 8-pixel rows in the uncompressed data */
	a5 = EXT16(W(d2));    /* (stored in a5 because there are no spare data registers) */
	d3 = 8;               /* a pattern row contains 8 pixels */
	d2 = 0;
	d4 = 0;
	NemDecPrepare();
	SETB(d5, r8(a0));     /* first byte fetch of compressed data */
	a0 += 1;
	SETW(d5, W(d5) << 8); /* shift up by a byte */
	SETB(d5, r8(a0));     /* second byte fetch of compressed data */
	a0 += 1;
	SETW(d6, 0x10);       /* set initial shift value */
	NemDecRun();
	work_cycles += nem_cycles;
}

/* part of the Nemesis decompressor
 * sub_1528: */
void NemDecRun(void)
{
	NemDecRun_from(false);
}

/* loc_156A: the pattern load queue resumes a decompression here */
void NemDecRun_writePixelLoopEntry(void)
{
	NemDecRun_from(true);
}

static void NemDecRun_from(bool at_writePixelLoopEntry)
{
	if (at_writePixelLoopEntry)
		goto writePixelLoopEntry;

NemDecRun:
	nem_cycles += 170; /* one code read and decoded */
	SETW(d7, W(d6));
	SETW(d7, W(d7) - 8); /* get shift value */
	SETW(d1, W(d5));
	SETW(d1, lsr_w(W(d1), d7)); /* makes it so high bit of the code is in 7th bit */

	/* if the high 6 bits are set, this signifies inline data */
	if (B(d1) >= 0xFC)
		goto NemDec_InlineData;

	SETW(d1, W(d1) & 0xFF);
	SETW(d1, W(d1) + W(d1));
	SETB(d0, r8(a1 + EXT16(W(d1)))); /* get code length in bits */
	SETW(d0, EXT8(B(d0)));
	SETW(d6, W(d6) - W(d0)); /* subtracted from the shift value, such that the next time around the next code is read */

	/* don't read a new byte if there's no need to */
	if (W(d6) < 9) {
		SETW(d6, W(d6) + 8);
		SETW(d5, W(d5) << 8);
		SETB(d5, r8(a0)); /* read next byte */
		a0 += 1;
	}

	/* .afterNewByteRead: */
	SETB(d1, r8(a1 + 1 + EXT16(W(d1))));
	SETW(d0, W(d1));
	SETW(d1, W(d1) & 0xF);  /* get palette index for pixel */
	SETW(d0, W(d0) & 0xF0);

/* loc_155E: */
getRepeatCount:
	SETW(d0, W(d0) >> 4);

/* loc_1560: */
writePixel:
	nem_cycles += 44;
	d4 <<= 4;                /* shift up by a nibble */
	SETB(d4, B(d4) | B(d1)); /* write pixel */

	/* loops until an entire 8-pixel row has been written */
	SETW(d3, W(d3) - 1);
	if (W(d3) != 0)
		goto writePixelLoopExitCheck;

	/* writes the row to its destination with the appropriately determined function
	 * jmp (a3): dynamic jump! to NemDec_WriteAndStay, NemDec_WriteAndAdvance,
	 * NemDec_WriteAndStay_XOR, or NemDec_WriteAndAdvance_XOR */
	switch (a3) {
	case NemDec_WriteAndStay: /* loc_15A0: */
		w32(a4, d4); /* write 8-pixel row */
		break;
	case NemDec_WriteAndStay_XOR: /* loc_15AA: */
		d2 ^= d4; /* XOR the previous row with the current one */
		w32(a4, d2);
		break;
	case NemDec_WriteAndAdvance: /* loc_15B6: */
		w32(a4, d4);
		a4 += 4;
		break;
	case NemDec_WriteAndAdvance_XOR: /* loc_15C0: */
		d2 ^= d4;
		w32(a4, d2);
		a4 += 4;
		break;
	default:
		not_yet_fatal("NemDecRun: a3 is not one of the four row writers");
	}
	a5 -= 1;
	nem_cycles += 50; /* one row written */

	/* don't return until all 8-pixel rows have been written */
	SETW(d4, W(a5));
	if (W(d4) == 0)
		return;

/* loc_156A: */
writePixelLoopEntry:
	d4 = 0; /* reset row */
	d3 = 8; /* reset nibble counter */

/* loc_156E: */
writePixelLoopExitCheck:
	if (dbf(&d0))
		goto writePixel;
	goto NemDecRun;

/* loc_1574: */
NemDec_InlineData:
	nem_cycles += 60; /* inline data costs a little more */
	SETW(d6, W(d6) - 6); /* 6 bits needed to signal inline data */
	if (W(d6) < 9) {
		SETW(d6, W(d6) + 8);
		SETW(d5, W(d5) << 8);
		SETB(d5, r8(a0));
		a0 += 1;
	}
	SETW(d6, W(d6) - 7); /* and 7 bits needed for the inline data itself */
	SETW(d1, W(d5));
	SETW(d1, lsr_w(W(d1), d6)); /* the shift makes it so that the low bit of the code is in position 0 */
	SETW(d0, W(d1));
	SETW(d1, W(d1) & 0xF);  /* get pixel palette index */
	SETW(d0, W(d0) & 0x70); /* high nibble is the repeat count for the pixel */
	if (W(d6) >= 9)
		goto getRepeatCount;
	SETW(d6, W(d6) + 8);
	SETW(d5, W(d5) << 8);
	SETB(d5, r8(a0));
	a0 += 1;
	goto getRepeatCount;
}

/* Part of the Nemesis decompressor
 * sub_15CC: */
void NemDecPrepare(void)
{
	SETB(d0, r8(a0));
	a0 += 1;

	/* don't return until the end of the code table description has been reached */
checkCodeTableDescriptionEnd:
	if (B(d0) == 0xFF)
		return;
	SETW(d7, W(d0));

/* loc_15D8: */
nextCode:
	SETB(d0, r8(a0)); /* read next byte */
	a0 += 1;
	if (B(d0) >= 0x80) /* sign bit being set means a new palette index */
		goto checkCodeTableDescriptionEnd; /* (note: a bmi could have been used instead of a cmpi+bhs) */

	SETB(d1, B(d0));
	SETW(d7, W(d7) & 0xF);  /* get palette index */
	SETW(d1, W(d1) & 0x70); /* get palette index repeat count */
	SETW(d7, W(d7) | W(d1)); /* combine the two */
	SETW(d0, W(d0) & 0xF);  /* get the length of the code in bits */
	SETB(d1, B(d0));
	SETW(d1, W(d1) << 8);
	SETW(d7, W(d7) | W(d1)); /* combine with palette index and repeat count to form code table entry */
	d1 = 8;

	/* extra processing is needed if the code isn't 8 bits long */
	SETW(d1, W(d1) - W(d0));
	if (W(d1) != 0)
		goto shorterThan8BitCode;

	SETB(d0, r8(a0)); /* get code */
	a0 += 1;
	SETW(d0, W(d0) + W(d0)); /* each code gets a word-sized entry in the table */
	w16(a1 + EXT16(W(d0)), W(d7)); /* store the entry for the code */
	goto nextCode; /* repeat */

/* the Nemesis decompressor uses prefix-free codes (no valid code is a prefix of a longer code)
 * e.g. if 10 is a valid 2-bit code, 110 is a valid 3-bit code but 100 isn't
 * also, when the actual compressed data is processed the high bit of each code is in bit position 7
 * so the code needs to be bit-shifted appropriately over here before being used as a code table index
 * additionally, the code needs multiple entries in the table because no masking is done during compressed data processing
 * so if 11000 is a valid code then all indices of the form 11000XXX need to have the same entry */
shorterThan8BitCode:
	SETB(d0, r8(a0)); /* get code */
	a0 += 1;
	SETW(d0, lsl_w(W(d0), d1)); /* shift so that the high bit is in the 7th bit */
	SETW(d0, W(d0) + W(d0));    /* get index into code table */
	d5 = 1;
	SETW(d5, lsl_w(W(d5), d1));
	SETW(d5, W(d5) - 1); /* d5 = 2^d1 - 1 */

	/* store the required number of entries */
	do {
		w16(a1 + EXT16(W(d0)), W(d7));
		SETW(d0, W(d0) + 2);
	} while (dbf(&d5));

	goto nextCode;
}

/* ---------------------------------------------------------------------------
 * END OF NEMESIS DECOMPRESSOR
 * --------------------------------------------------------------------------- */

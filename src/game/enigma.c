/*
 * Enigma Decompression Algorithm
 *
 * ARGUMENTS:
 * d0 = starting art tile (added to each 8x8 before writing to destination)
 * a0 = source address
 * a1 = destination address
 *
 * For format explanation see http://info.sonicretro.org/Enigma_compression
 *
 * s2.asm: EniDec .. EniDec_ChkGetNextByte.
 */
#include "s2.h"

static void EniDec_GetInlineCopyVal(void);
static void EniDec_ChkGetNextByte(void);

/* EniDec_17BC: */
void EniDec(void)
{
	SAVE_REGS(); /* movem.l d0-d7/a1-a5,-(sp) */
	a3 = EXT16(W(d0)); /* store starting art tile */
	SETB(d0, r8(a0));
	a0 += 1;
	SETW(d0, EXT8(B(d0)));
	a5 = EXT16(W(d0)); /* store first byte, extended to word */
	SETB(d4, r8(a0));  /* store second byte */
	a0 += 1;
	SETB(d4, B(d4) << 3); /* multiply by 8 */
	a2 = EXT16(r16(a0));  /* store third and fourth byte */
	a0 += 2;
	a2 += EXT16(W(a3));   /* add starting art tile */
	a4 = EXT16(r16(a0));  /* store fifth and sixth byte */
	a0 += 2;
	a4 += EXT16(W(a3));   /* add starting art tile */
	SETB(d5, r8(a0));     /* store seventh byte */
	a0 += 1;
	SETW(d5, W(d5) << 8); /* shift up by a byte */
	SETB(d5, r8(a0));     /* store eighth byte in lower register byte */
	a0 += 1;
	d6 = 16;              /* 16 bits = 2 bytes */

EniDec_Loop:
	d0 = 7; /* process 7 bits at a time */
	SETW(d7, W(d6));
	SETW(d7, W(d7) - W(d0));
	SETW(d1, W(d5));
	SETW(d1, lsr_w(W(d1), d7));
	SETW(d1, W(d1) & 0x7F); /* keep only lower 7 bits */
	SETW(d2, W(d1));
	if (W(d1) < 0x40) {       /* is bit 6 set? if it is, branch */
		d0 = 6;               /* if not, process 6 bits instead of 7 */
		SETW(d2, W(d2) >> 1); /* bitfield now becomes TTSSSS instead of TTTSSSS */
	}

	/* .sevenbitentry: */
	EniDec_ChkGetNextByte();
	SETW(d2, W(d2) & 0xF);  /* keep only lower nybble */
	SETW(d1, W(d1) >> 4);   /* store upper nybble (max value = 7) */
	SETW(d1, W(d1) + W(d1));
	/* jmp EniDec_JmpTable(pc,d1.w) */
	switch (W(d1)) {
	case 0x0:
	case 0x2: /* EniDec_Sub0: */
		do {
			w16(a1, W(a2)); /* write to destination */
			a1 += 2;
			a2 += 1;        /* increment */
		} while (dbf(&d2)); /* repeat */
		goto EniDec_Loop;

	case 0x4:
	case 0x6: /* EniDec_Sub4: */
		do {
			w16(a1, W(a4)); /* write to destination */
			a1 += 2;
		} while (dbf(&d2)); /* repeat */
		goto EniDec_Loop;

	case 0x8: /* EniDec_Sub8: */
		EniDec_GetInlineCopyVal();

		/* copy inline value */
		do {
			w16(a1, W(d1));
			a1 += 2;
		} while (dbf(&d2));
		goto EniDec_Loop;

	case 0xA: /* EniDec_SubA: */
		EniDec_GetInlineCopyVal();

		/* copy progressively incrementing inline value */
		do {
			w16(a1, W(d1));
			a1 += 2;
			SETW(d1, W(d1) + 1);
		} while (dbf(&d2));
		goto EniDec_Loop;

	case 0xC: /* EniDec_SubC: */
		EniDec_GetInlineCopyVal();

		/* copy progressively decrementing inline value */
		do {
			w16(a1, W(d1));
			a1 += 2;
			SETW(d1, W(d1) - 1);
		} while (dbf(&d2));
		goto EniDec_Loop;

	default: /* EniDec_SubE: */
		if (W(d2) == 0xF)
			break; /* EniDec_End */

		/* copy a series of inline values */
		do {
			EniDec_GetInlineCopyVal();
			w16(a1, W(d1));
			a1 += 2;
		} while (dbf(&d2));
		goto EniDec_Loop;
	}

	/* EniDec_End: */
	a0 -= 1; /* go back by a byte */
	if (W(d6) == 16) /* were we going to start on a completely new byte? */
		a0 -= 1;     /* if so, go back by a byte */

	/* .notnewbyte: */
	SETW(d0, W(a0));
	if (W(d0) & 1) /* are we on an odd byte? */
		a0 += 1;   /* ensure we're on an even byte */

	/* .evenbyte: */
	{
		u32 kept_a0 = a0, kept_a6 = a6;
		RESTORE_ALL_REGS(); /* movem.l (sp)+,d0-d7/a1-a5 */
		a0 = kept_a0;
		a6 = kept_a6;
	}
}

/* One of the five optional flag bits of an inline value: if the format byte
 * says the flag is present, take the next bit of the stream for it.
 * (add.b d1,d1 / bcc / subq.w #1,d6 / btst d6,d5) */
static bool EniDec_NextFlagBit(void)
{
	bool present = (B(d1) & 0x80) != 0;
	SETB(d1, B(d1) + B(d1));
	if (!present)
		return false;
	SETW(d6, W(d6) - 1); /* get next bit number */
	return ((d5 >> (d6 & 31)) & 1) != 0;
}

static void EniDec_GetInlineCopyVal(void)
{
	SETW(d3, W(a3)); /* store starting art tile */
	SETB(d1, B(d4)); /* store PCCVH bitfield */
	if (EniDec_NextFlagBit())                /* priority bit set ? */
		SETW(d3, W(d3) | high_priority);     /* set high priority bit in art tile */
	if (EniDec_NextFlagBit())                /* high palette line bit */
		SETW(d3, W(d3) + palette_line_2);    /* set second palette line bit */
	if (EniDec_NextFlagBit())                /* low palette line bit */
		SETW(d3, W(d3) + palette_line_1);    /* set first palette line bit */
	if (EniDec_NextFlagBit())                /* vertical flip flag */
		SETW(d3, W(d3) | flip_y);            /* set Y-flip bit */
	if (EniDec_NextFlagBit())                /* horizontal flip flag */
		SETW(d3, W(d3) | flip_x);            /* set X-flip bit */

	/* .skipxflip: */
	SETW(d1, W(d5));
	SETW(d7, W(d6)); /* get remaining bits */
	{
		bool enough = W(d7) >= W(a5);
		SETW(d7, W(d7) - W(a5)); /* subtract minimum bit number */
		if (enough)
			goto enoughbits; /* if we're beyond that, branch */
	}
	SETW(d6, W(d7));
	SETW(d6, W(d6) + 16); /* 16 bits = 2 bytes */
	SETW(d7, -W(d7));     /* calculate bit deficit */
	SETW(d1, lsl_w(W(d1), d7)); /* make space for this many bits */
	SETB(d5, r8(a0));     /* get next byte */
	{
		u32 count = d7 & 7; /* rol.b d7,d5 */
		u8 byte = B(d5);
		SETB(d5, (u8)(byte << count | byte >> ((8 - count) & 7)));
	}                     /* make the upper X bits the lower X bits */
	SETW(d7, W(d7) + W(d7));
	SETW(d5, W(d5) & r16(EniDec_AndVals - 2 + EXT16(W(d7)))); /* only keep X lower bits */
	SETW(d1, W(d1) + W(d5)); /* compensate for the bit deficit */

maskvalue:
	SETW(d0, W(a5)); /* get length in bits of inline copy value */
	SETW(d0, W(d0) + W(d0));
	SETW(d1, W(d1) & r16(EniDec_AndVals - 2 + EXT16(W(d0)))); /* only keep as many bits as required */
	SETW(d1, W(d1) + W(d3)); /* add starting art tile */
	SETB(d5, r8(a0));        /* get current byte, move onto next byte */
	a0 += 1;
	SETW(d5, W(d5) << 8);    /* shift up by a byte */
	SETB(d5, r8(a0));        /* store next byte in lower register byte */
	a0 += 1;
	return;

enoughbits:
	if (W(d7) == 0)
		goto justenough; /* if the exact number of bits are leftover, branch */
	SETW(d1, lsr_w(W(d1), d7)); /* remove unneeded bits to get inline copy value */
	SETW(d0, W(a5));
	SETW(d0, W(d0) + W(d0));
	SETW(d1, W(d1) & r16(EniDec_AndVals - 2 + EXT16(W(d0)))); /* only keep as many bits as required */
	SETW(d1, W(d1) + W(d3)); /* add starting art tile */
	SETW(d0, W(a5));         /* store number of bits used up by inline copy */
	EniDec_ChkGetNextByte(); /* move onto next byte */
	return;

justenough:
	d6 = 16; /* shift value = 16 bits = 2 bytes */
	goto maskvalue;
}

/* ---------------------------------------------------------------------------
 * Part of the Enigma decompressor, fetches the next byte if needed
 * --------------------------------------------------------------------------- */
static void EniDec_ChkGetNextByte(void)
{
	SETW(d6, W(d6) - W(d0)); /* subtract length of current entry from shift value so that next entry is read next time around */

	if (W(d6) >= 9)
		return;

	/* a new byte needs to be read */
	SETW(d6, W(d6) + 8);  /* 8 bits = 1 byte */
	SETW(d5, W(d5) << 8); /* shift up by a byte */
	SETB(d5, r8(a0));     /* store next byte in lower register byte */
	a0 += 1;
}

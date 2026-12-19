/*
 * Kosinski decompression. s2.asm: KosDec (KozDec_193A).
 */
#include "s2.h"

/* ---------------------------------------------------------------------------
 * KOSINSKI DECOMPRESSION PROCEDURE
 * (sometimes called KOZINSKI decompression)
 *
 * This is the only procedure in the game that stores variables on the stack.
 * (Here the stack word is a local variable; nothing else can see it.)
 *
 * ARGUMENTS:
 * a0 = source address
 * a1 = destination address
 *
 * For format explanation, see http://info.sonicretro.org/Kosinski_compression
 *
 * `move sr,d6` / `move d6,ccr` carry the bit that was shifted out across the
 * dbf; here the bit is kept in `carry`, and d6 only receives that bit, not
 * the rest of the status register.
 * --------------------------------------------------------------------------- */

/* move.b (a0)+,1(sp) / move.b (a0)+,(sp) / move.w (sp),d5 / moveq #$F,d4 */
#define KOS_NEXT_DESCRIPTION() do { \
		stack_word = (stack_word & 0xFF00) | r8(a0); a0 += 1; \
		stack_word = (stack_word & 0x00FF) | r8(a0) << 8; a0 += 1; \
		SETW(d5, stack_word); \
		d4 = 0xF; \
	} while (0)

/* KozDec_193A: */
void KosDec(void)
{
	u16 stack_word = 0; /* subq.l #2,sp */
	bool carry, extend;
	u32 cycles = 0; /* rough count of the 68000 cycles used, see WaitForVint */

	stack_word = (stack_word & 0xFF00) | r8(a0); a0 += 1;
	stack_word = (stack_word & 0x00FF) | r8(a0) << 8; a0 += 1;
	SETW(d5, stack_word); /* copy first description field */
	d4 = 0xF;             /* 16 bits in a byte */

Kos_Loop:
	carry = W(d5) & 1;
	SETW(d5, W(d5) >> 1); /* bit which is shifted out goes into C flag */
	SETW(d6, carry);
	if (!dbf(&d4))
		KOS_NEXT_DESCRIPTION(); /* get next description field if needed; reset bit counter */

	/* .chkbit: */
	if (!carry)
		goto Kos_RLE;

	/* bit was set - copy byte as-is */
	w8(a1, r8(a0));
	a0 += 1; a1 += 1;
	cycles += 70;
	goto Kos_Loop;

Kos_RLE:
	d3 = 0;
	carry = W(d5) & 1;
	SETW(d5, W(d5) >> 1); /* get next bit */
	SETW(d6, carry);
	if (!dbf(&d4))
		KOS_NEXT_DESCRIPTION();

	/* .chkbit: */
	if (carry)                /* was bit set ? */
		goto Kos_SeparateRLE; /* if it was, branch */
	extend = W(d5) & 1;
	SETW(d5, W(d5) >> 1); /* bit which is shifted out goes into X flag */
	if (!dbf(&d4))
		KOS_NEXT_DESCRIPTION();

	/* .loop1: */
	SETW(d3, W(d3) << 1 | extend); /* get high repeat count bit by shifting X flag in */
	extend = W(d5) & 1;
	SETW(d5, W(d5) >> 1);
	if (!dbf(&d4))
		KOS_NEXT_DESCRIPTION();

	/* .loop2: */
	SETW(d3, W(d3) << 1 | extend); /* get low repeat count bit */
	SETW(d3, W(d3) + 1);           /* increment repeat count */
	d2 = 0xFFFFFFFF;
	SETB(d2, r8(a0)); /* calculate offset */
	a0 += 1;
	cycles += 190;
	goto Kos_RLELoop;

Kos_SeparateRLE:
	SETB(d0, r8(a0)); /* get first byte */
	a0 += 1;
	SETB(d1, r8(a0)); /* get second byte */
	a0 += 1;
	d2 = 0xFFFFFFFF;
	SETB(d2, B(d1));
	SETW(d2, W(d2) << 5);
	SETB(d2, B(d0)); /* calculate offset */
	SETW(d1, W(d1) & 7); /* does a third byte need to be read ? */
	cycles += 160;
	if (W(d1) == 0)
		goto Kos_SeparateRLE2; /* if so, branch */
	SETB(d3, B(d1));     /* copy repeat count */
	SETW(d3, W(d3) + 1); /* and increment it */

Kos_RLELoop:
	do {
		SETB(d0, r8(a1 + EXT16(W(d2))));
		w8(a1, B(d0)); /* copy appropriate byte as many times as needed */
		a1 += 1;
		cycles += 32;
	} while (dbf(&d3));
	goto Kos_Loop;

Kos_SeparateRLE2:
	SETB(d1, r8(a0));
	a0 += 1;
	if (B(d1) == 0)
		goto Kos_Done; /* 0 indicates end of compressed data */
	if (B(d1) == 1)
		goto Kos_Loop; /* 1 indicates a new description needs to be read */
	SETB(d3, B(d1));   /* otherwise, copy repeat count */
	goto Kos_RLELoop;

Kos_Done:
	/* addq.l #2,sp: restore stack pointer */
	work_cycles += cycles;
}

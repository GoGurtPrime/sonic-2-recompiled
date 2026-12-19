/*
 * Random numbers, sine/cosine and arctangent.
 * s2.asm: RandomNumber, CalcSine, CalcAngle.
 */
#include "s2.h"

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* ---------------------------------------------------------------------------
 * Subroutine to generate a pseudo-random number in d0
 * d0 = (RNG & $FFFF0000) | ((RNG*41 & $FFFF) + ((RNG*41 & $FFFF0000) >> 16))
 * RNG = ((RNG*41 + ((RNG*41 & $FFFF) << 16)) & $FFFF0000) | (RNG*41 & $FFFF)
 * ---------------------------------------------------------------------------
 * sub_3390: */
void RandomNumber(void)
{
	d1 = r32(RNG_seed);
	if (d1 == 0)
		d1 = 0x2A6D365A; /* if the RNG is 0, reset it to this crazy number */

	/* set the high word of d0 to be the high word of the RNG
	 * and multiply the RNG by 41 */
/* .afterSanity0ResetCheck: */
	d0 = d1;
	d1 <<= 2;
	d1 += d0;
	d1 <<= 3;
	d1 += d0;

	/* add the low word of the RNG to the high word of the RNG
	 * and set the low word of d0 to be the result */
	SETW(d0, W(d1));
	SWAP(d1);
	SETW(d0, W(d0) + W(d1));
	SETW(d1, W(d0));
	SWAP(d1);

	w32(RNG_seed, d1);
}

/* ---------------------------------------------------------------------------
 * Subroutine to calculate sine and cosine of an angle
 * d0 = input byte = angle (360 degrees == 256)
 * d0 = output word = 255 * sine(angle)
 * d1 = output word = 255 * cosine(angle)
 * ---------------------------------------------------------------------------
 * sub_33B6: */
void CalcSine(void)
{
	SETW(d0, W(d0) & 0xFF);
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + 0x80);                   /* $40 = 90 degrees, sin(x+90) = cos(x) */
	SETW(d1, r16(Sine_Data + EXT16(W(d0))));  /* cos */
	SETW(d0, W(d0) - 0x80);
	SETW(d0, r16(Sine_Data + EXT16(W(d0))));  /* sin */
}

/* ---------------------------------------------------------------------------
 * Subroutine to calculate arctangent of y/x
 * d1 = input x
 * d2 = input y
 * d0 = output angle (360 degrees == 256)
 * ---------------------------------------------------------------------------
 * sub_364E: */
void CalcAngle(void)
{
	u32 saved_d3 = d3, saved_d4 = d4; /* movem.l d3-d4,-(sp) */

	d3 = 0;
	d4 = 0;
	SETW(d3, W(d1));
	SETW(d4, W(d2));
	SETW(d4, W(d4) | W(d3));
	if (W(d4) == 0)
		goto CalcAngle_Zero; /* special case return if x and y are both 0 */
	SETW(d4, W(d2));

	if ((s16)W(d3) < 0)
		SETW(d3, -W(d3)); /* calculate absolute value of x */
	if ((s16)W(d4) < 0)
		SETW(d4, -W(d4)); /* calculate absolute value of y */
	if (W(d4) >= W(d3))
		goto y_not_smaller; /* if abs(y) >= abs(x) */
	d4 <<= 8;
	/* divu.w d3,d4: quotient in the low word, remainder in the high word.
	 * (The quotient is at most $FF here, so the division cannot overflow.) */
	d4 = (d4 % W(d3)) << 16 | W(d4 / W(d3));
	d0 = 0;
	SETB(d0, r8(Angle_Data + EXT16(W(d4))));
	goto quadrant;

y_not_smaller:
	d3 <<= 8;
	/* divu.w d4,d3 (the quotient is at most $100; d4 is not 0 here) */
	d3 = (d3 % W(d4)) << 16 | W(d3 / W(d4));
	d0 = 0x40;
	SETB(d0, B(d0) - r8(Angle_Data + EXT16(W(d3)))); /* atan(y/x) = 90 - atan(x/y) */

quadrant:
	if ((s16)W(d1) < 0) {
		SETW(d0, -W(d0));
		SETW(d0, W(d0) + 0x80);  /* place angle in appropriate quadrant */
	}
	if ((s16)W(d2) < 0) {
		SETW(d0, -W(d0));
		SETW(d0, W(d0) + 0x100); /* place angle in appropriate quadrant */
	}
	d3 = saved_d3;
	d4 = saved_d4;
	return;

/* loc_36AA: */
CalcAngle_Zero:
	SETW(d0, 0x40); /* angle = 90 degrees */
	d3 = saved_d3;
	d4 = saved_d4;
}

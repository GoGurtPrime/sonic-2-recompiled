/*
 * Values that swing back and forth for moving platforms and the like, and
 * the animation timers that every ring shares. s2.asm: OscillateNumInit
 * (sub_4A70), OscillateNumDo (sub_4AC6), ChangeRingFrame (sub_4B64).
 */
#include "s2.h"

/* ---------------------------------------------------------------------------
 * Oscillating number subroutine
 * ---------------------------------------------------------------------------
 * sub_4A70: */
void OscillateNumInit(void)
{
	a1 = Oscillating_Numbers;
	a2 = Osc_Data;
	d1 = bytesToWcnt(Osc_Data_End - Osc_Data);
	/* loc_4A7C: Osc_Loop: */
	do {
		w16(a1, r16(a2));
		a1 += 2; a2 += 2;
	} while (dbf(&d1));
}

/* sub_4AC6: */
void OscillateNumDo(void)
{
	if (r16(Two_player_mode) == 0) {
		if (r8(MainCharacter + routine) >= 6)
			return; /* OscillateNumDo_Return */
	}
	a1 = Oscillating_Numbers;
	a2 = Osc_Data2;
	SETW(d3, r16(a1));
	a1 += 2;
	d1 = bytesToLcnt(Osc_Data2_End - Osc_Data2);

	do {
		SETW(d2, r16(a2));
		a2 += 2;
		SETW(d4, r16(a2));
		a2 += 2;
		if ((d3 & (1u << (d1 & 31))) == 0) {
			SETW(d0, r16(a1 + 2));
			SETW(d0, W(d0) + W(d2));
			w16(a1 + 2, W(d0));
			w16(a1, r16(a1) + W(d0));
			if (!(B(d4) > r8(a1)))
				d3 |= 1u << (d1 & 31);
		} else {
			SETW(d0, r16(a1 + 2));
			SETW(d0, W(d0) - W(d2));
			w16(a1 + 2, W(d0));
			w16(a1, r16(a1) + W(d0));
			if (B(d4) > r8(a1))
				d3 &= ~(1u << (d1 & 31));
		}
		a1 += 4;
	} while (dbf(&d1));

	w16(Oscillation_Control, W(d3));
	/* return_4B22: OscillateNumDo_Return: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to change synchronised animation variables (rings, giant rings)
 * ---------------------------------------------------------------------------
 * sub_4B64: */
void ChangeRingFrame(void)
{
	/* Spiked logs (from Sonic 1) */
	w8(Logspike_anim_counter, r8(Logspike_anim_counter) - 1);      /* has first timer reached 0? */
	if ((s8)r8(Logspike_anim_counter) < 0) {                       /* if not, branch */
		w8(Logspike_anim_counter, 12 - 1);                         /* reset first timer to 12 frames */
		w8(Logspike_anim_frame, r8(Logspike_anim_frame) - 1);      /* go to the next frame (backwards) */
		w8(Logspike_anim_frame, r8(Logspike_anim_frame) & 7);      /* limit to frames 0-7 */
	}

	/* .syncRings: */
	/* Rings (and Giant Rings) */
	w8(Rings_anim_counter, r8(Rings_anim_counter) - 1);            /* has second timer reached 0? */
	if ((s8)r8(Rings_anim_counter) < 0) {                          /* if not, branch */
		w8(Rings_anim_counter, 8 - 1);                             /* reset second timer to 8 frames */
		w8(Rings_anim_frame, r8(Rings_anim_frame) + 1);            /* go to next frame */
		w8(Rings_anim_frame, r8(Rings_anim_frame) & 3);            /* limit to frames 0-3 */
	}

	/* .syncUnknown: */
	/* This script has gone unused since even the Sonic 1 prototype. */
	w8(Unknown_anim_counter, r8(Unknown_anim_counter) - 1);        /* has third timer reached 0? */
	if ((s8)r8(Unknown_anim_counter) < 0) {                        /* if not, branch */
		w8(Unknown_anim_counter, 8 - 1);                           /* reset third timer to 8 frames */
		w8(Unknown_anim_frame, r8(Unknown_anim_frame) + 1);        /* go to next frame */
		if (r8(Unknown_anim_frame) >= 6)                           /* limit to frames 0-5 */
			w8(Unknown_anim_frame, 0);                             /* set to frame 0 when it reached 6 */
	}

	/* .syncScatteredRings: */
	/* Scattered Rings */
	if (r8(Ring_spill_anim_counter) == 0)                          /* is ring loss timer active at all? */
		return;                                                    /* if not, don't advance animation */
	d0 = 0;                                                        /* clear d0 */
	SETB(d0, r8(Ring_spill_anim_counter));                         /* get remaining ring loss timer */
	SETW(d0, W(d0) + r16(Ring_spill_anim_accum));                  /* add buffered timer vaule */
	w16(Ring_spill_anim_accum, W(d0));                             /* set that as the new buffered timer */
	SETW(d0, W(d0) << 7 | W(d0) >> 9);                             /* align for speed (rol.w #7) */
	SETW(d0, W(d0) & 3);                                           /* limit to frames 0-3 */
	w8(Ring_spill_anim_frame, B(d0));                              /* set as current frame for lost rings */
	w8(Ring_spill_anim_counter, r8(Ring_spill_anim_counter) - 1);  /* decrease ring loss timer */
}

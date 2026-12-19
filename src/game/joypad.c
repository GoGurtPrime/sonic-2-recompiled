/*
 * Controller reading. s2.asm: JoypadInit, ReadJoypads.
 */
#include "s2.h"

static void Joypad_Read(void);

/* ---------------------------------------------------------------------------
 * Subroutine to initialize joypads
 * ---------------------------------------------------------------------------
 * sub_10EC: */
void JoypadInit(void)
{
	stopZ80();
	d0 = 0x40;
	w8(HW_Port_1_Control, B(d0));    /* init port 1 (joypad 1) */
	w8(HW_Port_2_Control, B(d0));    /* init port 2 (joypad 2) */
	w8(HW_Expansion_Control, B(d0)); /* init port 3 (expansion/extra) */
	startZ80();
}

/* ---------------------------------------------------------------------------
 * Subroutine to read joypad input, and send it to the RAM
 * ---------------------------------------------------------------------------
 * sub_111C: */
void ReadJoypads(void)
{
	a0 = Ctrl_1;         /* address where joypad states are written */
	a1 = HW_Port_1_Data; /* first joypad port */
	Joypad_Read();       /* do the first joypad */
	a1 += 2;             /* do the second joypad */
	Joypad_Read();
}

/* sub_112A: */
static void Joypad_Read(void)
{
	w8(a1, 0);           /* Poll controller data port */
	SETB(d0, r8(a1));    /* Get controller port data (start/A) */
	SETB(d0, B(d0) << 2);
	SETB(d0, B(d0) & 0xC0);
	w8(a1, 0x40);        /* Poll controller data port again */
	SETB(d1, r8(a1));    /* Get controller port data (B/C/Dpad) */
	SETB(d1, B(d1) & 0x3F);
	SETB(d0, B(d0) | B(d1)); /* Fuse them into one controller bit array */
	SETB(d0, ~B(d0));
	SETB(d1, r8(a0));    /* Get button press data */
	SETB(d1, B(d1) ^ B(d0)); /* Toggle off held buttons */
	w8(a0, B(d0));       /* Store raw controller input for held button data */
	a0 += 1;
	SETB(d1, B(d1) & B(d0));
	w8(a0, B(d1));       /* Store pressed controller input */
	a0 += 1;
}

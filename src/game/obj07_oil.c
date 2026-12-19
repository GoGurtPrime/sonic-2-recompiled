/*
 * Object 07 - Oil Ocean in OOZ.
 * s2.asm: Obj07 (Sprite_24020) .. Obj07_End.
 *
 * oil_char1submersion = objoff_38
 * oil_char2submersion = objoff_3A
 */
#include "s2.h"

static void Obj07_Init(void);
static void Obj07_Main(void);
static void Obj07_SuffocateCharacter(void);

/* Sprite_24020: */
void Obj07(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj07_Index + EXT16(W(d0))));
	/* off_2402E: Obj07_States: */
	switch (W(d0)) {
	case 0: Obj07_Init(); break;
	case 2: Obj07_Main(); break;
	default: not_yet_fatal("Obj07: routine outside Obj07_Index");
	}
}

/* loc_24032: */
static void Obj07_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj07_Main */
	w16(a0 + y_pos, 0x758);
	w8(a0 + width_pixels, 64 / 2);
	w16(a0 + objoff_30, r16(a0 + y_pos));
	w8(a0 + oil_char1submersion, 0x30);
	w8(a0 + status, r8(a0 + status) | 1 << status_npc_no_balancing);
	Obj07_Main();
}

/* loc_24054: */
static void Obj07_Main(void)
{
	/* check player 1 */
	if (r16(Debug_placement_mode) != 0)
		return; /* Obj07_End */
	a1 = MainCharacter; /* a1=character */
	d1 = p1_standing;
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & B(d1));
	if (B(d0) != 0) {
		/* loc_24078: Obj07_CheckKillChar1: */
		if (r8(a0 + oil_char1submersion) == 0) {
			Obj07_SuffocateCharacter();
			return;
		}
		w8(a0 + oil_char1submersion, r8(a0 + oil_char1submersion) - 1);
	} else if (r8(a0 + oil_char1submersion) != 0x30) {
		w8(a0 + oil_char1submersion, r8(a0 + oil_char1submersion) + 1);
	}

	/* loc_24082: Obj07_CheckSupportChar1: */
	d1 = 0x20;
	d3 = 0;
	SETB(d3, r8(a0 + oil_char1submersion));
	d6 = p1_standing_bit;
	SETW(d4, r16(a1 + x_pos));
	w16(a0 + x_pos, W(d4));
	PlatformObject_SingleCharacter(); /* stop the character from falling past the oil */

	/* check player 2 */
	a1 = Sidekick; /* a1=character */
	d1 = p2_standing;
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & B(d1));
	if (B(d0) != 0) {
		/* loc_240B4: Obj07_CheckKillChar2: */
		if (r8(a0 + oil_char2submersion) == 0) {
			Obj07_SuffocateCharacter();
			return;
		}
		w8(a0 + oil_char2submersion, r8(a0 + oil_char2submersion) - 1);
	} else if (r8(a0 + oil_char2submersion) != 0x30) {
		w8(a0 + oil_char2submersion, r8(a0 + oil_char2submersion) + 1);
	}

	/* loc_240BE: Obj07_CheckSupportChar2: */
	d1 = 0x20;
	d3 = 0;
	SETB(d3, r8(a0 + oil_char2submersion));
	d6 = p2_standing_bit;
	SETW(d4, r16(a1 + x_pos));
	w16(a0 + x_pos, W(d4));
	PlatformObject_SingleCharacter(); /* stop the character from falling past the oil */
}

/* loc_240D6: */
static void Obj07_SuffocateCharacter(void)
{
	u32 saved_a0;

	SETB(d1, ~B(d1));
	w8(a0 + status, r8(a0 + status) & B(d1));
	saved_a0 = a0;
	a2 = a0;
	a0 = a1;
	KillCharacter();
	a0 = saved_a0; /* load 0bj address */
	/* Obj07_End: */
}

/*
 * Palette cycling in levels. s2.asm: PalCycle_Load (sub_19DC) and the
 * per-zone cycles it jumps to, PalCycle_SuperSonic (sub_213E).
 */
#include "s2.h"

/* sub_19DC: */
void PalCycle_Load(void)
{
	u16 zone_index;

	PalCycle_SuperSonic();
	d2 = 0;
	d0 = 0;
	SETB(d0, r8(Current_Zone));     /* use level number as index into palette cycles */
	SETW(d0, W(d0) + W(d0));        /* (multiply by element size = 2 bytes) */
	zone_index = W(d0);
	SETW(d0, r16(PalCycle + EXT16(W(d0)))); /* load animated palettes offset index into d0 */
	/* jump to PalCycle + offset index
	 * off_19F4: PalCycle */
	switch (zone_index) {
	case 0x00: PalCycle_EHZ(); break; /* EHZ */
	case 0x02: break;                 /* Zone 1: PalCycle_Null */
	case 0x04: PalCycle_WZ(); break;  /* WZ */
	case 0x06: break;                 /* Zone 3: PalCycle_Null */
	case 0x08: PalCycle_MTZ(); break; /* MTZ1,2 */
	case 0x0A: PalCycle_MTZ(); break; /* MTZ3 */
	case 0x0C: PalCycle_WFZ(); break; /* WFZ */
	case 0x0E: PalCycle_HTZ(); break; /* HTZ */
	case 0x10: PalCycle_HPZ(); break; /* HPZ */
	case 0x12: break;                 /* Zone 9: PalCycle_Null */
	case 0x14: PalCycle_OOZ(); break; /* OOZ */
	case 0x16: PalCycle_MCZ(); break; /* MCZ */
	case 0x18: PalCycle_CNZ(); break; /* CNZ */
	case 0x1A: PalCycle_CPZ(); break; /* CPZ */
	case 0x1C: PalCycle_CPZ(); break; /* DEZ */
	case 0x1E: PalCycle_ARZ(); break; /* ARZ */
	case 0x20: PalCycle_WFZ(); break; /* SCZ */
	default:   break; /* (the original would jump through garbage past the table) */
	}
}

void PalCycle_EHZ(void)
{
	a0 = CyclingPal_EHZ_ARZ_Water;
	w16(PalCycle_Timer, r16(PalCycle_Timer) - 1);
	if ((s16)r16(PalCycle_Timer) >= 0)
		return;
	w16(PalCycle_Timer, 7);
	SETW(d0, r16(PalCycle_Frame));
	w16(PalCycle_Frame, r16(PalCycle_Frame) + 1);
	SETW(d0, W(d0) & 3);
	SETW(d0, W(d0) << 3);
	w32(Normal_palette_line2 + 6, r32(a0 + EXT16(W(d0))));
	w32(Normal_palette_line2 + 0x1C, r32(a0 + 4 + EXT16(W(d0))));
}

/* Runs one of the cycle timers: true when the original's "bpl" is taken,
 * i.e. the timer has not run out yet. */
static bool timer_running(u32 timer)
{
	w16(timer, r16(timer) - 1);
	return (s16)r16(timer) >= 0;
}

/* addq.w #step,(frame).w / cmpi.w #limit,(frame).w / blo.s + / move.w #0,(frame).w */
static void advance_frame(u32 frame, u16 step, u16 limit)
{
	w16(frame, r16(frame) + step);
	if (r16(frame) >= limit)
		w16(frame, 0);
}

/* PalCycle_Level2: */
void PalCycle_WZ(void)
{
	if (timer_running(PalCycle_Timer))
		return;
	w16(PalCycle_Timer, 2);
	a0 = CyclingPal_WoodConveyor;
	SETW(d0, r16(PalCycle_Frame));
	{
		bool borrow = r16(PalCycle_Frame) < 2;
		w16(PalCycle_Frame, r16(PalCycle_Frame) - 2);
		if (borrow)
			w16(PalCycle_Frame, 6);
	}
	a1 = Normal_palette_line4 + 6;
	w32(a1, r32(a0 + EXT16(W(d0))));
	a1 += 4;
	w32(a1, r32(a0 + 4 + EXT16(W(d0))));
}

void PalCycle_MTZ(void)
{
	if (!timer_running(PalCycle_Timer)) {
		w16(PalCycle_Timer, 0x11);
		a0 = CyclingPal_MTZ1;
		SETW(d0, r16(PalCycle_Frame));
		advance_frame(PalCycle_Frame, 2, 0xC);
		a1 = Normal_palette_line3 + 0xA;
		w16(a1, r16(a0 + EXT16(W(d0))));
	}
	if (!timer_running(PalCycle_Timer2)) {
		w16(PalCycle_Timer2, 2);
		a0 = CyclingPal_MTZ2;
		SETW(d0, r16(PalCycle_Frame2));
		advance_frame(PalCycle_Frame2, 2, 6);
		a1 = Normal_palette_line3 + 2;
		w32(a1, r32(a0 + EXT16(W(d0))));
		a1 += 4;
		w16(a1, r16(a0 + 4 + EXT16(W(d0))));
	}
	if (timer_running(PalCycle_Timer3))
		return;
	w16(PalCycle_Timer3, 9);
	a0 = CyclingPal_MTZ3;
	SETW(d0, r16(PalCycle_Frame3));
	advance_frame(PalCycle_Frame3, 2, 0x14);
	a1 = Normal_palette_line3 + 0x1E;
	w16(a1, r16(a0 + EXT16(W(d0))));
}

void PalCycle_HTZ(void)
{
	a0 = CyclingPal_Lava;
	if (timer_running(PalCycle_Timer))
		return;
	w16(PalCycle_Timer, 0);
	SETW(d0, r16(PalCycle_Frame));
	w16(PalCycle_Frame, r16(PalCycle_Frame) + 1);
	SETW(d0, W(d0) & 0xF);
	/* byte_1B40: number of frames between changes of the lava palette */
	w8(PalCycle_Timer + 1, r8(PalCycle_HTZ_LavaDelayData + W(d0)));
	SETW(d0, W(d0) << 3);
	w32(Normal_palette_line2 + 6, r32(a0 + EXT16(W(d0))));
	w32(Normal_palette_line2 + 0x1C, r32(a0 + 4 + EXT16(W(d0))));
}

void PalCycle_HPZ(void)
{
	if (timer_running(PalCycle_Timer))
		return;
	w16(PalCycle_Timer, 4);
	a0 = CyclingPal_HPZWater;
	SETW(d0, r16(PalCycle_Frame));
	{
		bool borrow = r16(PalCycle_Frame) < 2;
		w16(PalCycle_Frame, r16(PalCycle_Frame) - 2);
		if (borrow)
			w16(PalCycle_Frame, 6);
	}
	a1 = Normal_palette_line4 + 0x12;
	w32(a1, r32(a0 + EXT16(W(d0))));
	a1 += 4;
	w32(a1, r32(a0 + 4 + EXT16(W(d0))));
	a0 = CyclingPal_HPZUnderwater;
	a1 = Underwater_palette_line4 + 0x12;
	w32(a1, r32(a0 + EXT16(W(d0))));
	a1 += 4;
	w32(a1, r32(a0 + 4 + EXT16(W(d0))));
}

void PalCycle_OOZ(void)
{
	if (timer_running(PalCycle_Timer))
		return;
	w16(PalCycle_Timer, 7);
	a0 = CyclingPal_Oil;
	SETW(d0, r16(PalCycle_Frame));
	w16(PalCycle_Frame, r16(PalCycle_Frame) + 2);
	w16(PalCycle_Frame, r16(PalCycle_Frame) & 6);
	a1 = Normal_palette_line3 + 0x14;
	w32(a1, r32(a0 + EXT16(W(d0))));
	a1 += 4;
	w32(a1, r32(a0 + 4 + EXT16(W(d0))));
}

void PalCycle_MCZ(void)
{
	if (r8(Current_Boss_ID) != 0)
		return;
	if (timer_running(PalCycle_Timer))
		return;
	w16(PalCycle_Timer, 1);
	a0 = CyclingPal_Lantern;
	SETW(d0, r16(PalCycle_Frame));
	w16(PalCycle_Frame, r16(PalCycle_Frame) + 2);
	w16(PalCycle_Frame, r16(PalCycle_Frame) & 6);
	w16(Normal_palette_line2 + 0x16, r16(a0 + EXT16(W(d0))));
}

void PalCycle_CNZ(void)
{
	if (timer_running(PalCycle_Timer))
		goto CNZ_SkipToBossPalCycle;
	w16(PalCycle_Timer, 7);
	a0 = CyclingPal_CNZ1;
	SETW(d0, r16(PalCycle_Frame));
	advance_frame(PalCycle_Frame, 2, 6);
	a0 = a0 + EXT16(W(d0));
	a1 = Normal_palette;
	w16(a1 + 0x4A, r16(a0 + 0));
	w16(a1 + 0x4C, r16(a0 + 6));
	w16(a1 + 0x4E, r16(a0 + 0xC));
	w16(a1 + 0x56, r16(a0 + 0x12));
	w16(a1 + 0x58, r16(a0 + 0x18));
	w16(a1 + 0x5A, r16(a0 + 0x1E));
	a0 = CyclingPal_CNZ3;
	a0 = a0 + EXT16(W(d0));
	w16(a1 + 0x64, r16(a0 + 0));
	w16(a1 + 0x66, r16(a0 + 6));
	w16(a1 + 0x68, r16(a0 + 0xC));
	a0 = CyclingPal_CNZ4;
	SETW(d0, r16(PalCycle_Frame_CNZ));
	advance_frame(PalCycle_Frame_CNZ, 2, 0x24);
	a1 = Normal_palette_line4 + 0x12;
	w16(a1, r16(a0 + 4 + EXT16(W(d0)))); a1 += 2;
	w16(a1, r16(a0 + 2 + EXT16(W(d0)))); a1 += 2;
	w16(a1, r16(a0 + EXT16(W(d0))));     a1 += 2;

CNZ_SkipToBossPalCycle:
	if (r8(Current_Boss_ID) == 0)
		return;
	if (timer_running(PalCycle_Timer2))
		return;
	w16(PalCycle_Timer2, 3);
	SETW(d0, r16(PalCycle_Frame2));
	advance_frame(PalCycle_Frame2, 2, 6);
	a0 = CyclingPal_CNZ1_B;
	a0 = a0 + EXT16(W(d0));
	a1 = Normal_palette;
	w16(a1 + 0x24, r16(a0 + 0));
	w16(a1 + 0x26, r16(a0 + 6));
	w16(a1 + 0x28, r16(a0 + 0xC));
	a0 = CyclingPal_CNZ2_B;
	SETW(d0, r16(PalCycle_Frame3));
	advance_frame(PalCycle_Frame3, 2, 0x14);
	w16(a1 + 0x3C, r16(a0 + EXT16(W(d0))));
	a0 = CyclingPal_CNZ3_B;
	SETW(d0, r16(PalCycle_Frame2_CNZ));
	w16(PalCycle_Frame2_CNZ, r16(PalCycle_Frame2_CNZ) + 2);
	w16(PalCycle_Frame2_CNZ, r16(PalCycle_Frame2_CNZ) & 0xE);
	w16(a1 + 0x3E, r16(a0 + EXT16(W(d0))));
}

void PalCycle_CPZ(void)
{
	if (timer_running(PalCycle_Timer))
		return;
	w16(PalCycle_Timer, 7);
	a0 = CyclingPal_CPZ1;
	SETW(d0, r16(PalCycle_Frame));
	advance_frame(PalCycle_Frame, 6, 0x36);
	a1 = Normal_palette_line4 + 0x18;
	w32(a1, r32(a0 + EXT16(W(d0))));
	a1 += 4;
	w16(a1, r16(a0 + 4 + EXT16(W(d0))));
	a0 = CyclingPal_CPZ2;
	SETW(d0, r16(PalCycle_Frame2));
	advance_frame(PalCycle_Frame2, 2, 0x2A);
	w16(Normal_palette_line4 + 0x1E, r16(a0 + EXT16(W(d0))));
	a0 = CyclingPal_CPZ3;
	SETW(d0, r16(PalCycle_Frame3));
	w16(PalCycle_Frame3, r16(PalCycle_Frame3) + 2);
	w16(PalCycle_Frame3, r16(PalCycle_Frame3) & 0x1E);
	w16(Normal_palette_line3 + 0x1E, r16(a0 + EXT16(W(d0))));
}

void PalCycle_ARZ(void)
{
	a0 = CyclingPal_EHZ_ARZ_Water;
	if (timer_running(PalCycle_Timer))
		return;
	w16(PalCycle_Timer, 5);
	SETW(d0, r16(PalCycle_Frame));
	w16(PalCycle_Frame, r16(PalCycle_Frame) + 1);
	SETW(d0, W(d0) & 3);
	SETW(d0, W(d0) << 3);
	a1 = Normal_palette_line3 + 4;
	w32(a1, r32(a0 + EXT16(W(d0))));
	a1 += 4;
	w32(a1, r32(a0 + 4 + EXT16(W(d0))));
}

void PalCycle_WFZ(void)
{
	if (!timer_running(PalCycle_Timer)) {
		w16(PalCycle_Timer, 1);
		a0 = CyclingPal_WFZFire;
		if (r8(WFZ_SCZ_Fire_Toggle) != 0) {
			w16(PalCycle_Timer, 5);
			a0 = CyclingPal_WFZBelt;
		}
		SETW(d0, r16(PalCycle_Frame));
		advance_frame(PalCycle_Frame, 8, 0x20);
		a1 = Normal_palette_line3 + 0xE;
		w32(a1, r32(a0 + EXT16(W(d0))));
		a1 += 4;
		w32(a1, r32(a0 + 4 + EXT16(W(d0))));
	}
	if (!timer_running(PalCycle_Timer2)) {
		w16(PalCycle_Timer2, 3);
		a0 = CyclingPal_WFZ1;
		SETW(d0, r16(PalCycle_Frame2));
		advance_frame(PalCycle_Frame2, 2, 0x44);
		w16(Normal_palette_line3 + 0x1C, r16(a0 + EXT16(W(d0))));
	}
	if (timer_running(PalCycle_Timer3))
		return;
	w16(PalCycle_Timer3, 5);
	a0 = CyclingPal_WFZ2;
	SETW(d0, r16(PalCycle_Frame3));
	advance_frame(PalCycle_Frame3, 2, 0x18);
	w16(Normal_palette_line3 + 0x1E, r16(a0 + EXT16(W(d0))));
}

/* Copies Super Sonic's colours for the current frame to Sonic's place in the
 * underwater palette of the two zones that have one. Returns false where
 * the original branches to .return without copying. */
static bool PalCycle_SuperSonic_underwater(void)
{
	/* underwater palettes */
	a0 = CyclingPal_CPZUWTransformation;
	if (r8(Current_Zone) != chemical_plant_zone) {
		if (r8(Current_Zone) != aquatic_ruin_zone)
			return false;
		a0 = CyclingPal_ARZUWTransformation;
	}
	a1 = Underwater_palette + 4;
	w32(a1, r32(a0 + EXT16(W(d0))));
	a1 += 4;
	w32(a1, r32(a0 + 4 + EXT16(W(d0))));
	return true;
}

/* sub_213E: */
void PalCycle_SuperSonic(void)
{
	SETB(d0, r8(Super_Sonic_palette));
	if (B(d0) == 0)
		return; /* return, if Sonic isn't super */
	if ((s8)B(d0) < 0)
		goto normal; /* branch, if fade-in is done */
	SETB(d0, B(d0) - 1);
	if (B(d0) != 0)
		goto revert; /* branch for values greater than 1 */

	/* fade from Sonic's to Super Sonic's palette
	 * run frame timer */
	w8(Palette_timer, r8(Palette_timer) - 1);
	if ((s8)r8(Palette_timer) >= 0)
		return;
	w8(Palette_timer, 3);

	/* increment palette frame and update Sonic's palette */
	a0 = CyclingPal_SSTransformation;
	SETW(d0, r16(Palette_frame));
	w16(Palette_frame, r16(Palette_frame) + 8); /* 1 palette entry = 1 word, Sonic uses 4 shades of blue */
	if (r16(Palette_frame) >= 0x30) {           /* has palette cycle reached the 6th frame? */
		w8(Super_Sonic_palette, 0xFF);          /* mark fade-in as done */
		w8(MainCharacter + obj_control, 0);     /* restore Sonic's movement */
	}
	a1 = Normal_palette + 4;
	w32(a1, r32(a0 + EXT16(W(d0))));
	a1 += 4;
	w32(a1, r32(a0 + 4 + EXT16(W(d0))));
	if (fix.supersonic_underwater_fade) {
		PalCycle_SuperSonic_underwater();
	} else {
		/* Note: The fade in for Sonic's underwater palette is missing.
		 * Because of this, Super Sonic's transformation will be uncorrect
		 * when underwater. */
	}
	return;

/* loc_2188: PalCycle_SuperSonic_revert: */
revert: /* runs the fade in transition backwards */
	/* run frame timer */
	w8(Palette_timer, r8(Palette_timer) - 1);
	if ((s8)r8(Palette_timer) >= 0)
		return;
	w8(Palette_timer, 3);

	/* decrement palette frame and update Sonic's palette */
	a0 = CyclingPal_SSTransformation;
	SETW(d0, r16(Palette_frame));
	{
		bool borrow = r16(Palette_frame) < 8;
		w16(Palette_frame, r16(Palette_frame) - 8); /* previous frame */
		if (borrow) {                               /* branch, if it isn't the first frame */
			if (fix.supersonic_revert_frame) {
				w16(Palette_frame, 0);
			} else {
				/* This does not clear the full variable, causing this palette cycle
				 * to behave incorrectly the next time it is activated. */
				w8(Palette_frame, 0);
			}
			w8(Super_Sonic_palette, 0); /* stop palette cycle */
		}
	}
	a1 = Normal_palette + 4;
	w32(a1, r32(a0 + EXT16(W(d0))));
	a1 += 4;
	w32(a1, r32(a0 + 4 + EXT16(W(d0))));
	PalCycle_SuperSonic_underwater();
	return;

/* loc_21E6: PalCycle_SuperSonic_normal: */
normal:
	/* run frame timer */
	w8(Palette_timer, r8(Palette_timer) - 1);
	if ((s8)r8(Palette_timer) >= 0)
		return;
	w8(Palette_timer, 7);

	/* increment palette frame and update Sonic's palette */
	a0 = CyclingPal_SSTransformation;
	SETW(d0, r16(Palette_frame));
	w16(Palette_frame, r16(Palette_frame) + 8); /* next frame */
	/* is it the last frame? */
	if (fix.supersonic_last_frame
	    ? r16(Palette_frame) > 0x78
	    : r16(Palette_frame) >= 0x78) { /* This condition causes the last frame to be skipped. */
		/* reset frame counter (Super Sonic's normal palette cycle starts at $30.
		 * Everything before that is for the palette fade) */
		w16(Palette_frame, 0x30);
	}
	a1 = Normal_palette + 4;
	w32(a1, r32(a0 + EXT16(W(d0))));
	a1 += 4;
	w32(a1, r32(a0 + 4 + EXT16(W(d0))));
	PalCycle_SuperSonic_underwater();
}

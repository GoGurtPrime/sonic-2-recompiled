/*
 * The slot machines in Casino Night Zone.
 * s2.asm: SlotMachine (loc_2BF24) .. SlotMachine_DoubleUp.
 *
 * a4 = SlotMachineVariables throughout; the offsets are slot_rout,
 * slot_timer, slot_index, slots_targ (slot1_targ, slot23_targ) and
 * slots_data (slotN_index, slotN_offset, slotN_speed, slotN_rout).
 */
#include "s2.h"

static void SlotMachine_DrawSlot_Copy(void);

/* ror.b / rol.b / ror.w / rol.w */
static u8 ror8(u8 v, unsigned n)
{
	n &= 7;
	return (u8)((v >> n) | (v << ((8 - n) & 7)));
}

static u8 rol8(u8 v, unsigned n)
{
	n &= 7;
	return (u8)((v << n) | (v >> ((8 - n) & 7)));
}

static u16 ror16(u16 v, unsigned n)
{
	n &= 15;
	return (u16)((v >> n) | (v << ((16 - n) & 15)));
}

static u16 rol16(u16 v, unsigned n)
{
	n &= 15;
	return (u16)((v << n) | (v >> ((16 - n) & 15)));
}

/* tiles_to_words(16) */
#define tiles_to_words(addr) (tiles_to_bytes(addr) / 2)

/* ---------------------------------------------------------------------------
 * runs the slot machines in CNZ
 * --------------------------------------------------------------------------- */
/* loc_2BF24: */
void SlotMachine(void)
{
	a4 = SlotMachineVariables;
	d0 = 0;
	SETB(d0, r8(a4 + slot_rout));
	/* loc_2BF32: SlotMachine_JmpTable */
	switch (W(d0)) {
	case 0x00: SlotMachine_Routine1(); break;
	case 0x04: SlotMachine_Routine2(); break;
	case 0x08: SlotMachine_Routine3(); break;
	case 0x0C: SlotMachine_Routine4(); break;
	case 0x10: SlotMachine_Routine5(); break;
	case 0x14: SlotMachine_Routine6(); break;
	case 0x18: break; /* rts */
	default: not_yet_fatal("SlotMachine: routine outside SlotMachine_JmpTable");
	}
}

/* loc_2BF4C: */
void SlotMachine_Routine1(void)
{
	a1 = a4; /* Copy destination */

	d0 = 8; /* 18 bytes, in words */
	do {
		w16(a1, 0);
		a1 += 2;
	} while (dbf(&d0));

	SETB(d0, r8(Vint_runcount + 3)); /* 'Random' seed */
	w8(a4 + slot1_index, B(d0)); /* Only last 3 bits matter */
	SETB(d0, ror8(B(d0), 3)); /* Remove last 3 bits */
	w8(a4 + slot2_index, B(d0)); /* Again, only last 3 bits matter */
	SETB(d0, ror8(B(d0), 3)); /* Remove 3 more bits (only have 2 bits now!) */
	w8(a4 + slot3_index, B(d0)); /* Only 3 bits matter, but we only have 2 anyway */
	w8(a4 + slot1_offset, 8); /* This will set a draw from start of tile */
	w8(a4 + slot2_offset, 8); /* This will set a draw from start of tile */
	w8(a4 + slot3_offset, 8); /* This will set a draw from start of tile */
	w8(a4 + slot1_speed, 8); /* Initial rolling speed */
	w8(a4 + slot2_speed, 8); /* Initial rolling speed */
	w8(a4 + slot3_speed, 8); /* Initial rolling speed */
	w8(a4 + slot_timer, 1); /* Roll each slot once */
	w8(a4 + slot_rout, r8(a4 + slot_rout) + 4); /* => SlotMachine_Routine2 */
}

/* loc_2BF9A: */
void SlotMachine_Routine2(void)
{
	SlotMachine_DrawSlot(); /* Draw the slots */
	if (r8(a4 + slot_timer) != 0) /* Are we still rolling? */
		return;
	w8(a4 + slot_rout, 0x18); /* => null routine (rts) */
	w16(a4 + slot1_speed, 0); /* Stop slot 1 */
	w16(a4 + slot2_speed, 0); /* Stop slot 2 */
	w16(a4 + slot3_speed, 0); /* Stop slot 3 */
}

/* loc_2BFBA: */
void SlotMachine_Routine3(void)
{
	bool carry;

	SETB(d0, r8(Vint_runcount + 3)); /* 'Random' seed */
	SETB(d0, B(d0) & 7); /* Only want last 3 bits */
	SETB(d0, B(d0) - 4); /* Subtract 4... */
	SETB(d0, B(d0) + 0x30); /* ...then add $30 (why not just add $2C?) */
	w8(a4 + slot1_speed, B(d0)); /* This is our starting speed for slot 1 */
	SETB(d0, r8(Vint_runcount + 3)); /* 'Random' seed */
	SETB(d0, rol8(B(d0), 4)); /* Get top nibble... */
	SETB(d0, B(d0) & 7); /* ...but discard what was the sign bit */
	SETB(d0, B(d0) - 4); /* Subtract 4... */
	SETB(d0, B(d0) + 0x30); /* ...then add $30 (why not just add $2C?) */
	w8(a4 + slot2_speed, B(d0)); /* This is our starting speed for slot 2 */
	SETB(d0, r8(Vint_runcount + 2)); /* 'Random' seed */
	SETB(d0, B(d0) & 7); /* Only want last 3 bits */
	SETB(d0, B(d0) - 4); /* Subtract 4... */
	SETB(d0, B(d0) + 0x30); /* ...then add $30 (why not just add $2C?) */
	w8(a4 + slot3_speed, B(d0)); /* This is our starting speed for slot 3 */
	w8(a4 + slot_timer, 2); /* Roll each slot twice under these conditions */
	w8(a4 + slot_index, 0); /* => SlotMachine_Subroutine1 */
	w8(a4 + slot1_rout, 0); /* => SlotMachine_Routine5_1 */
	w8(a4 + slot2_rout, 0); /* => SlotMachine_Routine5_1 */
	w8(a4 + slot3_rout, 0); /* => SlotMachine_Routine5_1 */
	w8(a4 + slot_rout, r8(a4 + slot_rout) + 4); /* => SlotMachine_Routine4 */
	SETB(d0, r8(Vint_runcount + 3)); /* 'Random' seed */
	SETB(d0, ror8(B(d0), 3)); /* Mess it around */
	a2 = SlotTargetValues;

	for (;;) {
		carry = B(d0) < r8(a2);
		SETB(d0, B(d0) - r8(a2)); /* Subtract from random seed */
		if (carry) /* Branch if result is less than zero */
			break;
		a2 += 3; /* Advance 3 bytes */
	} /* Keep looping */

	if (r8(a2) != 0xFF) { /* Is the previous value -1? */
		w8(a4 + slot1_targ, r8(a2 + 1)); /* Target value for slot 1 */
		w8(a4 + slot23_targ, r8(a2 + 2)); /* Target values for slots 2 and 3 */
		return;
	}

	SETB(d1, B(d0)); /* Copy our 'random' value */
	SETW(d1, W(d1) & 7); /* Want only last 3 bits */
	a1 = SlotSequence1; /* Slot sequence array for slot 1 */
	/* Uhhh... use d0 as array index? This should have been d1! Anyway, set slot 1 target */
	w8(a4 + slot1_targ, r8(a1 + EXT16(W(d0))));
	SETB(d0, ror8(B(d0), 3)); /* Rotate it */
	SETB(d1, B(d0)); /* Copy it */
	SETW(d1, W(d1) & 7); /* Want only last 3 bits */
	a1 = SlotSequence2; /* Slot sequence array for slot 2 */
	SETB(d2, r8(a1 + EXT16(W(d1)))); /* Use as array index */
	SETB(d2, B(d2) << 4); /* Move to high nibble */
	SETB(d0, ror8(B(d0), 3)); /* Rotate it again */
	SETW(d0, W(d0) & 7); /* Want only last 3 bits */
	a1 = SlotSequence3; /* Slot sequence array for slot 3 */
	SETB(d2, B(d2) | r8(a1 + EXT16(W(d0)))); /* Combine with earlier value */
	w8(a4 + slot23_targ, B(d2)); /* Target values for slots 2 and 3 */
}

/* loc_2C070: */
void SlotMachine_Routine4(void)
{
	SlotMachine_DrawSlot();
	if (r8(a4 + slot_timer) != 0) /* Are slots still going? */
		return;
	w8(a4 + slot1_speed, r8(a4 + slot1_speed) + 0x30); /* Increase slot 1 speed */
	w8(a4 + slot2_speed, r8(a4 + slot2_speed) + 0x30); /* Increase slot 2 speed */
	w8(a4 + slot3_speed, r8(a4 + slot3_speed) + 0x30); /* Increase slot 3 speed */
	SETB(d0, r8(Vint_runcount + 3)); /* 'Random' seed */
	SETB(d0, B(d0) & 0xF); /* Want only low nibble */
	SETB(d0, B(d0) + 0xC); /* Increase by $C */
	w8(a4 + slot_timer, B(d0)); /* New value for slot timer */
	w8(a4 + 2, 0); /* Clear otherwise unused variable */
	w8(a4 + slot_rout, r8(a4 + slot_rout) + 4); /* => SlotMachine_Routine5 */
}

/* loc_2C0A8: */
void SlotMachine_Routine5(void)
{
	SlotMachine_DrawSlot();
	if (r8(a4 + slot1_rout) == 0xC /* Is slot done? */
	    && r8(a4 + slot2_rout) == 0xC /* Is slot done? */
	    && r8(a4 + slot3_rout) == 0xC) { /* Is slot done? */
		SlotMachine_Routine6(); /* Branch if yes */
		return;
	}
	d0 = 0; /* Clear d0 */
	SETB(d0, r8(a4 + slot_index)); /* Get current slot index */
	a1 = a4 + slots_data; /* a1 = pointer to slots data */
	a1 += EXT16(W(d0)); /* a1 = pointer to current slot data */
	a3 = SlotSequence1; /* Get pointer to slot sequences */
	SETW(d0, W(d0) + W(d0)); /* Turn into index */
	a3 += EXT16(W(d0)); /* Get sequence for this slot */
	d0 = 0; /* Clear d0 again */
	SETB(d0, r8(a1 + slot1_rout - slot1_index)); /* Slot routine */
	/* loc_2C0E6: SlotMachine_Routine5_JmpTable */
	switch (W(d0)) {
	case 0x00: SlotMachine_Routine5_1(); break;
	case 0x04: SlotMachine_Routine5_2(); break;
	case 0x08: SlotMachine_Routine5_3(); break;
	case 0x0C: SlotMachine_Routine5_4(); break;
	default: not_yet_fatal("SlotMachine_Routine5: slot routine outside SlotMachine_Routine5_JmpTable");
	}
}

/* loc_2C0F6: */
void SlotMachine_GetTargetForSlot(void)
{
	SETW(d1, r16(a4 + slots_targ)); /* Get target slot faces */
	SETB(d0, r8(a4 + slot_index)); /* Get current slot index */
	if (B(d0) != 0) /* Branch if zero */
		SETW(d1, lsr_w(W(d1), d0)); /* Shift slot face into position */
	SETW(d1, W(d1) & 7); /* Only 8 slot faces */
	if ((s8)B(d1) > 5) /* Is this above bar? */
		SETB(d1, B(d1) - 2); /* Wrap back to ring/bar */
}

/* loc_2C112: */
void SlotMachine_ChangeTarget(void)
{
	SETW(d2, 0xFFF0); /* Kept faces mask */
	SETW(d1, W(d1) & 0xF); /* New slot target */
	SETB(d0, r8(a4 + slot_index)); /* Get current slot */
	if (B(d0) != 0) { /* Branch if it is slot 0 */
		SETW(d1, lsl_w(W(d1), d0)); /* Shift new slot target into position */
		SETW(d2, rol16(W(d2), d0 & 63)); /* Shift kept faces mask into position */
	}
	w16(a4 + slots_targ, r16(a4 + slots_targ) & W(d2)); /* Mask off current slot */
	w16(a4 + slots_targ, r16(a4 + slots_targ) | W(d1)); /* Put in new value for it */
	w16(a4 + slots_targ, r16(a4 + slots_targ) & 0x777); /* Slots are only 0-7 */
}

/* loc_2C134: */
void SlotMachine_Routine5_1(void)
{
	if (r8(a4 + slot_index) == 0) { /* Is this slot 1? */
		if ((s8)r8(a4 + slot_timer) >= 0) /* Is timer positive or zero? */
			return;
	} else {
		/* Is previous slot in state SlotMachine_Routine5_3 or SlotMachine_Routine5_4? */
		if ((s8)r8(a1 + slot1_rout - slot2_index) < 8)
			return;
	}
	SlotMachine_GetTargetForSlot();
	SETW(d0, r16(a1)); /* Get current slot index/offset */
	SETW(d0, W(d0) - 0xA0); /* Subtract 20 lines (2.5 tiles) from it */
	SETW(d0, W(d0) >> 8); /* Get effective slot index */
	SETW(d0, W(d0) & 7); /* Only want 3 bits */
	SETB(d0, r8(a3 + EXT16(W(d0)))); /* Get face from sequence */
	if (B(d0) != B(d1)) /* Are we close to target? */
		return;
	w8(a1 + slot1_rout - slot1_index, r8(a1 + slot1_rout - slot1_index) + 4); /* => SlotMachine_Routine5_2 */
	w8(a1 + slot1_speed - slot1_index, 0x60); /* Decrease slot speed */
}

/* loc_2C170: */
void SlotMachine_Routine5_2(void)
{
	SlotMachine_GetTargetForSlot();
	SETW(d0, r16(a1)); /* Get current slot index/offset */
	SETW(d0, W(d0) + 0xF0); /* Add 30 lines (3.75 tiles) to it */
	SETW(d0, W(d0) & 0x700); /* Limit to 8 faces */
	SETW(d0, W(d0) >> 8); /* Get effective slot index */
	SETB(d0, r8(a3 + EXT16(W(d0)))); /* Get face from sequence */
	if (B(d1) == B(d0)) /* Are we this close to target? */
		goto loc_2C1AE;
	if (r8(a1 + slot1_speed - slot1_index) > 0x20) /* Is slot speed more than $20? */
		w8(a1 + slot1_speed - slot1_index, r8(a1 + slot1_speed - slot1_index) - 0xC); /* Reduce slot speed */
	if ((s8)r8(a1 + slot1_speed - slot1_index) <= 0x18) /* Is slot speed $18 or less? */
		return;
	if (r8(a1 + slot1_offset - slot1_index) > 0x80) /* Is offset $80 or less? */
		return;
	w8(a1 + slot1_speed - slot1_index, r8(a1 + slot1_speed - slot1_index) - 2); /* Reduce slot speed */
	return;

loc_2C1AE:
	SETW(d0, r16(a1)); /* Get current slot index/offset */
	SETW(d0, W(d0) + 0x80); /* Subtract 16 lines (2 tiles) to it */
	SETW(d1, W(d0)); /* Copy to d1 */
	SETW(d1, W(d1) & 0x700); /* Limit to 8 faces */
	SETW(d1, W(d1) - 0x10); /* Subtract 2 lines (1/4 tile) from it */
	w16(a1, W(d1)); /* Store new value for index/offset */
	SETW(d0, W(d0) >> 8); /* Convert to index */
	SETW(d0, W(d0) & 7); /* Limit to 8 faces */
	SETB(d1, r8(a3 + EXT16(W(d0)))); /* Get face from sequence */
	SlotMachine_ChangeTarget(); /* Set slot index to face number, indtead of sequence index */
	w8(a1 + slot1_speed - slot1_index, (u8)-8); /* Rotate slowly on the other direction */
	w8(a1 + slot1_rout - slot1_index, r8(a1 + slot1_rout - slot1_index) + 4); /* => SlotMachine_Routine5_3 */
}

/* loc_2C1DA: */
void SlotMachine_Routine5_3(void)
{
	if (r8(a1 + slot1_offset - slot1_index) != 0) /* Is offset zero? */
		return;
	w8(a1 + slot1_speed - slot1_index, 0); /* Stop slot */
	w8(a1 + slot1_rout - slot1_index, r8(a1 + slot1_rout - slot1_index) + 4); /* => SlotMachine_Routine5_4 */
}

/* return_2C1EC: */
void SlotMachine_Routine5_4(void)
{
}

/* loc_2C1EE: */
void SlotMachine_Routine6(void)
{
	w16(a4 + slot1_speed, 0); /* Stop slot 1 */
	w16(a4 + slot2_speed, 0); /* Stop slot 2 */
	w16(a4 + slot3_speed, 0); /* Stop slot 3 */
	w8(a4 + slot_timer, 0); /* Stop drawing the slots */
	SlotMachine_ChooseReward();
	w8(a4 + slot_rout, 0x18); /* => null routine (rts) */
}

/* loc_2C20A */
void SlotMachine_DrawSlot(void)
{
	d0 = 0; /* Clear d0 */
	SETB(d0, r8(a4 + slot_index)); /* d0 = index of slot to draw */
	a1 = a4 + slots_data; /* a1 = pointer to slots data */
	a1 += EXT16(W(d0)); /* a1 = pointer to current slot data */
	a3 = SlotSequence1; /* Get slot sequence */
	a3 += EXT16(W(d0)); /* Add offset... */
	a3 += EXT16(W(d0)); /* ...twice */
	/* BranchTo_SlotMachine_Subroutine */
	switch (W(d0)) {
	case 0x00: SlotMachine_Subroutine1(); break;
	case 0x04: SlotMachine_Subroutine2(); break;
	case 0x08:
		/* SlotMachine_Subroutine3: */
		w8(a4 + slot_index, 0); /* => SlotMachine_Subroutine1 */
		w8(a4 + slot_timer, r8(a4 + slot_timer) - 1); /* Decrease timer */
		SETW(d2, tiles_to_bytes(ArtTile_ArtUnc_CNZSlotPics_3)); /* DMA destination */
		SlotMachine_DrawSlot_Copy();
		break;
	default: not_yet_fatal("SlotMachine_DrawSlot: slot_index outside BranchTo_SlotMachine_Subroutine");
	}
}

/* loc_2C23A: */
void SlotMachine_Subroutine1(void)
{
	w8(a4 + slot_index, r8(a4 + slot_index) + 4); /* => SlotMachine_Subroutine2 */
	SETW(d2, tiles_to_bytes(ArtTile_ArtUnc_CNZSlotPics_1)); /* DMA destination */
	SlotMachine_DrawSlot_Copy();
}

/* loc_2C246: */
void SlotMachine_Subroutine2(void)
{
	w8(a4 + slot_index, r8(a4 + slot_index) + 4); /* => SlotMachine_Subroutine3 */
	SETW(d2, tiles_to_bytes(ArtTile_ArtUnc_CNZSlotPics_2)); /* DMA destination */
	SlotMachine_DrawSlot_Copy();
}

/* The shared tail of the three subroutines (the '+' after SlotMachine_Subroutine2). */
static void SlotMachine_DrawSlot_Copy(void)
{
	SETW(d0, r16(a1)); /* Get last pixel offset */
	SETB(d1, r8(a1 + 2)); /* Get slot rotation speed */
	SETW(d1, EXT8(B(d1))); /* Extend to word */
	w16(a1, r16(a1) - W(d1)); /* Modify pixel offset */
	SETW(d3, r16(a1)); /* Get current pixel offset */
	SETW(d0, W(d0) & 0x7F8); /* Get only desired bits of last pixel offset */
	SETW(d3, W(d3) & 0x7F8); /* Get only desired bits of current pixel offset */
	if (W(d3) == W(d0)) /* Are those equal? */
		return; /* Branch if not (need new picture) */

	SlotMachine_GetPixelRow(); /* Get pointer to pixel row */
	a1 = Block_Table + 0x1000; /* Destination for pixel rows */

	SETW(d1, 4 * 8 - 1); /* Slot picture is 4 tiles */
	do {
		w32(a1 + 0x80, r32(a2 + 0x80)); /* Copy pixel row for second column */
		w32(a1 + 0x100, r32(a2 + 0x100)); /* Copy pixel row for third column */
		w32(a1 + 0x180, r32(a2 + 0x180)); /* Copy pixel row for fourth column */
		w32(a1, r32(a2)); /* Copy pixel row for first column, advance destination to next line */
		a2 += 4;
		a1 += 4;
		SETB(d3, B(d3) + 8); /* Increase offset by 8 (byte operation) */
		if (B(d3) == 0) { /* If the result is not zero, branch */
			SETW(d3, W(d3) + 0x100); /* Advance to next slot picture */
			SETW(d3, W(d3) & 0x700); /* Limit the sequence to 8 pictures */
			SlotMachine_GetPixelRow(); /* Need pointer to next pixel row */
		}
	} while (dbf(&d1)); /* Loop for aoo pixel rows */

	d1 = (Block_Table + 0x1000) & 0xFFFFFF; /* Source */
	if (r16(Two_player_mode) != 0)
		SETW(d2, W(d2) + tiles_to_bytes(ArtTile_ArtUnc_CNZSlotPics_1_2p - ArtTile_ArtUnc_CNZSlotPics_1));
	SETW(d3, tiles_to_words(16)); /* DMA transfer length (in words) */
	QueueDMATransfer();
}

/* loc_2C2B8 */
void SlotMachine_GetPixelRow(void)
{
	SETW(d0, W(d3)); /* d0 = pixel offset into slot picture */
	SETW(d0, W(d0) >> 8); /* Convert offset into index */
	SETW(d0, W(d0) & 7); /* Limit each sequence to 8 pictures */
	SETB(d0, r8(a3 + EXT16(W(d0)))); /* Get slot pic id */
	SETW(d0, W(d0) & 7); /* Get only lower 3 bits; leaves space for 2 more images */
	SETW(d0, ror16(W(d0), 7)); /* Equal to shifting left 9 places, or multiplying by 4*4 tiles, in bytes */
	a2 = ArtUnc_CNZSlotPics; /* Load slot pictures */
	a2 += EXT16(W(d0)); /* a2 = pointer to first tile of slot picture */
	SETW(d0, W(d3)); /* d0 = d3 */
	SETW(d0, W(d0) & 0xF8); /* Strip high word (picture index) */
	SETW(d0, W(d0) >> 1); /* Convert into bytes */
	a2 += EXT16(W(d0)); /* a2 = pointer to desired pixel row */
}

/* loc_2C2DE: */
void SlotMachine_ChooseReward(void)
{
	SETB(d2, r8(a4 + slot23_targ)); /* Get slots 2 and 3 */
	SETB(d3, B(d2)); /* Copy to d3 */
	SETW(d2, W(d2) & 0xF0); /* Strip off slot 3 nibble */
	SETW(d2, W(d2) >> 4); /* Shift slot 2 to position */
	SETW(d3, W(d3) & 0xF); /* Strip off slot 2 nibble */
	d0 = 0; /* Clear d0 */
	if (B(d2) == r8(a4 + slot1_targ)) /* Are slots 1 and 2 equal? */
		SETW(d0, W(d0) + 4);
	if (B(d3) == r8(a4 + slot1_targ)) /* Are slots 1 and 3 equal? */
		SETW(d0, W(d0) + 8);
	/* loc_2C304: SlotMachine_ChooseReward_JmpTable */
	switch (W(d0)) {
	case 0x00: SlotMachine_Unmatched1(); break;
	case 0x04: SlotMachine_Match12(); break;
	case 0x08: SlotMachine_Match13(); break;
	case 0x0C:
		/* SlotMachine_TripleMatch: */
		SETW(d0, W(d2)); /* d0 = reward index */
		SlotMachine_GetReward();
		w16(a4 + slots_targ, W(d0)); /* Store reward */
		break;
	}
}

/* loc_2C31C */
void SlotMachine_Match13(void)
{
	if (B(d3) == 3) { /* is slot 3 a jackpot? */
		SETW(d0, W(d2)); /* Slot 2 is reward index */
		SlotMachine_GetReward();
		SlotMachine_QuadrupleUp();
		w16(a4 + slots_targ, W(d0)); /* Store reward */
		return;
	}
	if (B(d2) != 3) { /* Is slot 2 a jackpot? */
		SlotMachine_Unmatched1(); /* Branch if not */
		return;
	}
	SETW(d0, W(d3)); /* Slot 3 is reward index */
	SlotMachine_GetReward();
	SlotMachine_DoubleUp();
	w16(a4 + slots_targ, W(d0)); /* Store reward */
}

/* loc_2C34A */
void SlotMachine_Match12(void)
{
	if (B(d2) == 3) { /* Is slot 2 a jackpot? */
		SETW(d0, W(d3)); /* Slot 3 is reward index */
		SlotMachine_GetReward();
		SlotMachine_QuadrupleUp();
		w16(a4 + slots_targ, W(d0)); /* Store reward */
		return;
	}
	if (B(d3) != 3) { /* Is slot 3 a jackpot? */
		SlotMachine_Unmatched1(); /* Branch if not */
		return;
	}
	SETW(d0, W(d2)); /* Slot 2 is reward index */
	SlotMachine_GetReward();
	SlotMachine_DoubleUp();
	w16(a4 + slots_targ, W(d0)); /* Store reward */
}

/* loc_2C374 */
void SlotMachine_Unmatched1(void)
{
	if (B(d3) != B(d2)) { /* Are slots 2 and 3 equal? */
		SlotMachine_CheckBars(); /* Branch if not */
		return;
	}
	if (r8(a4 + slot1_targ) == 3) { /* Is slot 1 a jackpot? */
		SETW(d0, W(d2)); /* Use slot 2 as reward index */
		SlotMachine_GetReward();
		SlotMachine_DoubleUp();
		w16(a4 + slots_targ, W(d0)); /* Store reward */
		return;
	}
	if (B(d2) != 3) { /* Is slot 2 a jackpot? */
		SlotMachine_CheckBars(); /* Branch if not */
		return;
	}
	SETB(d0, r8(a4 + slot1_targ)); /* Get slot 1 face */
	SETW(d0, W(d0) & 0xF); /* Strip high nibble */
	SlotMachine_GetReward();
	SlotMachine_QuadrupleUp();
	w16(a4 + slots_targ, W(d0)); /* Store reward */
}

/* loc_2C3A8 */
void SlotMachine_CheckBars(void)
{
	d1 = 2; /* Number of rings per bar */
	d0 = 0; /* Start with zero */
	if (r8(a4 + slot1_targ) == 5) /* Is slot 1 a bar? */
		SETW(d0, W(d0) + W(d1)); /* Gain 2 rings */
	if (B(d2) == 5) /* Is slot 2 a bar? */
		SETW(d0, W(d0) + W(d1)); /* Gain 2 rings */
	if (B(d3) == 5) /* Is slot 3 a bar? */
		SETW(d0, W(d0) + W(d1)); /* Gain 2 rings */
	w16(a4 + slots_targ, W(d0)); /* Store reward */
	/* For bars, the code past this line is useless. There should be an rts here. */
	SlotMachine_GetReward();
}

/* loc_2C3CA */
void SlotMachine_GetReward(void)
{
	SETW(d0, W(d0) + W(d0)); /* Convert to index */
	a2 = SlotRingRewards; /* Ring reward array */
	SETW(d0, r16(a2 + EXT16(W(d0)))); /* Get ring reward */
}

/* loc_2C3D8 */
void SlotMachine_QuadrupleUp(void)
{
	SETW(d0, W(d0) << 2); /* Quadruple reward */
}

/* loc_2C3DC */
void SlotMachine_DoubleUp(void)
{
	SETW(d0, W(d0) + W(d0)); /* Double reward */
}

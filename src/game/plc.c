/*
 * Pattern load cues: lists of compressed art to decompress into VRAM, either
 * all at once or a few tiles per frame from a queue in RAM.
 * s2.asm: LoadPLC .. RunPLC_ROM.
 */
#include "s2.h"

static void ProcessDPLC_Main(void);
static void ProcessDPLC_Pop(void);

/* ---------------------------------------------------------------------------
 * Subroutine to load pattern load cues (aka to queue pattern load requests)
 * ---------------------------------------------------------------------------
 *
 * ARGUMENTS
 * d0 = index of PLC list (see ArtLoadCues)
 *
 * NOTICE: This subroutine does not check for buffer overruns. The programmer
 *         (or hacker) is responsible for making sure that no more than
 *         16 load requests are copied into the buffer.
 *         _________DO NOT PUT MORE THAN 16 LOAD REQUESTS IN A LIST!__________
 *         (or if you change the size of Plc_Buffer, the limit becomes (Plc_Buffer_Only_End-Plc_Buffer)/6)
 *
 * sub_161E: PLCLoad: AddPLC: */
void LoadPLC(void)
{
	u32 saved_a1 = a1, saved_a2 = a2;
	a1 = ArtLoadCues;
	SETW(d0, W(d0) + W(d0));
	SETW(d0, r16(a1 + EXT16(W(d0))));
	a1 = a1 + EXT16(W(d0)); /* jump to relevant PLC */
	a2 = Plc_Buffer;

	/* exit this loop when we find space available in RAM */
	while (r32(a2) != 0) /* is space available in RAM ? */
		a2 += 6;         /* try next space */

	/* the PLC is only copied to RAM if it has a positive length */
	SETW(d0, r16(a1)); /* get PLC length */
	a1 += 2;
	if ((s16)W(d0) >= 0) { /* if it's negative, skip the next loop */
		do {
			w32(a2, r32(a1));
			a1 += 4; a2 += 4;
			w16(a2, r16(a1)); /* copy PLC to RAM */
			a1 += 2; a2 += 2;
		} while (dbf(&d0)); /* repeat for the whole length of the PLC */
	}

	a1 = saved_a1; /* a1=object */
	a2 = saved_a2;
}

/* Queue pattern load requests, but clear the PLQ first
 *
 * ARGUMENTS
 * d0 = index of PLC list (see ArtLoadCues)
 *
 * (the same notice about buffer overruns applies)
 * sub_1650: */
void LoadPLC2(void)
{
	u32 saved_a1 = a1, saved_a2 = a2;
	a1 = ArtLoadCues;
	SETW(d0, W(d0) + W(d0));
	SETW(d0, r16(a1 + EXT16(W(d0))));
	a1 = a1 + EXT16(W(d0)); /* jump to relevant PLC */
	ClearPLC();             /* erase any data in PLC buffer space */
	a2 = Plc_Buffer;

	/* the PLC is only copied to RAM if it has a positive length */
	SETW(d0, r16(a1)); /* get PLC length */
	a1 += 2;
	if ((s16)W(d0) >= 0) { /* if it's negative, skip the next loop */
		do {
			w32(a2, r32(a1));
			a1 += 4; a2 += 4;
			w16(a2, r16(a1));
			a1 += 2; a2 += 2;
		} while (dbf(&d0));
	}

	a1 = saved_a1;
	a2 = saved_a2;
}

/* Clear the pattern load queue ($FFF680 - $FFF700) */
void ClearPLC(void)
{
	a2 = Plc_Buffer;

	d0 = bytesToLcnt(Plc_Buffer_End - Plc_Buffer);
	do {
		w32(a2, 0);
		a2 += 4;
	} while (dbf(&d0));
}

/* ---------------------------------------------------------------------------
 * Subroutine to use graphics listed in a pattern load cue
 * ---------------------------------------------------------------------------
 * sub_168A: */
void RunPLC_RAM(void)
{
	/* Immediately returns if the queue is empty or processing of a previous piece is still ongoing */
	if (r32(Plc_Buffer) == 0)
		return;
	if (r16(Plc_PatternsLeft) != 0)
		return;

	a0 = r32(Plc_Buffer);
	a3 = NemDec_WriteAndStay;
	a1 = Decomp_Buffer;
	SETW(d2, r16(a0));
	a0 += 2;
	if ((s16)W(d2) < 0)
		a3 += NemDec_WriteAndStay_XOR - NemDec_WriteAndStay;
	SETW(d2, W(d2) & 0x7FFF);
	if (!fix.plc_init_order) {
		/* This is done too early: this variable is used to determine when
		 * there are PLCs to process, which means that as soon as this
		 * variable is set, PLC processing will occur during V-Int. If an
		 * interrupt occurs between here and the end of this function, then
		 * the PLC processor will begin despite it not being fully
		 * initialised yet, causing a crash. S3K fixes this bug by moving this
		 * instruction to the end of the function.
		 *
		 * (The port's V_Int cannot run in the middle of this function, so
		 * the crash cannot happen here either way.) */
		w16(Plc_PatternsLeft, W(d2));
	}

	NemDecPrepare();
	SETB(d5, r8(a0));
	a0 += 1;
	SETW(d5, W(d5) << 8);
	SETB(d5, r8(a0));
	a0 += 1;
	d6 = 0x10;
	d0 = 0;
	w32(Plc_Buffer, a0);
	w32(Plc_PtrNemCode, a3);
	w32(Plc_RepeatCount, d0);
	w32(Plc_PaletteIndex, d0);
	w32(Plc_PreviousRow, d0);
	w32(Plc_DataWord, d5);
	w32(Plc_ShiftValue, d6);
	if (fix.plc_init_order) {
		/* See above. */
		w16(Plc_PatternsLeft, W(d2));
	}
}

/* Process one PLC from the queue
 * sub_16E0: */
void ProcessDPLC(void)
{
	/* In Sonic 1, ProcessDPLC processed 9 patterns per frame, however Sonic 2
	 * instead only processes 6 patterns. It's possible this was made as an
	 * attempt to sidestep the PLC race conditions, or the occasional lag that
	 * could happen when decompressing the explosion graphics. */
	if (r16(Plc_PatternsLeft) == 0)
		return;
	w16(Plc_FramePatternsLeft, 6); /* 6 patterns are decompressed every frame */
	d0 = 0;
	SETW(d0, r16(Plc_Buffer + 4));
	w16(Plc_Buffer + 4, r16(Plc_Buffer + 4) + 6 * 0x20); /* increment by 6 patterns's worth of data */
	ProcessDPLC_Main();
}

/* Process one PLC from the queue
 * loc_16FC: */
void ProcessDPLC2(void)
{
	if (r16(Plc_PatternsLeft) == 0)
		return;
	w16(Plc_FramePatternsLeft, 3);
	d0 = 0;
	SETW(d0, r16(Plc_Buffer + 4));
	w16(Plc_Buffer + 4, r16(Plc_Buffer + 4) + 0x60);
	ProcessDPLC_Main();
}

/* loc_1714: */
static void ProcessDPLC_Main(void)
{
	a4 = VDP_control_port;
	d0 <<= 2; /* set up target VRAM address */
	SETW(d0, W(d0) >> 2);
	SETW(d0, W(d0) | (vdpComm(0x0000, VRAM, WRITE) >> 16));
	d0 = d0 << 16 | d0 >> 16;
	w32(a4, d0);
	a4 -= 4;
	a0 = r32(Plc_Buffer);
	a3 = r32(Plc_PtrNemCode);
	d0 = r32(Plc_RepeatCount);
	d1 = r32(Plc_PaletteIndex);
	d2 = r32(Plc_PreviousRow);
	d5 = r32(Plc_DataWord);
	d6 = r32(Plc_ShiftValue);
	a1 = Decomp_Buffer;

	do {
		a5 = 8;
		NemDecRun_writePixelLoopEntry();
		w16(Plc_PatternsLeft, r16(Plc_PatternsLeft) - 1);
		if (r16(Plc_PatternsLeft) == 0) {
			ProcessDPLC_Pop();
			return;
		}
		w16(Plc_FramePatternsLeft, r16(Plc_FramePatternsLeft) - 1);
	} while (r16(Plc_FramePatternsLeft) != 0);

	w32(Plc_Buffer, a0);
	w32(Plc_PtrNemCode, a3);
	w32(Plc_RepeatCount, d0);
	w32(Plc_PaletteIndex, d1);
	w32(Plc_PreviousRow, d2);
	w32(Plc_DataWord, d5);
	w32(Plc_ShiftValue, d6);
}

/* pop one request off the buffer so that the next one can be filled
 * loc_177A: */
static void ProcessDPLC_Pop(void)
{
	a0 = Plc_Buffer;
	d0 = bytesToLcnt(Plc_Buffer_Only_End - Plc_Buffer - 6);
	do {
		w32(a0, r32(a0 + 6));
		a0 += 4;
	} while (dbf(&d0));

	if (fix.plc_last_slot) {
		/* The above code does not properly 'pop' the 16th PLC entry.
		 * Because of this, occupying the 16th slot will cause it to
		 * be repeatedly decompressed infinitely.
		 * Granted, this could be conisdered more of an optimisation
		 * than a bug: treating the 16th entry as a dummy that
		 * should never be occupied makes this code unnecessary.
		 * Still, the overhead of this code is minimal. */
		if ((Plc_Buffer_Only_End - Plc_Buffer - 6) & 2)
			w16(a0, r16(a0 + 6));

		w32(Plc_Buffer_Only_End - 6, 0);
	}
}

/* ---------------------------------------------------------------------------
 * Subroutine to execute a pattern load cue directly from the ROM
 * rather than loading them into the queue first
 * --------------------------------------------------------------------------- */
void RunPLC_ROM(void)
{
	a1 = ArtLoadCues;
	SETW(d0, W(d0) + W(d0));
	SETW(d0, r16(a1 + EXT16(W(d0))));
	a1 = a1 + EXT16(W(d0));

	SETW(d1, r16(a1));
	a1 += 2;
	do {
		a0 = r32(a1); /* get source address */
		a1 += 4;
		d0 = 0;
		SETW(d0, r16(a1)); /* get destination VRAM address */
		a1 += 2;
		d0 <<= 2;
		SETW(d0, W(d0) >> 2);
		SETW(d0, W(d0) | (vdpComm(0x0000, VRAM, WRITE) >> 16));
		d0 = d0 << 16 | d0 >> 16; /* d0 = VDP command to write to destination */
		w32(VDP_control_port, d0);
		NemDec();
	} while (dbf(&d1));
}

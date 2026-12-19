/*
 * VDP setup, screen clearing, plane map transfers and the DMA queue.
 * s2.asm: VDPSetupGame, ClearScreen, PlaneMapToVRAM_*, QueueDMATransfer,
 * ProcessDMAQueue.
 */
#include "s2.h"

/* sub_1158: */
void VDPSetupGame(void)
{
	a0 = VDP_control_port;
	a1 = VDP_data_port;
	a2 = VDPSetupArray;
	d7 = bytesToWcnt(VDPSetupArray_End - VDPSetupArray);
	/* loc_116C: VDP_Loop */
	do {
		w16(a0, r16(a2));
		a2 += 2;
	} while (dbf(&d7)); /* set the VDP registers */

	SETW(d0, r16(VDPSetupArray + 2)); /* get command for register #1 */
	w16(VDP_Reg1_val, W(d0));         /* and store it in RAM (for easy display blanking/enabling) */
	w16(Hint_counter_reserve, 0x8A00 + 223); /* H-INT every 224th scanline */
	d0 = 0;

	w32(VDP_control_port, vdpComm(0x0000, VSRAM, WRITE));
	w16(a1, W(d0));
	w16(a1, W(d0));

	w32(VDP_control_port, vdpComm(0x0000, CRAM, WRITE));

	SETW(d7, bytesToWcnt(palette_line_size * 4));
	/* loc_11A0: VDP_ClrCRAM */
	do {
		w16(a1, W(d0));
	} while (dbf(&d7)); /* clear the CRAM */

	w32(Vscroll_Factor, 0);
	w32(unk_F61A, 0);
	u32 saved_d1 = d1;

	dmaFillVRAM(0, 0x0000, 0x10000); /* fill entire VRAM with 0 */

	d1 = saved_d1;
}

/* sub_1208: */
void ClearScreen(void)
{
	stopZ80();

	dmaFillVRAM(0, 0x0000, tiles_to_bytes(2));                           /* Fill first $40 bytes of VRAM with 0 */
	dmaFillVRAM(0, VRAM_Plane_A_Name_Table, VRAM_Plane_Table_Size);      /* Clear Plane A pattern name table */
	dmaFillVRAM(0, VRAM_Plane_B_Name_Table, VRAM_Plane_Table_Size);      /* Clear Plane B pattern name table */

	if (r16(Two_player_mode) != 0)
		dmaFillVRAM(0, VRAM_Plane_A_Name_Table_2P, VRAM_Plane_Table_Size);

	w32(Vscroll_Factor, 0);
	w32(unk_F61A, 0);

	if (fix.clearscreen_overrun) {
		clearRAM(Sprite_Table, Sprite_Table_End);
		clearRAM(Horiz_Scroll_Buf, Horiz_Scroll_Buf + HorizontalScrollBuffer_len);
	} else {
		/* These '+4's shouldn't be here; clearRAM accidentally clears an additional 4 bytes */
		clearRAM(Sprite_Table, Sprite_Table_End + 4);
		clearRAM(Horiz_Scroll_Buf, Horiz_Scroll_Buf + HorizontalScrollBuffer_len + 4);
	}

	startZ80();
}

/* ---------------------------------------------------------------------------
 * Subroutine to transfer a plane map to VRAM
 * ---------------------------------------------------------------------------
 *
 * control register:
 *    CD1 CD0 A13 A12 A11 A10 A09 A08     (D31-D24)
 *    A07 A06 A05 A04 A03 A02 A01 A00     (D23-D16)
 *     ?   ?   ?   ?   ?   ?   ?   ?      (D15-D8)
 *    CD5 CD4 CD3 CD2  ?   ?  A15 A14     (D7-D0)
 *
 *	A00-A15 - address
 *	CD0-CD3 - code
 *	CD4 - 1 if VRAM copy DMA mode. 0 otherwise.
 *	CD5 - DMA operation
 *
 *	Bits CD3-CD0:
 *	0000 - VRAM read
 *	0001 - VRAM write
 *	0011 - CRAM write
 *	0100 - VSRAM read
 *	0101 - VSRAM write
 *	1000 - CRAM read
 *
 * d0 = control register
 * d1 = width
 * d2 = heigth
 * a1 = source address
 */

/* Shared body of the three plane map routines; d4 is the per-line delta. */
static void PlaneMapToVRAM(void)
{
	do {
		w32(a6 + (VDP_control_port - VDP_data_port), d0); /* move d0 to VDP_control_port */
		SETW(d3, W(d1));

		do {
			w16(a6, r16(a1)); /* from source address to destination in VDP */
			a1 += 2;
		} while (dbf(&d3)); /* next tile */

		d0 += d4; /* increase destination address by one line */
	} while (dbf(&d2)); /* next line */
}

/* sub_140E: ShowVDPGraphics: PlaneMapToVRAM: */
void PlaneMapToVRAM_H40(void)
{
	a6 = VDP_data_port;
	d4 = vdpCommDelta(planeLoc(64, 0, 1)); /* $800000 */
	PlaneMapToVRAM();
}

/* ---------------------------------------------------------------------------
 * Alternate subroutine to transfer a plane map to VRAM
 * (used for Special Stage background)
 * ---------------------------------------------------------------------------
 * sub_142E: ShowVDPGraphics2: PlaneMapToVRAM2: */
void PlaneMapToVRAM_H80_SpecialStage(void)
{
	a6 = VDP_data_port;
	d4 = vdpCommDelta(planeLoc(128, 0, 1)); /* $1000000 */
	PlaneMapToVRAM();
}

/* ---------------------------------------------------------------------------
 * Subroutine that does the exact same thing as PlaneMapToVRAM_H80_SpecialStage
 * (this one is used at the Sega screen)
 * ---------------------------------------------------------------------------
 * sub_396E: ShowVDPGraphics3: PlaneMapToVRAM3: */
void PlaneMapToVRAM_H80_Sega(void)
{
	a6 = VDP_data_port;
	d4 = vdpCommDelta(planeLoc(128, 0, 1)); /* $1000000 */
	PlaneMapToVRAM();
}

/* ---------------------------------------------------------------------------
 * Subroutine for queueing VDP commands (seems to only queue transfers to VRAM),
 * to be issued the next time ProcessDMAQueue is called.
 * Can be called a maximum of 18 times before the buffer needs to be cleared
 * by issuing the commands (this subroutine DOES check for overflow)
 * ---------------------------------------------------------------------------
 * sub_144E: DMA_68KtoVRAM: QueueCopyToVRAM: QueueVDPCommand: Add_To_DMA_Queue: */
void QueueDMATransfer(void)
{
	a1 = r32(VDP_Command_Buffer_Slot);
	if (a1 == VDP_Command_Buffer_Slot)
		return; /* return if there's no more room in the buffer */

	/* piece together some VDP commands and store them for later... */
	SETW(d0, 0x9300); /* command to specify DMA transfer length & $00FF */
	SETB(d0, B(d3));
	w16(a1, W(d0)); /* store command */
	a1 += 2;

	SETW(d0, 0x9400); /* command to specify DMA transfer length & $FF00 */
	SETW(d3, W(d3) >> 8);
	SETB(d0, B(d3));
	w16(a1, W(d0)); /* store command */
	a1 += 2;

	SETW(d0, 0x9500); /* command to specify source address & $0001FE */
	d1 >>= 1;
	SETB(d0, B(d1));
	w16(a1, W(d0)); /* store command */
	a1 += 2;

	SETW(d0, 0x9600); /* command to specify source address & $01FE00 */
	d1 >>= 8;
	SETB(d0, B(d1));
	w16(a1, W(d0)); /* store command */
	a1 += 2;

	SETW(d0, 0x9700); /* command to specify source address & $FE0000 */
	d1 >>= 8;
	/* andi.b #$7F,d1: this instruction safely allows source to be in RAM; S3K added this */
	SETB(d0, B(d1));
	w16(a1, W(d0)); /* store command */
	a1 += 2;

	d2 &= 0xFFFF; /* command to specify destination address and begin DMA */
	d2 <<= 2;
	SETW(d2, W(d2) >> 2);
	d2 = d2 << 16 | d2 >> 16;
	d2 |= vdpComm(0x0000, VRAM, DMA); /* set bits to specify VRAM transfer */
	w32(a1, d2); /* store command */
	a1 += 4;

	w32(VDP_Command_Buffer_Slot, a1); /* set the next free slot address */
	if (a1 == VDP_Command_Buffer_Slot)
		return; /* return if there's no more room in the buffer */
	w16(a1, 0); /* put a stop token at the end of the used part of the buffer */
}

/* ---------------------------------------------------------------------------
 * Subroutine for issuing all VDP commands that were queued
 * (by earlier calls to QueueDMATransfer)
 * Resets the queue when it's done
 * ---------------------------------------------------------------------------
 * sub_14AC: CopyToVRAM: IssueVDPCommands: Process_DMA: Process_DMA_Queue: */
void ProcessDMAQueue(void)
{
	a5 = VDP_control_port;
	a1 = VDP_Command_Buffer;
	/* loc_14B6: ProcessDMAQueue_Loop: */
	for (;;) {
		SETW(d0, r16(a1));
		a1 += 2;
		if (W(d0) == 0)
			break; /* branch if we reached a stop token */
		/* issue a set of VDP commands... */
		w16(a5, W(d0));              /* transfer length */
		w16(a5, r16(a1)); a1 += 2;   /* transfer length */
		w16(a5, r16(a1)); a1 += 2;   /* source address */
		w16(a5, r16(a1)); a1 += 2;   /* source address */
		w16(a5, r16(a1)); a1 += 2;   /* source address */
		w16(a5, r16(a1)); a1 += 2;   /* destination */
		w16(a5, r16(a1)); a1 += 2;   /* destination */
		if (a1 == VDP_Command_Buffer_Slot)
			break; /* loop if we haven't reached the end of the buffer */
	}
	/* loc_14CE: ProcessDMAQueue_Done: */
	w16(VDP_Command_Buffer, 0);
	w32(VDP_Command_Buffer_Slot, VDP_Command_Buffer);
}

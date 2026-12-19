/*
 * Object AD - Clucker's base from WFZ.
 * s2.asm: ObjAD (Sprite_3941C), ObjAD_Init, ObjAD_Main.
 */
#include "s2.h"

void ObjAD(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3942A: ObjAD_Index */
	SETW(d1, r16(ObjAD_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjAD_Init(); break;
	case 2: ObjAD_Main(); break;
	default: not_yet_fatal("ObjAD: routine outside ObjAD_Index");
	}
}

/* loc_3942E: */
void ObjAD_Init(void)
{
	LoadSubObject();
	w8(a0 + mapping_frame, 0xC);
}

/* loc_3943A: */
void ObjAD_Main(void)
{
	SETW(d1, 0x1B);
	SETW(d2, 8);
	SETW(d3, 8);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	MarkObjGone();
}

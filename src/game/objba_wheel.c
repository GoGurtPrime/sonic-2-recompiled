/*
 * Object BA - Wheel from WFZ.
 * s2.asm: ObjBA (Sprite_3BB4C), ObjBA_Init, ObjBA_Main.
 */
#include "s2.h"

void ObjBA_Init(void);
void ObjBA_Main(void);

/* Sprite_3BB4C: */
void ObjBA(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3BB5A: ObjBA_Index */
	SETW(d1, r16(ObjBA_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjBA_Init(); break;
	case 0x2: ObjBA_Main(); break;
	default:  not_yet_fatal("ObjBA: routine outside ObjBA_Index");
	}
}

/* BranchTo7_LoadSubObject */
void ObjBA_Init(void)
{
	LoadSubObject();
}

/* BranchTo14_JmpTo39_MarkObjGone */
void ObjBA_Main(void)
{
	MarkObjGone();
}

/*
 * Object AB - Removed object (unknown, unused).
 * s2.asm: ObjAB (Sprite_390A2), ObjAB_Init, ObjAB_Main.
 */
#include "s2.h"

void ObjAB(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_390B0: ObjAB_Index */
	SETW(d1, r16(ObjAB_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjAB_Init(); break;
	case 2: ObjAB_Main(); break;
	default: not_yet_fatal("ObjAB: routine outside ObjAB_Index");
	}
}

/* BranchTo4_LoadSubObject */
void ObjAB_Init(void)
{
	LoadSubObject();
}

/* BranchTo10_JmpTo39_MarkObjGone */
void ObjAB_Main(void)
{
	MarkObjGone();
}

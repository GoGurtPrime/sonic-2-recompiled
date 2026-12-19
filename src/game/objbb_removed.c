/*
 * Object BB - Removed object (unknown, unused).
 * s2.asm: ObjBB (Sprite_3BB7C), ObjBB_Init, ObjBB_Main.
 */
#include "s2.h"

void ObjBB_Init(void);
void ObjBB_Main(void);

/* Sprite_3BB7C: */
void ObjBB(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3BB8A: ObjBB_Index */
	SETW(d1, r16(ObjBB_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjBB_Init(); break;
	case 0x2: ObjBB_Main(); break;
	default:  not_yet_fatal("ObjBB: routine outside ObjBB_Index");
	}
}

/* BranchTo8_LoadSubObject */
void ObjBB_Init(void)
{
	LoadSubObject();
}

/* BranchTo15_JmpTo39_MarkObjGone */
void ObjBB_Main(void)
{
	MarkObjGone();
}

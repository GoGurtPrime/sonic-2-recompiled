/*
 * Object BF - Rotaty-stick badnik from WFZ.
 * s2.asm: ObjBF (Sprite_3BEAA), ObjBF_Init, ObjBF_Animate.
 */
#include "s2.h"

void ObjBF_Init(void);
void ObjBF_Animate(void);

/* Sprite_3BEAA: */
void ObjBF(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3BEB8: ObjBF_Index */
	SETW(d1, r16(ObjBF_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjBF_Init(); break;
	case 0x2: ObjBF_Animate(); break;
	default:  not_yet_fatal("ObjBF: routine outside ObjBF_Index");
	}
}

/* BranchTo9_LoadSubObject */
void ObjBF_Init(void)
{
	LoadSubObject();
}

/* loc_3BEC0: */
void ObjBF_Animate(void)
{
	a1 = Ani_objBF;
	AnimateSprite();
	MarkObjGone();
}

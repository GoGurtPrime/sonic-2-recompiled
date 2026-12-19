/*
 * Object B7 - Unused huge vertical laser from WFZ.
 * s2.asm: ObjB7 (Sprite_3B8A6), ObjB7_Init, ObjB7_Main.
 */
#include "s2.h"

void ObjB7_Init(void);
void ObjB7_Main(void);

/* Sprite_3B8A6: */
void ObjB7(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3B8B4: ObjB7_Index */
	SETW(d1, r16(ObjB7_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjB7_Init(); break;
	case 0x2: ObjB7_Main(); break;
	default:  not_yet_fatal("ObjB7: routine outside ObjB7_Index");
	}
}

/* loc_3B8B8: */
void ObjB7_Init(void)
{
	LoadSubObject();
	w8(a0 + objoff_2A, 0x20);
}

/* loc_3B8C4: */
void ObjB7_Main(void)
{
	u8 old;

	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if (r8(a0 + objoff_2A) == 0) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	old = r8(a0 + objoff_2B);
	w8(a0 + objoff_2B, old ^ 1);
	if (!(old & 1))
		return; /* return_37A48 */
	MarkObjGone();
}

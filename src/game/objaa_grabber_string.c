/*
 * Object AA - The thin white string a Grabber hangs from.
 * s2.asm: ObjAA (Sprite_39066), ObjAA_Init, ObjAA_Main.
 */
#include "s2.h"

void ObjAA(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_39074: ObjAA_Index */
	SETW(d1, r16(ObjAA_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjAA_Init(); break;
	case 2: ObjAA_Main(); break;
	default: not_yet_fatal("ObjAA: routine outside ObjAA_Index");
	}
}

/* loc_39078: */
void ObjAA_Init(void)
{
	LoadSubObject();
	w16(a0 + y_pos, r16(a0 + y_pos) - 8);
}

/* loc_39082: */
void ObjAA_Main(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (r8(a1 + id) != ObjID_Grabber) { /* compare to objA7 (grabber badnik) */
		DeleteObject();
		return;
	}
	SETW(d0, r16(a1 + y_pos));
	SETW(d0, W(d0) - r16(a0 + y_pos));
	if ((s16)W(d0) >= 0) {
		SETW(d0, W(d0) >> 4);
		w8(a0 + mapping_frame, B(d0));
	}
	DisplaySprite();
}

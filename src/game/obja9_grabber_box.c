/*
 * Object A9 - The little hanger box thing a Grabber's string comes out of.
 * s2.asm: ObjA9 (Sprite_39032), ObjA9_Init, ObjA9_Main.
 */
#include "s2.h"

void ObjA9(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_39040: ObjA9_Index */
	SETW(d1, r16(ObjA9_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjA9_Init(); break;
	case 2: ObjA9_Main(); break;
	default: not_yet_fatal("ObjA9: routine outside ObjA9_Index");
	}
}

/* loc_39044: */
void ObjA9_Init(void)
{
	LoadSubObject();
	w8(a0 + mapping_frame, 2);
	w16(a0 + y_pos, r16(a0 + y_pos) - 0xC);
}

/* loc_39056: */
void ObjA9_Main(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (r8(a1 + id) != ObjID_Grabber) { /* compare to objA7 (grabber badnik) */
		DeleteObject();
		return;
	}
	DisplaySprite();
}

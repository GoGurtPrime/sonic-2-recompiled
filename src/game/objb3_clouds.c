/*
 * Object B3 - Clouds (placeable object) from SCZ.
 * s2.asm: ObjB3 (Sprite_3B2DE), ObjB3_Init, ObjB3_Main.
 */
#include "s2.h"

void ObjB3_Init(void);
void ObjB3_Main(void);

/* Sprite_3B2DE: */
void ObjB3(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3B2EC: ObjB3_Index */
	SETW(d1, r16(ObjB3_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjB3_Init(); break;
	case 0x2: ObjB3_Main(); break;
	default:  not_yet_fatal("ObjB3: routine outside ObjB3_Index");
	}
}

/* loc_3B2F0: */
void ObjB3_Init(void)
{
	LoadSubObject();
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETB(d0, B(d0) - 0x5E);
	w16(a0 + x_vel, r16(word_3B30C + EXT16(W(d0))));
	SETW(d0, W(d0) >> 1);
	w8(a0 + mapping_frame, B(d0));
}

/* loc_3B312: */
void ObjB3_Main(void)
{
	ObjectMove();
	SETW(d0, r16(Tornado_Velocity_X));
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	Obj_DeleteBehindScreen();
}

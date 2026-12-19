/*
 * Object BC - Fire coming out of Robotnik's ship in WFZ.
 * s2.asm: ObjBC (Sprite_3BBBC), ObjBC_Init, ObjBC_Main.
 */
#include "s2.h"

void ObjBC_Init(void);
void ObjBC_Main(void);

/* Sprite_3BBBC: */
void ObjBC(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3BBCA: ObjBC_Index */
	SETW(d1, r16(ObjBC_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjBC_Init(); break;
	case 0x2: ObjBC_Main(); break;
	default:  not_yet_fatal("ObjBC: routine outside ObjBC_Index");
	}
}

/* loc_3BBCE: */
void ObjBC_Init(void)
{
	LoadSubObject();
	w16(a0 + objoff_2C, r16(a0 + x_pos));
}

/* loc_3BBDA: */
void ObjBC_Main(void)
{
	u8 old;

	SETW(d0, r16(a0 + objoff_2C));
	SETW(d1, r16(Camera_BG_X_offset));
	if (W(d1) >= 0x380) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	SETW(d0, W(d0) + W(d1));
	w16(a0 + x_pos, W(d0));
	old = r8(a0 + objoff_2A);
	w8(a0 + objoff_2A, old ^ 1);
	if (!(old & 1))
		return; /* return_37A48 */
	DisplaySprite();
}

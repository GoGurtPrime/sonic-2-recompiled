/*
 * Object B9 - Laser from WFZ that shoots down the Tornado.
 * s2.asm: ObjB9 (Sprite_3BABA), ObjB9_Init, loc_3BAD2, loc_3BAF0, loc_3BAF8.
 */
#include "s2.h"

#ifndef signextendB
#define signextendB(v) ((u32)(s32)(s8)(v))
#endif

void ObjB9_Init(void);
void loc_3BAD2(void);
void loc_3BAF0(void);
void loc_3BAF8(void);

/* Sprite_3BABA: */
void ObjB9(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3BAC8: ObjB9_Index */
	SETW(d1, r16(ObjB9_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjB9_Init(); break;
	case 0x2: loc_3BAD2(); break;
	case 0x4: loc_3BAF0(); break;
	default:  not_yet_fatal("ObjB9: routine outside ObjB9_Index");
	}
}

/* BranchTo6_LoadSubObject */
void ObjB9_Init(void)
{
	LoadSubObject();
}

void loc_3BAD2(void)
{
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		loc_3BAF8();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + x_vel, (u16)-0x1000);
	d0 = signextendB(SndID_LargeLaser);
	PlaySound();
	loc_3BAF8();
}

void loc_3BAF0(void)
{
	ObjectMove();
	loc_3BAF8();
}

void loc_3BAF8(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d1, r16(Camera_X_pos));
	SETW(d1, W(d1) - 0x40);
	if ((s16)W(d0) < (s16)W(d1)) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	DisplaySprite();
}

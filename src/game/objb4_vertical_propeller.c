/*
 * Object B4 - Vertical propeller from WFZ.
 * s2.asm: ObjB4 (Sprite_3B36A), ObjB4_Init, ObjB4_Main.
 */
#include "s2.h"

#ifndef signextendB
#define signextendB(v) ((u32)(s32)(s8)(v))
#endif

void ObjB4_Init(void);
void ObjB4_Main(void);

/* Sprite_3B36A: */
void ObjB4(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3B378: ObjB4_Index */
	SETW(d1, r16(ObjB4_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjB4_Init(); break;
	case 0x2: ObjB4_Main(); break;
	default:  not_yet_fatal("ObjB4: routine outside ObjB4_Index");
	}
}

/* loc_3B37C: */
void ObjB4_Init(void)
{
	u8 old;

	LoadSubObject();
	old = r8(a0 + render_flags);
	w8(a0 + render_flags, old & ~(1 << render_flags_y_flip));
	if (old & (1 << render_flags_y_flip))
		w8(a0 + collision_flags, 0);
}

/* loc_3B38E: */
void ObjB4_Main(void)
{
	a1 = Ani_objB4;
	AnimateSprite();
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 0x1F);
	if (B(d0) == 0) {
		d0 = signextendB(SndID_Helicopter);
		PlaySoundLocal();
	}
	MarkObjGone();
}

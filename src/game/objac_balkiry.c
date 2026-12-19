/*
 * Object AC - Balkiry (jet badnik) from SCZ.
 * s2.asm: ObjAC (Sprite_3937A), ObjAC_Init, ObjAC_Main.
 */
#include "s2.h"

void ObjAC(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_39388: ObjAC_Index */
	SETW(d1, r16(ObjAC_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjAC_Init(); break;
	case 2: ObjAC_Main(); break;
	default: not_yet_fatal("ObjAC: routine outside ObjAC_Index");
	}
}

/* loc_3938C: */
void ObjAC_Init(void)
{
	LoadSubObject();
	w8(a0 + mapping_frame, 1);
	w16(a0 + x_vel, (u16)-0x300);
	/* bclr #render_flags.y_flip,render_flags(a0) */
	bool was_set = (r8(a0 + render_flags) >> render_flags_y_flip) & 1;
	w8(a0 + render_flags, (u8)(r8(a0 + render_flags) & ~(1u << render_flags_y_flip)));
	if (was_set)
		w16(a0 + x_vel, (u16)-0x500);
	a1 = Ani_obj9C;
	w32(a0 + objoff_2E, a1);
	loc_37ABE();
}

/* loc_393B6: */
void ObjAC_Main(void)
{
	ObjectMove();
	loc_36776();
	Obj_DeleteBehindScreen();
}

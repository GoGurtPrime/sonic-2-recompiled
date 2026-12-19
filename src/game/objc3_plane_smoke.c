/*
 * Object C3,C4 - Plane's smoke from WFZ (ObjC4 = ObjC3).
 * s2.asm: ObjC3 (Sprite_3C3D6) .. ObjC3_Main.
 */
#include "s2.h"

/* Sprite_3C3D6: */
void ObjC3(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjC3_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC3_Init(); break;
	case 2: ObjC3_Main(); break;
	default: not_yet_fatal("ObjC3: routine outside ObjC3_Index");
	}
}

/* loc_3C3E8: */
void ObjC3_Init(void)
{
	LoadSubObject();
	w8(a0 + anim_frame_duration, 7);
	RandomNumber();
	SETW(d0, r16(RNG_seed));
	SETW(d0, W(d0) & 0x1C);
	w16(a0 + x_pos, r16(a0 + x_pos) - W(d0));
	w16(a0 + y_pos, r16(a0 + y_pos) + 0x10);
	w16(a0 + y_vel, -0x100);
	w16(a0 + x_vel, -0x100);
}

/* loc_3C416: */
void ObjC3_Main(void)
{
	ObjectMove();
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) < 0) {
		w8(a0 + anim_frame_duration, 7);
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
		if (r8(a0 + mapping_frame) == 5) {
			DeleteObject();
			return;
		}
	}
	DisplaySprite();
}

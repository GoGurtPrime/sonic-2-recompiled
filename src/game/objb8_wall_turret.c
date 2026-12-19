/*
 * Object B8 - Wall turret from WFZ.
 * s2.asm: ObjB8 (Sprite_3B968), ObjB8_Init, loc_3B980, loc_3B9AA, loc_3B9D8.
 */
#include "s2.h"

void ObjB8_Init(void);
void loc_3B980(void);
void loc_3B9AA(void);
void loc_3B9D8(void);

/* Sprite_3B968: */
void ObjB8(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3B976: ObjB8_Index */
	SETW(d1, r16(ObjB8_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjB8_Init(); break;
	case 0x2: loc_3B980(); break;
	case 0x4: loc_3B9AA(); break;
	default:  not_yet_fatal("ObjB8: routine outside ObjB8_Index");
	}
}

/* BranchTo5_LoadSubObject */
void ObjB8_Init(void)
{
	LoadSubObject();
}

void loc_3B980(void)
{
	if (r8(a0 + render_flags) & (1 << render_flags_on_screen)) {
		Obj_GetOrientationToPlayer();
		if (W(d1) != 0) {
			SETW(d2, W(d2) + 0x60);
			if (W(d2) < 0xC0) {
				w8(a0 + routine, r8(a0 + routine) + 2);
				w16(a0 + objoff_2A, 2);
				MarkObjGone();
				return;
			}
		}
	}
	MarkObjGone();
}

void loc_3B9AA(void)
{
	Obj_GetOrientationToPlayer();
	d6 = 0;
	SETW(d2, W(d2) + 0x20);
	if (!(W(d2) < 0x40)) {
		SETW(d6, W(d0));
		SETW(d6, W(d6) >> 1);
		SETW(d6, W(d6) + 1);
	}
	/* loc_3B9C0: */
	w8(a0 + mapping_frame, B(d6));
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if (r16(a0 + objoff_2A) == 0) {
		w16(a0 + objoff_2A, 0x60);
		loc_3B9D8();
	}
	MarkObjGone();
}

void loc_3B9D8(void)
{
	if (!AllocateObjectAfterCurrent())
		return;
	w8(a1 + id, ObjID_Projectile); /* load obj98 */
	w8(a1 + mapping_frame, 3);
	w8(a1 + subtype, 0x8E); /* <== ObjB8_SubObjData2 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	a2 = ADDR_Obj98_WallTurretShotMove;
	w32(a1 + objoff_2A, a2);
	d0 = 0;
	SETB(d0, r8(a0 + mapping_frame));
	SETW(d0, W(d0) << 2);
	a2 = byte_3BA2A + EXT16(W(d0));
	SETB(d0, r8(a2));
	a2 += 1;
	SETW(d0, EXT8(B(d0)));
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0));
	SETB(d0, r8(a2));
	a2 += 1;
	SETW(d0, EXT8(B(d0)));
	w16(a1 + y_pos, r16(a1 + y_pos) + W(d0));
	w8(a1 + x_vel, r8(a2));
	a2 += 1;
	w8(a1 + y_vel, r8(a2));
	a2 += 1;
}

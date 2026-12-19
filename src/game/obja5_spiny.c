/*
 * Object A5 - Spiny (crawling badnik) and Object A6 - Spiny (on wall),
 * from CPZ.
 * s2.asm: ObjA5 (Sprite_38AEA) .. loc_38C6E.
 */
#include "s2.h"

/* Sprite_38AEA: */
void ObjA5(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjA5_Index + EXT16(W(d0))));
	/* off_38AF8: ObjA5_Index */
	switch (W(d0)) {
	case 0: ObjA5_Init(); break;
	case 2: loc_38B10(); break;
	case 4: loc_38B62(); break;
	default: not_yet_fatal("ObjA5: routine outside ObjA5_Index");
	}
}

/* loc_38AFE: */
void ObjA5_Init(void)
{
	LoadSubObject();
	w16(a0 + x_vel, (u16)-0x40);
	w16(a0 + objoff_2A, 0x80);
}

void loc_38B10(void)
{
	if (r8(a0 + objoff_2B) != 0) {
		w8(a0 + objoff_2B, r8(a0 + objoff_2B) - 1);
		goto loc_38B2C;
	}
	/* loc_38B1E: */
	Obj_GetOrientationToPlayer();
	SETW(d2, W(d2) + 0x60);
	if (W(d2) < 0xC0) {
		/* loc_38B4E: */
		w8(a0 + routine, r8(a0 + routine) + 2);
		w8(a0 + objoff_2B, 0x28);
		w8(a0 + mapping_frame, 2);
		MarkObjGone(); /* JmpTo39_MarkObjGone */
		return;
	}

loc_38B2C:
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if (r8(a0 + objoff_2A) == 0) {
		w16(a0 + objoff_2A, 0x80);
		w16(a0 + x_vel, (u16)-r16(a0 + x_vel));
	}
	/* loc_38B3C: */
	ObjectMove(); /* JmpTo26_ObjectMove */
	a1 = Ani_objA5;
	AnimateSprite(); /* JmpTo25_AnimateSprite */
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_38B62(void)
{
	w8(a0 + objoff_2B, r8(a0 + objoff_2B) - 1);
	if ((s8)r8(a0 + objoff_2B) < 0) {
		/* loc_38B78: */
		w8(a0 + routine, r8(a0 + routine) - 2);
		w8(a0 + objoff_2B, 0x40);
		MarkObjGone(); /* JmpTo39_MarkObjGone */
		return;
	}
	if (r8(a0 + objoff_2B) == 0x14)
		loc_38C22();
	/* + */
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

/* ----------------------------------------------------------------------------
 * Object A6 - Spiny (on wall) from CPZ
 * ----------------------------------------------------------------------------
 * Sprite_38B86: */
void ObjA6(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjA6_Index + EXT16(W(d0))));
	/* off_38B94: ObjA6_Index */
	switch (W(d0)) {
	case 0: ObjA6_Init(); break;
	case 2: loc_38BAC(); break;
	case 4: loc_38BFE(); break;
	default: not_yet_fatal("ObjA6: routine outside ObjA6_Index");
	}
}

/* loc_38B9A: */
void ObjA6_Init(void)
{
	LoadSubObject();
	w16(a0 + y_vel, (u16)-0x40);
	w16(a0 + objoff_2A, 0x80);
}

void loc_38BAC(void)
{
	if (r8(a0 + objoff_2B) != 0) {
		w8(a0 + objoff_2B, r8(a0 + objoff_2B) - 1);
		goto loc_38BC8;
	}
	/* loc_38BBA: */
	Obj_GetOrientationToPlayer();
	SETW(d2, W(d2) + 0x60);
	if (W(d2) < 0xC0) {
		/* loc_38BEA: */
		w8(a0 + routine, r8(a0 + routine) + 2);
		w8(a0 + objoff_2B, 0x28);
		w8(a0 + mapping_frame, 5);
		MarkObjGone(); /* JmpTo39_MarkObjGone */
		return;
	}

loc_38BC8:
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if (r8(a0 + objoff_2A) == 0) {
		w16(a0 + objoff_2A, 0x80);
		w16(a0 + y_vel, (u16)-r16(a0 + y_vel));
	}
	/* + */
	ObjectMove(); /* JmpTo26_ObjectMove */
	a1 = Ani_objA6;
	AnimateSprite(); /* JmpTo25_AnimateSprite */
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_38BFE(void)
{
	w8(a0 + objoff_2B, r8(a0 + objoff_2B) - 1);
	if ((s8)r8(a0 + objoff_2B) < 0) {
		/* loc_38C14: */
		w8(a0 + routine, r8(a0 + routine) - 2);
		w8(a0 + objoff_2B, 0x40);
		MarkObjGone(); /* JmpTo39_MarkObjGone */
		return;
	}
	if (r8(a0 + objoff_2B) == 0x14)
		loc_38C6E();
	/* + */
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_38C22(void)
{
	if (!AllocateObjectAfterCurrent()) /* JmpTo25_AllocateObjectAfterCurrent */
		return;
	w8(a1 + id, ObjID_Projectile); /* load obj98 */
	w8(a1 + mapping_frame, 6);
	w8(a1 + subtype, 0x34); /* <== ObjA6_SubObjData */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + y_vel, (u16)-0x300);
	SETW(d1, 0x100);
	a2 = MainCharacter; /* a2=character */
	SETW(d0, r16(a0 + x_pos));
	if (!(W(d0) < r16(a2 + x_pos)))
		SETW(d1, -W(d1));
	/* + */
	w16(a1 + x_vel, W(d1));
	a2 = ADDR_Obj98_SpinyShotFall;
	w32(a1 + objoff_2A, a2);
}

void loc_38C6E(void)
{
	if (!AllocateObjectAfterCurrent()) /* JmpTo25_AllocateObjectAfterCurrent */
		return;
	w8(a1 + id, ObjID_Projectile); /* load obj98 */
	w8(a1 + mapping_frame, 6);
	w8(a1 + subtype, 0x34); /* <== ObjA6_SubObjData */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	SETW(d1, 0x300);
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
		SETW(d1, -W(d1));
	/* + */
	w16(a1 + x_vel, W(d1));
	a2 = ADDR_Obj98_SpinyShotFall;
	w32(a1 + objoff_2A, a2);
}

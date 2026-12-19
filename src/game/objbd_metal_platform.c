/*
 * Object BD - Ascending/descending metal platforms from WFZ.
 * s2.asm: ObjBD (Sprite_3BC1C) .. loc_3BCF8.
 */
#include "s2.h"

/* FIX: objbd_delete_then_markobjgone - loc_3BCD6 deletes the platform, then loc_3BC50 still calls MarkObjGone on the freed slot */

void ObjBD_Init(void);
void loc_3BC3C(void);
void loc_3BC50(void);
void loc_3BC6C(void);
void loc_3BC92(void);
void loc_3BCAC(void);
void loc_3BCB6(void);
void loc_3BCC0(void);
void loc_3BCCC(void);
bool loc_3BCD6(void);
void loc_3BCDE(void);
void loc_3BCF8(void);

/* Sprite_3BC1C: */
void ObjBD(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3BC2A: ObjBD_Index */
	SETW(d1, r16(ObjBD_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjBD_Init(); break;
	case 0x2: loc_3BC3C(); break;
	case 0x4: loc_3BC50(); break;
	default:  not_yet_fatal("ObjBD: routine outside ObjBD_Index");
	}
}

/* loc_3BC30: */
void ObjBD_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + objoff_2A, 1);
}

void loc_3BC3C(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if (r16(a0 + objoff_2A) == 0) {
		w16(a0 + objoff_2A, 0x40);
		loc_3BCF8();
	}
	MarkObjGone3();
}

void loc_3BC50(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3BC62 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_3BC6C(); break;
	case 0x2: loc_3BCAC(); break;
	case 0x4: loc_3BCB6(); break;
	case 0x6: loc_3BCCC(); break;
	case 0x8:
		if (loc_3BCD6())
			return;
		break;
	default:  not_yet_fatal("ObjBD: routine_secondary outside off_3BC62");
	}
	MarkObjGone();
}

void loc_3BC6C(void)
{
	LoadSubObject();
	w8(a0 + mapping_frame, 2);
	w8(a0 + routine, r8(a0 + routine) - 2);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0xC7);
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
		w16(a0 + objoff_2A, 0x1C7);
	loc_3BC92();
}

void loc_3BC92(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETB(d0, B(d0) - 0x7E);
	w8(a0 + subtype, B(d0));
	w16(a0 + y_vel, r16(word_3BCA8 + EXT16(W(d0))));
}

void loc_3BCAC(void)
{
	a1 = Ani_objBD;
	AnimateSprite();
}

void loc_3BCB6(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		loc_3BCC0();
		return;
	}
	loc_3BCDE();
}

void loc_3BCC0(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim, 1);
}

void loc_3BCCC(void)
{
	a1 = Ani_objBD;
	AnimateSprite();
}

/* Returns true when the caller must return too (the fixBugs stack pop). */
bool loc_3BCD6(void)
{
	loc_3B7BC();
	if (fix.objbd_delete_then_markobjgone) {
		/* 'DeleteObject' is called here, but then 'loc_3BC50' calls 'MarkObjGone' afterwards.
		 * This can result in either the object being queued for display with 'DisplaySprite',
		 * or the object being deleted again with yet another call to 'DeleteObject'.
		 * To prevent this, just meddle with the stack to prevent returning to 'loc_3BC50', like this: */
		DeleteObject(); /* JmpTo65_DeleteObject */
		return true;
	}
	DeleteObject(); /* JmpTo65_DeleteObject */
	return false;
}

void loc_3BCDE(void)
{
	u16 saved_x = r16(a0 + x_pos);
	ObjectMove();
	SETW(d1, 0x23);
	SETW(d2, 4);
	SETW(d3, 5);
	SETW(d4, saved_x);
	PlatformObject();
}

void loc_3BCF8(void)
{
	if (!AllocateObjectAfterCurrent())
		return;
	w8(a1 + id, ObjID_SmallMetalPform); /* load objBD */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w8(a1 + routine, 4);
	w8(a1 + subtype, r8(a0 + subtype));
	w8(a1 + render_flags, r8(a0 + render_flags));
}

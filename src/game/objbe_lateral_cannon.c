/*
 * Object BE - Lateral cannon (temporary platform that pops in/out) from WFZ.
 * s2.asm: ObjBE (Sprite_3BD7A) .. loc_3BE04.
 */
#include "s2.h"

void ObjBE_Init(void);
void loc_3BDA2(void);
void loc_3BDC6(void);
void loc_3BDD4(void);
void loc_3BDF4(void);
void loc_3BE04(void);

/* Sprite_3BD7A: */
void ObjBE(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3BD88: ObjBE_Index */
	SETW(d1, r16(ObjBE_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjBE_Init(); break;
	case 0x2: loc_3BDA2(); break;
	case 0x4: loc_3BDC6(); break;
	case 0x6: loc_3BDD4(); break;
	case 0x8: loc_3BDC6(); break;
	case 0xA: loc_3BDF4(); break;
	default:  not_yet_fatal("ObjBE: routine outside ObjBE_Index");
	}
}

/* loc_3BD94: */
void ObjBE_Init(void)
{
	d0 = 0;
	SETB(d0, 0x41 << 1);
	LoadSubObject_Part2();
	loc_3B77E();
}

void loc_3BDA2(void)
{
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 0xF0);
	if (B(d0) != r8(a0 + subtype)) {
		MarkObjGone();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + anim, 0);
	w16(a0 + objoff_2A, 0xA0);
	MarkObjGone();
}

void loc_3BDC6(void)
{
	a1 = Ani_objBE;
	AnimateSprite();
	MarkObjGone();
}

void loc_3BDD4(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if (r16(a0 + objoff_2A) != 0) {
		loc_3BE04();
		MarkObjGone();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + anim, 1);
	loc_3B7BC();
	MarkObjGone();
}

void loc_3BDF4(void)
{
	w8(a0 + routine, 2);
	w16(a0 + objoff_2A, 0x40);
	MarkObjGone();
}

void loc_3BE04(void)
{
	u16 saved_x;

	SETB(d0, r8(a0 + mapping_frame));
	if (B(d0) != 3 && B(d0) != 4) {
		loc_3B7BC();
		return;
	}
	saved_x = r16(a0 + x_pos);
	SETW(d1, 0x23);
	SETW(d2, 0x18);
	SETW(d3, 0x19);
	SETW(d4, saved_x);
	PlatformObject();
}

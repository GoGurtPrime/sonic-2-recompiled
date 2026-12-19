/*
 * Object A4 - Asteron (exploding starfish badnik) from MTZ.
 * s2.asm: ObjA4 (Sprite_3899C) .. loc_38A58.
 */
#include "s2.h"

/* Sprite_3899C: */
void ObjA4(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjA4_Index + EXT16(W(d0))));
	/* off_389AA: ObjA4_Index */
	switch (W(d0)) {
	case 0: ObjA4_Init(); break;
	case 2: loc_389B6(); break;
	case 4: loc_389DA(); break;
	case 6: loc_38A2C(); break;
	default: not_yet_fatal("ObjA4: routine outside ObjA4_Index");
	}
}

/* BranchTo3_LoadSubObject */
void ObjA4_Init(void)
{
	LoadSubObject();
}

void loc_389B6(void)
{
	Obj_GetOrientationToPlayer();
	SETW(d2, W(d2) + 0x60);
	if (W(d2) >= 0xC0) {
		BranchTo6_JmpTo39_MarkObjGone();
		return;
	}
	SETW(d3, W(d3) + 0x40);
	if (W(d3) < 0x80) {
		loc_389D2();
		return;
	}
	BranchTo6_JmpTo39_MarkObjGone();
}

void BranchTo6_JmpTo39_MarkObjGone(void)
{
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_389D2(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_389DA(void)
{
	Obj_GetOrientationToPlayer();
	if ((s16)W(d2) < 0) /* abs.w d2 */
		SETW(d2, -W(d2));
	if (W(d2) < 0x10)
		goto loc_389FA;
	if (W(d2) >= 0x60)
		goto loc_389FA;
	w16(a0 + x_vel, r16(word_38A1A + EXT16(W(d0))));
	loc_38A1E();

loc_389FA:
	if ((s16)W(d3) < 0) /* abs.w d3 */
		SETW(d3, -W(d3));
	if (W(d3) < 0x10) {
		BranchTo7_JmpTo39_MarkObjGone();
		return;
	}
	if (W(d3) >= 0x60) {
		BranchTo7_JmpTo39_MarkObjGone();
		return;
	}
	w16(a0 + y_vel, r16(word_38A1A + EXT16(W(d1))));
	loc_38A1E();
	BranchTo7_JmpTo39_MarkObjGone();
}

void BranchTo7_JmpTo39_MarkObjGone(void)
{
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_38A1E(void)
{
	w8(a0 + routine, 6);
	w8(a0 + objoff_2A, 0x40);
}

void loc_38A2C(void)
{
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if ((s8)r8(a0 + objoff_2A) >= 0) {
		ObjectMove(); /* JmpTo26_ObjectMove */
		a1 = Ani_objA4;
		AnimateSprite(); /* JmpTo25_AnimateSprite */
		MarkObjGone(); /* JmpTo39_MarkObjGone */
		return;
	}
	/* loc_38A44: */
	w8(a0 + id, ObjID_Explosion); /* load 0bj27 */
	w8(a0 + routine, 2);
	loc_38A58();
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_38A58(void)
{
	SETB(d2, 0x30);
	d6 = word_38A68_counter;
	a2 = word_38A68;
	Obj_CreateProjectiles();
}

/*
 * Object 99 - Nebula (bomb-dropping badnik) from Sky Chase Zone.
 * s2.asm: Obj99 .. loc_37850 (return_37886).
 */
#include "s2.h"

void Obj99(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj99_Index + EXT16(W(d0))));
	/* off_377D6: Obj99_Index */
	switch (W(d0)) {
	case 0: Obj99_Init(); break;
	case 2: loc_377E8(); break;
	case 4: loc_3781C(); break;
	default: not_yet_fatal("Obj99: routine outside Obj99_Index");
	}
}

/* loc_377DC: */
void Obj99_Init(void)
{
	LoadSubObject();
	w16(a0 + x_vel, (u16)-0xC0);
}

void loc_377E8(void)
{
	Obj_GetOrientationToPlayer();
	if (W(d0) != 0)
		goto loc_377FA;
	if (W(d2) >= 0x80)
		goto loc_377FA;
	loc_37810();

loc_377FA:
	ObjectMove(); /* JmpTo26_ObjectMove */
	loc_36776();
	a1 = Ani_obj99;
	AnimateSprite(); /* JmpTo25_AnimateSprite */
	Obj_DeleteBehindScreen();
}

void loc_37810(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + y_vel, (u16)-0xA0);
}

void loc_3781C(void)
{
	if (r8(a0 + objoff_2A) != 0)
		goto loc_37834;
	Obj_GetOrientationToPlayer();
	SETW(d2, W(d2) + 8);
	if (W(d2) >= 0x10)
		goto loc_37834;
	loc_37850();

loc_37834:
	w16(a0 + y_vel, r16(a0 + y_vel) + 1);
	ObjectMove(); /* JmpTo26_ObjectMove */
	loc_36776();
	a1 = Ani_obj99;
	AnimateSprite(); /* JmpTo25_AnimateSprite */
	Obj_DeleteBehindScreen();
}

void loc_37850(void)
{
	w8(a0 + objoff_2A, 0xFF);
	if (!AllocateObjectAfterCurrent()) /* JmpTo25_AllocateObjectAfterCurrent */
		return; /* return_37886 */
	w8(a1 + id, ObjID_Projectile); /* load obj98 */
	w8(a1 + mapping_frame, 4);
	w8(a1 + subtype, 0x14); /* <== Obj99_SubObjData */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) + 0x18);
	a2 = ADDR_Obj98_NebulaBombFall;
	w32(a1 + objoff_2A, a2);
	/* return_37886: */
}

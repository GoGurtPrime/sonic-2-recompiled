/*
 * Object AE - Clucker (chicken badnik) from WFZ.
 * s2.asm: ObjAE (Sprite_39452), ObjAE_Init, loc_39488, loc_394A2, loc_394D2,
 * loc_394E0, loc_39508, loc_39516, loc_39526.
 */
#include "s2.h"

/* bset #n,offset(aN): byte operation on memory */
static void bset_mem(u32 addr, unsigned n) { w8(addr, (u8)(r8(addr) | (1u << (n & 7)))); }

void ObjAE(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_39460: ObjAE_Index */
	SETW(d1, r16(ObjAE_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjAE_Init(); break;
	case 0x2: loc_39488(); break;
	case 0x4: loc_394A2(); break;
	case 0x6: loc_394D2(); break;
	case 0x8: loc_394E0(); break;
	case 0xA: loc_39508(); break;
	case 0xC: loc_39516(); break;
	default: not_yet_fatal("ObjAE: routine outside ObjAE_Index");
	}
}

/* loc_3946E: */
void ObjAE_Init(void)
{
	LoadSubObject();
	w8(a0 + mapping_frame, 0x15);
	if ((r8(a0 + render_flags) >> render_flags_x_flip) & 1)
		bset_mem(a0 + status, status_npc_x_flip);
}

void loc_39488(void)
{
	Obj_GetOrientationToPlayer();
	SETW(d2, W(d2) + 0x80);
	if (W(d2) < 0x100)
		w8(a0 + routine, r8(a0 + routine) + 2);
	MarkObjGone();
}

void loc_394A2(void)
{
	SETB(d2, r8(a0 + routine));
	a1 = Ani_objAE_a;
	AnimateSprite();
	if (B(d2) == r8(a0 + routine)) {
		MarkObjGone();
		return;
	}
	a1 = a0 + mapping_frame;
	w32(a1, 0); /* Clear mapping_frame, anim_frame, anim, and prev_anim. */
	w16(a1 + (anim_frame_duration - mapping_frame), 0);
	w8(a1, 8);
	w8(a0 + collision_flags, col_32x32);
	MarkObjGone();
}

void loc_394D2(void)
{
	a1 = Ani_objAE_b;
	AnimateSprite();
	MarkObjGone();
}

void loc_394E0(void)
{
	if (r8(a0 + objoff_2A) != 0) {
		w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
		MarkObjGone();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	a1 = a0 + mapping_frame;
	w32(a1, 0); /* Clear mapping_frame, anim_frame, anim, and prev_anim. */
	w16(a1 + (anim_frame_duration - mapping_frame), 0);
	w8(a1, 0xB);
	loc_39526();
	MarkObjGone();
}

void loc_39508(void)
{
	a1 = Ani_objAE_c;
	AnimateSprite();
	MarkObjGone();
}

void loc_39516(void)
{
	w8(a0 + routine, 8);
	w8(a0 + objoff_2A, 0x40);
	MarkObjGone();
}

void loc_39526(void)
{
	if (!AllocateObjectAfterCurrent())
		return;
	w8(a1 + id, ObjID_Projectile); /* load obj98 */
	w8(a1 + mapping_frame, 0xD);
	w8(a1 + subtype, 0x46); /* <==  ObjAD_SubObjData3 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) + 0xB);
	SETW(d0, (u16)-0x200);
	SETW(d1, (u16)-8);
	if ((r8(a0 + render_flags) >> render_flags_x_flip) & 1) {
		SETW(d0, -W(d0));
		SETW(d1, -W(d1));
	}
	w16(a1 + x_vel, W(d0));
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d1));
	a2 = ADDR_Obj98_CluckerShotMove;
	w32(a1 + objoff_2A, a2);
}

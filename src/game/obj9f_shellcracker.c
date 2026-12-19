/*
 * Object 9F - Shellcracker (crab badnik) and Object A0 - Shellcracker's claw,
 * from MTZ.
 * s2.asm: Obj9F (Sprite_3800C) .. loc_38292 (return_382EE).
 */
#include "s2.h"

/* Sprite_3800C: */
void Obj9F(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj9F_Index + EXT16(W(d0))));
	/* off_3801A: Obj9F_Index */
	switch (W(d0)) {
	case 0: Obj9F_Init(); break;
	case 2: loc_3804E(); break;
	case 4: loc_380C4(); break;
	case 6: loc_380FC(); break;
	default: not_yet_fatal("Obj9F: routine outside Obj9F_Index");
	}
}

/* loc_38022: */
void Obj9F_Init(void)
{
	LoadSubObject();
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
		w8(a0 + status, r8(a0 + status) | 1 << status_npc_x_flip);
	/* + */
	w16(a0 + x_vel, (u16)-0x40);
	w8(a0 + y_radius, 24 / 2);
	w8(a0 + x_radius, 48 / 2);
	w16(a0 + objoff_2A, 0x140);
}

void loc_3804E(void)
{
	Obj_GetOrientationToPlayer();
	if (W(d0) == 0)
		goto loc_3805E;
	if (!(r8(a0 + render_flags) & (1 << render_flags_x_flip)))
		goto loc_38068;

loc_3805E:
	SETW(d2, W(d2) + 0x60);
	if (W(d2) < 0xC0) {
		loc_380AE();
		return;
	}

loc_38068:
	ObjectMove(); /* JmpTo26_ObjectMove */
	ObjCheckFloorDist();
	if ((s16)W(d1) < -8)
		goto loc_38096;
	if ((s16)W(d1) >= 0xC)
		goto loc_38096;
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0)
		goto loc_3809A;
	a1 = Ani_obj9F;
	AnimateSprite(); /* JmpTo25_AnimateSprite */
	MarkObjGone(); /* JmpTo39_MarkObjGone */
	return;

loc_38096:
	w16(a0 + x_vel, (u16)-r16(a0 + x_vel));

loc_3809A:
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + mapping_frame, 0);
	w16(a0 + objoff_2A, 0x3B);
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_380AE(void)
{
	w8(a0 + routine, 6);
	w8(a0 + mapping_frame, 0);
	w16(a0 + objoff_2A, 8);
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_380C4(void)
{
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen)))
		goto loc_380E4;
	Obj_GetOrientationToPlayer();
	if (W(d0) == 0)
		goto loc_380DA;
	if (!(r8(a0 + render_flags) & (1 << render_flags_x_flip)))
		goto loc_380E4;

loc_380DA:
	SETW(d2, W(d2) + 0x60);
	if (W(d2) < 0xC0) {
		loc_380AE();
		return;
	}

loc_380E4:
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		/* loc_380EE: */
		w8(a0 + routine, r8(a0 + routine) - 2);
		w16(a0 + objoff_2A, 0x140);
		MarkObjGone(); /* JmpTo39_MarkObjGone */
		return;
	}
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_380FC(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3810E + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: loc_38114(); break;
	case 2: loc_3812A(); break;
	case 4: loc_3813E(); break;
	default: not_yet_fatal("loc_380FC: routine_secondary outside off_3810E");
	}
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_38114(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) >= 0)
		return;
	/* loc_3811C: */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 3);
	loc_38292();
}

void loc_3812A(void)
{
	if (r8(a0 + objoff_2C) == 0)
		return;
	/* loc_38132: */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x20);
}

void loc_3813E(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) >= 0)
		return;
	/* loc_38146: */
	w8(a0 + routine_secondary, 0);
	w8(a0 + objoff_2C, 0);
	w8(a0 + routine, 2);
	w16(a0 + objoff_2A, 0x140);
}

/* ----------------------------------------------------------------------------
 * Object A0 - Shellcracker's claw from MTZ
 * ----------------------------------------------------------------------------
 * Sprite_3815C: */
void ObjA0(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjA0_Index + EXT16(W(d0))));
	/* off_3816A: ObjA0_Index */
	switch (W(d0)) {
	case 0: ObjA0_Init(); break;
	case 2: loc_381AC(); break;
	case 4: loc_38280(); break;
	default: not_yet_fatal("ObjA0: routine outside ObjA0_Index");
	}
}

/* loc_38170: */
void ObjA0_Init(void)
{
	LoadSubObject();
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	SETB(d0, r8(a1 + render_flags));
	SETB(d0, B(d0) & 1);
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d0));
	SETW(d0, r16(a0 + objoff_2E));
	if (W(d0) != 0) {
		w8(a0 + mapping_frame, 4);
		w16(a0 + x_pos, r16(a0 + x_pos) + 6);
		w16(a0 + y_pos, r16(a0 + y_pos) + 6);
	}
	/* loc_38198: */
	SETW(d0, W(d0) >> 1);
	w8(a0 + objoff_2A, r8(byte_381A4 + EXT16(W(d0))));
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_381AC(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (r8(a1 + id) != ObjID_Shellcracker) {
		loc_381D0();
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_381C8 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: loc_381E0(); break;
	case 2: loc_3822A(); break;
	case 4: loc_38244(); break;
	case 6:
		if (loc_38258())
			return; /* addq.w #4,sp: deleted, skip MarkObjGone */
		break;
	default: not_yet_fatal("loc_381AC: routine_secondary outside off_381C8");
	}
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_381D0(void)
{
	w8(a0 + routine, 4);
	w16(a0 + objoff_2A, 0x40);
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_381E0(void)
{
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if ((s8)r8(a0 + objoff_2A) > 0)
		return;
	loc_381EA();
}

void loc_381EA(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	SETW(d0, r16(a0 + objoff_2E));
	if (W(d0) >= 0xE) {
		/* loc_3821A: */
		w16(a0 + objoff_2A, 0xB);
		return;
	}
	SETW(d2, (u16)-0x400);
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
		SETW(d2, -W(d2));
	/* loc_38206: */
	w16(a0 + x_vel, W(d2));
	SETW(d0, W(d0) >> 1);
	SETB(d1, r8(byte_38222 + EXT16(W(d0))));
	w8(a0 + objoff_2A, B(d1));
	w8(a0 + objoff_2B, B(d1));
}

void loc_3822A(void)
{
	ObjectMove(); /* JmpTo26_ObjectMove */
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if ((s8)r8(a0 + objoff_2A) > 0)
		return;
	/* loc_38238: */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + objoff_2A, 8);
}

void loc_38244(void)
{
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if ((s8)r8(a0 + objoff_2A) > 0)
		return;
	/* loc_3824E: */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + x_vel, (u16)-r16(a0 + x_vel));
}

/* Returns true when it popped its caller's return address (addq.w #4,sp)
 * and deleted the object. */
bool loc_38258(void)
{
	ObjectMove(); /* JmpTo26_ObjectMove */
	w8(a0 + objoff_2B, r8(a0 + objoff_2B) - 1);
	if ((s8)r8(a0 + objoff_2B) > 0)
		return false;
	/* loc_38266: */
	if (r16(a0 + objoff_2E) == 0) {
		a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
		w8(a1 + mapping_frame, 0);
		w8(a1 + objoff_2C, 0xFF);
	}
	/* loc_3827A: */
	DeleteObject(); /* JmpTo65_DeleteObject */
	return true;
}

void loc_38280(void)
{
	ObjectMoveAndFall(); /* JmpTo8_ObjectMoveAndFall */
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_38292(void)
{
	d1 = 0;
	d6 = 7;

	do {
		/* loc_38296: */
		if (!AllocateObjectAfterCurrent()) /* JmpTo25_AllocateObjectAfterCurrent */
			return; /* return_382EE */
		w8(a1 + id, ObjID_ShellcrackerClaw); /* load objA0 */
		w8(a1 + subtype, 0x26); /* <== ObjA0_SubObjData */
		w8(a1 + mapping_frame, 5);
		w8(a1 + priority, 4);
		w16(a1 + objoff_2C, (u16)a0);
		w16(a1 + objoff_2E, W(d1));
		w16(a1 + x_pos, r16(a0 + x_pos));
		SETW(d2, (u16)-0x14);
		if (r8(a0 + render_flags) & (1 << render_flags_x_flip)) {
			SETW(d2, -W(d2));
			if (W(d1) != 0)
				SETW(d2, W(d2) - 0xC);
		}
		/* loc_382D8: */
		w16(a1 + x_pos, r16(a1 + x_pos) + W(d2));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + y_pos, r16(a1 + y_pos) - 8);
		SETW(d1, W(d1) + 2);
	} while (dbf(&d6));
	/* return_382EE: */
}

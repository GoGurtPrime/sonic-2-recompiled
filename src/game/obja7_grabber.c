/*
 * Object A7 - Grabber (spider badnik) from CPZ.
 * s2.asm: ObjA7 (Sprite_38DBA) .. BranchTo_ObjA7_CheckExplode.
 * (ObjA7_CheckExplode, loc_390BC and loc_39182 come later in s2.asm and are
 * not in this file.)
 */
#include "s2.h"

/* FIX: grabber_spindash - A player grabbed by Grabber while charging a Spin Dash keeps the Spin Dash state */

/* Sprite_38DBA: */
void ObjA7(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjA7_Index + EXT16(W(d0))));
	/* off_38DC8: ObjA7_Index */
	switch (W(d0)) {
	case 0: ObjA7_Init(); break;
	case 2: ObjA7_Main(); break;
	default: not_yet_fatal("ObjA7: routine outside ObjA7_Index");
	}
}

/* loc_38DCC: */
void ObjA7_Init(void)
{
	LoadSubObject();
	SETW(d0, (u16)-0x40);
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
		SETW(d0, -W(d0));
	/* + */
	w16(a0 + x_vel, W(d0));
	w16(a0 + objoff_2A, 0xFF);
	w8(a0 + objoff_2D, 2);
	a2 = ChildObject_391E0;
	LoadChildObject();
	a2 = ChildObject_391E4;
	LoadChildObject();
	a2 = ChildObject_391E8;
	LoadChildObject();
}

/* loc_38E0C: */
void ObjA7_Main(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_38E46 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_38E52(); break;
	case 0x2: loc_38E9A(); break;
	case 0x4: loc_38EB4(); break;
	case 0x6: loc_38F3E(); break;
	case 0x8: loc_38F58(); break;
	case 0xA: BranchTo_ObjA7_CheckExplode(); break;
	default: not_yet_fatal("ObjA7_Main: routine_secondary outside off_38E46");
	}
	ObjectMove(); /* JmpTo26_ObjectMove */
	d0 = 0;
	d1 = 0x10;
	a1 = EXT16(r16(a0 + objoff_3C)); /* a1=object */
	Obj_AlignChildXY();
	a1 = EXT16(r16(a0 + parent)); /* a1=object */
	w16(a1 + x_pos, r16(a0 + x_pos));
	a1 = EXT16(r16(a0 + objoff_3A)); /* a1=object */
	w16(a1 + x_pos, r16(a0 + x_pos));
	a2 = a0 + objoff_3A; /* a2=object */
	loc_39182();
}

void loc_38E52(void)
{
	Obj_GetOrientationToPlayer();
	SETW(d2, W(d2) + 0x40);
	if (W(d2) >= 0x80)
		goto loc_38E66;
	if (W(d3) > (u16)-0x80) {
		loc_38E84();
		return;
	}

loc_38E66:
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) >= 0)
		return; /* return_38E82 */
	w16(a0 + objoff_2A, 0xFF);
	w16(a0 + x_vel, (u16)-r16(a0 + x_vel));
	w8(a0 + render_flags, r8(a0 + render_flags) ^ 1 << render_flags_x_flip);
	w8(a0 + status, r8(a0 + status) ^ 1 << status_npc_x_flip);
	/* return_38E82: */
}

void loc_38E84(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2E, r16(a0 + x_vel));
	w16(a0 + x_vel, 0);
	w8(a0 + objoff_2C, 0x10);
}

void loc_38E9A(void)
{
	w8(a0 + objoff_2C, r8(a0 + objoff_2C) - 1);
	if ((s8)r8(a0 + objoff_2C) >= 0)
		return;
	/* loc_38EA2: */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + y_vel, 0x200);
	w8(a0 + objoff_2C, 0x40);
}

void loc_38EB4(void)
{
	if (r8(a0 + objoff_30) != 0) {
		ObjA7_GrabCharacter();
		return;
	}
	w8(a0 + objoff_2C, r8(a0 + objoff_2C) - 1);
	if (r8(a0 + objoff_2C) == 0) {
		/* loc_38ED6: */
		w8(a0 + routine_secondary, 0);
		w16(a0 + y_vel, 0);
		w16(a0 + x_vel, r16(a0 + objoff_2E));
		w8(a0 + mapping_frame, 0);
		return;
	}
	if (r8(a0 + objoff_2C) == 0x20)
		w16(a0 + y_vel, (u16)-r16(a0 + y_vel));
	/* loc_38ECC: */
	a1 = Ani_objA7;
	AnimateSprite(); /* JmpTo25_AnimateSprite */
}

/* loc_38EEE: */
void ObjA7_GrabCharacter(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	a1 = EXT16(r16(a0 + objoff_32));
	w8(a1 + obj_control, 0x81);
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w8(a1 + anim, AniIDSonAni_Float);
	if (fix.grabber_spindash) {
		/* If the player gets grabbed while charging a Spin Dash, they won't
		 * exist their Spin Dash state: the dust graphic will still appear,
		 * just floating in the air, and when the player touches the ground,
		 * they'll dash off. To fix this, just clear the player's Spin Dash
		 * flag, like this: */
		w8(a1 + spindash_flag, 0);
	}
	w8(a0 + mapping_frame, 1);
	if ((s16)r16(a0 + y_vel) < 0)
		goto loc_38F2A;
	w16(a0 + y_vel, (u16)-r16(a0 + y_vel));
	SETB(d0, r8(a0 + objoff_2C));
	SETB(d0, B(d0) - 0x40);
	SETW(d0, -W(d0));
	SETB(d0, B(d0) + 1);
	w8(a0 + objoff_2C, B(d0));

loc_38F2A:
	w8(a0 + objoff_2A, 1);
	w8(a0 + objoff_2B, 0x10);
	w8(a0 + objoff_37, 0x20);
}

void loc_38F3E(void)
{
	ObjA7_CheckExplode();
	loc_390BC();
	w8(a0 + objoff_2C, r8(a0 + objoff_2C) - 1);
	if (r8(a0 + objoff_2C) != 0)
		return;
	/* loc_38F4E: */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + y_vel, 0);
}

void loc_38F58(void)
{
	ObjA7_CheckExplode();
	loc_390BC();
}

void BranchTo_ObjA7_CheckExplode(void)
{
	ObjA7_CheckExplode();
}

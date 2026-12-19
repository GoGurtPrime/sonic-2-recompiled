/*
 * Object 9A - Turtloid (turtle badnik), Object 9B - Turtloid rider and
 * Object 9C - Balkiry's jet, from Sky Chase Zone.
 * s2.asm: Obj9A (Sprite_37936) .. loc_37AF2.
 */
#include "s2.h"

/* Sprite_37936: */
void Obj9A(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj9A_Index + EXT16(W(d0))));
	/* off_37944: Obj9A_Index */
	switch (W(d0)) {
	case 0: Obj9A_Init(); break;
	case 2: Obj9A_Main(); break;
	default: not_yet_fatal("Obj9A: routine outside Obj9A_Index");
	}
}

/* loc_37948: */
void Obj9A_Init(void)
{
	LoadSubObject();
	w16(a0 + x_vel, (u16)-0x80);
	loc_37A4A();
	a1 = Ani_obj9A;
	w32(a0 + objoff_2E, a1);
	loc_37ABE();
}

/* loc_37964: */
void Obj9A_Main(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3797A + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: loc_379A0(); break;
	case 2: loc_379CA(); break;
	case 4: loc_379EA(); break;
	case 6: return_37A04(); break;
	default: not_yet_fatal("Obj9A_Main: routine_secondary outside off_3797A");
	}
	loc_37982();
	Obj_DeleteBehindScreen();
}

void loc_37982(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */
	ObjectMove(); /* JmpTo26_ObjectMove */
	loc_36776();
	SETW(d1, 0x18);
	SETW(d2, 8);
	SETW(d3, 0xE);
	SETW(d4, saved_x); /* move.w (sp)+,d4 */
	PlatformObject(); /* JmpTo9_PlatformObject */
}

void loc_379A0(void)
{
	Obj_GetOrientationToPlayer();
	if ((s16)W(d0) < 0)
		return; /* return_37A48 */
	if (W(d2) >= 0x80)
		return; /* return_37A48 */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + x_vel, 0);
	w8(a0 + objoff_2A, 4);
	w8(a0 + mapping_frame, 1);
}

void loc_379CA(void)
{
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if ((s8)r8(a0 + objoff_2A) >= 0)
		return; /* return_37A48 */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + objoff_2A, 8);
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	w8(a1 + mapping_frame, 3);
	loc_37AF2();
}

void loc_379EA(void)
{
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if ((s8)r8(a0 + objoff_2A) >= 0)
		return; /* return_37A02 */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + x_vel, (u16)-0x80);
	w8(a0 + mapping_frame, 0);
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	/* return_37A02: */
}

void return_37A04(void)
{
}

/* ----------------------------------------------------------------------------
 * Object 9B - Turtloid rider from Sky Chase Zone
 * ----------------------------------------------------------------------------
 * Sprite_37A06: */
void Obj9B(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj9B_Index + EXT16(W(d0))));
	/* off_37A14: Obj9B_Index */
	switch (W(d0)) {
	case 0: Obj9B_Init(); break;
	case 2: Obj9B_Main(); break;
	default: not_yet_fatal("Obj9B: routine outside Obj9B_Index");
	}
}

/* BranchTo_LoadSubObject */
void Obj9B_Init(void)
{
	LoadSubObject();
}

/* loc_37A1C: */
void Obj9B_Main(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	a2 = word_37A2C;
	loc_37A30();
	Obj_DeleteBehindScreen();
}

void loc_37A30(void)
{
	w32(a0 + x_pos, r32(a1 + x_pos));
	w32(a0 + y_pos, r32(a1 + y_pos));
	SETW(d0, r16(a2));
	a2 += 2;
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	SETW(d0, r16(a2));
	a2 += 2;
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
	/* return_37A48: */
}

void loc_37A4A(void)
{
	if (!AllocateObjectAfterCurrent()) /* JmpTo25_AllocateObjectAfterCurrent */
		return; /* return_37A80 */
	w8(a1 + id, ObjID_TurtloidRider); /* load obj9B */
	w8(a1 + mapping_frame, 2);
	w8(a1 + subtype, 0x18); /* <== Obj9B_SubObjData */
	w16(a1 + objoff_2C, (u16)a0);
	w16(a0 + objoff_2C, (u16)a1);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + x_pos, r16(a1 + x_pos) + 4);
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) - 0x18);
	/* return_37A80: */
}

/* ----------------------------------------------------------------------------
 * Object 9C - Balkiry's jet from Sky Chase Zone
 * ----------------------------------------------------------------------------
 * Sprite_37A82: */
void Obj9C(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj9C_Index + EXT16(W(d0))));
	/* off_37A90: Obj9C_Index */
	switch (W(d0)) {
	case 0: Obj9C_Init(); break;
	case 2: Obj9C_Main(); break;
	default: not_yet_fatal("Obj9C: routine outside Obj9C_Index");
	}
}

/* BranchTo2_LoadSubObject */
void Obj9C_Init(void)
{
	LoadSubObject();
}

/* loc_37A98: */
void Obj9C_Main(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	SETB(d0, r8(a0 + objoff_32));
	if (B(d0) != r8(a1 + id)) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	w32(a0 + x_pos, r32(a1 + x_pos));
	w32(a0 + y_pos, r32(a1 + y_pos));
	a1 = r32(a0 + objoff_2E);
	AnimateSprite(); /* JmpTo25_AnimateSprite */
	Obj_DeleteBehindScreen();
}

void loc_37ABE(void)
{
	if (!AllocateObjectAfterCurrent()) /* JmpTo25_AllocateObjectAfterCurrent */
		return;
	w8(a1 + id, ObjID_BalkiryJet); /* load obj9C */
	w8(a1 + mapping_frame, 6);
	w8(a1 + subtype, 0x1A); /* <== Obj9C_SubObjData */
	w16(a1 + objoff_2C, (u16)a0);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w32(a1 + objoff_2E, r32(a0 + objoff_2E));
	w8(a1 + objoff_32, r8(a0 + id));
}

/* this code is for Obj9A */
void loc_37AF2(void)
{
	if (!AllocateObject()) /* JmpTo19_AllocateObject */
		return;
	w8(a1 + id, ObjID_Projectile); /* load obj98 */
	w8(a1 + mapping_frame, 6);
	w8(a1 + subtype, 0x1C); /* <== Obj9A_SubObjData2 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + x_pos, r16(a1 + x_pos) - 0x14);
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) + 0xA);
	w16(a1 + x_vel, (u16)-0x100);
	a2 = ADDR_Obj98_TurtloidShotMove;
	w32(a1 + objoff_2A, a2);
}

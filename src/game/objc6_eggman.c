/*
 * Object C6 - Eggman (running away in DEZ, and his helpers).
 * s2.asm: ObjC6 (Sprite_3CED0) .. ObjC6_State4.
 */
#include "s2.h"

static bool btst_m(u32 addr, unsigned bit) { return (r8(addr) >> bit) & 1; }
static bool bset_m(u32 addr, unsigned bit) { u8 v = r8(addr); w8(addr, (u8)(v | (1u << bit))); return (v >> bit) & 1; }
static bool bclr_m(u32 addr, unsigned bit) { u8 v = r8(addr); w8(addr, (u8)(v & ~(1u << bit))); return (v >> bit) & 1; }

/* Sprite_3CED0: */
void ObjC6(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3CEDE: ObjC6_States: */
	SETW(d1, r16(ObjC6_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC6_Init(); break;
	case 2: ObjC6_State2(); break;
	case 4: ObjC6_State3(); break;
	case 6: ObjC6_State4(); break;
	default: not_yet_fatal("ObjC6: routine outside ObjC6_Index");
	}
}

/* loc_3CEE6: */
void ObjC6_Init(void)
{
	LoadSubObject();
	SETB(d0, r8(a0 + subtype));
	SETB(d0, B(d0) - 0xA4);
	w8(a0 + routine, B(d0)); /* => ObjC6_State2, ObjC6_State3, or ObjC6_State4?? */
}

/* loc_3CEF8: */
void ObjC6_State2(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_3CF06: */
	SETW(d1, r16(ObjC6_State2_States + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC6_State2_State1(); break;
	case 2: ObjC6_State2_State2(); break;
	case 4: ObjC6_State2_State3(); break;
	case 6: ObjC6_State2_State4(); break;
	case 8: ObjC6_State2_State5(); break;
	default: not_yet_fatal("ObjC6: routine_secondary outside ObjC6_State2_States");
	}
}

/* loc_3CF10: a1=object (set in loc_3D94C) */
void ObjC6_State2_State1(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => ObjC6_State2_State2 */
	a2 = ChildObject_3D0D0;
	LoadChildObject();
	w16(a1 + x_pos, 0x3F8);
	w16(a1 + y_pos, 0x160);
	w16(DEZ_Eggman, (u16)a0);
	DisplaySprite();
}

/* loc_3CF32: */
void ObjC6_State2_State2(void)
{
	Obj_GetOrientationToPlayer();
	SETW(d2, W(d2) + 0x5C);
	if (W(d2) < 0xB8) {
		loc_3CF44();
		return;
	}
	DisplaySprite();
}

void loc_3CF44(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => ObjC6_State2_State3 */
	w16(a0 + objoff_2A, 0x18);
	w8(a0 + mapping_frame, 1);
	DisplaySprite();
}

/* loc_3CF58: */
void ObjC6_State2_State3(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		loc_3CF62();
		return;
	}
	DisplaySprite();
}

void loc_3CF62(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => ObjC6_State2_State4 */
	bset_m(a0 + status, status_npc_misc);
	w16(a0 + x_vel, 0x200);
	w16(a0 + objoff_2A, 0x10);
	DisplaySprite();
}

/* loc_3CF7C: */
void ObjC6_State2_State4(void)
{
	if (r16(a0 + x_pos) >= 0x810) {
		loc_3CFC0();
		return;
	}
	Obj_GetOrientationToPlayer();
	SETW(d2, W(d2) + 0x50);
	if (W(d2) < 0xA0) {
		SETW(d0, r16(a1 + x_pos));
		SETW(d0, W(d0) + 0x50);
		w16(a0 + x_pos, W(d0));
	}
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		w16(a0 + objoff_2A, 0x20);
		loc_3D00C();
	}
	ObjectMove();
	a1 = Ani_objC5_objC6;
	AnimateSprite();
	DisplaySprite();
}

void loc_3CFC0(void)
{
	w8(a0 + mapping_frame, 2);
	w16(a0 + x_vel, 0);
	if (btst_m(a0 + render_flags, render_flags_on_screen)) {
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => ObjC6_State2_State5 */
		w16(a0 + x_vel, 0x80);
		w16(a0 + y_vel, -0x200);
		w8(a0 + mapping_frame, 2);
		w16(a0 + objoff_2A, 0x50);
		bset_m(a0 + status, status_npc_p1_standing);
	}
	DisplaySprite();
}

/* loc_3CFF6: */
void ObjC6_State2_State5(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		DeleteObject();
		return;
	}
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x10);
	ObjectMove();
	DisplaySprite();
}

void loc_3D00C(void)
{
	a2 = ChildObject_3D0D4;
	LoadChildObject();
	w8(a1 + subtype, 0xAA); /* <== ObjC6_SubObjData */
	w8(a1 + mapping_frame, 5);
	w16(a1 + x_vel, -0x100);
	w16(a1 + y_pos, r16(a1 + y_pos) - 0x18);
	w16(a1 + objoff_2A, 8);
}

/* loc_3D036: */
void ObjC6_State3(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_3D044: */
	SETW(d1, r16(ObjC6_State3_States + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC6_State3_State1(); break;
	case 2: ObjC6_State3_State2(); break;
	case 4: ObjC6_State3_State3(); break;
	default: not_yet_fatal("ObjC6: routine_secondary outside ObjC6_State3_States");
	}
}

/* loc_3D04A: */
void ObjC6_State3_State1(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (btst_m(a1 + status, status_npc_misc)) {
		loc_3D05E();
		return;
	}
	loc_3D086();
	DisplaySprite();
}

void loc_3D05E(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => ObjC6_State3_State2 */
	DisplaySprite();
}

/* loc_3D066: */
void ObjC6_State3_State2(void)
{
	loc_3D086();
	a1 = Ani_objC6;
	AnimateSprite();
	DisplaySprite();
}

/* loc_3D078: */
void ObjC6_State3_State3(void)
{
	a1 = MainCharacter; /* a1=character */
	bclr_m(a1 + status, status_npc_p1_pushing);
	DeleteObject();
}

void loc_3D086(void)
{
	u16 saved_x = r16(a0 + x_pos);

	SETW(d1, 0x13);
	SETW(d2, 0x20);
	SETW(d3, 0x20);
	SETW(d4, saved_x);
	SolidObject();
}

/* loc_3D09C: */
void ObjC6_State4(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		DeleteObject();
		return;
	}
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x10);
	ObjectMove();
	MarkObjGone();
}

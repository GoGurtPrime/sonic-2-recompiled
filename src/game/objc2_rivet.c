/*
 * Object C2 - Rivet thing you bust to get into ship at the end of WFZ.
 * s2.asm: ObjC2 (Sprite_3C328) .. ObjC2_Bust.
 */
#include "s2.h"

static bool bset_m(u32 addr, unsigned bit) { u8 v = r8(addr); w8(addr, (u8)(v | (1u << bit))); return (v >> bit) & 1; }
static bool bclr_m(u32 addr, unsigned bit) { u8 v = r8(addr); w8(addr, (u8)(v & ~(1u << bit))); return (v >> bit) & 1; }

/* Sprite_3C328: */
void ObjC2(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjC2_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC2_Init(); break;
	case 2: ObjC2_Main(); break;
	default: not_yet_fatal("ObjC2: routine outside ObjC2_Index");
	}
}

/* BranchTo10_LoadSubObject */
void ObjC2_Init(void)
{
	LoadSubObject();
}

/* loc_3C33E: */
void ObjC2_Main(void)
{
	u16 saved_x;

	w8(a0 + objoff_30, r8(MainCharacter + anim));
	saved_x = r16(a0 + x_pos);
	SETW(d1, 0x1B);
	SETW(d2, 8);
	SETW(d3, 9);
	SETW(d4, saved_x);
	SolidObject();
	if (r8(a0 + status) & (1 << p1_standing_bit)) {
		ObjC2_Bust();
		return;
	}
	MarkObjGone();
}

/* loc_3C366: */
void ObjC2_Bust(void)
{
	if (r8(a0 + objoff_30) == 2) {
		w16(Camera_Min_X_pos, 0x2880);
		bclr_m(a0 + status, p1_standing_bit);
		w8(a0 + id, ObjID_Explosion); /* load 0bj27 (transform into explosion) */
		w8(a0 + routine, 2);
		bset_m(MainCharacter + status, status_player_in_air);
		bclr_m(MainCharacter + status, status_player_on_object);
		a1 = Level_Layout + 0x850; /* alter the level layout */
		w32(a1, 0x8A707172);
		a1 += 4;
		w16(a1, 0x7374);
		a1 += 2;
		a1 = Level_Layout + 0x950;
		w32(a1, 0x6E787978);
		a1 += 4;
		w16(a1, 0x787A);
		a1 += 2;
		w8(Screen_redraw_flag, 1);
	}
	MarkObjGone();
}

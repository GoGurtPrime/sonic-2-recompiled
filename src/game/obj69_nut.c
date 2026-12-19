/*
 * Object 69 - Nut from MTZ.
 * s2.asm: Obj69 (Sprite_27884) .. loc_279FC.
 *
 * Per character state (a4 = objoff_38(a0) for Sonic, objoff_3C(a0) for
 * Tails): 0(a4) b mode, 1(a4) b approached from the right.
 */
#include "s2.h"

void Obj69_Init(void);
void Obj69_Main(void);
void loc_278F4(void);
void Obj69_Action(void);
void loc_2792C(void);
void loc_2794C(void);
void loc_2796E(void);
void loc_279D4(void);
void loc_279FC(void);

/* Sprite_27884: */
void Obj69(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj69_Index + EXT16(W(d0))));
	/* off_27892: Obj69_Index */
	switch (W(d0)) {
	case 0: Obj69_Init(); break;
	case 2: Obj69_Main(); break;
	case 4: loc_279FC(); break;
	case 6: loc_278F4(); break;
	default: not_yet_fatal("Obj69: routine outside Obj69_Index");
	}
}

/* loc_2789A: */
void Obj69_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj69_MapUnc_27A26);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_MtzAsstBlocks, 1, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 64 / 2);
	w8(a0 + y_radius, 22 / 2);
	w8(a0 + priority, 4);
	w16(a0 + objoff_32, r16(a0 + y_pos));
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0x7F);
	SETW(d0, W(d0) << 3);
	w16(a0 + objoff_36, W(d0));
	Obj69_Main();
}

/* loc_278DC: */
void Obj69_Main(void)
{
	a1 = MainCharacter; /* a1=character */
	a4 = a0 + objoff_38;
	d6 = p1_standing_bit;
	Obj69_Action();
	a1 = Sidekick; /* a1=character */
	a4 = a0 + objoff_3C;
	d6 = p2_standing_bit;
	Obj69_Action();
	loc_278F4();
}

void loc_278F4(void)
{
	w16(a0 + y_pos, r16(a0 + y_pos) & 0x7FF);
	SETW(d1, 0x2B);
	SETW(d2, 0xC);
	SETW(d3, 0xD);
	SETW(d4, r16(a0 + x_pos));
	SolidObject(); /* JmpTo12_SolidObject */
	MarkObjGone(); /* JmpTo21_MarkObjGone */
}

/* loc_27912: */
void Obj69_Action(void)
{
	u16 index;

	if (!(r8(a0 + status) & (1 << (d6 & 7))))
		w8(a4, 0);
	d0 = 0;
	SETB(d0, r8(a4));
	index = W(d0);
	SETW(d0, r16(Obj69_Modes + EXT16(W(d0))));
	/* off_27926: Obj69_Modes */
	switch (index) {
	case 0: loc_2792C(); break;
	case 2: loc_2794C(); break;
	case 4: loc_2796E(); break;
	default: not_yet_fatal("Obj69: mode outside Obj69_Modes");
	}
}

void loc_2792C(void)
{
	bool borrow;

	if (!(r8(a0 + status) & (1 << (d6 & 7))))
		return;
	w8(a4, r8(a4) + 2);
	w8(a4 + 1, 0);
	SETW(d0, r16(a0 + x_pos));
	borrow = W(d0) < r16(a1 + x_pos);
	SETW(d0, W(d0) - r16(a1 + x_pos));
	if (borrow)
		w8(a4 + 1, 1);
	loc_2794C();
}

void loc_2794C(void)
{
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if (r8(a4 + 1) != 0)
		SETW(d0, W(d0) + 0xF);
	if (W(d0) >= 0x10)
		return;
	w16(a1 + x_pos, r16(a0 + x_pos));
	w8(a4, r8(a4) + 2);
}

void loc_2796E(void)
{
	bool borrow;

	SETW(d0, r16(a1 + x_pos));
	borrow = W(d0) < r16(a0 + x_pos);
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if (!borrow) {
		loc_279D4();
		return;
	}
	w16(a0 + objoff_34, r16(a0 + objoff_34) + W(d0));
	w16(a1 + x_pos, r16(a0 + x_pos));
	SETW(d0, r16(a0 + objoff_34));
	SETW(d0, (s16)W(d0) >> 3);
	SETW(d1, W(d0));
	SETW(d0, (s16)W(d0) >> 1);
	SETW(d0, W(d0) & 3);
	w8(a0 + mapping_frame, B(d0));
	SETW(d1, -W(d1));
	SETW(d1, W(d1) + r16(a0 + objoff_32));
	w16(a0 + y_pos, W(d1));
	SETW(d1, W(d1) - r16(a0 + objoff_32));
	SETW(d0, r16(a0 + objoff_36));
	if ((s16)W(d1) < (s16)W(d0))
		return; /* return_279D2 */
	SETW(d1, W(d0));
	SETW(d1, W(d1) + r16(a0 + objoff_32));
	w16(a0 + y_pos, W(d1));
	SETW(d0, W(d0) << 3);
	SETW(d0, -W(d0));
	w16(a0 + objoff_34, W(d0));
	w8(a0 + mapping_frame, 0);
	if ((s8)r8(a0 + subtype) < 0) {
	/* loc_279CC: */
		w8(a0 + routine, 4);
		return;
	}
	w8(a4, 0);
}

void loc_279D4(void)
{
	w16(a0 + objoff_34, r16(a0 + objoff_34) + W(d0));
	w16(a1 + x_pos, r16(a0 + x_pos));
	SETW(d0, r16(a0 + objoff_34));
	SETW(d0, (s16)W(d0) >> 3);
	SETW(d1, W(d0));
	SETW(d0, (s16)W(d0) >> 1);
	SETW(d0, W(d0) & 3);
	w8(a0 + mapping_frame, B(d0));
	SETW(d1, -W(d1));
	SETW(d1, W(d1) + r16(a0 + objoff_32));
	w16(a0 + y_pos, W(d1));
}

void loc_279FC(void)
{
	ObjectMove(); /* JmpTo13_ObjectMove */
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x38);
	ObjCheckFloorDist(); /* JmpTo_ObjCheckFloorDist */
	if ((s16)W(d1) < 0) {
		w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
		w16(a0 + y_pos, r16(a0 + y_pos) & 0x7FF);
		w16(a0 + y_vel, 0);
		w8(a0 + routine, r8(a0 + routine) + 2);
	}
	loc_278F4();
}

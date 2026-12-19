/*
 * Object 30 - Large rising lava during earthquake in HTZ.
 * s2.asm: Obj30 (Sprite_238DC) .. loc_239EA.
 *
 * objoff_30 = initial x position
 * objoff_32 = initial y position
 */
#include "s2.h"

void Obj30_Init(void);
void Obj30_Main(void);
void loc_23972(void);
void loc_2398A(void);
void Obj30_HurtSupportedPlayers(void);
void loc_239D0(void);
void loc_239EA(void);

/* Sprite_238DC: */
void Obj30(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj30_Index + EXT16(W(d0))));
	/* off_238EA: Obj30_Index */
	switch (index) {
	case 0x0: Obj30_Init(); break;
	case 0x2: Obj30_Main(); break;
	default:  not_yet_fatal("Obj30: routine outside Obj30_Index");
	}
}

/* loc_238F8: */
void Obj30_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + objoff_32, r16(a0 + y_pos));
	w16(a0 + objoff_30, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	w8(a0 + width_pixels, r8(Obj30_Widths + EXT16(W(d0))));
	if (B(d0) < 6) {
		Obj30_Main();
		return;
	}
	if (B(d0) == 6) {
		if (r16(Camera_Y_pos) >= 0x380) {
			Obj30_Main();
			return;
		}
	} else {
		if (r16(Camera_Y_pos) < 0x380) {
			Obj30_Main();
			return;
		}
	}
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0) {
		u32 addr = a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0));
		w8(addr, r8(addr) & (u8)~(1 << 7));
	}
	DeleteObject();
}

/* loc_23944: */
void Obj30_Main(void)
{
	u16 index;

	SETW(d0, r16(a0 + objoff_32));
	SETW(d0, W(d0) + r16(Camera_BG_Y_offset));
	w16(a0 + y_pos, W(d0));
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	index = W(d0);
	SETW(d1, r16(Obj30_Modes + EXT16(W(d0))));
	/* off_23968: Obj30_Modes */
	switch (index) {
	case 0x0:
	case 0x2: loc_23972(); break;
	case 0x4: loc_2398A(); break;
	case 0x6: loc_239D0(); break;
	case 0x8: loc_239EA(); break;
	default:  not_yet_fatal("Obj30: subtype outside Obj30_Modes");
	}
	if (r8(Screen_Shaking_Flag_HTZ) == 0) {
		MarkObjGone3();
		return;
	}
}

void loc_23972(void)
{
	SETW(d1, 0xCB);
	SETW(d2, 0x80);
	SETW(d3, 0x81);
	SETW(d4, r16(a0 + x_pos));
	SolidObject_Always();
	DropOnFloor();
}

void loc_2398A(void)
{
	SETW(d1, 0xCB);
	SETW(d2, 0x78);
	SETW(d3, 0x79);
	SETW(d4, r16(a0 + x_pos));
	SolidObject_Always();
	DropOnFloor();
	Obj30_HurtSupportedPlayers();
}

/* loc_239A2: */
void Obj30_HurtSupportedPlayers(void)
{
	u32 saved_a0;

	if (r8(a0 + status) & (1 << p1_standing_bit)) {
		saved_a0 = a0;
		a1 = a0;
		a0 = MainCharacter; /* a0=character */
		Touch_ChkHurt();
		a0 = saved_a0; /* load 0bj address */
	}
	if (r8(a0 + status) & (1 << p2_standing_bit)) {
		saved_a0 = a0;
		a1 = a0;
		a0 = Sidekick; /* a0=character */
		Touch_ChkHurt();
		a0 = saved_a0; /* load 0bj address */
	}
}

void loc_239D0(void)
{
	SETW(d1, 0xEB);
	SETW(d2, 0x78);
	SETW(d3, 0x79);
	SETW(d4, r16(a0 + x_pos));
	SolidObject_Always();
	DropOnFloor();
	Obj30_HurtSupportedPlayers();
}

void loc_239EA(void)
{
	SETW(d1, Obj30_SlopeData_end - Obj30_SlopeData - 1);
	SETW(d2, 0x2E);
	SETW(d4, r16(a0 + x_pos));
	a2 = Obj30_SlopeData;
	SlopedSolid();
	DropOnFloor();
}

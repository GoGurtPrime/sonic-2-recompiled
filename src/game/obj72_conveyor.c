/*
 * Object 72 - Conveyor belt from CPZ (invisible, pushes the characters).
 * s2.asm: Obj72, Obj72_Init, Obj72_Main, Obj72_Action.
 */
#include "s2.h"

void Obj72_Init(void);
void Obj72_Main(void);
void Obj72_Action(void);

void Obj72(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj72_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj72_Init(); break;
	case 2: Obj72_Main(); break;
	default: not_yet_fatal("Obj72: routine outside Obj72_Index");
	}
}

/* loc_2894E: */
void Obj72_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + objoff_3C, 0x30);
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0)
		w16(a0 + objoff_3C, 0x70);
	SETB(d0, B(d0) & 0x7F);
	SETB(d0, B(d0) << 4);
	w8(a0 + objoff_38, B(d0));
	w16(a0 + objoff_36, 2);
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		w16(a0 + objoff_36, (u16)-r16(a0 + objoff_36));
	Obj72_Main();
}

/* loc_28980: */
void Obj72_Main(void)
{
	a1 = MainCharacter; /* a1=character */
	Obj72_Action();
	a1 = Sidekick; /* a1=character */
	Obj72_Action();
	MarkObjGone3();
}

/* loc_28990: */
void Obj72_Action(void)
{
	d2 = 0;
	SETB(d2, r8(a0 + objoff_38));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + W(d3));
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d2));
	if (W(d0) >= W(d3))
		return;
	SETW(d1, r16(a1 + y_pos));
	SETW(d1, W(d1) - r16(a0 + y_pos));
	SETW(d0, r16(a0 + objoff_3C));
	SETW(d1, W(d1) + W(d0));
	if (W(d1) >= W(d0))
		return;
	if (r8(a1 + status) & (1 << status_player_in_air))
		return;
	SETW(d0, r16(a0 + objoff_36));
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0));
}

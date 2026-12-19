/*
 * Object 7F - Vine switch that you hang off in MCZ.
 * s2.asm: Obj7F (Sprite_297E4), Obj7F_Init, Obj7F_Main, Obj7F_Action,
 * loc_29890.
 */
#include "s2.h"

void Obj7F_Init(void);
void Obj7F_Main(void);
void Obj7F_Action(void);

void Obj7F(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj7F_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj7F_Init(); break;
	case 2: Obj7F_Main(); break;
	default: not_yet_fatal("Obj7F: routine outside Obj7F_Index");
	}
}

/* loc_297F6: */
void Obj7F_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj7F_MapUnc_29938);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_VineSwitch, 3, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 16 / 2);
	w8(a0 + priority, 4);
	Obj7F_Main();
}

/* loc_2981E: */
void Obj7F_Main(void)
{
	a2 = a0 + objoff_30;
	a1 = MainCharacter; /* a1=character */
	SETW(d0, r16(Ctrl_1));
	Obj7F_Action();
	a1 = Sidekick; /* a1=character */
	a2 += 1;
	SETW(d0, r16(Ctrl_2));
	Obj7F_Action();
	MarkObjGone();
}

/* loc_2983C: */
void Obj7F_Action(void)
{
	if (r8(a2) != 0) {
		SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask));
		if (B(d0) == 0)
			return;
		w8(a1 + obj_control, 0);
		w8(a2, 0);
		w8(a2 + 2, 18);
		SETW(d0, W(d0) & ((button_up_mask | button_down_mask | button_left_mask | button_right_mask) << 8));
		if (W(d0) != 0)
			w8(a2 + 2, 60);
		w16(a1 + y_vel, (u16)-0x300);
		SETB(d0, r8(a0 + subtype));
		SETW(d0, W(d0) & 0xF);
		a3 = ButtonVine_Trigger;
		a3 = a3 + EXT16(W(d0));
		w8(a3, r8(a3) & ~1);
		w8(a0 + mapping_frame, 0);
		if (r16(a0 + objoff_30) != 0)
			w8(a0 + mapping_frame, 1);
		return;
	}

	/* loc_29890: */
	if (r8(a2 + 2) != 0) {
		w8(a2 + 2, r8(a2 + 2) - 1);
		if (r8(a2 + 2) != 0)
			return;
	}
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + 0xC);
	if (W(d0) >= 0x18)
		return;
	SETW(d1, r16(a1 + y_pos));
	SETW(d1, W(d1) - r16(a0 + y_pos));
	SETW(d1, W(d1) - 0x28);
	if (W(d1) >= 0x10)
		return;
	if ((s8)r8(a1 + obj_control) < 0)
		return;
	if (r8(a1 + routine) >= 4)
		return;
	if (r16(Debug_placement_mode) != 0)
		return;
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w16(a1 + inertia, 0);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) + 0x30);
	w8(a1 + anim, AniIDSonAni_Hang2);
	w8(a1 + obj_control, 1);
	w8(a2, 1);
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF);
	a3 = ButtonVine_Trigger;
	w8(a3 + EXT16(W(d0)), r8(a3 + EXT16(W(d0))) | 1);
	SETW(d0, SndID_Blip);
	PlaySound();
	w8(a0 + mapping_frame, 0);
	if (r16(a0 + objoff_30) == 0)
		return;
	w8(a0 + mapping_frame, 1);
	/* return_29936: */
}

/*
 * Object D9 - Invisible sprite that you can hang on to, like the blocks in WFZ.
 * s2.asm: ObjD9 (Sprite_2C92C) .. ObjD9_CheckCharacter_End.
 */
#include "s2.h"

static void ObjD9_Init(void);
static void ObjD9_Main(void);
static void ObjD9_CheckCharacter(void);

/* Sprite_2C92C: */
void ObjD9(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(ObjD9_Index + EXT16(W(d0))));
	/* off_2C93A: ObjD9_Index */
	switch (index) {
	case 0: ObjD9_Init(); break;
	case 2: ObjD9_Main(); break;
	default: not_yet_fatal("ObjD9: routine outside ObjD9_Index");
	}
}

/* loc_2C93E: */
static void ObjD9_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 48 / 2);
	w8(a0 + priority, 4);
	ObjD9_Main();
}

/* loc_2C954: */
static void ObjD9_Main(void)
{
	a2 = a0 + objoff_30;
	a1 = MainCharacter; /* a1=character */
	SETW(d0, r16(Ctrl_1));
	ObjD9_CheckCharacter();
	a1 = Sidekick; /* a1=character */
	a2 += 1;
	SETW(d0, r16(Ctrl_2));
	ObjD9_CheckCharacter();
	MarkObjGone3();
}

/* loc_2C972: */
static void ObjD9_CheckCharacter(void)
{
	if (r8(a2) != 0) {
		SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask));
		if (B(d0) == 0)
			return;
		w8(a1 + obj_control, 0);
		w8(a2, 0);
		w8(a2 + 2, 18);
		SETW(d0, W(d0) & (button_up_mask | button_down_mask | button_left_mask | button_right_mask) << 8);
		if (W(d0) != 0)
			w8(a2 + 2, 60);
		w16(a1 + y_vel, (u16)-0x300);
		return;
	}

	/* loc_2C9A0: */
	if (r8(a2 + 2) != 0) {
		w8(a2 + 2, r8(a2 + 2) - 1);
		if (r8(a2 + 2) != 0)
			return;
	}
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + 0x18);
	if (W(d0) >= 0x30)
		return;
	SETW(d1, r16(a1 + y_pos));
	SETW(d1, W(d1) - r16(a0 + y_pos));
	if (W(d1) >= 0x10)
		return;
	if ((s8)r8(a1 + obj_control) < 0)
		return;
	if (r8(a1 + routine) >= 6)
		return;
	if (r16(Debug_placement_mode) != 0)
		return;
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w16(a1 + inertia, 0);
	w16(a1 + y_pos, r16(a0 + y_pos));
	w8(a1 + anim, AniIDSonAni_Hang2);
	w8(a1 + obj_control, 1);
	w8(a2, 1);
	/* return_2CA08: ObjD9_CheckCharacter_End: */
}

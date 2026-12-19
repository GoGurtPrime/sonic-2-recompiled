/*
 * Object 80 - Vine that you hang off and it moves down from MCZ
 * (and the hook on a chain from WFZ).
 * s2.asm: Obj80 (Sprite_2997C), Obj80_Init, Obj80_MCZ_Init, Obj80_MCZ_Main,
 * Obj80_Action, loc_29B42, loc_29B50, loc_29B5E, Obj80_WFZ_Main.
 */
#include "s2.h"

void Obj80_Init(void);
void Obj80_MCZ_Init(void);
void Obj80_MCZ_Main(void);
void Obj80_WFZ_Main(void);
void Obj80_Action(void);

void Obj80(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj80_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj80_Init(); break;     /* Init */
	case 2: Obj80_MCZ_Main(); break; /* MCZ Vine */
	case 4: Obj80_WFZ_Main(); break; /* WFZ Hook */
	default: not_yet_fatal("Obj80: routine outside Obj80_Index");
	}
}

/* loc_29990: */
void Obj80_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	w8(a0 + y_radius, 256 / 2);
	w8(a0 + render_flags, r8(a0 + render_flags) | (1 << render_flags_explicit_height));
	w16(a0 + objoff_3C, r16(a0 + y_pos));
	if (r8(Current_Zone) != wing_fortress_zone) {
		Obj80_MCZ_Init();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj80_MapUnc_29DD0);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_WfzHook_Fudge, 1, 0));
	Adjust2PArtPointer();
	w16(a0 + objoff_2E, 0xA0);
	SETB(d0, r8(a0 + subtype));
	SETB(d1, B(d0));
	SETB(d0, B(d0) & 0xF);
	if (B(d0) != 0)
		w16(a0 + objoff_2E, 0x60);
	SETB(d0, r8(a0 + subtype));
	w16(a0 + objoff_3A, 2);
	SETB(d1, B(d1) & 0x70);
	if (B(d1) != 0) {
		SETW(d0, r16(a0 + objoff_2E));
		w16(a0 + objoff_38, W(d0));
		w8(a0 + objoff_36, 1);
		w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
		SETW(d0, W(d0) >> 4);
		SETW(d0, W(d0) + 1);
		w8(a0 + mapping_frame, B(d0));
	}
	Obj80_WFZ_Main();
}

/* loc_29A1C: */
void Obj80_MCZ_Init(void)
{
	w32(a0 + mappings, Obj80_MapUnc_29C64);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_VinePulley, 3, 0));
	Adjust2PArtPointer();
	w16(a0 + objoff_2E, 0xB0);
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0)
		w8(a0 + objoff_34, 1);
	w16(a0 + objoff_3A, 2);
	SETB(d0, B(d0) & 0x70);
	if (B(d0) != 0) {
		SETW(d0, r16(a0 + objoff_2E));
		w16(a0 + objoff_38, W(d0));
		w8(a0 + objoff_36, 1);
		w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
		SETW(d0, W(d0) >> 5);
		SETW(d0, W(d0) + 1);
		w8(a0 + mapping_frame, B(d0));
	}
	Obj80_MCZ_Main();
}

/* loc_29A66: */
void Obj80_MCZ_Main(void)
{
	if (r8(a0 + objoff_36) != 0) {
		if (r16(a0 + objoff_30) != 0)
			goto loc_29A8A;
		goto loc_29A7A;
	}
	/* loc_29A74: */
	if (r16(a0 + objoff_30) == 0)
		goto loc_29A8A;

loc_29A7A:
	SETW(d2, r16(a0 + objoff_38));
	if (W(d2) == r16(a0 + objoff_2E))
		goto loc_29AAE;
	SETW(d2, W(d2) + r16(a0 + objoff_3A));
	goto loc_29A94;

loc_29A8A:
	SETW(d2, r16(a0 + objoff_38));
	if (W(d2) == 0)
		goto loc_29AAE;
	SETW(d2, W(d2) - r16(a0 + objoff_3A));

loc_29A94:
	w16(a0 + objoff_38, W(d2));
	SETW(d0, r16(a0 + objoff_3C));
	SETW(d0, W(d0) + W(d2));
	w16(a0 + y_pos, W(d0));
	SETW(d0, W(d2));
	if (W(d0) != 0) {
		SETW(d0, W(d0) >> 5);
		SETW(d0, W(d0) + 1);
	}
	w8(a0 + mapping_frame, B(d0));

loc_29AAE:
	a2 = a0 + objoff_30;
	a1 = MainCharacter; /* a1=character */
	SETW(d0, r16(Ctrl_1));
	Obj80_Action();
	a1 = Sidekick; /* a1=character */
	a2 += 1;
	SETW(d0, r16(Ctrl_2));
	Obj80_Action();
	MarkObjGone();
}

/* loc_29ACC: */
void Obj80_Action(void)
{
	if (r8(a2) == 0)
		goto loc_29B5E;
	if (!(r8(a1 + render_flags) & (1 << render_flags_on_screen)))
		goto loc_29B42;
	if (r8(a1 + routine) >= 4)
		goto loc_29B42;
	SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask));
	if (B(d0) == 0)
		goto loc_29B50;
	w8(a1 + obj_control, 0);
	w8(a2, 0);
	w8(a2 + 2, 18);
	SETW(d0, W(d0) & ((button_up_mask | button_down_mask | button_left_mask | button_right_mask) << 8));
	if (W(d0) != 0)
		w8(a2 + 2, 60);
	if (d0 & (1 << (button_left + 8)))
		w16(a1 + x_vel, (u16)-0x200);
	if (d0 & (1 << (button_right + 8)))
		w16(a1 + x_vel, 0x200);
	w16(a1 + y_vel, (u16)-0x380);
	w8(a1 + status, r8(a1 + status) | (1 << status_player_in_air));
	if (r8(a0 + objoff_34) == 0)
		return;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF);
	a3 = ButtonVine_Trigger;
	a3 = a3 + EXT16(W(d0));
	w8(a3, r8(a3) & ~1);
	return;

loc_29B42:
	w8(a1 + obj_control, 0);
	w8(a2, 0);
	w8(a2 + 2, 60);
	return;

loc_29B50:
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) + 0x94);
	return;

loc_29B5E:
	if (r8(a2 + 2) != 0) {
		w8(a2 + 2, r8(a2 + 2) - 1);
		if (r8(a2 + 2) != 0)
			return;
	}
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + 0x10);
	if (W(d0) >= 0x20)
		return;
	SETW(d1, r16(a1 + y_pos));
	SETW(d1, W(d1) - r16(a0 + y_pos));
	SETW(d1, W(d1) - 0x88);
	if (W(d1) >= 0x18)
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
	w16(a1 + y_pos, r16(a1 + y_pos) + 0x94);
	w8(a1 + anim, AniIDSonAni_Hang2);
	w8(a1 + obj_control, 1);
	w8(a2, 1);
	if (r8(a0 + objoff_34) == 0)
		return;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF);
	a3 = ButtonVine_Trigger;
	w8(a3 + EXT16(W(d0)), r8(a3 + EXT16(W(d0))) | 1);
	SETW(d0, SndID_Blip);
	PlaySound();
	/* return_29BF8: */
}

/* loc_29BFA: */
void Obj80_WFZ_Main(void)
{
	if (r8(a0 + objoff_36) != 0) {
		if (r16(a0 + objoff_30) != 0)
			goto loc_29C1E;
		goto loc_29C0E;
	}
	/* loc_29C08: */
	if (r16(a0 + objoff_30) == 0)
		goto loc_29C1E;

loc_29C0E:
	SETW(d2, r16(a0 + objoff_38));
	if (W(d2) == r16(a0 + objoff_2E))
		goto loc_29C42;
	SETW(d2, W(d2) + r16(a0 + objoff_3A));
	goto loc_29C28;

loc_29C1E:
	SETW(d2, r16(a0 + objoff_38));
	if (W(d2) == 0)
		goto loc_29C42;
	SETW(d2, W(d2) - r16(a0 + objoff_3A));

loc_29C28:
	w16(a0 + objoff_38, W(d2));
	SETW(d0, r16(a0 + objoff_3C));
	SETW(d0, W(d0) + W(d2));
	w16(a0 + y_pos, W(d0));
	SETW(d0, W(d2));
	if (W(d0) != 0) {
		SETW(d0, W(d0) >> 4);
		SETW(d0, W(d0) + 1);
	}
	w8(a0 + mapping_frame, B(d0));

loc_29C42:
	a2 = a0 + objoff_30;
	a1 = MainCharacter; /* a1=character */
	SETW(d0, r16(Ctrl_1));
	Obj80_Action();
	a1 = Sidekick; /* a1=character */
	a2 += 1;
	SETW(d0, r16(Ctrl_2));
	Obj80_Action();
	MarkObjGone();
}

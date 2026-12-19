/*
 * Object B2 - The Tornado (Tails' plane).
 * s2.asm: ObjB2 (Sprite_3A790) .. ObjB2_Animate_Pilot, all its modes and
 * helpers (ObjB2_Main_SCZ, ObjB2_Main_WFZ_Start, ObjB2_Main_WFZ_End,
 * ObjB2_Invisible_grabber, loc_3AD0C, loc_3AD2A, loc_3AD42, ObjB2_Align_plane,
 * ObjB2_Move_*, ObjB2_Horizontal_limit, ObjB2_Vertical_limit,
 * ObjB2_Main_WFZ_Start_load_smoke).
 */
#include "s2.h"

#ifndef signextendB
#define signextendB(v) ((u32)(s32)(s8)(v))
#endif

void ObjB2_Init(void);
void ObjB2_Main_SCZ(void);
void ObjB2_animate(void);
void ObjB2_SCZ_Finished(void);
void ObjB2_Main_WFZ_Start(void);
void ObjB2_Main_WFZ_Start_init(void);
void ObjB2_Main_WFZ_Start_main(void);
void ObjB2_Main_WFZ_Start_shot_down(void);
void ObjB2_Main_WFZ_Start_fall_down(void);
void ObjB2_Main_WFZ_End(void);
void ObjB2_Wait_Leader_position(void);
void ObjB2_Move_Leader_edge(void);
void ObjB2_Wait_for_plane(void);
void ObjB2_Prepare_to_jump(void);
void ObjB2_Jump_to_plane(void);
void ObjB2_Landed_on_plane(void);
void loc_3AB18(void);
void ObjB2_Approaching_ship(void);
void ObjB2_Jump_to_ship(void);
void loc_3AB8A(void);
void ObjB2_Dock_on_DEZ(void);
void ObjB2_Start_DEZ(void);
void ObjB2_Deactivate_level(void);
void ObjB2_Waiting_animation(void);
void ObjB2_Invisible_grabber(void);
void loc_3AC7E(void);
void loc_3AC84(void);
void loc_3ACC8(void);
void loc_3ACF2(void);
void loc_3AD0C(void);
void loc_3AD2A(void);
void loc_3AD42(void);
void loc_3AD54(void);
void loc_3AD5C(void);
void loc_3AD6E(void);
void ObjB2_Align_plane(void);
void ObjB2_Move_with_player(void);
void ObjB2_Move_below_player(void);
void ObjB2_Move_vert(void);
void ObjB2_Move_obbey_player(void);
void ObjB2_Move_vert2(void);
void ObjB2_Horizontal_limit(void);
void ObjB2_Vertical_limit(void);
void ObjB2_Main_WFZ_Start_load_smoke(void);
void ObjB2_Animate_Pilot(void);
static void loc_3A930(void);

/* Sprite_3A790: */
void ObjB2(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3A79E: ObjB2_Index */
	SETW(d1, r16(ObjB2_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjB2_Init(); break;
	case 0x2: ObjB2_Main_SCZ(); break;
	case 0x4: ObjB2_Main_WFZ_Start(); break;
	case 0x6: ObjB2_Main_WFZ_End(); break;
	case 0x8: ObjB2_Invisible_grabber(); break;
	case 0xA: loc_3AD0C(); break;
	case 0xC: loc_3AD2A(); break;
	case 0xE: loc_3AD42(); break;
	default:  not_yet_fatal("ObjB2: routine outside ObjB2_Index");
	}
}

/* loc_3A7AE: */
void ObjB2_Init(void)
{
	LoadSubObject();
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETB(d0, B(d0) - 0x4E);
	w8(a0 + routine, B(d0));
	if (r16(Player_mode) == 2 && B(d0) < 8) {
		w8(a0 + mapping_frame, 4);
		w8(a0 + anim, 1);
	}
	/* BranchTo5_JmpTo45_DisplaySprite */
	DisplaySprite();
}

/* loc_3A7DE: */
void ObjB2_Main_SCZ(void)
{
	u16 saved_x;

	ObjB2_Animate_Pilot();
	if (r16(Debug_placement_mode) != 0) {
		ObjB2_animate();
		return;
	}
	a1 = MainCharacter; /* a1=character */
	SETW(d0, r16(a1 + art_tile));
	SETW(d0, W(d0) & high_priority);
	SETW(d1, r16(a0 + art_tile));
	SETW(d1, W(d1) & drawing_mask);
	SETW(d1, W(d1) | W(d0));
	w16(a0 + art_tile, W(d1));
	saved_x = r16(a0 + x_pos);
	ObjB2_Move_with_player();
	w8(a0 + objoff_2E, r8(a0 + status));
	SETW(d1, 0x1B);
	SETW(d2, 8);
	SETW(d3, 9);
	SETW(d4, saved_x);
	SolidObject();
	ObjB2_Move_obbey_player();
	SETB(d0, r8(a0 + objoff_2E));
	SETB(d1, r8(a0 + status));
	SETB(d0, B(d0) & p1_standing); /* 'on object' bit */
	SETB(d1, B(d1) & p1_standing); /* 'on object' bit */
	SETB(d1, B(d1) ^ B(d0));
	w8(a0 + objoff_2E, B(d1));
	a1 = MainCharacter; /* a1=character */
	SETW(d1, r16(a1 + x_pos));
	SETW(d0, r16(Camera_X_pos));
	w16(Camera_Min_X_pos, W(d0));
	SETW(d2, W(d0));
	SETW(d2, W(d2) + 0x11);
	if (!(W(d1) > W(d2))) {
		SETW(d1, W(d1) + 1);
		w16(a1 + x_pos, W(d1));
	}
	/* loc_3A85E: */
	if (W(d0) < 0x1400) {
		/* loc_3A878: */
		SETW(d0, W(d0) - 0x40);
	} else {
		if (W(d1) >= 0x1568) {
			ObjB2_SCZ_Finished();
			return;
		}
		w8(Control_Locked, 0xFF);
		w16(Ctrl_1_Logical, (button_right_mask << 8) | button_right_mask);
	}
	/* loc_3A87C: */
	w16(Camera_Max_X_pos, W(d0));
	ObjB2_animate();
}

/* loc_3A880: */
void ObjB2_animate(void)
{
	a1 = Ani_objB2_a;
	AnimateSprite();
	DisplaySprite();
}

/* loc_3A88E: */
void ObjB2_SCZ_Finished(void)
{
	ObjB2_Deactivate_level();
	w16(Current_ZoneAndAct, wing_fortress_zone_act_1);
	ObjB2_animate();
}

/* loc_3A89A: */
void ObjB2_Main_WFZ_Start(void)
{
	ObjB2_Animate_Pilot();
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3A8BA + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjB2_Main_WFZ_Start_init(); break;
	case 0x2: ObjB2_Main_WFZ_Start_main(); break;
	case 0x4: ObjB2_Main_WFZ_Start_shot_down(); break;
	case 0x6: ObjB2_Main_WFZ_Start_fall_down(); break;
	default:  not_yet_fatal("ObjB2: routine_secondary outside off_3A8BA");
	}
	a1 = Ani_objB2_a;
	AnimateSprite();
	Obj_DeleteOffScreen();
}

/* loc_3A8C2: */
void ObjB2_Main_WFZ_Start_init(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_32, 0xC0);
	w16(a0 + x_vel, 0x100);
}

/* loc_3A8D4: */
void ObjB2_Main_WFZ_Start_main(void)
{
	u16 saved_x;

	w16(a0 + objoff_32, r16(a0 + objoff_32) - 1);
	if ((s16)r16(a0 + objoff_32) >= 0) {
		saved_x = r16(a0 + x_pos);
		ObjectMove();
		loc_36776();
		SETW(d1, 0x1B);
		SETW(d2, 8);
		SETW(d3, 9);
		SETW(d4, saved_x);
		SolidObject();
		ObjB2_Horizontal_limit();
		return;
	}
	/* loc_3A8FC: */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x60);
	w16(a0 + objoff_32, 1);
	w16(a0 + x_vel, 0x100);
	w16(a0 + y_vel, 0x100);
}

/* loc_3A91A: */
void ObjB2_Main_WFZ_Start_shot_down(void)
{
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 0x1F);
	if (B(d0) == 0) {
		d0 = signextendB(SndID_Scatter);
		PlaySound();
	}
	/* loc_3A92A: */
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		/* loc_3A946: */
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
		loc_3B7BC();
		return;
	}
	loc_3A930();
}

/* loc_3A930: */
static void loc_3A930(void)
{
	ObjB2_Align_plane();
	w16(a0 + objoff_32, r16(a0 + objoff_32) - 1);
	if (r16(a0 + objoff_32) != 0)
		return; /* return_37A48 */
	w16(a0 + objoff_32, 0xE);
	ObjB2_Main_WFZ_Start_load_smoke();
}

/* loc_3A94E: */
void ObjB2_Main_WFZ_Start_fall_down(void)
{
	ObjectMove();
	loc_3A930();
}

/* loc_3A954: */
void ObjB2_Main_WFZ_End(void)
{
	ObjB2_Animate_Pilot();
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_3A970: ObjB2_Main_WFZ_states */
	SETW(d1, r16(ObjB2_Main_WFZ_states + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: ObjB2_Wait_Leader_position(); break;
	case 0x02: ObjB2_Move_Leader_edge(); break;
	case 0x04: ObjB2_Wait_for_plane(); break;
	case 0x06: ObjB2_Prepare_to_jump(); break;
	case 0x08: ObjB2_Jump_to_plane(); break;
	case 0x0A: ObjB2_Landed_on_plane(); break;
	case 0x0C: ObjB2_Approaching_ship(); break;
	case 0x0E: ObjB2_Jump_to_ship(); break;
	case 0x10: ObjB2_Dock_on_DEZ(); break;
	default:   not_yet_fatal("ObjB2: routine_secondary outside ObjB2_Main_WFZ_states");
	}
	a1 = Ani_objB2_a;
	AnimateSprite();
}

/* loc_3A982: */
void ObjB2_Wait_Leader_position(void)
{
	a1 = MainCharacter; /* a1=character */
	if (r16(a1 + y_pos) < 0x5EC)
		return;
	w16(Ctrl_1_Logical, 0);
	w16(a0 + objoff_2E, r16(a0 + objoff_2E) + 1);
	if (r16(a0 + objoff_2E) < 0x40)
		return; /* return_3A99E */
	/* loc_3A9A0: */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + x_pos, 0x2E58);
	w16(a0 + y_pos, 0x66C);
	a1 = MainCharacter; /* a1=character */
	ObjB2_Waiting_animation();
	a2 = ChildObject_3AFBC;
	LoadChildObject();
	w16(a1 + x_pos, 0x3118);
	w16(a1 + y_pos, 0x3F0);
	a2 = ChildObject_3AFB8;
	LoadChildObject();
	w16(a1 + x_pos, 0x3070);
	w16(a1 + y_pos, 0x3B0);
	a2 = ChildObject_3AFB8;
	LoadChildObject();
	w16(a1 + x_pos, 0x3070);
	w16(a1 + y_pos, 0x430);
	a2 = ChildObject_3AFC0;
	LoadChildObject();
	w16(a1 + x_pos, 0);
	w16(a1 + y_pos, 0);
}

/* loc_3AA0E: ObjB2_Move_Leader_egde: */
void ObjB2_Move_Leader_edge(void)
{
	a1 = MainCharacter; /* a1=character */
	if (r16(a1 + x_pos) < 0x2E30) {
		w16(Ctrl_1_Logical, (button_right_mask << 8) | button_right_mask);
		return;
	}
	/* loc_3AA22: */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(Ctrl_1_Logical, 0);
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w16(a1 + inertia, 0);
	w16(Sonic_top_speed, son_maxspeed);
	w16(Sonic_acceleration, son_acceleration);
	w16(Sonic_deceleration, son_deceleration);
	ObjB2_Waiting_animation();
}

/* loc_3AA4C: */
void ObjB2_Wait_for_plane(void)
{
	if (r16(Camera_BG_X_offset) < 0x380) {
		w16(Ctrl_1_Logical, 0);
		ObjB2_Waiting_animation();
		return;
	}
	/* loc_3AA5C: */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + x_vel, 0x100);
	w16(a0 + y_vel, (u16)-0x100);
	w16(a0 + objoff_2A, 0);
	ObjB2_Waiting_animation();
}

/* loc_3AA74: */
void ObjB2_Prepare_to_jump(void)
{
	ObjB2_Waiting_animation();
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) + 1);
	if (r16(a0 + objoff_2A) == 0x30) {
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
		w16(Ctrl_1_Logical, (button_A_mask << 8) | button_A_mask);
		w16(a0 + objoff_2E, 0x38);
		if (r8(Super_Sonic_flag) != 0)
			w16(a0 + objoff_2E, 0x28);
	}
	/* loc_3AAA0: */
	ObjB2_Align_plane();
	DisplaySprite();
}

/* loc_3AAA8: */
void ObjB2_Jump_to_plane(void)
{
	w16(Ctrl_1_Logical, 0);
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) + 1);
	w16(a0 + objoff_2E, r16(a0 + objoff_2E) - 1);
	if ((s16)r16(a0 + objoff_2E) >= 0)
		w16(Ctrl_1_Logical, ((button_right_mask | button_A_mask) << 8) | button_right_mask | button_A_mask);
	/* loc_3AABC: */
	ObjB2_Align_plane();
	if (r8(a0 + status) & (1 << p1_standing_bit)) {
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
		w16(a0 + objoff_2E, 0x20);
		a1 = Level_Layout + 0x0D2;
		w32(a1, 0x501F0025);
		a1 += 4;
		a1 = Level_Layout + 0x1D2;
		w32(a1, 0x25001F50);
		a1 += 4;
		a1 = Level_Layout + 0xBD6;
		w32(a1, 0x501F0025);
		a1 += 4;
		a1 = Level_Layout + 0xCD6;
		w32(a1, 0x25001F50);
		a1 += 4;
	}
	/* BranchTo6_JmpTo45_DisplaySprite: */
	DisplaySprite();
}

/* loc_3AAFE: */
void ObjB2_Landed_on_plane(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) + 1);
	if (r16(a0 + objoff_2A) >= 0x100) {
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
		a1 = EXT16(r16(a0 + objoff_3A)); /* a1=object?? */
		w8(a1 + routine_secondary, 2);
	}
	loc_3AB18();
}

void loc_3AB18(void)
{
	w16(Ctrl_1_Logical, 0);
	a1 = MainCharacter; /* a1=character */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w16(a1 + inertia, 0);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_in_air));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_rolling));
	w32(a1 + mapping_frame, (1u << 24) | (0 << 16) | (AniIDSonAni_Wait << 8) | (AniIDSonAni_Wait << 0));
	w16(a1 + anim_frame_duration, 0x100);
	w8(a1 + y_radius, 38 / 2);
	if (r16(Player_mode) == 2)
		w8(a1 + y_radius, 30 / 2);
	/* loc_3AB60: */
	ObjB2_Align_plane();
	DisplaySprite();
}

/* loc_3AB68: */
void ObjB2_Approaching_ship(void)
{
	w16(Ctrl_1_Logical, 0);
	ObjB2_Waiting_animation();
	if (r16(a0 + objoff_2A) < 0x437) {
		loc_3AB8A();
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	ObjB2_Jump_to_ship();
}

/* loc_3AB7C: */
void ObjB2_Jump_to_ship(void)
{
	if (r16(a0 + objoff_2A) < 0x447)
		w16(Ctrl_1_Logical, (button_A_mask << 8) | button_A_mask);
	loc_3AB8A();
}

void loc_3AB8A(void)
{
	if (r16(a0 + objoff_2A) < 0x460) {
		ObjB2_Dock_on_DEZ();
		return;
	}
	w8(Dynamic_Resize_Routine, 6); /* => LevEvents_WFZ_Routine4 */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	a2 = ChildObject_3AFB8;
	LoadChildObject();
	w16(a1 + x_pos, 0x3090);
	w16(a1 + y_pos, 0x3D0);
	a2 = ChildObject_3AFB8;
	LoadChildObject();
	w16(a1 + x_pos, 0x30C0);
	w16(a1 + y_pos, 0x3F0);
	a2 = ChildObject_3AFB8;
	LoadChildObject();
	w16(a1 + x_pos, 0x3090);
	w16(a1 + y_pos, 0x410);
	ObjB2_Dock_on_DEZ();
}

/* loc_3ABDE: */
void ObjB2_Dock_on_DEZ(void)
{
	if (r16(a0 + objoff_2A) >= 0x9C0) {
		ObjB2_Start_DEZ();
		return;
	}
	SETW(d0, r16(a0 + objoff_2A));
	SETW(d0, W(d0) + 1);
	w16(a0 + objoff_2A, W(d0));
	SETW(d1, r16(a0 + objoff_34));
	SETW(d2, r16(word_3AC16 + EXT16(W(d1))));
	if (W(d0) >= W(d2)) {
		SETW(d1, W(d1) + 2);
		w16(a0 + objoff_34, W(d1));
		a1 = byte_3AC2A + EXT16(W(d1));
		w8(a0 + x_vel, r8(a1));
		a1 += 1;
		w8(a0 + y_vel, r8(a1));
		a1 += 1;
	}
	/* loc_3AC0E: */
	ObjB2_Align_plane();
	DisplaySprite();
}

/* loc_3AC40: */
void ObjB2_Start_DEZ(void)
{
	w16(Current_ZoneAndAct, death_egg_zone_act_1);
	ObjB2_Deactivate_level();
}

/* loc_3AC46: */
void ObjB2_Deactivate_level(void)
{
	w16(Level_Inactive_flag, 1);
	w8(Last_star_pole_hit, 0);
	w8(Last_star_pole_hit_2P, 0);
}

/* loc_3AC56: */
void ObjB2_Waiting_animation(void)
{
	a1 = MainCharacter; /* a1=character */
	w32(a1 + mapping_frame, (1u << 24) | (0 << 16) | (AniIDSonAni_Wait << 8) | (AniIDSonAni_Wait << 0));
	w16(a1 + anim_frame_duration, 0x100);
}

/* loc_3AC6A: */
void ObjB2_Invisible_grabber(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3AC78 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_3AC7E(); break;
	case 0x2: loc_3AC84(); break;
	case 0x4: loc_3ACF2(); break;
	default:  not_yet_fatal("ObjB2: routine_secondary outside off_3AC78");
	}
}

void loc_3AC7E(void)
{
	w8(a0 + collision_flags, col_12x12 | col_special);
	loc_3AC84();
}

void loc_3AC84(void)
{
	if (r8(a0 + collision_property) == 0)
		return; /* return_3ACF0 */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + collision_flags, 0);
	w16(Camera_Y_pos_bias, (screen_height / 2) + 8);
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	w8(a1 + status, r8(a1 + status) | (1 << status_npc_p2_pushing));
	a1 = MainCharacter; /* a1=character */
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) - 0x10);
	w16(a1 + x_pos, W(d0));
	if (r16(Player_mode) == 2)
		w16(a1 + y_pos, r16(a1 + y_pos) - 0x10);
	loc_3ACC8();
}

void loc_3ACC8(void)
{
	w8(a1 + status, r8(a1 + status) | (1 << status_player_x_flip));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_in_air));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_rolling));
	w8(a1 + anim, AniIDSonAni_Hang);
	w8(MainCharacter + obj_control, 1);
	w8(WindTunnel_holding_flag, 1);
	w16(Ctrl_1_Logical, 0);
}

void loc_3ACF2(void)
{
	a1 = MainCharacter; /* a1=character */
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) - 0x10);
	w16(a1 + x_pos, W(d0));
}

/* loc_3AD1C: */
static void loc_3AD1C(void)
{
	u8 old = r8(a0 + status);
	w8(a0 + status, old ^ (1 << status_npc_misc));
	if (old & (1 << status_npc_misc))
		return; /* return_37A48 */
	DisplaySprite();
}

void loc_3AD0C(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3AD1A + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_3AD1C(); break;
	default:  not_yet_fatal("ObjB2: routine_secondary outside off_3AD1A");
	}
}

/* loc_3AD3A: */
static void loc_3AD3A(void)
{
	ObjectMove();
	MarkObjGone();
}

void loc_3AD2A(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3AD38 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_3AD3A(); break;
	default:  not_yet_fatal("ObjB2: routine_secondary outside off_3AD38");
	}
}

void loc_3AD42(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3AD50 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_3AD54(); break;
	case 0x2: loc_3AD5C(); break;
	default:  not_yet_fatal("ObjB2: routine_secondary outside off_3AD50");
	}
}

void loc_3AD54(void)
{
	loc_3AD6E();
	DisplaySprite();
}

void loc_3AD5C(void)
{
	loc_3AD6E();
	a1 = Ani_objB2_b;
	AnimateSprite();
	DisplaySprite();
}

void loc_3AD6E(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - 0xC);
	w16(a0 + x_pos, W(d0));
	SETW(d0, r16(a1 + y_pos));
	SETW(d0, W(d0) + 0x28);
	w16(a0 + y_pos, W(d0));
}

/* loc_3AD8C: */
void ObjB2_Align_plane(void)
{
	u16 saved_x = r16(a0 + x_pos);
	ObjectMove();
	loc_36776();
	SETW(d1, 0x1B);
	SETW(d2, 8);
	SETW(d3, 9);
	SETW(d4, saved_x);
	SolidObject();
}

/* loc_3ADAA: */
void ObjB2_Move_with_player(void)
{
	a1 = MainCharacter; /* a1=character */
	if (!(r8(a1 + status) & (1 << status_player_on_object))) {
		ObjB2_Move_below_player();
		return;
	}
	ObjB2_Move_vert();
	ObjB2_Vertical_limit();
	ObjectMove();
	loc_36776();
}

/* loc_3ADC6: */
void ObjB2_Move_below_player(void)
{
	if (r8(a0 + objoff_2E) != 0) {
		Obj_GetOrientationToPlayer();
		w16(a0 + objoff_38, W(d2));
	}
	/* loc_3ADD4: */
	SETW(d0, 1);
	SETW(d3, r16(a0 + objoff_38));
	if (W(d3) != 0) {
		if ((s16)W(d3) >= 0)
			SETW(d0, -W(d0));
		/* loc_3ADE2: */
		SETW(d3, W(d3) + W(d0));
		w16(a0 + objoff_38, W(d3));
	}
	/* loc_3ADE8: */
	SETW(d1, r16(a1 + x_pos));
	SETW(d1, W(d1) + W(d3));
	w16(a0 + x_pos, W(d1));
	loc_36776();
}

/* loc_3ADF6: */
void ObjB2_Move_vert(void)
{
	if (r8(a0 + objoff_2F) == 0) {
		if (r8(a0 + objoff_2E) == 0)
			return; /* return_3AE38 */
		w8(a0 + objoff_2F, 0xFF);
		w8(a0 + objoff_30, 0);
		w16(a0 + y_vel, 0x200);
		w8(a0 + objoff_31, 0x14);
	}
	/* loc_3AE16: */
	w8(a0 + objoff_31, r8(a0 + objoff_31) - 1);
	if ((s8)r8(a0 + objoff_31) < 0) {
		w8(a0 + objoff_2F, 0);
		w16(a0 + y_vel, 0);
		return;
	}
	/* loc_3AE26: */
	SETW(d0, r16(a0 + y_vel));
	if (!((s16)W(d0) <= -0x100))
		SETW(d0, W(d0) + -0x20);
	/* loc_3AE34: */
	w16(a0 + y_vel, W(d0));
}

/* loc_3AE3A: */
void ObjB2_Move_obbey_player(void)
{
	a1 = MainCharacter; /* a1=character */
	if (!(r8(a1 + status) & (1 << status_player_on_object))) {
		ObjB2_Move_vert2();
		return;
	}
	if (r8(a0 + objoff_2F) == 0) {
		w16(a0 + y_vel, 0);
		SETW(d2, r16(Ctrl_1));
		SETW(d3, 0x80);
		SETW(d2, W(d2) & ((button_up_mask | button_down_mask) << 8));
		if (W(d2) != 0) {
			SETW(d2, W(d2) & (button_down_mask << 8));
			if (W(d2) == 0)
				SETW(d3, -W(d3));
			/* loc_3AE66: */
			w16(a0 + y_vel, W(d3));
			ObjB2_Vertical_limit();
			ObjectMove();
		}
	}
	/* loc_3AE72: */
	Obj_GetOrientationToPlayer();
	d3 = 0x10;
	SETW(d2, W(d2) + W(d3));
	if (W(d2) < 0x20)
		return; /* return_3AE9E */
	SETW(d2, r16(a1 + inertia));
	if ((s16)W(d2) < 0)
		SETW(d2, -W(d2));
	if (W(d2) >= 0x900)
		return;
	if (W(d0) != 0)
		SETW(d3, -W(d3));
	/* loc_3AE94: */
	SETW(d1, r16(a1 + x_pos));
	SETW(d1, W(d1) + W(d3));
	w16(a0 + x_pos, W(d1));
}

/* loc_3AEA0: */
void ObjB2_Move_vert2(void)
{
	if (r8(a0 + objoff_30) == 0) {
		if (r8(a0 + objoff_2E) == 0)
			return; /* return_3AE9E */
		w8(a0 + objoff_30, 0xFF);
		w8(a0 + objoff_2F, 0);
		w16(a0 + y_vel, 0x200);
		w8(a0 + objoff_31, 0x2B);
	}
	/* loc_3AEC0: */
	w8(a0 + objoff_31, r8(a0 + objoff_31) - 1);
	if ((s8)r8(a0 + objoff_31) < 0) {
		w8(a0 + objoff_30, 0);
		w16(a0 + y_vel, 0);
		return;
	}
	/* loc_3AED0: */
	SETW(d0, r16(a0 + y_vel));
	if (!((s16)W(d0) <= -0x100))
		SETW(d0, W(d0) + -0x20);
	/* loc_3AEDE: */
	w16(a0 + y_vel, W(d0));
	ObjB2_Vertical_limit();
	ObjectMove();
}

/* loc_3AEEC: */
void ObjB2_Horizontal_limit(void)
{
	Obj_GetOrientationToPlayer();
	d3 = 0x10;
	SETW(d2, W(d2) + W(d3));
	if (W(d2) < 0x20)
		return; /* return_3AF0A */
	if (W(d0) != 0)
		SETW(d3, -W(d3));
	/* loc_3AF00: */
	SETW(d1, r16(a0 + x_pos));
	SETW(d1, W(d1) - W(d3));
	w16(a1 + x_pos, W(d1));
}

/* loc_3AF0C: */
void ObjB2_Vertical_limit(void)
{
	SETW(d0, r16(Camera_Y_pos));
	SETW(d1, r16(a0 + y_pos));
	SETW(d2, r16(a0 + y_vel));
	if (W(d2) == 0)
		return; /* return_3AF32 */
	if ((s16)W(d2) < 0) {
		SETW(d0, W(d0) + 0x34);
		if (W(d1) < W(d0))
			goto loc_3AF2E;
		return;
	}
	/* loc_3AF26: */
	SETW(d0, W(d0) + 0xA8);
	if (W(d1) < W(d0))
		return; /* return_3AF32 */
loc_3AF2E:
	w16(a0 + y_vel, 0);
}

/* loc_3AF34: */
void ObjB2_Main_WFZ_Start_load_smoke(void)
{
	if (!AllocateObjectAfterCurrent())
		return; /* return_3AF56 */
	w8(a1 + id, ObjID_TornadoSmoke2); /* load objC3 */
	w8(a1 + subtype, 0x90); /* <== ObjC3_SubObjData */
	w16(a1 + objoff_2C, W(a0));
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
}

/* loc_3AF58: */
void ObjB2_Animate_Pilot(void)
{
	w8(a0 + objoff_37, r8(a0 + objoff_37) - 1);
	if ((s8)r8(a0 + objoff_37) >= 0)
		return;
	/* loc_3AF60: */
	w8(a0 + objoff_37, 8);
	d0 = 0;
	SETB(d0, r8(a0 + objoff_36));
	d1 = Tails_pilot_frames_end - Tails_pilot_frames;
	if (r16(Player_mode) == 2)
		d1 = Sonic_pilot_frames_end - Sonic_pilot_frames;
	/* loc_3AF78: */
	SETB(d0, B(d0) + 1);
	if (!(W(d0) < W(d1)))
		d0 = 0;
	/* loc_3AF80: */
	w8(a0 + objoff_36, B(d0));
	if (r16(Player_mode) == 2) {
		SETB(d0, r8(Sonic_pilot_frames + EXT16(W(d0))));
		LoadSonicDynPLC_Part2();
		return;
	}
	/* loc_3AF94: */
	SETB(d0, r8(Tails_pilot_frames + EXT16(W(d0))));
	LoadTailsDynPLC_Part2();
}

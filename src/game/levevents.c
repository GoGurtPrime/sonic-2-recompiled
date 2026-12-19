/*
 * Dynamic level events: screen resizing, boss arenas, earthquakes, etc.
 * s2.asm: LevEvents_EHZ2 .. LevEvents_SCZ2, ScrollBG, PlayLevelMusic,
 * LoadPLC_AnimalExplosion.
 *
 * RunDynamicLevelEvents and LevEvents_EHZ (which only tests the act) are in
 * camera.c.
 */
#include "s2.h"

/* ---------------------------------------------------------------------------
 * Emerald Hill Zone act 2
 * --------------------------------------------------------------------------- */

/* loc_E676: */
void LevEvents_EHZ2_Routine1(void)
{
	if (r16(Two_player_mode) != 0) {
		w16(Camera_Max_X_pos, 0x2920);
		w16(Tails_Max_X_pos, 0x2920);
		return;
	}
	if (r16(Camera_X_pos) < 0x2780)
		return;
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
	w16(Camera_Max_Y_pos_target, 0x390);
	w16(Tails_Max_Y_pos, 0x390);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_EHZ2_Routine2 */
}

/* loc_E6B0: */
void LevEvents_EHZ2_Routine2(void)
{
	if (r16(Camera_X_pos) < 0x28F0)
		return;
	w16(Camera_Min_X_pos, 0x28F0);
	w16(Camera_Max_X_pos, 0x2940);
	w16(Tails_Min_X_pos, 0x28F0);
	w16(Tails_Max_X_pos, 0x2940);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_EHZ2_Routine3 */
	SETW(d0, MusID_FadeOut);
	PlayMusic();
	w8(Boss_spawn_delay, 0);
	w8(Current_Boss_ID, 2);
	d0 = PLCID_EhzBoss;
	LoadPLC();
}

/* loc_E6EE: */
void LevEvents_EHZ2_Routine3(void)
{
	if (r16(Camera_Y_pos) >= 0x388) {
		w16(Camera_Min_Y_pos, 0x388);
		w16(Tails_Min_Y_pos, 0x388);
	}
	w8(Boss_spawn_delay, r8(Boss_spawn_delay) + 1);
	if (r8(Boss_spawn_delay) < 0x5A)
		return;
	if (AllocateObject()) {
		w8(a1 + id, ObjID_EHZBoss); /* load obj56 (EHZ boss) */
		w8(a1 + subtype, 0x81);
		w16(a1 + x_pos, 0x29D0);
		w16(a1 + y_pos, 0x426);
	}
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_EHZ2_Routine4 */
	SETW(d0, MusID_Boss);
	PlayMusic();
}

/* loc_E738: */
void LevEvents_EHZ2_Routine4(void)
{
	if (r8(Boss_defeated_flag) == 0)
		return;
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Max_X_pos, r16(Camera_Max_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
}

void LevEvents_EHZ2(void)
{
	d0 = 0;
	SETB(d0, r8(Dynamic_Resize_Routine));
	SETW(d0, r16(LevEvents_EHZ2_Index + W(d0)));
	switch (r8(Dynamic_Resize_Routine)) {
	case 0: LevEvents_EHZ2_Routine1(); break;
	case 2: LevEvents_EHZ2_Routine2(); break;
	case 4: LevEvents_EHZ2_Routine3(); break;
	case 6: LevEvents_EHZ2_Routine4(); break;
	default: not_yet_fatal("LevEvents_EHZ2: bad Dynamic_Resize_Routine");
	}
}

/* return_E752: */
void LevEvents_001(void)
{
}

/* return_E754: LevEvents_002: */
void LevEvents_WZ(void)
{
}

/* return_E756: */
void LevEvents_003(void)
{
}

/* return_E758: */
void LevEvents_MTZ(void)
{
}

/* ---------------------------------------------------------------------------
 * Metropolis Zone act 3
 * --------------------------------------------------------------------------- */

/* loc_E772: */
void LevEvents_MTZ3_Routine1(void)
{
	if (r16(Camera_X_pos) < 0x2530)
		return;
	w16(Camera_Max_Y_pos, 0x500);
	w16(Camera_Max_Y_pos_target, 0x450);
	w16(Tails_Max_Y_pos, 0x450);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_MTZ3_Routine2 */
}

/* loc_E792: */
void LevEvents_MTZ3_Routine2(void)
{
	if (r16(Camera_X_pos) < 0x2980)
		return;
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
	w16(Camera_Max_Y_pos_target, 0x400);
	w16(Tails_Max_Y_pos, 0x400);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_MTZ3_Routine3 */
}

/* loc_E7B8: */
void LevEvents_MTZ3_Routine3(void)
{
	if (r16(Camera_X_pos) < 0x2A80)
		return;
	w16(Camera_Min_X_pos, 0x2AB0);
	w16(Camera_Max_X_pos, 0x2AB0);
	w16(Tails_Min_X_pos, 0x2AB0);
	w16(Tails_Max_X_pos, 0x2AB0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_MTZ3_Routine4 */
	SETW(d0, MusID_FadeOut);
	PlayMusic();
	w8(Boss_spawn_delay, 0);
	w8(Current_Boss_ID, 7);
	d0 = PLCID_MtzBoss;
	LoadPLC();
}

/* loc_E7F6: */
void LevEvents_MTZ3_Routine4(void)
{
	if (r16(Camera_Y_pos) >= 0x400) {
		w16(Camera_Min_Y_pos, 0x400);
		w16(Tails_Min_Y_pos, 0x400);
	}
	w8(Boss_spawn_delay, r8(Boss_spawn_delay) + 1);
	if (r8(Boss_spawn_delay) < 0x5A)
		return;
	if (AllocateObject())
		w8(a1 + id, ObjID_MTZBoss); /* load obj54 (MTZ boss) */
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_MTZ3_Routine5 */
	SETW(d0, MusID_Boss);
	PlayMusic();
}

/* loc_E82E: */
void LevEvents_MTZ3_Routine5(void)
{
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Max_X_pos, r16(Camera_Max_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
}

/* loc_E75A: */
void LevEvents_MTZ3(void)
{
	d0 = 0;
	SETB(d0, r8(Dynamic_Resize_Routine));
	SETW(d0, r16(LevEvents_MTZ3_Index + W(d0)));
	switch (r8(Dynamic_Resize_Routine)) {
	case 0: LevEvents_MTZ3_Routine1(); break;
	case 2: LevEvents_MTZ3_Routine2(); break;
	case 4: LevEvents_MTZ3_Routine3(); break;
	case 6: LevEvents_MTZ3_Routine4(); break;
	case 8: LevEvents_MTZ3_Routine5(); break;
	default: not_yet_fatal("LevEvents_MTZ3: bad Dynamic_Resize_Routine");
	}
}

/* ---------------------------------------------------------------------------
 * Computes how much the background layer has been scrolled in X and Y and
 * stores result to Camera_BG_X_pos_diff and Camera_BG_Y_pos_diff.
 * Caps maximum scroll speed to 16 pixels per frame in either direction.
 * This is used to decide how much of the BG needs to be reloaded.
 *
 * Used for rising lava/terrain in HTZ, and for WFZ->DEZ transition in WFZ.
 *
 * Input:
 *	d0	Target X position of background
 *	d1	Target Y position of background
 * --------------------------------------------------------------------------- */
/* sub_EB78 */
void ScrollBG(void)
{
	SETW(d0, W(d0) - r16(Camera_BG_X_pos));
	SETW(d0, W(d0) - r16(Camera_BG_X_offset));
	if ((s16)W(d0) >= 0) {
		/* .going_right: */
		if (W(d0) >= 16)
			SETW(d0, 16);
	} else {
		if (!((s16)W(d0) > -16))
			SETW(d0, -16);
	}
	/* .move_x: */
	w8(Camera_BG_X_pos_diff, B(d0));
	SETW(d1, W(d1) - r16(Camera_BG_Y_pos));
	SETW(d1, W(d1) - r16(Camera_BG_Y_offset));
	if ((s16)W(d1) >= 0) {
		/* .going_down: */
		if (W(d1) >= 16)
			SETW(d1, 16);
	} else {
		if (!((s16)W(d1) > -16))
			SETW(d1, -16);
	}
	/* .move_y: */
	w8(Camera_BG_Y_pos_diff, B(d1));
}

/* (The unused routine after ScrollBG, which moves the background with the
 * second controller, is left out.) */

/* ---------------------------------------------------------------------------
 * Wing Fortress Zone
 * --------------------------------------------------------------------------- */

/* loc_E86A: */
void LevEvents_WFZ_Routine1(void)
{
	w32(Camera_BG_X_pos, r32(Camera_X_pos));
	w32(Camera_BG_Y_pos, r32(Camera_Y_pos));
	d0 = 0;
	w16(Camera_BG_X_pos_diff, W(d0));
	w16(Camera_BG_Y_pos_diff, W(d0));
	w16(Camera_BG_X_offset, W(d0));
	w16(Camera_BG_Y_offset, W(d0));
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_WFZ_Routine2 */
}

/* loc_E88E: */
void LevEvents_WFZ_Routine2(void)
{
	if (r16(Camera_X_pos) >= 0x2BC0 && r16(Camera_Y_pos) >= 0x580) {
		w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_WFZ_Routine3 */
		w16(WFZ_BG_Y_Speed, 0);
	}
	w16(Camera_BG_X_pos_diff, r16(Camera_X_pos_diff));
	w16(Camera_BG_Y_pos_diff, r16(Camera_Y_pos_diff));
	SETW(d0, r16(Camera_X_pos));
	SETW(d1, r16(Camera_Y_pos));
	ScrollBG();
}

/* loc_E8C0: */
void LevEvents_WFZ_Routine3(void)
{
	if (r16(Camera_BG_X_offset) != 0x800)
		w16(Camera_BG_X_offset, r16(Camera_BG_X_offset) + 2);
	if ((s16)r16(Camera_BG_X_offset) < 0x600)
		goto LevEvents_WFZ_Routine3_Part2;
	SETW(d0, r16(WFZ_BG_Y_Speed));
	d1 = 4;
	if (W(d0) < 0x840) {
		SETW(d0, W(d0) + W(d1));
		w16(WFZ_BG_Y_Speed, W(d0));
	}
	SETW(d0, W(d0) >> 8);
	w16(Camera_BG_Y_offset, r16(Camera_BG_Y_offset) + W(d0));
	/* loc_E8EC: */
LevEvents_WFZ_Routine3_Part2:
	w16(Camera_BG_X_pos_diff, r16(Camera_X_pos_diff));
	w16(Camera_BG_Y_pos_diff, r16(Camera_Y_pos_diff));
	SETW(d0, r16(Camera_X_pos));
	SETW(d1, r16(Camera_Y_pos));
	ScrollBG();
}

/* loc_E904: */
void LevEvents_WFZ_Routine4(void)
{
	if (r16(Camera_BG_X_offset) != (u16)-0x2C0) {
		w16(Camera_BG_X_offset, r16(Camera_BG_X_offset) - 2);
		if (r16(Camera_BG_Y_offset) != 0x1B81) {
			SETW(d0, r16(WFZ_BG_Y_Speed));
			if (W(d0) != 0) {
				d1 = 4;
				SETW(d1, -W(d1));
				SETW(d0, W(d0) + W(d1));
				w16(WFZ_BG_Y_Speed, W(d0));
				SETW(d0, W(d0) >> 8);
			}
			SETW(d0, W(d0) + 1);
			w16(Camera_BG_Y_offset, r16(Camera_BG_Y_offset) + W(d0));
		}
	}
	w16(Camera_BG_X_pos_diff, r16(Camera_X_pos_diff));
	w16(Camera_BG_Y_pos_diff, r16(Camera_Y_pos_diff));
	SETW(d0, r16(Camera_X_pos));
	SETW(d1, r16(Camera_Y_pos));
	ScrollBG();
}

/* loc_E94A: */
void LevEvents_WFZ_Routine5(void)
{
	if (r16(Camera_X_pos) < 0x2880)
		return;
	if (r16(Camera_Y_pos) < 0x400)
		return;
	w16(WFZ_LevEvent_Subrout, r16(WFZ_LevEvent_Subrout) + 2); /* => LevEvents_WFZ_Routine6 */
	d0 = PLCID_WfzBoss;
	LoadPLC();
	w16(Camera_Min_X_pos, 0x2880);
}

/* loc_E96C: */
void LevEvents_WFZ_Routine6(void)
{
	if (r16(Camera_Y_pos) < 0x500)
		return;
	w16(WFZ_LevEvent_Subrout, r16(WFZ_LevEvent_Subrout) + 2); /* => LevEvents_WFZ_RoutineNull */
	w8(Control_Locked, 0xFF);
	d0 = PLCID_Tornado;
	LoadPLC();
}

/* return_E984: */
void LevEvents_WFZ_RoutineNull(void)
{
}

/* loc_E842: */
void LevEvents_WFZ(void)
{
	d0 = 0;
	SETB(d0, r8(Dynamic_Resize_Routine));
	SETW(d0, r16(LevEvents_WFZ_Index + W(d0)));
	switch (r8(Dynamic_Resize_Routine)) {
	case 0: LevEvents_WFZ_Routine1(); break;
	case 2: LevEvents_WFZ_Routine2(); break;
	case 4: LevEvents_WFZ_Routine3(); break;
	case 6: LevEvents_WFZ_Routine4(); break;
	default: not_yet_fatal("LevEvents_WFZ: bad Dynamic_Resize_Routine");
	}
	SETW(d0, r16(WFZ_LevEvent_Subrout));
	SETW(d0, r16(LevEvents_WFZ_Index2 + W(d0)));
	switch (r16(WFZ_LevEvent_Subrout)) {
	case 0: LevEvents_WFZ_Routine5(); break;
	case 2: LevEvents_WFZ_Routine6(); break;
	case 4: LevEvents_WFZ_RoutineNull(); break;
	default: not_yet_fatal("LevEvents_WFZ: bad WFZ_LevEvent_Subrout");
	}
}

/* ---------------------------------------------------------------------------
 * Hill Top Zone act 1
 * --------------------------------------------------------------------------- */

/* loc_E9A2: */
void LevEvents_HTZ_Routine1(void)
{
	if (r16(Camera_Y_pos) < 0x400)
		goto LevEvents_HTZ_Routine1_Part2;
	if (r16(Camera_X_pos) < 0x1800)
		goto LevEvents_HTZ_Routine1_Part2;
	w8(Screen_Shaking_Flag_HTZ, 1);
	w32(Camera_BG_X_pos, r32(Camera_X_pos));
	w32(Camera_BG_Y_pos, r32(Camera_Y_pos));
	d0 = 0;
	w16(Camera_BG_X_pos_diff, W(d0));
	w16(Camera_BG_Y_pos_diff, W(d0));
	w16(Camera_BG_X_offset, W(d0));
	w16(Camera_BG_Y_offset, 320);
	w16(Camera_BG_Y_pos, r16(Camera_BG_Y_pos) - 0x100);
	w16(HTZ_Terrain_Delay, 0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_HTZ_Routine2 */
	return;

LevEvents_HTZ_Routine1_Part2:
	if (r8(Screen_Shaking_Flag_HTZ) == 0)
		return;
	SETW(d0, 0x200);
	d1 = 0;
	w16(Camera_BG_X_pos_diff, W(d1));
	w16(Camera_BG_Y_pos_diff, W(d1));
	ScrollBG();
	SETW(d1, W(d1) | W(d0));
	if (W(d1) != 0)
		return;
	w8(Screen_Shaking_Flag_HTZ, 0);
}

/* loc_EA0E: */
void LevEvents_HTZ_Routine2(void)
{
	if (r16(Camera_X_pos) < 0x1978)
		goto LevEvents_HTZ_Routine2_Continue;
	if (r16(Camera_X_pos) < 0x1E00)
		goto keep_shaking;
	w8(Screen_Shaking_Flag, 0);
	goto LevEvents_HTZ_Routine2_Continue;

keep_shaking:
	if (r8(HTZ_Terrain_Direction) != 0)
		goto sinking;
	if (r16(Camera_BG_Y_offset) == 320)
		goto flip_delay;
	SETW(d0, r16(Level_frame_counter));
	SETW(d1, W(d0));
	SETW(d0, W(d0) & 3);
	if (W(d0) != 0)
		goto LevEvents_HTZ_Routine2_Continue;
	w16(Camera_BG_Y_offset, r16(Camera_BG_Y_offset) + 1);
	SETW(d1, W(d1) & 0x3F);
	if (W(d1) != 0)
		goto LevEvents_HTZ_Routine2_Continue;
	SETW(d0, SndID_Rumbling2); /* rumbling sound */
	PlaySound();
	goto LevEvents_HTZ_Routine2_Continue;

sinking:
	if (r16(Camera_BG_Y_offset) == 224)
		goto flip_delay;
	SETW(d0, r16(Level_frame_counter));
	SETW(d1, W(d0));
	SETW(d0, W(d0) & 3);
	if (W(d0) != 0)
		goto LevEvents_HTZ_Routine2_Continue;
	w16(Camera_BG_Y_offset, r16(Camera_BG_Y_offset) - 1);
	SETW(d1, W(d1) & 0x3F);
	if (W(d1) != 0)
		goto LevEvents_HTZ_Routine2_Continue;
	SETW(d0, SndID_Rumbling2);
	PlaySound();
	goto LevEvents_HTZ_Routine2_Continue;

flip_delay:
	w8(Screen_Shaking_Flag, 0);
	w16(HTZ_Terrain_Delay, r16(HTZ_Terrain_Delay) - 1);
	if ((s16)r16(HTZ_Terrain_Delay) >= 0)
		goto LevEvents_HTZ_Routine2_Continue;
	w16(HTZ_Terrain_Delay, 0x78);
	w8(HTZ_Terrain_Direction, r8(HTZ_Terrain_Direction) ^ 1);
	w8(Screen_Shaking_Flag, 1);

	/* loc_EAA0: */
LevEvents_HTZ_Routine2_Continue:
	if (r16(Camera_X_pos) < 0x1800)
		goto exit_left;
	if (r16(Camera_X_pos) >= 0x1F00)
		goto exit_right;
	w16(Camera_BG_X_pos_diff, r16(Camera_X_pos_diff));
	w16(Camera_BG_Y_pos_diff, r16(Camera_Y_pos_diff));
	SETW(d0, r16(Camera_X_pos));
	SETW(d1, r16(Camera_Y_pos));
	ScrollBG();
	return;

exit_left:
	w32(Camera_BG_X_pos, 0x4000000);
	d0 = 0;
	w32(Camera_BG_Y_pos, d0);
	w32(Camera_BG_X_offset, d0);
	w8(HTZ_Terrain_Direction, B(d0));
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) - 2); /* => LevEvents_HTZ_Routine1 */
	SETW(d0, MusID_StopSFX);
	PlaySound();
	return;

exit_right:
	w32(Camera_BG_X_pos, 0x4000000);
	d0 = 0;
	w32(Camera_BG_Y_pos, d0);
	w32(Camera_BG_X_offset, d0);
	w8(HTZ_Terrain_Direction, B(d0));
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_HTZ_Routine3 */
	SETW(d0, MusID_StopSFX);
	PlaySound();
}

/* loc_EB14: */
void LevEvents_HTZ_Routine3(void)
{
	if (r16(Camera_X_pos) >= 0x1F00)
		goto LevEvents_HTZ_Routine3_Part2;
	w8(Screen_Shaking_Flag_HTZ, 1);
	w32(Camera_BG_X_pos, r32(Camera_X_pos));
	w32(Camera_BG_Y_pos, r32(Camera_Y_pos));
	d0 = 0;
	w16(Camera_BG_X_pos_diff, W(d0));
	w16(Camera_BG_Y_pos_diff, W(d0));
	w16(Camera_BG_X_offset, W(d0));
	w16(Camera_BG_Y_offset, 320);
	w16(Camera_BG_Y_pos, r16(Camera_BG_Y_pos) - 0x100);
	w16(HTZ_Terrain_Delay, 0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) - 2); /* => LevEvents_HTZ_Routine2 */
	return;

	/* loc_EB54: */
LevEvents_HTZ_Routine3_Part2:
	if (r8(Screen_Shaking_Flag_HTZ) == 0)
		return;
	SETW(d0, 0x200);
	d1 = 0;
	w16(Camera_BG_X_pos_diff, W(d1));
	w16(Camera_BG_Y_pos_diff, W(d1));
	ScrollBG();
	SETW(d1, W(d1) | W(d0));
	if (W(d1) != 0)
		return;
	w8(Screen_Shaking_Flag_HTZ, 0);
}

/* ---------------------------------------------------------------------------
 * Hill Top Zone act 2
 * --------------------------------------------------------------------------- */

/* loc_EC0E: */
void LevEvents_HTZ2_Routine1(void)
{
	if (r16(Camera_X_pos) < 0x14C0)
		goto LevEvents_HTZ2_Routine1_Part2;
	w8(Screen_Shaking_Flag_HTZ, 1);
	w32(Camera_BG_X_pos, r32(Camera_X_pos));
	w32(Camera_BG_Y_pos, r32(Camera_Y_pos));
	d0 = 0;
	w16(Camera_BG_X_pos_diff, W(d0));
	w16(Camera_BG_Y_pos_diff, W(d0));
	w16(Camera_BG_X_offset, W(d0));
	w16(Camera_BG_Y_offset, 0x2C0);
	w16(Camera_BG_Y_pos, r16(Camera_BG_Y_pos) - 0x100);
	w16(HTZ_Terrain_Delay, 0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_HTZ2_Routine2 */
	if (r16(Camera_Y_pos) < 0x380)
		return;
	w16(Camera_BG_X_offset, -0x680);
	w16(Camera_BG_X_pos, r16(Camera_BG_X_pos) + 0x480);
	w16(Camera_BG_Y_offset, 0x300);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 6); /* => LevEvents_HTZ2_Routine5 */
	return;

LevEvents_HTZ2_Routine1_Part2:
	if (r8(Screen_Shaking_Flag_HTZ) == 0)
		return;
	SETW(d0, 0x200);
	d1 = 0;
	w16(Camera_BG_X_pos_diff, W(d1));
	w16(Camera_BG_Y_pos_diff, W(d1));
	ScrollBG();
	SETW(d1, W(d1) | W(d0));
	if (W(d1) != 0)
		return;
	w8(Screen_Shaking_Flag_HTZ, 0);
}

/* loc_EC90: */
void LevEvents_HTZ2_Routine2(void)
{
	if (r16(Camera_X_pos) < 0x1678)
		goto LevEvents_HTZ2_Routine2_Continue;
	if (r16(Camera_X_pos) < 0x1A00)
		goto keep_shaking;
	w8(Screen_Shaking_Flag, 0);
	goto LevEvents_HTZ2_Routine2_Continue;

keep_shaking:
	if (r8(HTZ_Terrain_Direction) != 0)
		goto sinking;
	if (r16(Camera_BG_Y_offset) == 0x2C0)
		goto flip_delay;
	SETW(d0, r16(Level_frame_counter));
	SETW(d1, W(d0));
	SETW(d0, W(d0) & 3);
	if (W(d0) != 0)
		goto LevEvents_HTZ2_Routine2_Continue;
	w16(Camera_BG_Y_offset, r16(Camera_BG_Y_offset) + 1);
	SETW(d1, W(d1) & 0x3F);
	if (W(d1) != 0)
		goto LevEvents_HTZ2_Routine2_Continue;
	SETW(d0, SndID_Rumbling2);
	PlaySound();
	goto LevEvents_HTZ2_Routine2_Continue;

sinking:
	if (r16(Camera_BG_Y_offset) == 0)
		goto flip_delay;
	SETW(d0, r16(Level_frame_counter));
	SETW(d1, W(d0));
	SETW(d0, W(d0) & 3);
	if (W(d0) != 0)
		goto LevEvents_HTZ2_Routine2_Continue;
	w16(Camera_BG_Y_offset, r16(Camera_BG_Y_offset) - 1);
	SETW(d1, W(d1) & 0x3F);
	if (W(d1) != 0)
		goto LevEvents_HTZ2_Routine2_Continue;
	SETW(d0, SndID_Rumbling2);
	PlaySound();
	goto LevEvents_HTZ2_Routine2_Continue;

flip_delay:
	w8(Screen_Shaking_Flag, 0);
	w16(HTZ_Terrain_Delay, r16(HTZ_Terrain_Delay) - 1);
	if ((s16)r16(HTZ_Terrain_Delay) >= 0)
		goto LevEvents_HTZ2_Routine2_Continue;
	w16(HTZ_Terrain_Delay, 0x78);
	w8(HTZ_Terrain_Direction, r8(HTZ_Terrain_Direction) ^ 1);
	w8(Screen_Shaking_Flag, 1);

	/* loc_ED22: */
LevEvents_HTZ2_Routine2_Continue:
	if (r16(Camera_X_pos) < 0x14C0)
		goto exit_left;
	if (r16(Camera_X_pos) >= 0x1B00)
		goto exit_right;
	w16(Camera_BG_X_pos_diff, r16(Camera_X_pos_diff));
	w16(Camera_BG_Y_pos_diff, r16(Camera_Y_pos_diff));
	SETW(d0, r16(Camera_X_pos));
	SETW(d1, r16(Camera_Y_pos));
	ScrollBG();
	return;

exit_left:
	w32(Camera_BG_X_pos, 0x4000000);
	d0 = 0;
	w32(Camera_BG_Y_pos, d0);
	w32(Camera_BG_X_offset, d0);
	w8(HTZ_Terrain_Direction, B(d0));
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) - 2); /* => LevEvents_HTZ2_Routine1 */
	SETW(d0, MusID_StopSFX);
	PlaySound();
	return;

exit_right:
	w32(Camera_BG_X_pos, 0x4000000);
	d0 = 0;
	w32(Camera_BG_Y_pos, d0);
	w32(Camera_BG_X_offset, d0);
	w8(HTZ_Terrain_Direction, B(d0));
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_HTZ2_Routine3 */
	SETW(d0, MusID_StopSFX);
	PlaySound();
}

/* loc_ED96: */
void LevEvents_HTZ2_Routine3(void)
{
	if (r16(Camera_X_pos) >= 0x1B00)
		goto LevEvents_HTZ2_Routine3_Part2;
	w8(Screen_Shaking_Flag_HTZ, 1);
	w32(Camera_BG_X_pos, r32(Camera_X_pos));
	w32(Camera_BG_Y_pos, r32(Camera_Y_pos));
	d0 = 0;
	w16(Camera_BG_X_pos_diff, W(d0));
	w16(Camera_BG_Y_pos_diff, W(d0));
	w16(Camera_BG_X_offset, W(d0));
	w16(Camera_BG_Y_offset, 0x2C0);
	w16(Camera_BG_Y_pos, r16(Camera_BG_Y_pos) - 0x100);
	w16(HTZ_Terrain_Delay, 0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) - 2); /* => LevEvents_HTZ2_Routine2 */
	return;

LevEvents_HTZ2_Routine3_Part2:
	if (r8(Screen_Shaking_Flag_HTZ) == 0)
		return;
	SETW(d0, 0x200);
	d1 = 0;
	w16(Camera_BG_X_pos_diff, W(d1));
	w16(Camera_BG_Y_pos_diff, W(d1));
	ScrollBG();
	SETW(d1, W(d1) | W(d0));
	if (W(d1) != 0)
		return;
	w8(Screen_Shaking_Flag_HTZ, 0);
}

/* loc_EDFA: */
void LevEvents_HTZ2_Routine4(void)
{
	if (r16(Camera_X_pos) < 0x15F0)
		goto LevEvents_HTZ2_Routine4_Continue;
	if (r16(Camera_X_pos) >= 0x1AC0)
		goto LevEvents_HTZ2_Routine4_Continue;
	if (r8(HTZ_Terrain_Direction) != 0)
		goto sinking;
	if (r16(Camera_BG_Y_offset) == 0x300)
		goto flip_delay;
	SETW(d0, r16(Level_frame_counter));
	SETW(d1, W(d0));
	SETW(d0, W(d0) & 3);
	if (W(d0) != 0)
		goto LevEvents_HTZ2_Routine4_Continue;
	w16(Camera_BG_Y_offset, r16(Camera_BG_Y_offset) + 1);
	SETW(d1, W(d1) & 0x3F);
	if (W(d1) != 0)
		goto LevEvents_HTZ2_Routine4_Continue;
	SETW(d0, SndID_Rumbling2);
	PlaySound();
	goto LevEvents_HTZ2_Routine4_Continue;

sinking:
	if (r16(Camera_BG_Y_offset) == 0)
		goto flip_delay;
	SETW(d0, r16(Level_frame_counter));
	SETW(d1, W(d0));
	SETW(d0, W(d0) & 3);
	if (W(d0) != 0)
		goto LevEvents_HTZ2_Routine4_Continue;
	w16(Camera_BG_Y_offset, r16(Camera_BG_Y_offset) - 1);
	SETW(d1, W(d1) & 0x3F);
	if (W(d1) != 0)
		goto LevEvents_HTZ2_Routine4_Continue;
	SETW(d0, SndID_Rumbling2);
	PlaySound();
	goto LevEvents_HTZ2_Routine4_Continue;

flip_delay:
	w8(Screen_Shaking_Flag, 0);
	w16(HTZ_Terrain_Delay, r16(HTZ_Terrain_Delay) - 1);
	if ((s16)r16(HTZ_Terrain_Delay) >= 0)
		goto LevEvents_HTZ2_Routine4_Continue;
	w16(HTZ_Terrain_Delay, 0x78);
	w8(HTZ_Terrain_Direction, r8(HTZ_Terrain_Direction) ^ 1);
	w8(Screen_Shaking_Flag, 1);

LevEvents_HTZ2_Routine4_Continue:
	if (r16(Camera_X_pos) < 0x14C0)
		goto exit_left;
	if (r16(Camera_X_pos) >= 0x1B00)
		goto exit_right;
	w16(Camera_BG_X_pos_diff, r16(Camera_X_pos_diff));
	w16(Camera_BG_Y_pos_diff, r16(Camera_Y_pos_diff));
	SETW(d0, r16(Camera_X_pos));
	SETW(d1, r16(Camera_Y_pos));
	ScrollBG();
	return;

exit_left:
	w32(Camera_BG_X_pos, 0x4000000);
	d0 = 0;
	w32(Camera_BG_Y_pos, d0);
	w32(Camera_BG_X_offset, d0);
	w8(HTZ_Terrain_Direction, B(d0));
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) - 6); /* => LevEvents_HTZ2_Routine1 */
	SETW(d0, MusID_StopSFX);
	PlaySound();
	return;

exit_right:
	w32(Camera_BG_X_pos, 0x4000000);
	d0 = 0;
	w32(Camera_BG_Y_pos, d0);
	w32(Camera_BG_X_offset, d0);
	w8(HTZ_Terrain_Direction, B(d0));
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_HTZ2_Routine5 */
	SETW(d0, MusID_StopSFX);
	PlaySound();
}

/* loc_EEF8: */
void LevEvents_HTZ2_Routine5(void)
{
	if (r16(Camera_X_pos) >= 0x1B00)
		goto LevEvents_HTZ2_Routine5_Part2;
	w8(Screen_Shaking_Flag_HTZ, 1);
	w32(Camera_BG_X_pos, r32(Camera_X_pos));
	w32(Camera_BG_Y_pos, r32(Camera_Y_pos));
	d0 = 0;
	w16(Camera_BG_X_pos_diff, W(d0));
	w16(Camera_BG_Y_pos_diff, W(d0));
	w16(Camera_BG_X_offset, -0x680);
	w16(Camera_BG_X_pos, r16(Camera_BG_X_pos) + 0x480);
	w16(Camera_BG_Y_offset, 0x300);
	w16(Camera_BG_Y_pos, r16(Camera_BG_Y_pos) - 0x100);
	w16(HTZ_Terrain_Delay, 0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) - 2); /* => LevEvents_HTZ2_Routine4 */
	return;

LevEvents_HTZ2_Routine5_Part2:
	if (r8(Screen_Shaking_Flag_HTZ) == 0)
		return;
	SETW(d0, 0x200);
	d1 = 0;
	w16(Camera_BG_X_pos_diff, W(d1));
	w16(Camera_BG_Y_pos_diff, W(d1));
	ScrollBG();
	SETW(d1, W(d1) | W(d0));
	if (W(d1) != 0)
		return;
	w8(Screen_Shaking_Flag_HTZ, 0);
}

/* sub_EF66: */
void LevEvents_HTZ2_Prepare(void)
{
	if (r16(Camera_X_pos) < 0x2B00)
		return;
	if ((s8)r8(Dynamic_Resize_Routine) >= 0xA)
		return;
	w8(Dynamic_Resize_Routine, 0xA); /* => LevEvents_HTZ2_Routine6 */
	w8(Screen_Shaking_Flag_HTZ, 0);
}

/* loc_EF84: */
void LevEvents_HTZ2_Routine6(void)
{
	if (r16(Camera_X_pos) < 0x2C50)
		return;
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
	w16(Camera_Max_Y_pos_target, 0x480);
	w16(Tails_Max_Y_pos, 0x480);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_HTZ2_Routine7 */
}

/* loc_EFAA: */
void LevEvents_HTZ2_Routine7(void)
{
	if (r16(Camera_X_pos) < 0x2EDF)
		return;
	w16(Camera_Min_X_pos, 0x2EE0);
	w16(Camera_Max_X_pos, 0x2F5E);
	w16(Tails_Min_X_pos, 0x2EE0);
	w16(Tails_Max_X_pos, 0x2F5E);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_HTZ2_Routine8 */
	SETW(d0, MusID_FadeOut);
	PlayMusic();
	w8(Boss_spawn_delay, 0);
	w8(Current_Boss_ID, 3);
	d0 = PLCID_HtzBoss;
	LoadPLC();
}

/* loc_EFE8: */
void LevEvents_HTZ2_Routine8(void)
{
	if (r16(Camera_Y_pos) >= 0x478) {
		w16(Camera_Min_Y_pos, 0x478);
		w16(Tails_Min_Y_pos, 0x478);
	}
	w8(Boss_spawn_delay, r8(Boss_spawn_delay) + 1);
	if (r8(Boss_spawn_delay) < 0x5A)
		return;
	if (AllocateObject())
		w8(a1 + id, ObjID_HTZBoss); /* load obj52 (HTZ boss) */
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2); /* => LevEvents_HTZ2_Routine9 */
	SETW(d0, MusID_Boss);
	PlayMusic();
}

/* loc_F020: */
void LevEvents_HTZ2_Routine9(void)
{
	if (r8(Boss_defeated_flag) == 0)
		return;
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Max_X_pos, r16(Camera_Max_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
	if (r16(Camera_X_pos) < 0x30E0)
		return;
	if (r16(Camera_Min_Y_pos) >= 0x428)
		w16(Camera_Min_Y_pos, r16(Camera_Min_Y_pos) - 2);
	if (r16(Camera_Max_Y_pos_target) >= 0x430)
		w16(Camera_Max_Y_pos_target, r16(Camera_Max_Y_pos_target) - 2);
}

/* sub_EBEA: */
void LevEvents_HTZ2(void)
{
	LevEvents_HTZ2_Prepare();
	d0 = 0;
	SETB(d0, r8(Dynamic_Resize_Routine));
	SETW(d0, r16(LevEvents_HTZ2_Index + W(d0)));
	switch (r8(Dynamic_Resize_Routine)) {
	case 0x00: LevEvents_HTZ2_Routine1(); break; /* earthquake left */
	case 0x02: LevEvents_HTZ2_Routine2(); break; /* earthquake (top) */
	case 0x04: LevEvents_HTZ2_Routine3(); break; /* earthquake right (top) */
	case 0x06: LevEvents_HTZ2_Routine4(); break; /* earthquake (bottom) */
	case 0x08: LevEvents_HTZ2_Routine5(); break; /* earthquake right (bottom) */
	case 0x0A: LevEvents_HTZ2_Routine6(); break; /* boss area cutoff */
	case 0x0C: LevEvents_HTZ2_Routine7(); break; /* boss area camera shift */
	case 0x0E: LevEvents_HTZ2_Routine8(); break; /* boss begin */
	case 0x10: LevEvents_HTZ2_Routine9(); break; /* boss end / extend camera */
	default: not_yet_fatal("LevEvents_HTZ2: bad Dynamic_Resize_Routine");
	}
}

/* loc_E986: */
void LevEvents_HTZ(void)
{
	if (r8(Current_Act) != 0) {
		LevEvents_HTZ2();
		return;
	}
	d0 = 0;
	SETB(d0, r8(Dynamic_Resize_Routine));
	SETW(d0, r16(LevEvents_HTZ_Index + W(d0)));
	switch (r8(Dynamic_Resize_Routine)) {
	case 0: LevEvents_HTZ_Routine1(); break; /* left of earthquake */
	case 2: LevEvents_HTZ_Routine2(); break; /* earthquake */
	case 4: LevEvents_HTZ_Routine3(); break; /* right of earthquake */
	default: not_yet_fatal("LevEvents_HTZ: bad Dynamic_Resize_Routine");
	}
}

/* return_F05A: */
void LevEvents_HPZ(void)
{
}

/* return_F05C: */
void LevEvents_009(void)
{
}

/* ---------------------------------------------------------------------------
 * Oil Ocean Zone
 * --------------------------------------------------------------------------- */

/* loc_F07C: */
void LevEvents_OOZ2_Routine1(void)
{
	if (r16(Camera_X_pos) < 0x2668)
		return;
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
	w16(Oil + y_pos, 0x2D8);
	w16(Camera_Max_Y_pos_target, 0x1E0);
	w16(Tails_Max_Y_pos, 0x1E0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
}

/* loc_F0A8: */
void LevEvents_OOZ2_Routine2(void)
{
	if (r16(Camera_X_pos) < 0x2880)
		return;
	w16(Camera_Min_X_pos, 0x2880);
	w16(Camera_Max_X_pos, 0x28C0);
	w16(Tails_Min_X_pos, 0x2880);
	w16(Tails_Max_X_pos, 0x28C0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	SETW(d0, MusID_FadeOut);
	PlayMusic();
	w8(Boss_spawn_delay, 0);
	w8(Current_Boss_ID, 8);
	d0 = PLCID_OozBoss;
	LoadPLC();
	d0 = PalID_OOZ_B;
	PalLoad_Now();
}

/* loc_F0EC: */
void LevEvents_OOZ2_Routine3(void)
{
	if (r16(Camera_Y_pos) >= 0x1D8) {
		w16(Camera_Min_Y_pos, 0x1D8);
		w16(Tails_Min_Y_pos, 0x1D8);
	}
	w8(Boss_spawn_delay, r8(Boss_spawn_delay) + 1);
	if (r8(Boss_spawn_delay) < 0x5A)
		return;
	if (AllocateObject())
		w8(a1 + id, ObjID_OOZBoss); /* load obj55 (OOZ boss) */
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	SETW(d0, MusID_Boss);
	PlayMusic();
}

/* loc_F124: */
void LevEvents_OOZ2_Routine4(void)
{
	if (r8(Boss_defeated_flag) == 0)
		return;
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Max_X_pos, r16(Camera_Max_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
}

/* loc_F066: */
void LevEvents_OOZ2(void)
{
	d0 = 0;
	SETB(d0, r8(Dynamic_Resize_Routine));
	SETW(d0, r16(LevEvents_OOZ2_Index + W(d0)));
	switch (r8(Dynamic_Resize_Routine)) {
	case 0: LevEvents_OOZ2_Routine1(); break;
	case 2: LevEvents_OOZ2_Routine2(); break;
	case 4: LevEvents_OOZ2_Routine3(); break;
	case 6: LevEvents_OOZ2_Routine4(); break;
	default: not_yet_fatal("LevEvents_OOZ2: bad Dynamic_Resize_Routine");
	}
}

/* loc_F05E: */
void LevEvents_OOZ(void)
{
	if (r8(Current_Act) != 0)
		LevEvents_OOZ2();
}

/* ---------------------------------------------------------------------------
 * Mystic Cave Zone
 * --------------------------------------------------------------------------- */

/* loc_F15C: */
void LevEvents_MCZ2_Routine1(void)
{
	if (r16(Two_player_mode) != 0) {
		w16(Camera_Max_X_pos, 0x2100);
		w16(Tails_Max_X_pos, 0x2100);
		return;
	}
	if (r16(Camera_X_pos) < 0x2080)
		return;
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
	w16(Camera_Max_Y_pos_target, 0x5D0);
	w16(Tails_Max_Y_pos, 0x5D0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
}

/* loc_F196: */
void LevEvents_MCZ2_Routine2(void)
{
	if (r16(Camera_X_pos) < 0x20F0)
		return;
	w16(Camera_Max_X_pos, 0x20F0);
	w16(Camera_Min_X_pos, 0x20F0);
	w16(Tails_Max_X_pos, 0x20F0);
	w16(Tails_Min_X_pos, 0x20F0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	SETW(d0, MusID_FadeOut);
	PlayMusic();
	w8(Boss_spawn_delay, 0);
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtUnc_FallingRocks), VRAM, WRITE));
	a6 = VDP_data_port;
	a2 = ArtUnc_FallingRocks;

	d0 = 7;
	do {
		for (int i = 0; i < 8; i++) {
			w32(a6, r32(a2));
			a2 += 4;
		}
	} while (dbf(&d0));

	w8(Current_Boss_ID, 5);
	d0 = PLCID_MczBoss;
	LoadPLC();
	d0 = PalID_MCZ_B;
	PalLoad_Now();
}

/* loc_F206: */
void LevEvents_MCZ2_Routine3(void)
{
	if (r16(Camera_Y_pos) >= 0x5C8) {
		w16(Camera_Min_Y_pos, 0x5C8);
		w16(Tails_Min_Y_pos, 0x5C8);
	}
	w8(Boss_spawn_delay, r8(Boss_spawn_delay) + 1);
	if (r8(Boss_spawn_delay) < 0x5A)
		return;
	if (AllocateObject())
		w8(a1 + id, ObjID_MCZBoss); /* load obj57 (MCZ boss) */
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	SETW(d0, MusID_Boss);
	PlayMusic();
}

/* loc_F23E: */
void LevEvents_MCZ2_Routine4(void)
{
	if (r8(Screen_Shaking_Flag) != 0) {
		SETW(d0, r16(Level_frame_counter));
		SETW(d0, W(d0) & 0x1F);
		if (W(d0) == 0) {
			SETW(d0, SndID_Rumbling2);
			PlaySound();
		}
	}
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Max_X_pos, r16(Camera_Max_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
}

/* loc_F146: */
void LevEvents_MCZ2(void)
{
	d0 = 0;
	SETB(d0, r8(Dynamic_Resize_Routine));
	SETW(d0, r16(LevEvents_MCZ2_Index + W(d0)));
	switch (r8(Dynamic_Resize_Routine)) {
	case 0: LevEvents_MCZ2_Routine1(); break;
	case 2: LevEvents_MCZ2_Routine2(); break;
	case 4: LevEvents_MCZ2_Routine3(); break;
	case 6: LevEvents_MCZ2_Routine4(); break;
	default: not_yet_fatal("LevEvents_MCZ2: bad Dynamic_Resize_Routine");
	}
}

/* loc_F13E: */
void LevEvents_MCZ(void)
{
	if (r8(Current_Act) != 0)
		LevEvents_MCZ2();
}

/* ---------------------------------------------------------------------------
 * Casino Night Zone
 * --------------------------------------------------------------------------- */

/* loc_F28E: */
void LevEvents_CNZ2_Routine1(void)
{
	if (r16(Two_player_mode) != 0) {
		w16(Camera_Max_X_pos, 0x26A0);
		w16(Tails_Max_X_pos, 0x26A0);
		return;
	}
	if (r16(Camera_X_pos) < 0x27C0)
		return;
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
	w16(Camera_Max_Y_pos_target, 0x62E);
	w16(Tails_Max_Y_pos, 0x62E);
	w8(Level_Layout + 0xC54, 0xF9);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
}

/* loc_F2CE: */
void LevEvents_CNZ2_Routine2(void)
{
	if (r16(Camera_X_pos) < 0x2890)
		return;
	w8(Level_Layout + 0xC50, 0xF9);
	w16(Camera_Min_X_pos, 0x2860);
	w16(Camera_Max_X_pos, 0x28E0);
	w16(Tails_Min_X_pos, 0x2860);
	w16(Tails_Max_X_pos, 0x28E0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	SETW(d0, MusID_FadeOut);
	PlayMusic();
	w8(Boss_spawn_delay, 0);
	w8(Current_Boss_ID, 6);
	d0 = PLCID_CnzBoss;
	LoadPLC();
	d0 = PalID_CNZ_B;
	PalLoad_Now();
}

/* loc_F318: */
void LevEvents_CNZ2_Routine3(void)
{
	if (r16(Camera_Y_pos) >= 0x4E0) {
		w16(Camera_Min_Y_pos, 0x4E0);
		w16(Tails_Min_Y_pos, 0x4E0);
	}
	w8(Boss_spawn_delay, r8(Boss_spawn_delay) + 1);
	if (r8(Boss_spawn_delay) < 0x5A)
		return;
	if (AllocateObject())
		w8(a1 + id, ObjID_CNZBoss); /* load obj51 */
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	SETW(d0, MusID_Boss);
	PlayMusic();
}

/* loc_F350: */
void LevEvents_CNZ2_Routine4(void)
{
	if (r16(Camera_X_pos) < 0x2A00)
		return;
	w16(Camera_Max_Y_pos_target, 0x5D0);
	w16(Tails_Max_Y_pos, 0x5D0);
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Max_X_pos, r16(Camera_Max_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
}

/* loc_F278: */
void LevEvents_CNZ2(void)
{
	d0 = 0;
	SETB(d0, r8(Dynamic_Resize_Routine));
	SETW(d0, r16(LevEvents_CNZ2_Index + W(d0)));
	switch (r8(Dynamic_Resize_Routine)) {
	case 0: LevEvents_CNZ2_Routine1(); break;
	case 2: LevEvents_CNZ2_Routine2(); break;
	case 4: LevEvents_CNZ2_Routine3(); break;
	case 6: LevEvents_CNZ2_Routine4(); break;
	default: not_yet_fatal("LevEvents_CNZ2: bad Dynamic_Resize_Routine");
	}
}

/* loc_F26A: */
void LevEvents_CNZ(void)
{
	SlotMachine();
	if (r8(Current_Act) != 0)
		LevEvents_CNZ2();
	/* no events for act 1 */
}

/* ---------------------------------------------------------------------------
 * Chemical Plant Zone
 * --------------------------------------------------------------------------- */

/* loc_F396: */
void LevEvents_CPZ2_Routine1(void)
{
	if (r16(Camera_X_pos) < 0x2680)
		return;
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
	w16(Camera_Max_Y_pos_target, 0x450);
	w16(Tails_Max_Y_pos, 0x450);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
}

/* loc_F3BC: */
void LevEvents_CPZ2_Routine2(void)
{
	if (r16(Camera_X_pos) < 0x2A20)
		return;
	w16(Camera_Min_X_pos, 0x2A20);
	w16(Camera_Max_X_pos, 0x2A20);
	w16(Tails_Min_X_pos, 0x2A20);
	w16(Tails_Max_X_pos, 0x2A20);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	SETW(d0, MusID_FadeOut);
	PlayMusic();
	w8(Boss_spawn_delay, 0);
	w8(Current_Boss_ID, 1);
	d0 = PLCID_CpzBoss;
	LoadPLC();
}

/* loc_F3FA: */
void LevEvents_CPZ2_Routine3(void)
{
	if (r16(Camera_Y_pos) >= 0x448) {
		w16(Camera_Min_Y_pos, 0x448);
		w16(Tails_Min_Y_pos, 0x448);
	}
	w8(Boss_spawn_delay, r8(Boss_spawn_delay) + 1);
	if (r8(Boss_spawn_delay) < 0x5A)
		return;
	if (AllocateObject())
		w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	SETW(d0, MusID_Boss);
	PlayMusic();
}

/* loc_F432: */
void LevEvents_CPZ2_Routine4(void)
{
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Max_X_pos, r16(Camera_Max_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
}

/* loc_F380: */
void LevEvents_CPZ2(void)
{
	d0 = 0;
	SETB(d0, r8(Dynamic_Resize_Routine));
	SETW(d0, r16(LevEvents_CPZ2_Index + W(d0)));
	switch (r8(Dynamic_Resize_Routine)) {
	case 0: LevEvents_CPZ2_Routine1(); break;
	case 2: LevEvents_CPZ2_Routine2(); break;
	case 4: LevEvents_CPZ2_Routine3(); break;
	case 6: LevEvents_CPZ2_Routine4(); break;
	default: not_yet_fatal("LevEvents_CPZ2: bad Dynamic_Resize_Routine");
	}
}

/* loc_F378: */
void LevEvents_CPZ(void)
{
	if (r8(Current_Act) != 0)
		LevEvents_CPZ2();
}

/* ---------------------------------------------------------------------------
 * Death Egg Zone
 * --------------------------------------------------------------------------- */

/* loc_F45E: */
void LevEvents_DEZ_Routine1(void)
{
	SETW(d0, 320);
	if (W(d0) > r16(Camera_X_pos))
		return;
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_MechaSonic); /* load objAF (Silver Sonic) */
	w8(a1 + subtype, 0x48);
	w16(a1 + x_pos, 0x348);
	w16(a1 + y_pos, 0xA0);
	d0 = PLCID_FieryExplosion;
	LoadPLC();
}

/* return_F490: */
void LevEvents_DEZ_Routine2(void)
{
}

/* loc_F492: */
void LevEvents_DEZ_Routine3(void)
{
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	if (r16(Camera_X_pos) < 0x300)
		return;
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	d0 = PLCID_DezBoss;
	LoadPLC();
}

/* loc_F4AC: */
void LevEvents_DEZ_Routine4(void)
{
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	SETW(d0, 0x680);
	if (W(d0) > r16(Camera_X_pos))
		return;
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	w16(Camera_Min_X_pos, W(d0));
	SETW(d0, W(d0) + 0xC0);
	w16(Camera_Max_X_pos, W(d0));
}

/* return_F4CE: */
void LevEvents_DEZ_Routine5(void)
{
}

/* loc_F446: */
void LevEvents_DEZ(void)
{
	d0 = 0;
	SETB(d0, r8(Dynamic_Resize_Routine));
	SETW(d0, r16(LevEvents_DEZ_Index + W(d0)));
	switch (r8(Dynamic_Resize_Routine)) {
	case 0: LevEvents_DEZ_Routine1(); break;
	case 2: LevEvents_DEZ_Routine2(); break;
	case 4: LevEvents_DEZ_Routine3(); break;
	case 6: LevEvents_DEZ_Routine4(); break;
	case 8: LevEvents_DEZ_Routine5(); break;
	default: not_yet_fatal("LevEvents_DEZ: bad Dynamic_Resize_Routine");
	}
}

/* ---------------------------------------------------------------------------
 * Aquatic Ruin Zone
 * --------------------------------------------------------------------------- */

/* loc_F4EE: */
void LevEvents_ARZ2_Routine1(void)
{
	if (r16(Camera_X_pos) < 0x2810)
		return;
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
	w16(Camera_Max_Y_pos_target, 0x400);
	w16(Tails_Max_Y_pos, 0x400);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	w8(Current_Boss_ID, 4);
	d0 = PLCID_ArzBoss;
	LoadPLC();
}

/* loc_F520: */
void LevEvents_ARZ2_Routine2(void)
{
	if (r16(Camera_X_pos) < 0x2A40)
		return;
	w16(Camera_Max_X_pos, 0x2A40);
	w16(Camera_Min_X_pos, 0x2A40);
	w16(Tails_Max_X_pos, 0x2A40);
	w16(Tails_Min_X_pos, 0x2A40);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	SETW(d0, MusID_FadeOut);
	PlayMusic();
	w8(Boss_spawn_delay, 0);
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_ARZBoss); /* load obj89 */
}

/* loc_F55C: */
void LevEvents_ARZ2_Routine3(void)
{
	if (r16(Camera_Y_pos) >= 0x3F8) {
		w16(Camera_Min_Y_pos, 0x3F8);
		w16(Tails_Min_Y_pos, 0x3F8);
	}
	w8(Boss_spawn_delay, r8(Boss_spawn_delay) + 1);
	if (r8(Boss_spawn_delay) < 0x5A)
		return;
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	SETW(d0, MusID_Boss);
	PlayMusic();
}

/* loc_F58A: */
void LevEvents_ARZ2_Routine4(void)
{
	w16(Camera_Min_X_pos, r16(Camera_X_pos));
	w16(Tails_Max_X_pos, r16(Camera_Max_X_pos));
	w16(Tails_Min_X_pos, r16(Camera_X_pos));
}

/* loc_F4D8: */
void LevEvents_ARZ2(void)
{
	d0 = 0;
	SETB(d0, r8(Dynamic_Resize_Routine));
	SETW(d0, r16(LevEvents_ARZ2_Index + W(d0)));
	switch (r8(Dynamic_Resize_Routine)) {
	case 0: LevEvents_ARZ2_Routine1(); break;
	case 2: LevEvents_ARZ2_Routine2(); break;
	case 4: LevEvents_ARZ2_Routine3(); break;
	case 6: LevEvents_ARZ2_Routine4(); break;
	default: not_yet_fatal("LevEvents_ARZ2: bad Dynamic_Resize_Routine");
	}
}

/* loc_F4D0: */
void LevEvents_ARZ(void)
{
	if (r8(Current_Act) != 0)
		LevEvents_ARZ2();
}

/* ---------------------------------------------------------------------------
 * Sky Chase Zone
 * --------------------------------------------------------------------------- */

/* loc_F5BE: */
void LevEvents_SCZ_Routine1(void)
{
	w16(Tornado_Velocity_X, 1);
	w16(Tornado_Velocity_Y, 0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
}

/* loc_F5D0: */
void LevEvents_SCZ_Routine2(void)
{
	if (r16(Camera_X_pos) < 0x1180)
		return;
	w16(Tornado_Velocity_X, -1);
	w16(Tornado_Velocity_Y, 1);
	w16(Camera_Max_Y_pos_target, 0x500);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
}

/* loc_F5F0: */
void LevEvents_SCZ_Routine3(void)
{
	if (r16(Camera_Y_pos) < 0x500)
		return;
	w16(Tornado_Velocity_X, 1);
	w16(Tornado_Velocity_Y, 0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
}

/* return_F622: */
void LevEvents_SCZ_RoutineNull(void)
{
}

/* loc_F60A: */
void LevEvents_SCZ_Routine4(void)
{
	if (r16(Camera_X_pos) < 0x1400)
		return; /* LevEvents_SCZ_RoutineNull */
	w16(Tornado_Velocity_X, 0);
	w16(Tornado_Velocity_Y, 0);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
}

/* return_F624: */
void LevEvents_SCZ2(void)
{
}

/* loc_F59E: */
void LevEvents_SCZ(void)
{
	if (r8(Current_Act) != 0) {
		LevEvents_SCZ2();
		return;
	}
	d0 = 0;
	SETB(d0, r8(Dynamic_Resize_Routine));
	SETW(d0, r16(LevEvents_SCZ_Index + W(d0)));
	switch (r8(Dynamic_Resize_Routine)) {
	case 0: LevEvents_SCZ_Routine1(); break;
	case 2: LevEvents_SCZ_Routine2(); break;
	case 4: LevEvents_SCZ_Routine3(); break;
	case 6: LevEvents_SCZ_Routine4(); break;
	case 8: LevEvents_SCZ_RoutineNull(); break;
	default: not_yet_fatal("LevEvents_SCZ: bad Dynamic_Resize_Routine");
	}
}

/* loc_F626: */
void PlayLevelMusic(void)
{
	SETW(d0, r16(Level_Music));
	PlayMusic();
}

/* loc_F62E: */
void LoadPLC_AnimalExplosion(void)
{
	d0 = 0;
	SETB(d0, r8(Current_Zone));
	a2 = Animal_PLCTable;
	SETB(d0, r8(a2 + W(d0)));
	LoadPLC();
	d0 = PLCID_Explosion;
	LoadPLC();
}

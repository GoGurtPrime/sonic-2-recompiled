/*
 * When debug mode is currently in use: the object placement cursor that
 * replaces Sonic. s2.asm: DebugMode (loc_41A78) .. LoadDebugObjectSprite
 * (sub_41CEC). The object lists (DebugObjectLists) stay in ROM.
 */
#include "s2.h"

/* FIX: debug_enter_keeps_in_air - Entering debug mode keeps Sonic's 'in air' bit, which changes the camera's vertical deadzone */
/* FIX: debug_spawn_while_dead - Placing an object in debug mode while dead crashes, because the new object is displayed before it is set up */
/* FIX: debug_exit_underwater - Leaving debug mode clears the 'underwater' flag, or leaves Sonic with underwater physics above water */

#define make_art_tile_2p(addr, pal, pri) \
	((u16)((((pri) & 1) << 15) | (((pal) & 3) << 13) | (((addr) & tile_mask) >> 1)))

#define DIRECTIONS (button_up_mask | button_down_mask | button_left_mask | button_right_mask)

/* loc_41A78: */
void DebugMode(void)
{
	d0 = 0;
	SETB(d0, r8(Debug_placement_mode));
	SETW(d1, r16(Debug_Index + EXT16(W(d0))));
	/* off_41A86: Debug_Index */
	switch (W(d0)) {
	case 0: Debug_Init(); break;
	case 2: Debug_Main(); break;
	default: break; /* (the mode is only ever 0 or 2 here) */
	}
}

/* loc_41A8A: */
void Debug_Init(void)
{
	w8(Debug_placement_mode, r8(Debug_placement_mode) + 2);
	w16(Camera_Min_Y_pos_Debug_Copy, r16(Camera_Min_Y_pos));
	w16(Camera_Max_Y_pos_Debug_Copy, r16(Camera_Max_Y_pos_target));
	if (r8(Current_Zone) == sky_chase_zone) {
		w16(Camera_Min_X_pos, 0);
		w16(Camera_Max_X_pos, 0x3FFF);
	}
	w16(MainCharacter + y_pos, r16(MainCharacter + y_pos) & 0x7FF);
	w16(Camera_Y_pos, r16(Camera_Y_pos) & 0x7FF);
	w16(Camera_BG_Y_pos, r16(Camera_BG_Y_pos) & 0x7FF);
	w8(Scroll_lock, 0);
	w8(a0 + mapping_frame, 0);
	w8(a0 + anim, AniIDSonAni_Walk);
	if (fix.debug_enter_keeps_in_air) {
		/* The 'in air' bit is left as whatever it was when Sonic entered
		 * Debug Mode. This affects the camera's vertical deadzone.
		 * Since 'Debug_ExitDebugMode' explicitly sets the 'in air' bit, it can
		 * be assumed that having it cleared here was intended. */
		w8(MainCharacter + status, r8(MainCharacter + status) & ~(1 << status_player_in_air));
	}
	/* S1 leftover */
	if (r8(Game_Mode) == GameModeID_SpecialStage) { /* special stage mode? (you can't enter debug mode in S2's special stage) */
		d0 = 6; /* force zone 6's debug object list (was the ending in S1) */
	} else {
		/* .islevel: */
		d0 = 0;
		SETB(d0, r8(Current_Zone));
	}
	/* .selectlist: */
	a2 = DebugObjectLists;
	SETW(d0, W(d0) + W(d0));
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	SETW(d6, r16(a2));
	a2 += 2;
	if (!(B(d6) > r8(Debug_object)))
		w8(Debug_object, 0);
	LoadDebugObjectSprite();
	w8(Debug_Accel_Timer, 0xC);
	w8(Debug_Speed, 1);
	Debug_Main(); /* (falls through) */
}

/* loc_41B0C: */
void Debug_Main(void)
{
	/* S1 leftover */
	d0 = 6; /* force zone 6's debug object list (was the ending in S1) */
	if (r8(Game_Mode) != GameModeID_SpecialStage) { /* special stage mode? (you can't enter debug mode in S2's special stage) */
		d0 = 0;
		SETB(d0, r8(Current_Zone));
	}
	/* .isntlevel: */
	a2 = DebugObjectLists;
	SETW(d0, W(d0) + W(d0));
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	SETW(d6, r16(a2));
	a2 += 2;
	Debug_Control();
	DisplaySprite();
}

/* sub_41B34: Debug_ControlMovement: */
void Debug_Control(void)
{
	d4 = 0;
	SETW(d1, 1);
	SETB(d4, r8(Ctrl_1_Press));
	SETW(d4, W(d4) & DIRECTIONS);
	if (W(d4) != 0)
		goto Debug_Move;
	SETB(d0, r8(Ctrl_1_Held));
	SETW(d0, W(d0) & DIRECTIONS);
	if (W(d0) != 0)
		goto Debug_ContinueMoving;
	w8(Debug_Accel_Timer, 0xC);
	w8(Debug_Speed, 0xF);
	goto Debug_ControlObjects;

/* loc_41B5E: */
Debug_ContinueMoving:
	w8(Debug_Accel_Timer, r8(Debug_Accel_Timer) - 1);
	if (r8(Debug_Accel_Timer) != 0)
		goto Debug_TimerNotOver;
	w8(Debug_Accel_Timer, 1);
	w8(Debug_Speed, r8(Debug_Speed) + 1);
	if (r8(Debug_Speed) != 0)
		goto Debug_Move;
	w8(Debug_Speed, 0xFF);
/* loc_41B76: */
Debug_Move:
	SETB(d4, r8(Ctrl_1_Held));
/* loc_41B7A: */
Debug_TimerNotOver:
	d1 = 0;
	SETB(d1, r8(Debug_Speed));
	SETW(d1, W(d1) + 1);
	d1 = (d1 >> 16) | (d1 << 16); /* swap d1 */
	d1 = (u32)((s32)d1 >> 4);
	d2 = r32(a0 + y_pos);
	d3 = r32(a0 + x_pos);

	/* Move up */
	if (B(d4) & (1 << button_up)) {
		d2 -= d1;
		d0 = 0;
		SETW(d0, r16(Camera_Min_Y_pos));
		d0 = (d0 >> 16) | (d0 << 16);
		if ((s32)d2 < (s32)d0)
			d2 = d0;
	}
	/* loc_41BA4: .upNotHeld:
	 * Move down */
	if (B(d4) & (1 << button_down)) {
		d2 += d1;
		d0 = 0;
		SETW(d0, r16(Camera_Max_Y_pos_target));
		SETW(d0, W(d0) + screen_height - 1);
		d0 = (d0 >> 16) | (d0 << 16);
		if ((s32)d2 >= (s32)d0)
			d2 = d0;
	}
	/* loc_41BBE: .downNotHeld:
	 * Move left */
	if (B(d4) & (1 << button_left)) {
		bool borrow = d3 < d1;
		d3 -= d1;
		if (borrow)
			d3 = 0;
	}
	/* loc_41BCA: .leftNotHeld:
	 * Move right */
	if (B(d4) & (1 << button_right))
		d3 += d1;
	/* loc_41BD2: .rightNotHeld: */
	w32(a0 + y_pos, d2);
	w32(a0 + x_pos, d3);

/* loc_41BDA: Debug_CycleObjectsBackwards: */
Debug_ControlObjects:
	if (!(r8(Ctrl_1_Held) & (1 << button_A)))
		goto Debug_SpawnObject;
	if (!(r8(Ctrl_1_Press) & (1 << button_C)))
		goto Debug_CycleObjects;
	/* Cycle backwards though object list */
	{
		bool borrow = r8(Debug_object) < 1;
		w8(Debug_object, r8(Debug_object) - 1);
		if (borrow)
			w8(Debug_object, r8(Debug_object) + B(d6));
	}
	goto BranchTo_LoadDebugObjectSprite;

/* loc_41BF6: */
Debug_CycleObjects:
	if (!(r8(Ctrl_1_Press) & (1 << button_A)))
		goto Debug_SpawnObject;
	/* Cycle forwards though object list */
	w8(Debug_object, r8(Debug_object) + 1);
	if (!(B(d6) > r8(Debug_object)))
		w8(Debug_object, 0);

BranchTo_LoadDebugObjectSprite:
	LoadDebugObjectSprite();
	return;

/* loc_41C12: */
Debug_SpawnObject:
	if (!(r8(Ctrl_1_Press) & (1 << button_C)))
		goto Debug_ExitDebugMode;
	/* Spawn object */
	if (!AllocateObject())
		goto Debug_ExitDebugMode;
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w8(a1 + id, r8(a0 + mappings)); /* load obj */
	w8(a1 + render_flags, r8(a0 + render_flags));
	if (fix.debug_spawn_while_dead) {
		/* The high bit of 'render_flags' is not cleared here. This causes
		 * 'RunObjectDisplayOnly' to display the object even when it isn't
		 * fully initialised. This causes the crash that occurs when you
		 * attempt to spawn an object in Debug Mode while dead. */
		w8(a1 + render_flags, r8(a1 + render_flags) & (~(1 << render_flags_on_screen) & 0xFF));
	}
	w8(a1 + status, r8(a0 + render_flags));
	w8(a1 + status, r8(a1 + status) & (~(1 << status_npc_no_balancing) & 0xFF));
	d0 = 0;
	SETB(d0, r8(Debug_object));
	SETW(d0, W(d0) << 3);
	w8(a1 + subtype, r8(a2 + 4 + EXT16(W(d0))));
	return;

/* loc_41C56: */
Debug_ExitDebugMode:
	if (!(r8(Ctrl_1_Press) & (1 << button_B)))
		return;
	/* Exit debug mode */
	d0 = 0;
	w16(Debug_placement_mode, W(d0));
	a1 = MainCharacter; /* a1=character */
	w32(a1 + mappings, ADDR_MapUnc_Sonic);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtUnc_Sonic, 0, 0));
	if (r16(Two_player_mode) != 0)
		w16(a1 + art_tile, make_art_tile_2p(ArtTile_ArtUnc_Sonic, 0, 0));
	/* loc_41C82: .notTwoPlayerMode: */
	Debug_ResetPlayerStats();
	w8(a1 + y_radius, 38 / 2);
	w8(a1 + x_radius, 18 / 2);
	w16(Camera_Min_Y_pos, r16(Camera_Min_Y_pos_Debug_Copy));
	w16(Camera_Max_Y_pos_target, r16(Camera_Max_Y_pos_Debug_Copy));
	/* useless leftover; this is for S1's special stage */
	if (r8(Game_Mode) != GameModeID_SpecialStage) /* special stage mode? */
		return;                                   /* if not, branch */
	w8(MainCharacter + anim, AniIDSonAni_Roll);
	w8(MainCharacter + status, r8(MainCharacter + status) | (1 << status_player_rolling));
	w8(MainCharacter + status, r8(MainCharacter + status) | (1 << status_player_in_air));
	/* return_41CB6: */
}

/* sub_41CB8: */
void Debug_ResetPlayerStats(void)
{
	/* (The disassembly's fixBugs build clears d0 here in case a caller left
	 * it dirty. The only caller has just cleared it, so nothing differs.) */
	w8(a1 + anim, B(d0));
	w16(a1 + x_sub, W(d0)); /* subpixel x */
	w16(a1 + y_sub, W(d0)); /* subpixel y */
	w8(a1 + obj_control, B(d0));
	w8(a1 + spindash_flag, B(d0));
	w16(a1 + x_vel, W(d0));
	w16(a1 + y_vel, W(d0));
	w16(a1 + inertia, W(d0));
	if (fix.debug_exit_underwater) {
		w8(a1 + status, r8(a1 + status) & (1 << status_player_underwater)); /* Preserve the 'is underwater' flag, and clear everything else. */
		w8(a1 + status, r8(a1 + status) | (1 << status_player_in_air));     /* Set the 'in air' flag. */
	} else {
		/* This resets the 'is underwater' flag, causing the bug where if you
		 * enter Debug Mode underwater, and exit it above-water, Sonic will
		 * still move as if he's underwater. */
		w8(a1 + status, 1 << status_player_in_air);
	}
	w8(a1 + routine, 2);
	w8(a1 + routine_secondary, 0);
}

/* sub_41CEC: */
void LoadDebugObjectSprite(void)
{
	d0 = 0;
	SETB(d0, r8(Debug_object));
	SETW(d0, W(d0) << 3);
	w32(a0 + mappings, r32(a2 + EXT16(W(d0))));
	w16(a0 + art_tile, r16(a2 + 6 + EXT16(W(d0))));
	w8(a0 + mapping_frame, r8(a2 + 5 + EXT16(W(d0))));
	Adjust2PArtPointer();
}

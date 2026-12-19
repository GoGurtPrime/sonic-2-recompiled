/*
 * Object 79 - Star pole / starpost / checkpoint, and the special stage
 * stars that circle it.
 * s2.asm: Obj79 (Sprite_1F0B4) .. Obj79_CheckActivation, Obj79_Animate,
 * Obj79_Dongle, Obj79_MoveDonglyThing, Obj79_SaveData,
 * Obj79_SaveDataPlayer2, Obj79_LoadData, Obj79_MakeSpecialStars, Obj79_Star.
 */
#include "s2.h"

/* FIX: debug_starpost_respawn - A starpost placed in Debug Mode has no respawn entry, so activating one activates every later debug starpost */

/* Sprite_1F0B4: */
void Obj79(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_1F0C2: Obj79_States: Obj79_Index */
	SETW(d1, r16(Obj79_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj79_Init(); break;
	case 0x2: Obj79_Main(); break;
	case 0x4: Obj79_Animate(); break;
	case 0x6: Obj79_Dongle(); break;
	case 0x8: Obj79_Star(); break;
	default:  not_yet_fatal("Obj79: routine outside Obj79_Index");
	}
}

/* loc_1F0CC: */
void Obj79_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj79_Main */
	w32(a0 + mappings, Obj79_MapUnc_1F424);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Checkpoint, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 16 / 2);
	w8(a0 + priority, 5);
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (fix.debug_starpost_respawn) {
		/* If you spawn a checkpoint in Debug Mode and activate it, then
		 * every checkpoint that is spawned with Debug Mode afterwards will be
		 * activated too. The cause of the bug is that the spawned checkpoint
		 * does not have a respawn entry, but this object fails to check for
		 * that before accessing the respawn table. */
		if (B(d0) == 0) {
			Obj79_Main();
			return;
		}
	}
	{
		u32 entry = a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0));
		w8(entry, r8(entry) & ~(1 << 7));
		if ((r8(entry) & (1 << 0)) == 0) {
			SETB(d1, r8(Last_star_pole_hit));
			SETB(d1, B(d1) & 0x7F);
			SETB(d2, r8(a0 + subtype));
			SETB(d2, B(d2) & 0x7F);
			if (B(d1) < B(d2)) {
				Obj79_Main();
				return;
			}
		}
		/* loc_1F120: */
		w8(entry, r8(entry) | (1 << 0));
	}
	w8(a0 + anim, 2);
	Obj79_Main();
}

/* loc_1F12C: */
void Obj79_Main(void)
{
	if (r16(Debug_placement_mode) != 0) {
		Obj79_Animate();
		return;
	}
	a3 = MainCharacter; /* a3=character */
	SETB(d1, r8(Last_star_pole_hit));
	Obj79_CheckActivation();
	if (r16(Two_player_mode) == 0) {
		Obj79_Animate();
		return;
	}
	a3 = Sidekick; /* a3=character */
	SETB(d1, r8(Last_star_pole_hit_2P));
	Obj79_CheckActivation();
	Obj79_Animate();
}

/* loc_1F154: */
void Obj79_CheckActivation(void)
{
	SETB(d1, B(d1) & 0x7F);
	SETB(d2, r8(a0 + subtype));
	SETB(d2, B(d2) & 0x7F);
	if (B(d1) >= B(d2)) {
		/* loc_1F222: */
		if (r8(a0 + anim) != 0)
			return;
		w8(a0 + anim, 2);
		return;
	}
	SETW(d0, r16(a3 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + 8);
	if (W(d0) >= 0x10)
		return;
	SETW(d0, r16(a3 + y_pos));
	SETW(d0, W(d0) - r16(a0 + y_pos));
	SETW(d0, W(d0) + 0x40);
	if (W(d0) >= 0x68)
		return;
	SETW(d0, SndID_Checkpoint); /* checkpoint ding-dong sound */
	PlaySound();
	if (AllocateObject()) {
		w8(a1 + id, ObjID_Starpost); /* load obj79 */
		w8(a1 + routine, 6); /* => Obj79_Dongle */
		w16(a1 + objoff_30, r16(a0 + x_pos));
		w16(a1 + objoff_32, r16(a0 + y_pos));
		w16(a1 + objoff_32, r16(a1 + objoff_32) - 0x14);
		w32(a1 + mappings, r32(a0 + mappings));
		w16(a1 + art_tile, r16(a0 + art_tile));
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 16 / 2);
		w8(a1 + priority, 4);
		w8(a1 + mapping_frame, 2);
		w16(a1 + objoff_36, 0x20);
		w16(a1 + parent, (u16)a0);
		if (r16(Two_player_mode) == 0
		    && r8(Emerald_count) != 7
		    && r16(Ring_count) >= 50)
			Obj79_MakeSpecialStars();
	}
	/* loc_1F206: */
	w8(a0 + anim, 1);
	Obj79_SaveData();
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (fix.debug_starpost_respawn) {
		/* (see Obj79_Init) */
		if (B(d0) == 0)
			return;
	}
	{
		u32 entry = a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0));
		w8(entry, r8(entry) | (1 << 0));
	}
	/* return_1F220: */
}

/* loc_1F230: */
void Obj79_Animate(void)
{
	a1 = Ani_obj79;
	AnimateSprite();
	MarkObjGone();
}

/* loc_1F240: */
void Obj79_Dongle(void)
{
	w16(a0 + objoff_36, r16(a0 + objoff_36) - 1);
	if ((s16)r16(a0 + objoff_36) >= 0) {
		Obj79_MoveDonglyThing();
		return;
	}
	a1 = EXT16(r16(a0 + parent)); /* a1=object */
	if (r8(a1 + id) == ObjID_Starpost) {
		w8(a1 + anim, 2);
		w8(a1 + mapping_frame, 0);
	}
	DeleteObject();
}

/* loc_1F262: */
void Obj79_MoveDonglyThing(void)
{
	SETB(d0, r8(a0 + angle));
	w8(a0 + angle, r8(a0 + angle) - 0x10);
	SETB(d0, B(d0) - 0x40);
	CalcSine();
	d1 = (u32)((s32)(s16)W(d1) * 0xC00);
	d1 = d1 << 16 | d1 >> 16;
	SETW(d1, W(d1) + r16(a0 + objoff_30));
	w16(a0 + x_pos, W(d1));
	d0 = (u32)((s32)(s16)W(d0) * 0xC00);
	d0 = d0 << 16 | d0 >> 16;
	SETW(d0, W(d0) + r16(a0 + objoff_32));
	w16(a0 + y_pos, W(d0));
	MarkObjGone();
}

/* hit a starpost / save checkpoint
 * loc_1F298: */
void Obj79_SaveData(void)
{
	if (a3 != EXT16(MainCharacter)) { /* is it player 1? */
		Obj79_SaveDataPlayer2(); /* if not, branch */
		return;
	}
	w8(Last_star_pole_hit, r8(a0 + subtype));
	w8(Saved_Last_star_pole_hit, r8(Last_star_pole_hit));
	w16(Saved_x_pos, r16(a0 + x_pos));
	w16(Saved_y_pos, r16(a0 + y_pos));
	w16(Saved_art_tile, r16(MainCharacter + art_tile));
	w16(Saved_Solid_bits, r16(MainCharacter + top_solid_bit));
	w16(Saved_Ring_count, r16(Ring_count));
	w8(Saved_Extra_life_flags, r8(Extra_life_flags));
	w32(Saved_Timer, r32(Timer));
	w8(Saved_Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine));
	w16(Saved_Camera_Max_Y_pos, r16(Camera_Max_Y_pos));
	w16(Saved_Camera_X_pos, r16(Camera_X_pos));
	w16(Saved_Camera_Y_pos, r16(Camera_Y_pos));
	w16(Saved_Camera_BG_X_pos, r16(Camera_BG_X_pos));
	w16(Saved_Camera_BG_Y_pos, r16(Camera_BG_Y_pos));
	w16(Saved_Camera_BG2_X_pos, r16(Camera_BG2_X_pos));
	w16(Saved_Camera_BG2_Y_pos, r16(Camera_BG2_Y_pos));
	w16(Saved_Camera_BG3_X_pos, r16(Camera_BG3_X_pos));
	w16(Saved_Camera_BG3_Y_pos, r16(Camera_BG3_Y_pos));
	w16(Saved_Water_Level, r16(Water_Level_2));
	w8(Saved_Water_routine, r8(Water_routine));
	w8(Saved_Water_move, r8(Water_fullscreen_flag));
}

/* second player hit a checkpoint in 2-player mode
 * loc_1F326: */
void Obj79_SaveDataPlayer2(void)
{
	w8(Last_star_pole_hit_2P, r8(a0 + subtype));
	w8(Saved_Last_star_pole_hit_2P, r8(Last_star_pole_hit_2P));
	w16(Saved_x_pos_2P, r16(a0 + x_pos));
	w16(Saved_y_pos_2P, r16(a0 + y_pos));
	w16(Saved_art_tile_2P, r16(Sidekick + art_tile));
	w16(Saved_Solid_bits_2P, r16(Sidekick + top_solid_bit));
	w16(Saved_Ring_count_2P, r16(Ring_count_2P));
	w8(Saved_Extra_life_flags_2P, r8(Extra_life_flags_2P));
	w32(Saved_Timer_2P, r32(Timer_2P));
}

/* continue from a starpost / load checkpoint
 * loc_1F35E: */
void Obj79_LoadData(void)
{
	w8(Last_star_pole_hit, r8(Saved_Last_star_pole_hit));
	w16(MainCharacter + x_pos, r16(Saved_x_pos));
	w16(MainCharacter + y_pos, r16(Saved_y_pos));
	w16(Ring_count, r16(Saved_Ring_count));
	w8(Extra_life_flags, r8(Saved_Extra_life_flags));
	w16(Ring_count, 0);
	w8(Extra_life_flags, 0);
	w32(Timer, r32(Saved_Timer));
	w8(Timer_frame, 59);
	w8(Timer_second, r8(Timer_second) - 1);
	w16(MainCharacter + art_tile, r16(Saved_art_tile));
	w16(MainCharacter + top_solid_bit, r16(Saved_Solid_bits));
	w8(Dynamic_Resize_Routine, r8(Saved_Dynamic_Resize_Routine));
	w8(Water_routine, r8(Saved_Water_routine));
	w16(Camera_Max_Y_pos, r16(Saved_Camera_Max_Y_pos));
	w16(Camera_Max_Y_pos_target, r16(Saved_Camera_Max_Y_pos));
	w16(Camera_X_pos, r16(Saved_Camera_X_pos));
	w16(Camera_Y_pos, r16(Saved_Camera_Y_pos));
	w16(Camera_BG_X_pos, r16(Saved_Camera_BG_X_pos));
	w16(Camera_BG_Y_pos, r16(Saved_Camera_BG_Y_pos));
	w16(Camera_BG2_X_pos, r16(Saved_Camera_BG2_X_pos));
	w16(Camera_BG2_Y_pos, r16(Saved_Camera_BG2_Y_pos));
	w16(Camera_BG3_X_pos, r16(Saved_Camera_BG3_X_pos));
	w16(Camera_BG3_Y_pos, r16(Saved_Camera_BG3_Y_pos));
	if (r8(Water_flag) != 0) { /* does the level have water? */
		w16(Water_Level_2, r16(Saved_Water_Level));
		w8(Water_routine, r8(Saved_Water_routine));
		w8(Water_fullscreen_flag, r8(Saved_Water_move));
	}
	if ((s8)r8(Last_star_pole_hit) >= 0)
		return; /* return_1F412 */
	SETW(d0, r16(Saved_x_pos));
	SETW(d0, W(d0) - 0xA0);
	w16(Camera_Min_X_pos, W(d0));
}

/* loc_1F4C4: */
void Obj79_MakeSpecialStars(void)
{
	d1 = 4 - 1; /* execute the loop 4 times (1 for each star) */
	d2 = 0;

	do {
		if (!AllocateObjectAfterCurrent())
			return;
		w8(a1 + id, r8(a0 + id)); /* load obj79 */
		w32(a1 + mappings, Obj79_MapUnc_1F4A0);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Checkpoint, 0, 0));
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + routine, 8); /* => Obj79_Star */
		SETW(d0, r16(a0 + x_pos));
		w16(a1 + x_pos, W(d0));
		w16(a1 + objoff_30, W(d0));
		SETW(d0, r16(a0 + y_pos));
		SETW(d0, W(d0) - 0x30);
		w16(a1 + y_pos, W(d0));
		w16(a1 + objoff_32, W(d0));
		w8(a1 + priority, r8(a0 + priority));
		w8(a1 + width_pixels, 16 / 2);
		w8(a1 + mapping_frame, 1);
		w16(a1 + x_vel, (u16)-0x400);
		w16(a1 + y_vel, 0);
		w16(a1 + objoff_34, W(d2)); /* set the angle */
		SETW(d2, W(d2) + 0x40); /* increase the angle for next time */
	} while (dbf(&d1)); /* loop */
}

/* loc_1F536: */
void Obj79_Star(void)
{
	bool zero;

	SETB(d0, r8(a0 + collision_property));
	if (B(d0) != 0) {
		SETB(d0, B(d0) & 1);
		if (B(d0) != 0) {
			w8(f_bigring, 1);
			w8(Game_Mode, GameModeID_SpecialStage); /* => SpecialStage */
		}
		w8(a0 + collision_property, 0);
	}

	/* loc_1F554: */
	w16(a0 + objoff_34, r16(a0 + objoff_34) + 0xA);
	SETW(d0, r16(a0 + objoff_34));
	SETW(d0, W(d0) & 0xFF);
	CalcSine();
	SETW(d0, (u16)((s16)W(d0) >> 5));
	SETW(d1, (u16)((s16)W(d1) >> 3));
	SETW(d3, W(d1));
	SETW(d2, r16(a0 + objoff_34));
	SETW(d2, W(d2) & 0x3E0);
	SETW(d2, W(d2) >> 5);
	d5 = 2;
	d4 = 0;
	if ((s16)W(d2) > 0x10)
		SETW(d1, -W(d1));
	SETW(d2, W(d2) & 0xF);
	if ((s16)W(d2) > 8) {
		SETW(d2, -W(d2));
		SETW(d2, W(d2) & 7);
	}

	/* loc_1F594: */
	do {
		SETW(d2, W(d2) >> 1);
		zero = W(d2) == 0;
		if (!zero)
			SETW(d4, W(d4) + W(d1));
		SETW(d1, W(d1) << 1);
	} while (dbf(&d5));

	SETW(d4, (u16)((s16)W(d4) >> 4));
	SETW(d0, W(d0) + W(d4));
	w16(a0 + objoff_36, r16(a0 + objoff_36) + 1);
	SETW(d1, r16(a0 + objoff_36));
	if (W(d1) == 0x80)
		goto loc_1F5BE;
	if ((s16)W(d1) > 0x80)
		goto loc_1F5C4;

loc_1F5B4:
	d0 = (u32)((s32)(s16)W(d0) * (s32)(s16)W(d1));
	d3 = (u32)((s32)(s16)W(d3) * (s32)(s16)W(d1));
	SETW(d0, (u16)((s16)W(d0) >> 7));
	SETW(d3, (u16)((s16)W(d3) >> 7));
	goto loc_1F5D6;

loc_1F5BE:
	w8(a0 + collision_flags, col_8x8 | col_special);

loc_1F5C4:
	if ((s16)W(d1) <= 0x180)
		goto loc_1F5D6;
	SETW(d1, -W(d1));
	SETW(d1, W(d1) + 0x200);
	if ((s16)W(d1) < 0) {
		DeleteObject(); /* JmpTo10_DeleteObject */
		return;
	}
	goto loc_1F5B4;

loc_1F5D6:
	SETW(d2, r16(a0 + objoff_30));
	SETW(d2, W(d2) + W(d3));
	w16(a0 + x_pos, W(d2));
	SETW(d2, r16(a0 + objoff_32));
	SETW(d2, W(d2) + W(d0));
	w16(a0 + y_pos, W(d2));
	w8(a0 + anim_frame, r8(a0 + anim_frame) + 1);
	SETB(d0, r8(a0 + anim_frame));
	SETW(d0, W(d0) & 6);
	SETW(d0, W(d0) >> 1);
	if (B(d0) == 3)
		d0 = 1;
	w8(a0 + mapping_frame, B(d0));
	MarkObjGone();
}

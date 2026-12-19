/*
 * Object 16 - Diagonally moving lift from HTZ.
 * s2.asm: Obj16 (Sprite_21DAC) .. Obj16_Fall.
 *
 * objoff_30 = initial x position
 * objoff_32 = initial y position
 * objoff_34 = frames left to slide
 */
#include "s2.h"

void Obj16_Init(void);
void Obj16_Main(void);
void Obj16_RunSecondaryRoutine(void);
void Obj16_Wait(void);
void Obj16_Slide(void);
void Obj16_Fall(void);

/* Sprite_21DAC: */
void Obj16(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj16_Index + EXT16(W(d0))));
	/* off_21DBA: Obj16_Index */
	switch (index) {
	case 0x0: Obj16_Init(); break;
	case 0x2: Obj16_Main(); break;
	default:  not_yet_fatal("Obj16: routine outside Obj16_Index");
	}
}

/* loc_21DBE: */
void Obj16_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj16_MapUnc_21F14);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HtzZipline, 2, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 64 / 2);
	w8(a0 + mapping_frame, 0);
	w8(a0 + priority, 1);
	w16(a0 + objoff_30, r16(a0 + x_pos));
	w16(a0 + objoff_32, r16(a0 + y_pos));
	w8(a0 + y_radius, 128 / 2);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_explicit_height);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) << 3);
	w16(a0 + objoff_34, W(d0));
	Obj16_Main();
}

/* loc_21E10: */
void Obj16_Main(void)
{
	u16 saved_x = r16(a0 + x_pos);

	Obj16_RunSecondaryRoutine();
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d3, -0x28);
	SETW(d4, saved_x);
	PlatformObject();
	MarkObjGone();
}

/* loc_21E2C: */
void Obj16_RunSecondaryRoutine(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(Obj16_Main_States + EXT16(W(d0))));
	/* off_21E3A: Obj16_Main_States */
	switch (index) {
	case 0x0: Obj16_Wait(); break;
	case 0x2: Obj16_Slide(); break;
	case 0x4: Obj16_Fall(); break;
	default:  not_yet_fatal("Obj16: routine_secondary outside Obj16_Main_States");
	}
}

/* loc_21E40: */
void Obj16_Wait(void)
{
	SETB(d0, r8(a0 + status)); /* get the status flags */
	SETB(d0, B(d0) & standing_mask); /* is one of the players standing on it? */
	if (B(d0) == 0) /* if not, branch */
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + x_vel, 0x200);
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		w16(a0 + x_vel, -r16(a0 + x_vel));
	w16(a0 + y_vel, 0x100);
}

/* loc_21E68: */
void Obj16_Slide(void)
{
	SETW(d0, r16(Level_frame_counter));
	SETW(d0, W(d0) & 0xF); /* play the sound only every 16 frames */
	if (W(d0) == 0) {
		SETW(d0, SndID_HTZLiftClick);
		PlaySound();
	}
	ObjectMove();
	w16(a0 + objoff_34, r16(a0 + objoff_34) - 1);
	if (r16(a0 + objoff_34) != 0)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 2);
	w16(a0 + x_vel, 0);
	w16(a0 + y_vel, 0);
	if (!AllocateObjectAfterCurrent())
		return;
	w8(a1 + id, ObjID_Scenery); /* load obj1C */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w8(a1 + render_flags, r8(a0 + render_flags));
	w8(a1 + subtype, 6);
}

/* loc_21EC2: */
void Obj16_Fall(void)
{
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x38);
	SETW(d0, r16(Camera_Max_Y_pos));
	SETW(d0, W(d0) + screen_height);
	if (W(d0) >= r16(a0 + y_pos))
		return;
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) != 0) {
		u8 bit = r8(a0 + status) & (1 << p1_standing_bit);
		w8(a0 + status, r8(a0 + status) & (u8)~(1 << p1_standing_bit));
		if (bit) {
			w8(MainCharacter + status, r8(MainCharacter + status) & (u8)~(1 << status_player_on_object));
			w8(MainCharacter + status, r8(MainCharacter + status) | 1 << status_player_in_air);
		}
		bit = r8(a0 + status) & (1 << p2_standing_bit);
		w8(a0 + status, r8(a0 + status) & (u8)~(1 << p2_standing_bit));
		if (bit) {
			w8(Sidekick + status, r8(Sidekick + status) & (u8)~(1 << status_player_on_object));
			w8(Sidekick + status, r8(Sidekick + status) | 1 << status_player_in_air);
		}
	}
	w16(a0 + x_pos, 0x4000);
}

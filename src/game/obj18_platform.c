/*
 * Object 18 - Stationary floating platform from ARZ, EHZ and HTZ.
 * s2.asm: Obj18 (Sprite_104AC) .. Obj18_UpdateAngle: Obj18_Init,
 * Obj18_TopSolid, Obj18_NonSolid, Obj18_Despawn, Obj18_Delete,
 * Obj18_FullSolid, Obj18_Nudge, Obj18_Move and the Obj18_Behaviours,
 * Obj18_DropPlayer.
 *
 * subtype bits: sffftttt
 * t = platform behavior (see Obj18_Behaviours)
 * f = sprite frame and width (indexes Obj18_InitData)
 * s = solidity type ; 0 = top solid, 1 = full solid
 *
 * obj18_y_actual = objoff_2C ; word ; unmodified y-position
 * obj18_x_origin = objoff_32 ; word ; center point of movement
 * obj18_y_origin = objoff_34 ; word ; ''
 * obj18_y_offset = objoff_38 ; byte ; adjustment for sag
 * obj18_delay    = objoff_3A ; word ; fall or rise timer
 */
#include "s2.h"

#define roundToNextMultiple(x, n) ((((x) + (n) - 1) / (n)) * (n))

/* Sprite_104AC: */
void Obj18(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_104BA: Obj18_Index */
	SETW(d1, r16(Obj18_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj18_Init(); break;
	case 2: Obj18_TopSolid(); break;
	case 4: Obj18_Delete(); break;
	case 6: Obj18_NonSolid(); break;
	case 8: Obj18_FullSolid(); break;
	default: not_yet_fatal("Obj18: routine outside Obj18_Index");
	}
}

/* loc_104CE: */
void Obj18_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj18_TopSolid */
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) >> (4 - 1)); /* shift subtype bits -> 000sffft */
	SETW(d0, W(d0) & 0xE);      /* remove s and high t bits */
	a2 = Obj18_InitData + EXT16(W(d0)); /* use f bits * 2 as index */
	w8(a0 + width_pixels, r8(a2)); a2 += 1;
	w8(a0 + mapping_frame, r8(a2)); a2 += 1;
	w32(a0 + mappings, Obj18_MapUnc_107F6);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 2, 0));
	if (r8(Current_Zone) == aquatic_ruin_zone) {
		w32(a0 + mappings, Obj18_MapUnc_1084E);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 2, 0));
	}
	/* .notMapARZ: */
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	w16(a0 + obj18_y_actual, r16(a0 + y_pos));
	w16(a0 + obj18_y_origin, r16(a0 + y_pos));
	w16(a0 + obj18_x_origin, r16(a0 + x_pos));
	w16(a0 + angle, 0x80); /* overwritten by most movement types */
	if ((s8)r8(a0 + subtype) < 0) {
		w8(a0 + routine, r8(a0 + routine) + 6); /* => Obj18_FullSolid */
		w8(a0 + subtype, r8(a0 + subtype) & 0xF); /* filter t bits for use as index */
		w8(a0 + y_radius, 96 / 2);
		if (r8(Current_Zone) == aquatic_ruin_zone)
			w8(a0 + y_radius, 80 / 2);
		/* .notHeightARZ: */
		w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_explicit_height);
		Obj18_FullSolid();
		return;
	}
	/* .topSolid: */
	w8(a0 + subtype, r8(a0 + subtype) & 0xF); /* filter t bits for use as index */
	/* fall through to Obj18_TopSolid */
	Obj18_TopSolid();
}

/* loc_1056A: */
void Obj18_TopSolid(void)
{
	u16 saved_x;

	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0) {
		if (r8(a0 + obj18_y_offset) != 0) /* has platform stopped sagging? */
			w8(a0 + obj18_y_offset, r8(a0 + obj18_y_offset) - 4); /* else, rise */
	} else {
		/* .sag: */
		if (r8(a0 + obj18_y_offset) != 0x40) /* is platform sagging enough? */
			w8(a0 + obj18_y_offset, r8(a0 + obj18_y_offset) + 4); /* else, sag more */
	}
	/* .doMovement: */
	saved_x = r16(a0 + x_pos);
	Obj18_Move();
	Obj18_Nudge();
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	d3 = 8;
	SETW(d4, saved_x);
	PlatformObject();
	Obj18_Despawn();
}

/* loc_105A8: */
void Obj18_NonSolid(void)
{
	Obj18_Move();
	Obj18_Nudge();
	/* fall through to Obj18_Despawn */
	Obj18_Despawn();
}

/* loc_105B0: */
void Obj18_Despawn(void)
{
	if (r16(Two_player_mode) != 0) {
		DisplaySprite();
		return;
	}
	/* .not2P: local version of MarkObjGone */
	SETW(d0, r16(a0 + obj18_x_origin));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x80 + roundToNextMultiple(screen_width, 0x80) + 0x80) {
		Obj18_Delete();
		return;
	}
	DisplaySprite();
}

/* BranchTo3_DeleteObject: */
void Obj18_Delete(void)
{
	DeleteObject();
}

/* loc_105D4: */
void Obj18_FullSolid(void)
{
	u16 saved_x;

	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0) {
		if (r8(a0 + obj18_y_offset) != 0) /* has platform stopped sagging? */
			w8(a0 + obj18_y_offset, r8(a0 + obj18_y_offset) - 4); /* else, rise */
	} else {
		/* .sag: */
		if (r8(a0 + obj18_y_offset) != 0x40) /* is platform sagging enough? */
			w8(a0 + obj18_y_offset, r8(a0 + obj18_y_offset) + 4); /* else, sag more */
	}
	/* .doMovement: */
	saved_x = r16(a0 + x_pos);
	Obj18_Move();
	Obj18_Nudge();
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	d2 = 0;
	SETB(d2, r8(a0 + y_radius));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, saved_x);
	SolidObject();
	Obj18_Despawn();
}

/* Subroutine to adjust the platform's y-positon to simulate it sagging under
 * the player's weight
 * sub_1061E: */
void Obj18_Nudge(void)
{
	SETB(d0, r8(a0 + obj18_y_offset));
	CalcSine();
	SETW(d1, 0x400);
	d0 = (u32)((s32)(s16)W(d0) * (s32)(s16)W(d1));
	d0 = d0 << 16 | d0 >> 16;
	SETW(d0, W(d0) + r16(a0 + obj18_y_actual));
	w16(a0 + y_pos, W(d0));
}

/* Subroutine to handle the platform's different movement modes
 * sub_10638: */
void Obj18_Move(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF); /* filter for t bits */
	SETW(d0, W(d0) + W(d0));
	/* off_1064C: Obj18_Behaviours */
	SETW(d1, r16(Obj18_Behaviours + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: Obj18_Stationary(); break;
	case 0x02: Obj18_Horizontal_normal(); break;
	case 0x04: Obj18_Vertical_normal(); break;
	case 0x06: Obj18_Falling(); break;
	case 0x08: Obj18_Fall(); break;
	case 0x0A: Obj18_Horizontal_reversed(); break;
	case 0x0C: Obj18_Vertical_reversed(); break;
	case 0x0E: Obj18_ButtonTrigger(); break;
	case 0x10: Obj18_Rise(); break;
	case 0x12: Obj18_Stationary(); break;
	case 0x14: Obj18_ShortVertical_reversed(); break;
	case 0x16: Obj18_ShortVertical_normal(); break;
	case 0x18: Obj18_Vertical_altNormal(); break;
	case 0x1A: Obj18_Vertical_altReversed(); break;
	default: not_yet_fatal("Obj18_Move: subtype outside Obj18_Behaviours");
	}
}

/* 0, 9 - Platform that doesn't move
 * return_10668: */
void Obj18_Stationary(void)
{
}

/* 1, 5 - Horizontally moving platform. Movement has a radius of $40
 * 1 - Start at lower end of range: -$40
 * 5 - Start at upper end of range: $40
 * loc_1066A: Obj18_Horizontal: */
void Obj18_Horizontal_reversed(void)
{
	SETW(d0, r16(a0 + obj18_x_origin));
	SETB(d1, r8(a0 + angle));
	SETB(d1, -B(d1));
	SETB(d1, B(d1) + 0x40);
	Obj18_Horizontal_moveX();
}

/* loc_1067A: */
void Obj18_Horizontal_normal(void)
{
	SETW(d0, r16(a0 + obj18_x_origin));
	SETB(d1, r8(a0 + angle));
	SETB(d1, B(d1) - 0x40);
	Obj18_Horizontal_moveX();
}

/* loc_10686: */
void Obj18_Horizontal_moveX(void)
{
	SETW(d1, EXT8(B(d1)));
	SETW(d0, W(d0) + W(d1));
	w16(a0 + x_pos, W(d0));
	Obj18_UpdateAngle();
}

/* 2, 6, $C, $D - Vertically moving platform
 * Regular movement (2, 6) has a radius of $40
 * 2 - Start at lower end of range: -$40
 * 6 - Start at upper end of range: $40
 * Alternative movement ($C, $D) has a(n imperfect) radius of $30
 * $C - Start at lower end of range: -$2F
 * $D - Start at upper end of range: $2F
 * loc_10692: Obj18_Vertical: */
void Obj18_Vertical_altReversed(void)
{
	SETW(d0, r16(a0 + obj18_y_origin));
	SETB(d1, r8(Oscillating_Data + 0xC));
	SETB(d1, -B(d1));
	SETB(d1, B(d1) + 0x30); /* range: -$2F..$30 */
	Obj18_Vertical_moveY();
}

/* loc_106A2: */
void Obj18_Vertical_altNormal(void)
{
	SETW(d0, r16(a0 + obj18_y_origin));
	SETB(d1, r8(Oscillating_Data + 0xC));
	SETB(d1, B(d1) - 0x30); /* range: -$30..$2F */
	Obj18_Vertical_moveY();
}

/* loc_106B0: */
void Obj18_Vertical_reversed(void)
{
	SETW(d0, r16(a0 + obj18_y_origin));
	SETB(d1, r8(a0 + angle));
	SETB(d1, -B(d1));
	SETB(d1, B(d1) + 0x40);
	Obj18_Vertical_moveY();
}

/* loc_106C0: */
void Obj18_Vertical_normal(void)
{
	SETW(d0, r16(a0 + obj18_y_origin));
	SETB(d1, r8(a0 + angle));
	SETB(d1, B(d1) - 0x40);
	Obj18_Vertical_moveY();
}

/* loc_106CC: */
void Obj18_Vertical_moveY(void)
{
	SETW(d1, EXT8(B(d1)));
	SETW(d0, W(d0) + W(d1));
	w16(a0 + obj18_y_actual, W(d0));
	Obj18_UpdateAngle();
}

/* 3 - Platform will drop half a second after it is stood on
 * loc_106D8: */
void Obj18_Falling(void)
{
	if (r16(a0 + obj18_delay) != 0) { /* has timer been set? */
		/* loc_106F0: .countdown: */
		w16(a0 + obj18_delay, r16(a0 + obj18_delay) - 1);
		if (r16(a0 + obj18_delay) != 0)
			return;
		w16(a0 + obj18_delay, 0x20); /* start timer */
		w8(a0 + subtype, r8(a0 + subtype) + 1); /* => Obj18_Fall */
		return;
	}
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0)
		return;
	w16(a0 + obj18_delay, 30); /* set drop timer */
}

/* 4 - Platform as it is falling
 * Will drop players after half a second, which translates into $65 pixels
 * below the platform's initial position
 * loc_10702: */
void Obj18_Fall(void)
{
	bool was_set;

	if (r16(a0 + obj18_delay) != 0) {
		w16(a0 + obj18_delay, r16(a0 + obj18_delay) - 1);
		if (r16(a0 + obj18_delay) == 0) {
			was_set = (r8(a0 + status) & (1 << p1_standing_bit)) != 0;
			w8(a0 + status, r8(a0 + status) & ~(1 << p1_standing_bit));
			if (was_set) {
				a1 = MainCharacter; /* a1=character */
				Obj18_DropPlayer();
			}
			/* .noP1: */
			was_set = (r8(a0 + status) & (1 << p2_standing_bit)) != 0;
			w8(a0 + status, r8(a0 + status) & ~(1 << p2_standing_bit));
			if (was_set) {
				a1 = Sidekick; /* a1=character */
				Obj18_DropPlayer();
			}
			/* .noP2: */
			w8(a0 + routine, 6); /* => Obj18_NonSolid */
		}
	}
	/* loc_10730: .moveY: */
	d3 = r32(a0 + obj18_y_actual);
	SETW(d0, r16(a0 + y_vel));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 8;
	d3 += d0;
	w32(a0 + obj18_y_actual, d3);
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x38);
	SETW(d0, r16(Camera_Max_Y_pos));
	SETW(d0, W(d0) + screen_height + 0x40);
	if (W(d0) >= r16(a0 + obj18_y_actual))
		return;
	w8(a0 + routine, 4); /* => Obj18_Delete */
}

/* Subroutine to detach the player from the falling platform and transfer its
 * downward velocity. Input: a1 Address to player object
 * sub_1075E: */
void Obj18_DropPlayer(void)
{
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a1 + routine, 2);
	w16(a1 + y_vel, r16(a0 + y_vel));
}

/* 7 - Platform will rise one second after a button is pressed
 * Leftover from S1. The subtype bits used to determine the button ID are
 * cleared during init, but would also conflict with the frame/width and
 * solidity selection. As a result, this platform type can respond to only
 * button ID 0
 * loc_10778: */
void Obj18_ButtonTrigger(void)
{
	if (r16(a0 + obj18_delay) != 0) { /* has timer been set? */
		/* loc_10798: .countdown: */
		w16(a0 + obj18_delay, r16(a0 + obj18_delay) - 1);
		if (r16(a0 + obj18_delay) != 0)
			return;
		w8(a0 + subtype, r8(a0 + subtype) + 1); /* => Obj18_Rise */
		return;
	}
	a2 = ButtonVine_Trigger;
	d0 = 0;
	SETB(d0, r8(a0 + subtype)); /* high nybble determines the button ID */
	SETW(d0, W(d0) >> 4);       /* d0 = button ID */
	if (r8(a2 + EXT16(W(d0))) == 0)
		return;
	w16(a0 + obj18_delay, 60); /* start timer */
}

/* 8 - Platform as it is rising. Will stop $200 pixels above its initial
 * position. loc_107A4: */
void Obj18_Rise(void)
{
	w16(a0 + obj18_y_actual, r16(a0 + obj18_y_actual) - 2);
	SETW(d0, r16(a0 + obj18_y_origin));
	SETW(d0, W(d0) - 0x200); /* target is $200 above start position */
	if (W(d0) != r16(a0 + obj18_y_actual)) /* is target reached? */
		return;
	w8(a0 + subtype, 0); /* => Obj18_Stationary */
}

/* $A, $B - Vertically moving platform with smaller movement range
 * Movement has a radius of $20
 * $A - Start at lower end of range: -$20
 * $B - Start at upper end of range: $20
 * loc_107BC: Obj18_ShortVertical: */
void Obj18_ShortVertical_reversed(void)
{
	SETW(d0, r16(a0 + obj18_y_origin));
	SETB(d1, r8(a0 + angle));
	SETB(d1, B(d1) - 0x40);
	SETW(d1, EXT8(B(d1)));
	SETW(d1, (u16)((s16)W(d1) >> 1));
	SETW(d0, W(d0) + W(d1));
	w16(a0 + obj18_y_actual, W(d0));
	Obj18_UpdateAngle();
}

/* loc_107D6: */
void Obj18_ShortVertical_normal(void)
{
	SETW(d0, r16(a0 + obj18_y_origin));
	SETB(d1, r8(a0 + angle));
	SETB(d1, -B(d1));
	SETB(d1, B(d1) + 0x40);
	SETW(d1, EXT8(B(d1)));
	SETW(d1, (u16)((s16)W(d1) >> 1));
	SETW(d0, W(d0) + W(d1));
	w16(a0 + obj18_y_actual, W(d0));
	/* fall through to Obj18_UpdateAngle */
	Obj18_UpdateAngle();
}

/* loc_107EE: */
void Obj18_UpdateAngle(void)
{
	w8(a0 + angle, r8(Oscillating_Data + 0x18)); /* range: 0..$80 */
}

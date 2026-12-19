/*
 * Object 50 - Aquis (seahorse badnik) from OOZ.
 * s2.asm: Obj50 (Sprite_2CCC8) .. Obj50_ControlWing.
 *
 * Obj50_unknown1 = objoff_2A, Obj50_shooting_flag = objoff_2D,
 * Obj50_shots_remaining = objoff_2E, Obj50_unknown2 = objoff_30,
 * Obj50_unknown3 = objoff_32, Obj50_unknown4 = objoff_34,
 * Obj50_child / Obj50_parent = objoff_36, Obj50_waterlevel = objoff_3A,
 * Obj50_timer = objoff_3C
 */
#include "s2.h"

static void Obj50_Init(void);
static void Obj50_Main(void);
static void Obj50_Wing(void);
static void Obj50_Bullet(void);
static void Obj50_CheckIfOnScreen(void);
static void Obj50_Chase(void);
static void Obj50_Shooting(void);
static void Obj50_ChkIfShoot(void);
static void Obj50_FollowPlayer(void);
static void Obj50_DoneFollowing(void);
static void Obj50_WaitForNextShot(void);
static void Obj50_GoAway(void);
static void Obj50_ControlWing(void);

/* Sprite_2CCC8: */
void Obj50(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_2CCD6: Obj50_Index */
	SETW(d1, r16(Obj50_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj50_Init(); break;
	case 2: Obj50_Main(); break;
	case 4: Obj50_Wing(); break;
	case 6: Obj50_Bullet(); break;
	default: not_yet_fatal("Obj50: routine outside Obj50_Index");
	}
}

/* loc_2CCDE: */
static void Obj50_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj50_MapUnc_2CF94);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Aquis, 1, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + collision_flags, col_32x16);
	w8(a0 + priority, 4);
	w8(a0 + width_pixels, 32 / 2);
	w16(a0 + x_vel, (u16)-0x100);

	/* This entire block is a remnant of its behavior in older builds. There:
	 * - The lower four bits of subtype were (X*16) for its movement range.
	 * - The upper four bits of subtype were (Y*256) for how long until it fires. */
	SETB(d0, r8(a0 + subtype));
	SETB(d1, B(d0));
	SETW(d1, W(d1) & 0xF0);
	SETW(d1, W(d1) << 4);
	w16(a0 + Obj50_shots_remaining, W(d1)); /* looks like the number of shots could be set via subtype at one point */
	w16(a0 + Obj50_unknown2, W(d1)); /* unused */
	SETW(d0, W(d0) & 0xF);
	SETW(d0, W(d0) << 4);
	SETW(d0, W(d0) - 1);
	w16(a0 + Obj50_unknown3, W(d0)); /* unused */
	w16(a0 + Obj50_unknown4, W(d0)); /* unused */
	w16(a0 + Obj50_unknown1, r16(a0 + y_pos)); /* unused */

	/* In earlier builds, Aquis hardcoded Water_Level_1 to $39C due to how its behavior
	 * worked. September 14th changed this. */
	w16(a0 + Obj50_waterlevel, r16(Water_Level_1));

	w8(a0 + Obj50_shots_remaining, 3); /* hardcoded to three shots */

	/* creat wing child object */
	if (AllocateObject()) {
		w8(a1 + id, ObjID_Aquis); /* load obj50 */
		w8(a1 + routine, 4); /* => Obj50_Wing */
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + x_pos, r16(a1 + x_pos) + 0xA);
		w16(a1 + y_pos, r16(a1 + y_pos) + (u16)-6);
		w32(a1 + mappings, Obj50_MapUnc_2CF94);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Aquis, 1, 0));
		w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
		w8(a1 + priority, 3);
		w8(a1 + status, r8(a0 + status));
		w8(a1 + anim, 3);
		w32(a0 + Obj50_child, a1);
		w32(a1 + Obj50_parent, a0);
		w8(a0 + status, r8(a0 + status) | 1 << status_npc_p2_pushing);
	}
	Obj50_Main();
}

/* loc_2CDA2: */
static void Obj50_Main(void)
{
	a1 = Ani_obj50;
	AnimateSprite();
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_2CDC2: Obj50_Main_Index */
	SETW(d1, r16(Obj50_Main_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj50_CheckIfOnScreen(); break;
	case 2: Obj50_Chase(); break;
	case 4: Obj50_Shooting(); break;
	case 6: ObjectMove(); break; /* BranchTo_JmpTo20_ObjectMove */
	default: not_yet_fatal("Obj50: routine_secondary outside Obj50_Main_Index");
	}
	Obj50_ControlWing();
	MarkObjGone();
}

/* loc_2CDCA: */
static void Obj50_Wing(void)
{
	a1 = r32(a0 + Obj50_parent); /* a1=object */
	/* This check is made redundant by the one after it. */
	if (r8(a1 + id) == 0) { /* is parent object's slot empty? */
		DeleteObject();
		return;
	}
	if (r8(a1 + id) != ObjID_Aquis) { /* is parent object ObjID_Aquis? */
		DeleteObject();
		return;
	}
	if (r8(a1 + status) & (1 << status_npc_no_balancing)) { /* is parent object marked as destroyed? */
		DeleteObject();
		return;
	}
	a1 = Ani_obj50;
	AnimateSprite();
	DisplaySprite();
}

/* loc_2CDF4: */
static void Obj50_Bullet(void)
{
	ObjectMove();
	a1 = Ani_obj50;
	AnimateSprite();
	MarkObjGone();
}

/* wait and do nothing until on screen
 * loc_2CE06: */
static void Obj50_CheckIfOnScreen(void)
{
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen)))
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj50_Chase */
}

/* loc_2CE14: */
static void Obj50_Chase(void)
{
	Obj50_FollowPlayer();
}

/* loc_2CE1A: */
static void Obj50_Shooting(void)
{
	Obj50_WaitForNextShot();
	Obj50_ChkIfShoot();
}

/* loc_2CE24: */
static void Obj50_ChkIfShoot(void)
{
	if (r8(a0 + Obj50_shooting_flag) != 0) /* is object allowed to shoot? */
		return;
	w8(a0 + Obj50_shooting_flag, 0xFF); /* else, disallow shooting after this */
	Obj_GetOrientationToPlayer();
	if (W(d1) == 0) /* is player above object? */
		return;
	if (W(d1) >= 0xFFF0) /* ? d1 should only be 0 or 2 here... */
		return;

	/* shoot bullet */
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_Aquis); /* load obj50 */
	w8(a1 + routine, 6); /* => Obj50_Bullet */
	w16(a1 + x_pos, r16(a0 + x_pos)); /* align with parent object */
	w16(a1 + y_pos, r16(a0 + y_pos));
	w32(a1 + mappings, Obj50_MapUnc_2CF94);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Aquis, 1, 0));
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
	w8(a1 + priority, 3);
	w8(a1 + collision_flags, col_8x8 | col_hurt);
	w8(a1 + anim, 2);
	SETW(d0, 0xA); /* set y offset */
	SETW(d1, 0x10); /* set x offset */
	SETW(d2, -0x300); /* set x velocity */
	if (r8(a0 + status) & (1 << status_npc_x_flip)) { /* is object facing right? */
		SETW(d1, -W(d1)); /* else, align bullet with other side of object... */
		SETW(d2, -W(d2)); /* ...and move in the opposite direction */
	}
	w16(a1 + y_pos, r16(a1 + y_pos) - W(d0));
	w16(a1 + x_pos, r16(a1 + x_pos) - W(d1));
	w16(a1 + x_vel, W(d2));
	w16(a1 + y_vel, 0x200);
	/* return_2CEAC: */
}

/* follow player for a while; target is whichever character is the closest
 * loc_2CEAE: */
static void Obj50_FollowPlayer(void)
{
	w8(a0 + Obj50_timer, r8(a0 + Obj50_timer) - 1);
	if ((s8)r8(a0 + Obj50_timer) < 0) { /* branch, if counter has expired */
		Obj50_DoneFollowing();
		return;
	}
	Obj_GetOrientationToPlayer();
	w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_x_flip)); /* face right */
	if (W(d0) != 0) /* branch, if player is right from object */
		w8(a0 + status, r8(a0 + status) | 1 << status_npc_x_flip); /* otherwise, face left */
	/* make object move towards player; d0 and d1 were set by the GetOrientationToPlayer routine */
	SETW(d2, r16(Obj50_Speeds + EXT16(W(d0))));
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d2));
	SETW(d2, r16(Obj50_Speeds + EXT16(W(d1))));
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d2));
	SETW(d0, 0x100); /* $100 is object's max x... */
	SETW(d1, W(d0)); /* ...and y velocity */
	Obj_CapSpeed();
	ObjectMove();
}

/* loc_2CEEA: */
static void Obj50_DoneFollowing(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj50_Shooting */
	w8(a0 + Obj50_timer, 0x20);
	Obj_MoveStop();
}

/* loc_2CEF8: */
static void Obj50_WaitForNextShot(void)
{
	w8(a0 + Obj50_timer, r8(a0 + Obj50_timer) - 1); /* wait for a while */
	if ((s8)r8(a0 + Obj50_timer) >= 0) /* branch, if counter has expired */
		return;
	/* check if object is out of shots and flee if it is */
	w8(a0 + Obj50_shots_remaining, r8(a0 + Obj50_shots_remaining) - 1);
	if ((s8)r8(a0 + Obj50_shots_remaining) < 0) { /* branch, if object is out of atttacks */
		Obj50_GoAway();
		return;
	}
	/* otherwise, shoot and return to chasing the player */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) - 2); /* => Obj50_Chase */
	w16(a0 + y_vel, (u16)-0x100);
	w8(a0 + Obj50_timer, 0x80); /* reset timer */
	w8(a0 + Obj50_shooting_flag, 0); /* reenbale shooting */
}

/* loc_2CF1C: */
static void Obj50_GoAway(void)
{
	w8(a0 + routine_secondary, 6); /* => BranchTo_JmpTo20_ObjectMove */
	w16(a0 + x_vel, (u16)-0x200); /* fly off to the left */
	w16(a0 + y_vel, 0);
}

/* loc_2CF32: */
static void Obj50_ControlWing(void)
{
	d0 = 0xA; /* x offset */
	d1 = (u32)-6; /* y offset */
	a1 = r32(a0 + Obj50_child); /* a1=object */
	w16(a1 + x_pos, r16(a0 + x_pos)); /* align child with parent object */
	w16(a1 + y_pos, r16(a0 + y_pos));
	w8(a1 + status, r8(a0 + status));
	w8(a1 + respawn_index, r8(a0 + respawn_index));
	w8(a1 + render_flags, r8(a0 + render_flags));
	if (r8(a1 + status) & (1 << status_npc_x_flip)) /* is object facing right? */
		SETW(d0, -W(d0)); /* else, align wing with other side of object */
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0));
	w16(a1 + y_pos, r16(a1 + y_pos) + W(d1));
}

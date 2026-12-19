/*
 * Object 4B - Buzzer (Buzz bomber) from EHZ.
 * s2.asm: Obj4B (Sprite_2D068) .. Obj4B_ShootProjectile.
 *
 * Obj4B_parent = objoff_2A (long), Obj4B_move_timer = objoff_2E,
 * Obj4B_turn_delay = objoff_30, Obj4B_shooting_flag = objoff_32 (byte),
 * Obj4B_shot_timer = objoff_34
 */
#include "s2.h"

/* FIX: buzzer_flame_linger - the flame checks only that its parent's slot is not empty, so it lingers after the Buzzer is destroyed */

static void Obj4B_Init(void);
static void Obj4B_Main(void);
static void Obj4B_Flame(void);
static void Obj4B_Projectile(void);
static void Obj4B_Roaming(void);
static void Obj4B_TurnAround(void);
static void Obj4B_ChkPlayers(void);
static void Obj4B_Shooting(void);
static void Obj4B_ShootProjectile(void);

/* Sprite_2D068: Obj_Buzzer: */
void Obj4B(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_2D076: Obj4B_Index */
	SETW(d1, r16(Obj4B_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj4B_Init(); break;
	case 2: Obj4B_Main(); break;
	case 4: Obj4B_Flame(); break;
	case 6: Obj4B_Projectile(); break;
	default: not_yet_fatal("Obj4B: routine outside Obj4B_Index");
	}
}

/* loc_2D07E: */
static void Obj4B_Projectile(void)
{
	ObjectMove();
	a1 = Ani_obj4B;
	AnimateSprite();
	MarkObjGone_P1();
}

/* loc_2D090: */
static void Obj4B_Flame(void)
{
	a1 = r32(a0 + Obj4B_parent); /* a1=object */
	if (fix.buzzer_flame_linger) {
		if (r8(a1 + id) != ObjID_Buzzer) {
			DeleteObject();
			return;
		}
	} else {
		/* This check doesn't really work: it's possible for an object to be
		 * loaded into the parent's slot before this object can check if the
		 * slot is empty. In fact, it will always be immediately occupied by
		 * the explosion object. This defect causes the flame to linger for a
		 * while after the Buzzer is destroyed. A better way to do this check
		 * would be to check if the ID is equal to 'ObjID_Buzzer'. */
		if (r8(a1 + id) == 0) { /* branch, if object slot is empty */
			DeleteObject();
			return;
		}
	}
	if ((s16)r16(a1 + Obj4B_turn_delay) >= 0) /* branch, if parent isn't currently turning around */
		return;
	/* follow parent object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w8(a0 + status, r8(a1 + status));
	w8(a0 + render_flags, r8(a1 + render_flags));
	a1 = Ani_obj4B;
	AnimateSprite();
	MarkObjGone_P1();
}

/* loc_2D0C8: */
static void Obj4B_Init(void)
{
	w32(a0 + mappings, Obj4B_MapUnc_2D2EA);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Buzzer, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + collision_flags, col_32x16);
	w8(a0 + priority, 4);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + y_radius, 32 / 2);
	w8(a0 + x_radius, 48 / 2);
	w8(a0 + priority, 3);
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj4B_Main */

	/* load exhaust flame object */
	if (!AllocateObjectAfterCurrent())
		return;

	w8(a1 + id, ObjID_Buzzer); /* load obj4B */
	w8(a1 + routine, 4); /* => Obj4B_Flame */
	w32(a1 + mappings, Obj4B_MapUnc_2D2EA);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Buzzer, 0, 0));
	Adjust2PArtPointer2();
	w8(a1 + priority, 4);
	w8(a1 + width_pixels, 32 / 2);
	w8(a1 + status, r8(a0 + status));
	w8(a1 + render_flags, r8(a0 + render_flags));
	w8(a1 + anim, 1);
	w32(a1 + Obj4B_parent, a0);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a0 + Obj4B_move_timer, 0x100);
	w16(a0 + x_vel, (u16)-0x100);
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
		w16(a0 + x_vel, (u16)-r16(a0 + x_vel));
}

/* loc_2D174: */
static void Obj4B_Main(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_2D190: Obj4B_Buzzer_States */
	SETW(d1, r16(Obj4B_Buzzer_States + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj4B_Roaming(); break;
	case 2: Obj4B_Shooting(); break;
	default: not_yet_fatal("Obj4B: routine_secondary outside Obj4B_Buzzer_States");
	}
	a1 = Ani_obj4B;
	AnimateSprite();
	MarkObjGone_P1();
}

/* loc_2D194: */
static void Obj4B_Roaming(void)
{
	Obj4B_ChkPlayers();
	w16(a0 + Obj4B_turn_delay, r16(a0 + Obj4B_turn_delay) - 1);
	SETW(d0, r16(a0 + Obj4B_turn_delay));
	if (W(d0) == 0xF) {
		Obj4B_TurnAround();
		return;
	}
	if ((s16)W(d0) >= 0)
		return;
	w16(a0 + Obj4B_move_timer, r16(a0 + Obj4B_move_timer) - 1);
	if ((s16)r16(a0 + Obj4B_move_timer) > 0) {
		ObjectMove();
		return;
	}
	w16(a0 + Obj4B_turn_delay, 0x1E);
	/* return_2D1B8: */
}

/* loc_2D1BA: */
static void Obj4B_TurnAround(void)
{
	w8(a0 + Obj4B_shooting_flag, 0); /* reenable shooting */
	w16(a0 + x_vel, (u16)-r16(a0 + x_vel)); /* reverse movement direction */
	w8(a0 + render_flags, r8(a0 + render_flags) ^ (1 << render_flags_x_flip));
	w8(a0 + status, r8(a0 + status) ^ (1 << status_npc_x_flip));
	w16(a0 + Obj4B_move_timer, 0x100);
}

/* Start of subroutine Obj4B_ChkPlayers
 * sub_2D1D6: */
static void Obj4B_ChkPlayers(void)
{
	if (r8(a0 + Obj4B_shooting_flag) != 0) /* branch, if shooting is disabled */
		return;
	SETW(d0, r16(a0 + x_pos));
	a1 = MainCharacter; /* a1=character */
	if (r8(Vint_runcount + 3) & 1) /* target Sidekick on uneven frames */
		a1 = Sidekick; /* a1=character */
	SETW(d0, W(d0) - r16(a1 + x_pos)); /* get object's distance to player */
	SETW(d1, W(d0)); /* save value for later */
	if ((s16)W(d1) < 0) /* branch, if it was positive */
		SETW(d0, -W(d0)); /* get absolute value */
	/* test if player is inside an 8 pixel wide strip */
	if ((s16)W(d0) < 0x28)
		return;
	if ((s16)W(d0) > 0x30)
		return;

	if ((s16)W(d1) < 0) { /* test sign of distance */
		if (!(r8(a0 + render_flags) & (1 << render_flags_x_flip)))
			return; /* branch, if object is facing right */
	} else {
		/* loc_2D216: Obj4B_PlayerIsLeft: */
		if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
			return; /* branch, if object is facing left */
	}

	/* loc_2D21E: Obj4B_ReadyToShoot: */
	w8(a0 + Obj4B_shooting_flag, 0xFF); /* disable shooting */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj4B_Shooting */
	w8(a0 + anim, 3); /* play shooting animation */
	w16(a0 + Obj4B_shot_timer, 0x32);
	/* return_2D232: */
}

/* loc_2D234: */
static void Obj4B_Shooting(void)
{
	bool less;

	SETW(d0, r16(a0 + Obj4B_shot_timer)); /* get timer value */
	less = (s16)W(d0) < 1; /* subq.w #1 / blt: true result below zero */
	SETW(d0, W(d0) - 1); /* decrement */
	if (less) {
		/* loc_2D248: Obj4B_DoneShooting: */
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) - 2); /* => Obj4B_Roaming */
		return;
	}
	w16(a0 + Obj4B_shot_timer, W(d0)); /* update timer value */
	if (W(d0) == 0x14) { /* has timer reached a certain value? */
		Obj4B_ShootProjectile();
		return;
	}
}

/* loc_2D24E: */
static void Obj4B_ShootProjectile(void)
{
	/* Find next open object space. When none is found, the original
	 * branches to the final add.w d0,x_pos(a1) all the same. */
	if (AllocateObjectAfterCurrent()) {
		w8(a1 + id, ObjID_Buzzer); /* load obj4B */
		w8(a1 + routine, 6); /* => Obj4B_Projectile */
		w32(a1 + mappings, Obj4B_MapUnc_2D2EA);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Buzzer, 0, 0));
		Adjust2PArtPointer2();
		w8(a1 + priority, 4);
		w8(a1 + collision_flags, col_8x8 | col_hurt);
		w8(a1 + width_pixels, 32 / 2);
		w8(a1 + status, r8(a0 + status));
		w8(a1 + render_flags, r8(a0 + render_flags));
		w8(a1 + anim, 2);
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + y_pos, r16(a1 + y_pos) + 0x18); /* align vertically with stinger */
		SETW(d0, 0xD); /* absolute horizontal offset for stinger */
		w16(a1 + y_vel, 0x180);
		w16(a1 + x_vel, (u16)-0x180);
		if (r8(a1 + render_flags) & (1 << render_flags_x_flip)) { /* is object facing left? */
			w16(a1 + x_vel, (u16)-r16(a1 + x_vel)); /* move in other direction */
			SETW(d0, -W(d0)); /* make offset negative */
		}
	}
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0)); /* align horizontally with stinger */
}

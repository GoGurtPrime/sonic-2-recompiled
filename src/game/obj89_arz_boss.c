/*
 * Object 89 - ARZ boss (main vehicle, pillars, arrows, bulging eyes).
 * s2.asm: Obj89 (Sprite_30480) .. Obj89_Arrow_DropPlayer.
 *
 * Main vehicle:
 *   obj89_hammer_y_vel = objoff_2E, obj89_target = objoff_38,
 *   obj89_hammer_y_pos = objoff_3A, obj89_hammer_flags = objoff_3E
 * Pillars & arrows:
 *   obj89_pillar_parent = objoff_2A, obj89_pillar_shake_time = objoff_30,
 *   obj89_pillar_shaking = objoff_38, obj89_eyes_timer = objoff_30,
 *   obj89_arrow_routine = objoff_2A, obj89_arrow_timer = objoff_30,
 *   obj89_arrow_parent2 = objoff_34, obj89_arrow_parent = objoff_38,
 *   obj89_checkplayerhurt = objoff_36 (fixBugs only)
 */
#include "s2.h"

/* only defined by the disassembly when fixBugs is set */
#ifndef obj89_checkplayerhurt
#define obj89_checkplayerhurt objoff_36
#endif

/* FIX: arz_boss_arrow_subtypes - The arrow and bulging eyes are subtypes of the pillar object, so a stale obj89_pillar_parent is dereferenced for them */
/* FIX: boss_multisprite_priority - Multi-sprite bosses use DisplaySprite, whose priority is overwritten by sub3_y_pos, so they draw on the wrong layer */
/* FIX: arz_boss_laugh_delay - Eggman does not laugh at a hurt player until the player has landed */
/* FIX: arz_boss_hammer_fall_direction - The defeated ARZ boss's hammer always falls to the left */
/* FIX: arz_pillar_standing_flags - A sinking ARZ pillar leaves players standing on it in the air */
/* FIX: arz_arrow_platform_timer - Once an ARZ arrow's timer runs, it stops being a platform and AI Tails never makes it fall */

#define BTST(v, bit) (((v) >> (bit)) & 1)

/* jmpto JmpTo37_DisplaySprite, with the fixBugs display layer for the vehicle */
static void Obj89_Main_Display(void)
{
	if (fix.boss_multisprite_priority) {
		/* Multi-sprite objects cannot use the 'priority' SST value, so they
		 * must use 'DisplaySprite3' instead of 'DisplaySprite'.
		 * This object's 'priority' is overwritten by 'sub3_y_pos', causing it
		 * to display on the wrong layer. */
		SETW(d0, object_display_list_size * 2);
		DisplaySprite3();
	} else {
		DisplaySprite();
	}
}

/* Sprite_30480: */
void Obj89(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + boss_subtype));
	SETW(d1, r16(Obj89_Index + EXT16(W(d0))));
	/* off_3048E: Obj89_Index */
	switch (W(d0)) {
	case 0: Obj89_Init(); return;   /* 0 - Init */
	case 2: Obj89_Main(); return;   /* 2 - Main Vehicle */
	case 4: Obj89_Pillar(); return; /* 4 - Pillars & Arrows */
	case 6:
		/* These shouldn't be subtypes of the pillar object, as the
		 * 'obj89_pillar_parent' variable does not exist to them: they
		 * should be subtypes of the main boss object instead.
		 * This mistake causes 'obj89_pillar_parent' to be deferenced
		 * even when it is set to 0, or overwritten by
		 * 'obj89_arrow_routine', which can cause crashes or other
		 * eratic behaviour. */
		if (fix.arz_boss_arrow_subtypes) {
			Obj89_Arrow(); /* 6 - arrow */
			return;
		}
		break;
	case 8:
		if (fix.arz_boss_arrow_subtypes) {
			Obj89_Pillar_BulgingEyes(); /* 8 - pillar normal (standing) */
			return;
		}
		break;
	}
	not_yet_fatal("Obj89: boss_subtype outside Obj89_Index");
}

/* loc_30494: */
void Obj89_Init(void)
{
	if (r32(Plc_Buffer) != 0) /* is art finished loading? */
		return;
	if (r16(Player_mode) != 0) /* is player mode anything other than Sonic & Tails? */
		goto Obj89_Init_RaisePillars;
	SETW(d0, r16(MainCharacter + x_pos));
	if ((s16)W(d0) < 0x2A60) /* is Sonic too close to the left edge? */
		goto Obj89_Init_Standard;
	if ((s16)W(d0) > 0x2B60) /* is Sonic too close to the right edge? */
		goto Obj89_Init_Standard;
	if (r8(Sidekick + obj_control) == 0x81) /* branch, if Tails is flying */
		goto Obj89_Init_RaisePillars;
	SETW(d0, r16(Sidekick + x_pos));
	if ((s16)W(d0) < 0x2A60) /* is Tails too close to the left edge? */
		goto Obj89_Init_Standard;
	if ((s16)W(d0) > 0x2B60) /* is Tails too close to the right edge? */
		goto Obj89_Init_Standard;

Obj89_Init_RaisePillars: /* loc_304D4: */
	w8(Screen_Shaking_Flag, 1); /* make screen shake */
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_ARZBoss, 0, 0));
	w32(a0 + mappings, Obj89_MapUnc_30E04);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + mainspr_width, 64 / 2);
	if (!fix.boss_multisprite_priority) {
		/* Multi-sprite objects cannot use the 'priority' SST as it is
		 * overwritten by 'sub3_y_pos'. */
		w8(a0 + priority, 2);
	}
	w8(a0 + boss_subtype, 2); /* => Obj89_Main */
	w16(a0 + x_pos, 0x2AE0);
	w16(a0 + y_pos, 0x388);
	w16(Boss_X_pos, 0x2AE0);
	w16(Boss_Y_pos, 0x388);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_multi_sprite);
	w8(a0 + mainspr_childsprites, 3);
	w8(a0 + collision_flags, col_48x48);
	w8(a0 + boss_hitcount2, 8);
	w8(a0 + mainspr_mapframe, 8);
	w16(a0 + obj89_hammer_y_vel, (u16)-0x380);
	w8(Boss_CollisionRoutine, 0); /* disable special collisions */
	w16(a0 + sub2_x_pos, 0x2AE0);
	w16(a0 + sub2_y_pos, 0x488);
	w8(a0 + sub2_mapframe, 0);
	w16(a0 + sub3_x_pos, 0x2AE0);
	w16(a0 + sub3_y_pos, 0x488);
	w8(a0 + sub3_mapframe, 9);
	w16(a0 + sub4_x_pos, 0x2AE0);
	w16(a0 + sub4_y_pos, 0x488);
	w8(a0 + sub4_mapframe, 6);
	w16(Boss_Y_vel, 0x100);

	/* load first pillar object */
	if (!AllocateObject())
		goto Obj89_Init_Standard;
	w8(a1 + id, ObjID_ARZBoss); /* load obj89 */
	w32(a1 + mappings, Obj89_MapUnc_30D68);
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_ARZBoss, 0, 0));
	w8(a1 + width_pixels, 32 / 2);
	w8(a1 + priority, 4);
	w16(a1 + x_pos, 0x2A50);
	w16(a1 + y_pos, 0x510);
	w8(a1 + boss_subtype, r8(a1 + boss_subtype) + 4); /* => Obj89_Pillar */
	w32(a1 + obj89_pillar_parent, a0);
	w8(a1 + mapping_frame, 0);
	w8(a1 + priority, 2);
	w8(a1 + y_radius, 64 / 2);
	a2 = a1; /* save first pillar's address */
	if (!AllocateObjectAfterCurrent())
		goto Obj89_Init_Standard;
	d0 = 0;

	SETW(d1, bytesToLcnt(object_size));

	/* loc_305DC: Obj89_Init_DuplicatePillar: */
	do {
		w32(a1 + EXT16(W(d0)), r32(a2 + EXT16(W(d0))));
		SETW(d0, W(d0) + 4);
	} while (dbf(&d1));
	if (object_size & 3)
		w16(a1 + EXT16(W(d0)), r16(a2 + EXT16(W(d0))));

	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_x_flip);
	w16(a1 + x_pos, 0x2B70); /* move pillar to other side of boss area */

Obj89_Init_Standard: /* loc_305F4: */
	Obj89_Init_AnimationArray();
}

/* loc_305FA: */
void Obj89_Init_AnimationArray(void)
{
	a2 = Boss_AnimationArray;
	w8(a2, 4); a2 += 1; /* main vehicle */
	w8(a2, 0); a2 += 1;
	w8(a2, 0); a2 += 1; /* face */
	w8(a2, 0); a2 += 1;
	w8(a2, 2); a2 += 1; /* hammer */
	w8(a2, 0); a2 += 1;
	w8(a2, 1); a2 += 1; /* flames */
	w8(a2, 0); a2 += 1;
}

/* loc_30620: */
void Obj89_Main(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + boss_routine));
	SETW(d1, r16(Obj89_Main_Index + EXT16(W(d0))));
	/* off_3062E: Obj89_Main_Index */
	switch (W(d0)) {
	case 0x0: Obj89_Main_Sub0(); break; /* moving down into arena */
	case 0x2: Obj89_Main_Sub2(); break; /* moving left/right */
	case 0x4: Obj89_Main_Sub4(); break; /* having reached pillar */
	case 0x6: Obj89_Main_Sub6(); break; /* hit with hammer */
	case 0x8: Obj89_Main_Sub8(); break; /* boss exploding */
	case 0xA: Obj89_Main_SubA(); break; /* move boss down and alter a little up again */
	case 0xC: Obj89_Main_SubC(); break; /* beaten boss moving away */
	default: not_yet_fatal("Obj89_Main: boss_routine outside Obj89_Main_Index");
	}
}

/* loc_3063C: */
void Obj89_Main_Sub0(void)
{
	Boss_MoveObject();
	Obj89_Main_HandleFace();
	Obj89_Main_AlignParts();
	if ((s16)r16(Boss_Y_pos) < 0x430) /* has boss reached its target? */
		goto Obj89_Main_Sub0_Standard;
	w16(Boss_Y_pos, 0x430);
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj89_Main_Sub2 */
	w16(Boss_Y_vel, 0); /* stop y movement */
	w16(Boss_X_vel, (u16)-0xC8); /* move leftward */
	w8(a0 + obj89_target, 0xFF);

Obj89_Main_Sub0_Standard: /* loc_3066C: */
	a1 = Ani_obj89_b;
	AnimateBoss();
	Obj89_Main_Display();
}

/* loc_3067A: */
void Obj89_Main_Sub2(void)
{
	Boss_MoveObject();
	Obj89_Main_HandleFace();
	Obj89_Main_AlignParts();
	if (r8(a0 + obj89_target) != 0) /* is boss going left? */
		goto Obj89_Main_Sub2_GoingLeft;
	if ((s16)r16(Boss_X_pos) < 0x2B10) /* is boss right in front of the right pillar? */
		goto Obj89_Main_Sub2_Standard;
	goto Obj89_Main_Sub2_AtTarget;

Obj89_Main_Sub2_GoingLeft: /* loc_30696: */
	if ((s16)r16(Boss_X_pos) > 0x2AB0) /* is boss right in front of the left pillar? */
		goto Obj89_Main_Sub2_Standard;

Obj89_Main_Sub2_AtTarget: /* loc_3069E: */
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj89_Main_Sub4 */
	w16(Boss_X_vel, 0);

Obj89_Main_Sub2_Standard: /* loc_306AA: */
	a1 = Ani_obj89_b;
	AnimateBoss();
	Obj89_Main_Display();
}

/* loc_306B8: */
void Obj89_Main_Sub4(void)
{
	Boss_MoveObject();
	Obj89_Main_HandleFace();
	Obj89_Main_AlignParts();
	if (r8(a0 + boss_sine_count) != (u8)-0x40) /* has boss reached the right height in its hovering animation? */
		goto Obj89_Main_Sub4_Standard;
	a1 = Boss_AnimationArray;
	w8(a1 + 2 * 2, r8(a1 + 2 * 2) & 0xF0); /* reset hammer animation */
	w8(a1 + 2 * 2, r8(a1 + 2 * 2) | 3); /* reset hammer animation timer */
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj89_Main_Sub6 */
	w8(a0 + obj89_target, BTST(r8(a0 + render_flags), render_flags_x_flip) ? 0xFF : 0); /* target opposite side */
	w16(Boss_Countdown, 0x1E);
	SETB(d0, SndID_Hammer);
	PlaySound();

Obj89_Main_Sub4_Standard: /* loc_306F8: */
	a1 = Ani_obj89_b;
	AnimateBoss();
	Obj89_Main_Display();
}

/* loc_30706: */
void Obj89_Main_Sub6(void)
{
	s16 result;

	if (r16(Boss_Countdown) == 0x14) { /* has counter reached a specific value? */
		w8(a0 + obj89_hammer_flags, r8(a0 + obj89_hammer_flags) | 1); /* hammer just hit a pillar */
		w8(Boss_CollisionRoutine, 1); /* enable hammer collision */
	}
	result = (s16)(r16(Boss_Countdown) - 1);
	w16(Boss_Countdown, (u16)result); /* decrement counter */
	if (result >= 0) /* branch, if counter > 0 */
		goto Obj89_Main_Sub6_Standard;
	w8(Boss_CollisionRoutine, 0); /* disable hammer collision */
	w8(a0 + boss_routine, 2); /* => Obj89_Main_Sub2 */
	{
		u8 old = r8(a0 + render_flags);
		w8(a0 + render_flags, old ^ (1 << render_flags_x_flip)); /* face opposite direction */
		if (!BTST(old, render_flags_x_flip))
			goto Obj89_Main_Sub6_MoveRight; /* branch, if new direction is right */
	}
	w16(Boss_X_vel, (u16)-0xC8); /* move left */
	goto Obj89_Main_Sub6_Standard;

Obj89_Main_Sub6_MoveRight: /* loc_3073C: */
	w16(Boss_X_vel, 0xC8); /* move right */

Obj89_Main_Sub6_Standard: /* loc_30742: */
	Boss_MoveObject();
	Obj89_Main_HandleFace();
	Obj89_Main_AlignParts();
	a1 = Ani_obj89_b;
	AnimateBoss();
	Obj89_Main_Display();
}

/* loc_3075C: */
void Obj89_Main_HandleFace(void)
{
	Obj89_Main_HandleHoveringAndHits();
	if (fix.arz_boss_laugh_delay) {
		/* Due to how this code works, Eggman does not laugh (or play any
		 * animation for that matter) until the player has hit the ground.
		 * To fix this, we'll simply force it to run when Sonic or Tails
		 * are hurt using a flag. */
		if (r8(a0 + obj89_checkplayerhurt) != 0) /* should Eggman be laughing? */
			goto Obj89_Main_ChkHurt;
	}
	if (r8(MainCharacter + routine) == 4) /* is Sonic hurt? */
		goto Obj89_Main_Laugh;
	if (r8(Sidekick + routine) != 4) /* is Tails hurt? */
		goto Obj89_Main_ChkHurt;

Obj89_Main_Laugh: /* loc_30770: */
	a1 = Boss_AnimationArray;
	w8(a1 + 1 * 2 + 1, 0x31); /* use laughing animation */
	if (fix.arz_boss_laugh_delay)
		w8(a0 + obj89_checkplayerhurt, 1); /* set flag to immediately start laughing */

Obj89_Main_ChkHurt: /* loc_3077A: */
	if (r8(a0 + boss_invulnerable_time) != 64 - 1) /* was boss hurt? */
		goto return_3078C;
	a1 = Boss_AnimationArray;
	w8(a1 + 1 * 2 + 1, (u8)-0x40); /* use hurt animation */

return_3078C:
	if (fix.arz_boss_laugh_delay) {
		if (r8(Boss_AnimationArray + 3) == 0x17) /* has Eggman stopped laughing? */
			w8(a0 + obj89_checkplayerhurt, 0); /* clear laughing flag if he has */
	}
}

/* loc_3078E: */
void Obj89_Main_HandleHoveringAndHits(void)
{
	SETB(d0, r8(a0 + boss_sine_count));
	CalcSine();
	SETW(d0, (u16)((s16)W(d0) >> 6));
	SETW(d0, W(d0) + r16(Boss_Y_pos));
	w16(a0 + y_pos, W(d0));
	w16(a0 + x_pos, r16(Boss_X_pos));
	w8(a0 + boss_sine_count, r8(a0 + boss_sine_count) + 2);
	if (r8(a0 + boss_routine) >= 8) /* has boss been defeated? */
		return;
	if (r8(a0 + boss_hitcount2) == 0) { /* has boss run out of hits? */
		Obj89_Main_KillBoss();
		return;
	}
	if (r8(a0 + collision_flags) != 0) /* are boss's collisions enabled? */
		return;
	if (r8(a0 + boss_invulnerable_time) == 0) { /* is boss invulnerable? */
		w8(a0 + boss_invulnerable_time, 64); /* make boss invulnerable */
		SETW(d0, SndID_BossHit); /* play "boss hit" sound */
		PlaySound();
	}

/* loc_307D6: Obj89_Main_Flash: */
	a1 = Normal_palette_line2 + 2;
	d0 = 0; /* 0000 = black */
	if (r16(a1) == 0) /* is current color black? */
		SETW(d0, 0xEEE); /* 0EEE = white */
	w16(a1, W(d0)); /* set color */
	w8(a0 + boss_invulnerable_time, r8(a0 + boss_invulnerable_time) - 1);
	if (r8(a0 + boss_invulnerable_time) != 0) /* branch, if invulnerability hasn't run out */
		return;
	w8(a0 + collision_flags, col_48x48); /* restore collisions */
}

/* loc_307F4: */
void Obj89_Main_KillBoss(void)
{
	d0 = 100;
	AddPoints();
	w16(Boss_Countdown, 0xB3); /* set timer */
	w8(a0 + boss_routine, 8); /* => Obj89_Main_Sub8 */
	a1 = Boss_AnimationArray;
	w8(a1 + 1 * 2, 5); /* use defeated animation */
	w8(a1 + 1 * 2 + 1, 0); /* reset animation */
	d0 = PLCID_Capsule;
	LoadPLC();
	w8(a0 + sub2_mapframe, 5);
}

/* loc_30824: */
void Obj89_Main_AlignParts(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d1, r16(a0 + y_pos));
	w16(a0 + sub2_x_pos, W(d0));
	w16(a0 + sub2_y_pos, W(d1));
	w16(a0 + sub4_x_pos, W(d0));
	w16(a0 + sub4_y_pos, W(d1));
	if (r8(a0 + boss_defeated) != 0) { /* branch, if boss was defeated */
		Obj89_Main_DropHammer();
		return;
	}
	w16(a0 + sub3_x_pos, W(d0));
	w16(a0 + sub3_y_pos, W(d1));
	w16(a0 + obj89_hammer_y_pos, W(d1));
}

/* loc_30850: */
void Obj89_Main_DropHammer(void)
{
	if ((s16)r16(Boss_Countdown) > 0x78) /* wait until timer is below $78 */
		return;
	w16(a0 + sub3_x_pos, r16(a0 + sub3_x_pos) - 1); /* make hammer move left */
	if (fix.arz_boss_hammer_fall_direction) {
		/* This properly makes the hammer fall the opposite direction. */
		if (BTST(r8(a0 + render_flags), render_flags_x_flip)) /* is Eggman facing right? */
			w16(a0 + sub3_x_pos, r16(a0 + sub3_x_pos) + 2); /* make the hammer move right */
	}
	d0 = r32(a0 + obj89_hammer_y_pos);
	SETW(d1, r16(a0 + obj89_hammer_y_vel));
	w16(a0 + obj89_hammer_y_vel, r16(a0 + obj89_hammer_y_vel) + 0x38); /* add gravity */
	d1 = EXT16(W(d1));
	d1 <<= 8;
	d0 += d1;
	w32(a0 + obj89_hammer_y_pos, d0); /* update position */
	w16(a0 + sub3_y_pos, r16(a0 + obj89_hammer_y_pos));
	if ((s16)r16(a0 + sub3_y_pos) < 0x540) /* has the hammer reached the bottom? */
		return;
	w16(a0 + obj89_hammer_y_vel, 0); /* else, make hammer invisible */
}

/* loc_3088C: */
void Obj89_Main_Sub8(void)
{
	s16 result;

	w8(a0 + boss_defeated, 0xFF);
	result = (s16)(r16(Boss_Countdown) - 1);
	w16(Boss_Countdown, (u16)result);
	if (result < 0)
		goto Obj89_Main_SetupEscapeAnim;
	Boss_LoadExplosion();
	goto Obj89_Main_Sub8_Standard;

Obj89_Main_SetupEscapeAnim: /* loc_3089C: */
	w8(a0 + mainspr_childsprites, 3);
	a2 = Boss_AnimationArray;
	w8(a2 + 2 * 2, 1); /* hammer */
	w8(a2 + 2 * 2 + 1, 0);
	w8(a2 + 1 * 2, 0); /* face */
	w8(a2 + 1 * 2 + 1, 0);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
	w16(Boss_X_vel, 0); /* stop movement */
	w16(Boss_Y_vel, 0);
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj89_Main_SubA */
	w16(Boss_Countdown, (u16)-0x12);

Obj89_Main_Sub8_Standard: /* loc_308D6: */
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	a1 = Ani_obj89_b;
	AnimateBoss();
	Obj89_Main_AlignParts();
	Obj89_Main_Display();
}

/* loc_308F4: */
void Obj89_Main_SubA(void)
{
	s16 result;

	result = (s16)(r16(Boss_Countdown) + 1); /* note: countdown starts out as -$12 */
	w16(Boss_Countdown, (u16)result);
	if (result == 0)
		goto Obj89_Main_SubA_StopFall; /* branch, if countdown reached 0 */
	if (result > 0)
		goto Obj89_Main_SubA_Phase2; /* branch, if falling phase is over */
	w16(Boss_Y_vel, r16(Boss_Y_vel) + 0x18); /* else, make boss fall */
	goto Obj89_Main_SubA_Standard;

Obj89_Main_SubA_StopFall: /* loc_30904: */
	w16(Boss_Y_vel, 0); /* stop fall */
	goto Obj89_Main_SubA_Standard;

Obj89_Main_SubA_Phase2: /* loc_3090A: */
	if (r16(Boss_Countdown) < 0x18)
		goto Obj89_Main_SubA_Ascend;
	if (r16(Boss_Countdown) == 0x18)
		goto Obj89_Main_SubA_StopAscent;
	if (r16(Boss_Countdown) < 0x20)
		goto Obj89_Main_SubA_Standard;
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj89_Main_SubC */
	goto Obj89_Main_SubA_Standard;

Obj89_Main_SubA_Ascend: /* loc_30922: */
	w16(Boss_Y_vel, r16(Boss_Y_vel) - 8); /* ascend slowly */
	goto Obj89_Main_SubA_Standard;

Obj89_Main_SubA_StopAscent: /* loc_3092A: */
	w16(Boss_Y_vel, 0); /* stop ascent */
	PlayLevelMusic();
	LoadPLC_AnimalExplosion();

Obj89_Main_SubA_Standard: /* loc_30936: */
	Boss_MoveObject();
	Obj89_Main_HandleHoveringAndHits();
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	a1 = Ani_obj89_b;
	AnimateBoss();
	Obj89_Main_AlignParts();
	Obj89_Main_Display();
}

/* loc_3095C: */
void Obj89_Main_SubC(void)
{
	w16(Boss_X_vel, 0x400);
	w16(Boss_Y_vel, (u16)-0x40);
	if (r16(Camera_Max_X_pos) >= 0x2C00) /* has camera reached its target position? */
		goto Obj89_Main_SubC_ChkDelete;
	w16(Camera_Max_X_pos, r16(Camera_Max_X_pos) + 2); /* else, move camera */
	goto Obj89_Main_SubC_Standard;

Obj89_Main_SubC_ChkDelete: /* loc_30976: */
	if (!BTST(r8(a0 + render_flags), render_flags_on_screen)) { /* is boss still visible? */
		DeleteObject(); /* JmpTo54_DeleteObject */
		return;
	}

Obj89_Main_SubC_Standard: /* loc_3097C: */
	Boss_MoveObject();
	Obj89_Main_HandleHoveringAndHits();
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	a1 = Ani_obj89_b;
	AnimateBoss();
	Obj89_Main_AlignParts();
	Obj89_Main_Display();
}

/* loc_309A8: */
void Obj89_Pillar(void)
{
	d0 = 0;
	a1 = r32(a0 + obj89_pillar_parent); /* a1=object */
	if ((s8)r8(a1 + boss_routine) >= 8) /* has boss been defeated? */
		w8(a0 + routine_secondary, 4);

/* loc_309BC: Obj89_Pillar_Normal: */
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(Obj89_Pillar_Index + EXT16(W(d0))));
	/* off_309C8: Obj89_Pillar_Index (pillar/arrow object) */
	switch (W(d0)) {
	case 0: Obj89_Pillar_Sub0(); return; /* 0 - raise pillars */
	case 2: Obj89_Pillar_Sub2(); return; /* 2 - pillars shaking(?) */
	case 4: Obj89_Pillar_Sub4(); return; /* 4 - move pillars down */
	case 6:
		/* See the bugfix under 'Obj89_Index'. */
		if (!fix.arz_boss_arrow_subtypes) {
			Obj89_Arrow(); /* 6 - arrow */
			return;
		}
		break;
	case 8:
		if (!fix.arz_boss_arrow_subtypes) {
			Obj89_Pillar_BulgingEyes(); /* 8 - pillar normal (standing) */
			return;
		}
		break;
	}
	not_yet_fatal("Obj89_Pillar: routine_secondary outside Obj89_Pillar_Index");
}

/* loc_309D2: */
void Obj89_Pillar_Sub0(void)
{
	s16 y;

	Obj89_Pillar_SolidObject();
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 0x1F);
	if (B(d0) == 0) {
		SETW(d0, SndID_Rumbling2); /* play rumbling sound every 32 frames */
		PlaySound();
	}
	y = (s16)(r16(a0 + y_pos) - 1);
	w16(a0 + y_pos, (u16)y); /* raise pillar */
	if (y > 0x488) /* has pillar reached its target height? */
		goto BranchTo_JmpTo37_DisplaySprite;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj89_Pillar_Sub2 */
	w8(Screen_Shaking_Flag, 0); /* stop screen shaking */

BranchTo_JmpTo37_DisplaySprite:
	DisplaySprite();
}

/* loc_30A04: */
void Obj89_Pillar_Sub2(void)
{
	/* note: the boss switches targets before bit 0 of obj89_hammer_flags is set.  In other
	 * words, it's always the pillar facing the new target that fires. */
	Obj89_Pillar_SolidObject();
	a3 = r32(a0 + obj89_pillar_parent); /* a3=object */
	if (!BTST(r8(a3 + obj89_hammer_flags), 0))
		goto Obj89_Pillar_Sub2_Standard; /* branch, if hammer hasn't hit a pillar */
	if (r8(a3 + obj89_target) == 0) /* is boss targeting the right? */
		goto Obj89_Pillar_Sub2_RightPillar;
	if (!BTST(r8(a0 + render_flags), render_flags_x_flip)) /* is pillar facing left? */
		goto Obj89_Pillar_Sub2_Standard;
	goto loc_30A2C;

Obj89_Pillar_Sub2_RightPillar: /* loc_30A24: */
	if (BTST(r8(a0 + render_flags), render_flags_x_flip)) /* is pillar facing right? */
		goto Obj89_Pillar_Sub2_Standard;

loc_30A2C:
	w8(a3 + obj89_hammer_flags, r8(a3 + obj89_hammer_flags) & ~1); /* clear "hitting-pillar" flag */
	Obj89_Pillar_Shoot(); /* shoot an arrow */
	w8(a0 + obj89_pillar_shaking, 0xFF); /* make pillar shake */

Obj89_Pillar_Sub2_Standard: /* loc_30A3A: */
	Obj89_Pillar_ChkShake();
	DisplaySprite();
}

/* loc_30A42: */
void Obj89_Pillar_ChkShake(void)
{
	s16 t;

	if (r8(a0 + obj89_pillar_shaking) == 0) /* is pillar shaking? */
		return;
	if ((s16)r16(a0 + obj89_pillar_shake_time) <= 0) /* has timer been set? */
		w16(a0 + obj89_pillar_shake_time, 0x1F); /* else, initialize timer */
	t = (s16)(r16(a0 + obj89_pillar_shake_time) - 1);
	w16(a0 + obj89_pillar_shake_time, (u16)t);
	if (t > 0) { /* branch, if timer hasn't expired */
		Obj89_Pillar_Shake();
		return;
	}
	w8(a0 + obj89_pillar_shaking, 0); /* stop shaking */
	w16(a0 + obj89_pillar_shake_time, 0); /* clear timer */
	if (r8(a3 + obj89_target) == 0) /* is boss targeting the left? */
		w16(a0 + x_pos, 0x2A50); /* reset x position of left pillar */
	else
		w16(a0 + x_pos, 0x2B70); /* reset x position of right pillar */

/* loc_30A7A: Obj89_Pillar_Sub2_End: */
	w16(a0 + y_pos, 0x488); /* reset y position */
}

/* loc_30A82: */
void Obj89_Pillar_Shake(void)
{
	SETW(d1, 0x2A50); /* load left pillar's default x position */
	if (r8(a3 + obj89_target) != 0) /* is boss targeting the left */
		SETW(d1, 0x2B70); /* load right pillar's default x position */
	SETB(d0, r8(Vint_runcount + 3));
	SETW(d0, W(d0) & 1);
	SETW(d0, W(d0) + W(d0));
	SETW(d1, W(d1) + r16(Obj89_Pillar_ShakeOffsets + EXT16(W(d0))));
	w16(a0 + x_pos, W(d1)); /* add offset to x position */
	SETW(d1, 0x488); /* load  pillar's default y position */
	SETW(d1, W(d1) + r16(Obj89_Pillar_ShakeOffsets + EXT16(W(d0))));
	w16(a0 + y_pos, W(d1)); /* add offset to y position */
}

/* loc_30AB4: */
void Obj89_Pillar_Shoot(void)
{
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_ARZBoss); /* load obj89 */
	if (fix.arz_boss_arrow_subtypes) {
		/* See the bugfix under 'Obj89_Index'. */
		w8(a1 + boss_subtype, 8); /* => Obj89_Pillar_BulgingEyes */
	} else {
		w8(a1 + boss_subtype, 4);
		w8(a1 + routine_secondary, 8); /* => Obj89_Pillar_BulgingEyes */
	}
	w32(a1 + mappings, Obj89_MapUnc_30D68);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_ARZBoss, 0, 0));
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
	d6 = 0;
	w8(a1 + mapping_frame, 2);
	w16(a1 + x_pos, 0x2A6A); /* align with left pillar */
	if (r8(a3 + obj89_target) != 0) { /* is boss targeting the right? */
		SETB(d6, 0xFF);
		w16(a1 + x_pos, 0x2B56); /* align with right pillar */
		w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_x_flip);
	}
	w16(a1 + obj89_eyes_timer, 0x28);
	RandomNumber();
	SETW(d0, W(d0) & 3);
	SETW(d0, W(d0) + W(d0));
	w16(a1 + y_pos, r16(Obj89_Arrow_Offsets + EXT16(W(d0))));
	a2 = a1;
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_ARZBoss); /* load obj89 */
	if (fix.arz_boss_arrow_subtypes) {
		/* See the bugfix under 'Obj89_Index'. */
		w8(a1 + boss_subtype, 6); /* => Obj89_Arrow */
	} else {
		w8(a1 + boss_subtype, 4);
		w8(a1 + routine_secondary, 6); /* => Obj89_Arrow */
	}
	w32(a1 + obj89_arrow_parent2, a2);
	w8(a1 + subtype, B(d6));
	w32(a1 + obj89_arrow_parent, a3);
}

/* loc_30B4A: */
void Obj89_Pillar_Sub4(void)
{
	if (fix.arz_pillar_standing_flags) {
		/* This code is flawed in that it does not reset the character's standing
		 * flags for the pillar, leading to a case where one player can walk on air
		 * if another player defeats the boss. This fixes that, and also adjusts the
		 * code to keep the pillars solid when they descend. */
		u16 saved_y;
		SETW(d1, 0x23);
		SETW(d2, 0x44);
		SETW(d3, 0x45);
		SETW(d4, r16(a0 + x_pos));
		saved_y = r16(a0 + y_pos);
		w16(a0 + y_pos, r16(a0 + y_pos) + 4);
		SolidObject();
		w16(a0 + y_pos, saved_y);
	}
	w8(Screen_Shaking_Flag, 1); /* make screen shake */
	w16(a0 + y_pos, r16(a0 + y_pos) + 1); /* lower pillar */
	if ((s16)r16(a0 + y_pos) < 0x510) { /* has pillar lowered into the ground? */
		DisplaySprite(); /* BranchTo2_JmpTo37_DisplaySprite */
		return;
	}
	if (fix.arz_pillar_standing_flags) {
		/* Read above. This was copied from Obj26_Solid. */
		SETB(d0, r8(a0 + status));
		SETB(d0, B(d0) & (standing_mask | pushing_mask)); /* is someone touching the pillar? */
		if (B(d0) == 0)
			goto Obj89_Pillar_Lower;
		SETB(d1, B(d0));
		SETB(d1, B(d1) & (p1_standing | p1_pushing)); /* is it the main character? */
		if (B(d1) != 0) {
			w8(MainCharacter + status, r8(MainCharacter + status) & (u8)~(1 << status_player_on_object | 1 << status_player_pushing));
			w8(MainCharacter + status, r8(MainCharacter + status) | 1 << status_player_in_air); /* prevent Sonic from walking in the air */
		}
		SETB(d0, B(d0) & (p2_standing | p2_pushing)); /* is it the sidekick? */
		if (B(d0) == 0)
			goto Obj89_Pillar_Lower;
		w8(Sidekick + status, r8(Sidekick + status) & (u8)~(1 << status_player_on_object | 1 << status_player_pushing));
		w8(Sidekick + status, r8(Sidekick + status) | 1 << status_player_in_air); /* prevent Tails from walking in the air */
	}
Obj89_Pillar_Lower:
	w8(Screen_Shaking_Flag, 0); /* else, stop shaking the screen */
	DeleteObject(); /* JmpTo55_DeleteObject */
}

/* loc_30B6C: */
void Obj89_Pillar_BulgingEyes(void)
{
	w16(a0 + obj89_eyes_timer, r16(a0 + obj89_eyes_timer) - 1);
	if (r16(a0 + obj89_eyes_timer) == 0) {
		DeleteObject(); /* JmpTo55_DeleteObject */
		return;
	}
	DisplaySprite();
}

/* loc_30B7A: */
void Obj89_Pillar_SolidObject(void)
{
	u16 saved_y;

	SETW(d1, 0x23);
	SETW(d2, 0x44);
	SETW(d3, 0x45);
	SETW(d4, r16(a0 + x_pos));
	saved_y = r16(a0 + y_pos);
	w16(a0 + y_pos, r16(a0 + y_pos) + 4); /* assume a slightly lower y position */
	SolidObject();
	w16(a0 + y_pos, saved_y); /* restore y position */
}

/* loc_30B9E: */
void Obj89_Arrow(void)
{
	d0 = 0;
	a1 = r32(a0 + obj89_arrow_parent); /* a1=object */
	if ((s8)r8(a1 + boss_routine) >= 8) /* has boss been defeated? */
		w8(a0 + obj89_arrow_routine, 6); /* => Obj89_Arrow_Sub6 */

/* loc_30BB2: Obj89_Arrow_Normal: */
	SETB(d0, r8(a0 + obj89_arrow_routine));
	SETW(d1, r16(Obj89_Arrow_Index + EXT16(W(d0))));
	/* off_30BBE: Obj89_Arrow_Index */
	switch (W(d0)) {
	case 0: Obj89_Arrow_Init(); break; /* launch arrow (init) */
	case 2: Obj89_Arrow_Sub2(); break; /* arrow in air */
	case 4: Obj89_Arrow_Sub4(); break; /* arrow stuck */
	case 6: Obj89_Arrow_Sub6(); break; /* falling down */
	case 8: DeleteObject(); break;     /* BranchTo_JmpTo55_DeleteObject */
	default: not_yet_fatal("Obj89_Arrow: obj89_arrow_routine outside Obj89_Arrow_Index");
	}
}

/* loc_30BC8: */
void Obj89_Arrow_Init(void)
{
	w32(a0 + mappings, Obj89_MapUnc_30D68);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_ARZBoss, 0, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + mainspr_width, 288 / 2);
	w8(a0 + priority, 4);
	w8(a0 + obj89_arrow_routine, r8(a0 + obj89_arrow_routine) + 2); /* => Obj89_Arrow_Sub2 */
	a1 = r32(a0 + obj89_arrow_parent2); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos)); /* align with parent object */
	w16(a0 + y_pos, r16(a1 + y_pos));
	w16(a0 + y_vel, 4);
	w8(a0 + mapping_frame, 4);
	w16(a0 + y_pos, r16(a0 + y_pos) + 9);
	if (r8(a0 + subtype) != 0) { /* was arrow fired from right pillar? */
		w8(a0 + status, r8(a0 + status) | 1 << status_npc_x_flip); /* make arrow face left */
		w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
		w16(a0 + x_vel, (u16)-3); /* move left */
	} else {
		w16(a0 + x_vel, 3); /* move right */
	}

/* loc_30C2E: Obj89_Arrow_Init_End: */
	w8(a0 + collision_flags, col_32x2 | col_hurt);
}

/* loc_30C36: */
void Obj89_Arrow_Sub2(void)
{
	if (BTST(r8(a0 + status), status_npc_no_balancing))
		w8(a0 + obj89_arrow_routine, 8); /* => BranchTo_JmpTo55_DeleteObject */
	SETW(d0, r16(a0 + x_pos)); /* load x position... */
	SETW(d0, W(d0) + r16(a0 + x_vel)); /* ...and add x velocity */
	if ((s16)r16(a0 + x_vel) >= 0) /* is arrow moving right? */
		goto Obj89_Arrow_Sub2_GoingRight;
	if ((s16)W(d0) > 0x2A77)
		goto Obj89_Arrow_Sub2_Move; /* branch, if arrow hasn't reached left pillar */
	SETW(d0, 0x2A77); /* else, make arrow stick to left pillar */
	goto Obj89_Arrow_Sub2_Stop;

Obj89_Arrow_Sub2_GoingRight: /* loc_30C5E: */
	if ((s16)W(d0) < 0x2B49)
		goto Obj89_Arrow_Sub2_Move; /* branch, if arrow hasn't reached right pillar */
	SETW(d0, 0x2B49); /* else, make arrow stick to right pillar */

Obj89_Arrow_Sub2_Stop: /* loc_30C68: */
	w8(a0 + obj89_arrow_routine, r8(a0 + obj89_arrow_routine) + 2); /* => Obj89_Arrow_Sub4 */
	w16(a0 + x_pos, W(d0)); /* update position */
	SETB(d0, SndID_ArrowStick);
	PlaySound();
	DisplaySprite();
	return;

Obj89_Arrow_Sub2_Move: /* loc_30C7E: */
	w16(a0 + x_pos, W(d0)); /* update position */
	DisplaySprite();
}

/* loc_30C86: */
void Obj89_Arrow_Sub4(void)
{
	w8(a0 + collision_flags, col_none); /* make arrow harmless */
	if (BTST(r8(a0 + status), status_npc_no_balancing))
		w8(a0 + obj89_arrow_routine, r8(a0 + obj89_arrow_routine) + 2); /* => Obj89_Arrow_Sub6 */
	Obj89_Arrow_Platform();
	a1 = Ani_obj89_a;
	AnimateSprite();
	DisplaySprite();
}

/* loc_30CAC: */
void Obj89_Arrow_Sub6(void)
{
	Obj89_Arrow_ChkDropPlayers();
	SETW(d0, r16(a0 + y_pos)); /* load y position... */
	SETW(d0, W(d0) + r16(a0 + y_vel)); /* ...and add y velocity */
	if ((s16)W(d0) > 0x4F0) { /* has arrow dropped to the ground? */
		DeleteObject(); /* JmpTo55_DeleteObject */
		return;
	}
	w16(a0 + y_pos, W(d0)); /* update y position */
	DisplaySprite();
}

/* loc_30CCC: */
void Obj89_Arrow_Platform(void)
{
	if (fix.arz_arrow_platform_timer) {
		/* PlatformObject originally only ran while the decay timer was zero, so once
		 * Sonic/Tails stepped on the arrow (and timer gets set) it stopped running
		 * for the whole countdown. They were then held only by a stale on_object
		 * state, letting them walk on air off the arrow's top until it fell or they
		 * jumped. This runs PlatformObject every frame the arrow is stuck and handles
		 * the decay timer separately below, fixing the bug. */
		SETW(d1, 0x1B);
		SETW(d2, 1);
		SETW(d3, 2);
		SETW(d4, r16(a0 + x_pos));
		PlatformObject();
		/* AI Tails normally does not cause the arrow they are standing on
		 * to fall, this fixes that. */
		if (BTST(r8(a0 + status), status_npc_p2_standing)) { /* is Tails standing on the arrow? */
			if (r16(a0 + obj89_arrow_timer) == 0) /* is the timer already counting down? */
				w16(a0 + obj89_arrow_timer, 0x1F); /* else, set timer */
		}
		/* .notTails: */
		if (BTST(r8(a0 + status), status_npc_p1_standing)) { /* is Sonic standing on the arrow? */
			if (r16(a0 + obj89_arrow_timer) == 0) /* is the timer already counting down? */
				w16(a0 + obj89_arrow_timer, 0x1F); /* else, set timer */
		}
		/* .chkTimer: */
		if (r16(a0 + obj89_arrow_timer) == 0) /* is the timer set? */
			return;
		w16(a0 + obj89_arrow_timer, r16(a0 + obj89_arrow_timer) - 1); /* decrement timer */
		if (r16(a0 + obj89_arrow_timer) != 0) /* branch, if timer hasn't expired */
			return;
		w8(a0 + obj89_arrow_routine, 6); /* => Obj89_Arrow_Sub6 */
		return;
	}
	if (r16(a0 + obj89_arrow_timer) != 0) /* is timer set? */
		goto Obj89_Arrow_Platform_Decay;
	SETW(d1, 0x1B);
	SETW(d2, 1);
	SETW(d3, 2);
	SETW(d4, r16(a0 + x_pos));
	PlatformObject();
	if (!BTST(r8(a0 + status), status_npc_p1_standing)) /* is Sonic standing on the arrow? */
		return;
	w16(a0 + obj89_arrow_timer, 0x1F); /* else, set timer */

Obj89_Arrow_Platform_Decay: /* loc_30CF4: */
	w16(a0 + obj89_arrow_timer, r16(a0 + obj89_arrow_timer) - 1); /* decrement timer */
	if (r16(a0 + obj89_arrow_timer) != 0) /* branch, if timer hasn't expired */
		return;
	w8(a0 + obj89_arrow_routine, 6); /* => Obj89_Arrow_Sub6 */
}

/* loc_30D04: */
void Obj89_Arrow_ChkDropPlayers(void)
{
	u8 old = r8(a0 + status);
	w8(a0 + status, old & ~(1 << p1_standing_bit));
	if (BTST(old, p1_standing_bit)) { /* branch, if Sonic wasn't standing on the arrow */
		a1 = MainCharacter; /* a1=character */
		Obj89_Arrow_DropPlayer();
	}
	old = r8(a0 + status);
	w8(a0 + status, old & ~(1 << p2_standing_bit));
	if (!BTST(old, p2_standing_bit)) /* branch, if Tails wasn't standing on the arrow */
		return;
	a1 = Sidekick; /* a1=character */
	Obj89_Arrow_DropPlayer();
}

/* loc_30D1E: */
void Obj89_Arrow_DropPlayer(void)
{
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
}

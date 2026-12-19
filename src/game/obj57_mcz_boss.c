/*
 * Object 57 - MCZ boss (main vehicle, falling spikes and stones).
 * s2.asm: Obj57 (Sprite_30FA4) .. Obj57_FallingStuff.
 *
 * OST: first $10 bytes for main sprite, 6 bytes for childsprites (5th byte unused)
 *   obj57_sub5_y_vel = objoff_2E  ; word - y_vel of second digger when falling down
 *   obj57_sub2_y_vel = objoff_30  ; word - y_vel of first digger when falling down
 *   obj57_sub2_y_pos2 = objoff_34 ; longword - y_pos of first digger when falling down
 *   obj57_sub5_y_pos2 = objoff_3A ; longword - y_pos of second digger when falling down
 */
#include "s2.h"

/* FIX: boss_multisprite_priority - Multi-sprite bosses use DisplaySprite, whose priority is overwritten by sub3_y_pos, so they draw on the wrong layer */
/* FIX: mcz_boss_drill_fall_direction - The defeated MCZ boss's drills always fall the same way regardless of facing */
/* FIX: mcz_boss_anim_wrong_register - Obj57_Main_SubA writes the hover animation through a2 instead of a1, into a random part of RAM */

#define BTST(v, bit) (((v) >> (bit)) & 1)
#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* jmpto JmpTo38_DisplaySprite, with the fixBugs display layer for the vehicle */
static void Obj57_Main_Display(void)
{
	if (fix.boss_multisprite_priority) {
		/* Multi-sprite objects cannot use the 'priority' SST value, so they
		 * must use 'DisplaySprite3' instead of 'DisplaySprite'.
		 * This object's 'priority' is overwritten by 'sub3_y_pos', causing it
		 * to display on the wrong layer. */
		SETW(d0, object_display_list_size * 3);
		DisplaySprite3();
	} else {
		DisplaySprite();
	}
}

/* Sprite_30FA4: */
void Obj57(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + boss_subtype));
	SETW(d1, r16(Obj57_Index + EXT16(W(d0))));
	/* off_30FB2: Obj57_Index */
	switch (W(d0)) {
	case 0: Obj57_Init(); break;         /* 0 - Init */
	case 2: Obj57_Main(); break;         /* 2 - Main Vehicle */
	case 4: Obj57_FallingStuff(); break; /* 4 - Spikes & Stones */
	default: not_yet_fatal("Obj57: boss_subtype outside Obj57_Index");
	}
}

/* loc_30FB8: */
void Obj57_Init(void)
{
	w32(a0 + mappings, Obj57_MapUnc_316EC);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_MCZBoss, 0, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	if (!fix.boss_multisprite_priority) {
		/* Multi-sprite objects cannot use the 'priority' SST as it is
		 * overwritten by 'sub3_y_pos'. */
		w8(a0 + priority, 3); /* gets overwritten */
	}
	w16(a0 + x_pos, 0x21A0);
	w16(a0 + y_pos, 0x560);
	w8(a0 + mainspr_mapframe, 5);
	w8(a0 + boss_subtype, r8(a0 + boss_subtype) + 2);
	w8(a0 + boss_routine, 2);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_multi_sprite); /* use subobjects for rendering */
	w8(a0 + mainspr_childsprites, 4);
	w8(a0 + collision_flags, col_48x48);
	w8(a0 + boss_hitcount2, 8);
	w16(Boss_X_pos, r16(a0 + x_pos));
	w16(Boss_Y_pos, r16(a0 + y_pos));
	w16(Boss_Y_vel, 0xC0); /* move down */
	w8(Boss_CollisionRoutine, 0);
	w8(Screen_Shaking_Flag, 1);
	w8(a0 + mainspr_width, 128 / 2);
	w16(a0 + sub2_x_pos, r16(a0 + x_pos));
	w16(a0 + sub2_y_pos, r16(a0 + y_pos));
	w8(a0 + sub2_mapframe, 2);
	w16(a0 + sub3_x_pos, r16(a0 + x_pos));
	w16(a0 + sub3_y_pos, r16(a0 + y_pos));
	w8(a0 + sub3_mapframe, 1);
	w16(a0 + sub4_x_pos, r16(a0 + x_pos));
	w16(a0 + sub4_y_pos, r16(a0 + y_pos));
	w8(a0 + sub4_mapframe, 0xE);
	w16(a0 + sub5_x_pos, r16(a0 + x_pos));
	w16(a0 + sub5_y_pos, r16(a0 + y_pos));
	w8(a0 + sub5_mapframe, 2);
	w16(a0 + sub5_x_pos, r16(a0 + sub5_x_pos) - 0x28);
	w16(Boss_Countdown, 0x28);
	w16(a0 + obj57_sub5_y_vel, (u16)-0x380);
	w16(a0 + obj57_sub2_y_vel, (u16)-0x380);

	Obj57_InitAnimationData();
}

/* loc_31090: */
void Obj57_InitAnimationData(void)
{
	a2 = Boss_AnimationArray;
	w8(a2, 2); a2 += 1;    /* hover thingies (fire on) */
	w8(a2, 0); a2 += 1;
	w8(a2, 3); a2 += 1;    /* digger 1 (vertical) */
	w8(a2, 0); a2 += 1;
	w8(a2, 0x10); a2 += 1; /* main vehicle */
	w8(a2, 0); a2 += 1;
	w8(a2, 0xD); a2 += 1;  /* main vehicle center (including Robotnik's face) */
	w8(a2, 0); a2 += 1;
	w8(a2, 3); a2 += 1;    /* digger 2 (vertical) */
	w8(a2, 0); a2 += 1;
}

/* loc_310BE: Main Vehicle */
void Obj57_Main(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + boss_routine));
	SETW(d1, r16(Obj57_Main_Index + EXT16(W(d0))));
	/* off_310CC: Obj57_Main_Index */
	switch (W(d0)) {
	case 0x0: Obj57_Main_Sub0(); break; /* boss just moving up */
	case 0x2: Obj57_Main_Sub2(); break; /* boss moving down, stuff falling down */
	case 0x4: Obj57_Main_Sub4(); break; /* moving down, stop stuff falling down */
	case 0x6: Obj57_Main_Sub6(); break; /* digger transition (rotation), moving back and forth */
	case 0x8: Obj57_Main_Sub8(); break; /* boss defeated, standing still, exploding */
	case 0xA: Obj57_Main_SubA(); break; /* slowly hovering down, no explosions */
	case 0xC: Obj57_Main_SubC(); break; /* moving away fast */
	default: not_yet_fatal("Obj57_Main: boss_routine outside Obj57_Main_Index");
	}
}

/* loc_310DA: boss just moving up */
void Obj57_Main_Sub0(void)
{
	s16 result;

	result = (s16)(r16(Boss_Countdown) - 1); /* countdown */
	w16(Boss_Countdown, (u16)result);
	if (result >= 0)
		goto Obj57_Main_Sub0_Continue;
	w8(Boss_AnimationArray + 5, 0); /* reset anim main vehicle */
	Boss_MoveObject();
	if ((s16)r16(Boss_Y_pos) > 0x560) /* a little above top screen boundary */
		goto Obj57_Main_Sub0_Continue; /* if below that, branch */
	w16(Boss_Y_vel, 0x100);
	SETW(d3, r16(MainCharacter + x_pos));
	if (W(d3) >= 0x2190)
		SETW(d3, 0x2120);
	else
		SETW(d3, 0x2200);
	w16(Boss_X_pos, W(d3));
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* stuff falling down */
	w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_x_flip));
	SETW(d0, r16(MainCharacter + x_pos));
	SETW(d0, W(d0) - r16(Boss_X_pos));
	if ((s16)W(d0) < 0)
		goto Obj57_Main_Sub0_Continue;
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);

Obj57_Main_Sub0_Continue: /* loc_3112C: if countdown finished or boss below $560 */
	if (r16(Boss_Countdown) == 0x28)
		w8(Boss_CollisionRoutine, 0);
	if ((s16)r16(Boss_Y_pos) >= 0x620) /* if above, screenshaking & stones */
		goto Obj57_Main_Sub0_Standard;
	w8(Screen_Shaking_Flag, 1);
	Obj57_SpawnStoneSpike();

Obj57_Main_Sub0_Standard:
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	Obj57_HandleHits();
	a1 = Ani_obj57;
	AnimateBoss();
	Obj57_TransferPositions();
	Obj57_Main_Display();
}

/* loc_3116E: boss moving down, stuff falling down */
void Obj57_Main_Sub2(void)
{
	Boss_MoveObject();
	Obj57_SpawnStoneSpike();
	if ((s16)r16(Boss_Y_pos) < 0x620) /* if below... */
		goto Obj57_Main_Sub2_Standard;
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* ...next routine */
	w8(Screen_Shaking_Flag, 0); /* no screen shaking */

Obj57_Main_Sub2_Standard:
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	Obj57_HandleHits();
	a1 = Ani_obj57;
	AnimateBoss();
	Obj57_TransferPositions();
	Obj57_Main_Display();
}

/* loc_311AA: moving down, stop stuff falling down */
void Obj57_Main_Sub4(void)
{
	Boss_MoveObject();
	if ((s16)r16(Boss_Y_pos) < 0x660)
		goto Obj57_Main_Sub4_Standard; /* if above, keep moving down */
	w16(Boss_Y_pos, 0x660); /* if below, routine 6 + new anim */
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2);
	a1 = Boss_AnimationArray;
	w8(a1 + 2, r8(a1 + 2) & 0xF0);
	w8(a1 + 2, r8(a1 + 2) | 6); /* (6) prepare for digger rotation to diag/hztl */
	w8(a1 + 8, r8(a1 + 8) & 0xF0);
	w8(a1 + 8, r8(a1 + 8) | 6); /* (6) prepare for digger rotation to diag/hztl */
	w8(a1 + 6, r8(a1 + 6) & 0xF0);
	w8(a1 + 6, r8(a1 + 6) | 0xD); /* (D) Robotnik face normal */
	w8(a1 + 5, 0x20); /* main vehicle light on */
	w16(Boss_Countdown, 0x64);
	w8(a1 + 1, 0x30); /* hover thingies fire off */
	w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_x_flip));
	SETW(d0, r16(MainCharacter + x_pos));
	SETW(d0, W(d0) - r16(Boss_X_pos));
	if ((s16)W(d0) >= 0)
		w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
	w16(Boss_X_vel, (u16)-0x200); /* boss moving horizontally */
	w16(Boss_Y_vel, 0);
	if (!BTST(r8(a0 + render_flags), render_flags_x_flip))
		goto Obj57_Main_Sub4_Standard;
	w16(Boss_X_vel, (u16)-r16(Boss_X_vel));

Obj57_Main_Sub4_Standard:
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	Obj57_HandleHits();
	a1 = Ani_obj57;
	AnimateBoss();
	Obj57_TransferPositions();
	Obj57_Main_Display();
}

/* loc_3124A: digger transition (rotation), moving back and forth */
void Obj57_Main_Sub6(void)
{
	w16(Boss_Countdown, r16(Boss_Countdown) - 1);
	if ((s16)r16(Boss_Countdown) > 0x28)
		goto Obj57_Main_Sub6_Standard;
	w8(Boss_CollisionRoutine, 1);
	if ((s16)r16(Boss_Countdown) >= 0)
		goto Obj57_Main_Sub6_Standard;
	if (r8(a0 + boss_hurt_sonic) != 0) { /* has Sonic just been hurt? */
		w8(a0 + boss_hurt_sonic, 0); /* if yes, clear this flag */
		goto Obj57_Main_Sub6_ReAscend1;
	}
	Boss_MoveObject();
	if ((s16)r16(Boss_X_pos) <= 0x2120) {
		w16(Boss_X_pos, 0x2120);
		goto Obj57_Main_Sub6_ReAscend2;
	}
	if ((s16)r16(Boss_X_pos) < 0x2200)
		goto Obj57_Main_Sub6_Standard;
	w16(Boss_X_pos, 0x2200);
	goto Obj57_Main_Sub6_ReAscend2;

Obj57_Main_Sub6_ReAscend1: /* loc_31298: that's a dumb name for a label */
	a1 = Boss_AnimationArray;
	w8(a1 + 7, 0x30); /* face grin after hurting Sonic */

Obj57_Main_Sub6_ReAscend2: /* loc_312A2: set to routine 0 and make boss move up again */
	w16(Boss_X_vel, 0);
	w8(a0 + boss_routine, 0);
	a1 = Boss_AnimationArray;
	w8(a1 + 2, r8(a1 + 2) & 0xF0);
	w8(a1 + 2, r8(a1 + 2) | 0xB); /* (B) prepare for digger rotation to diag/vert */
	w8(a1 + 8, r8(a1 + 8) & 0xF0);
	w8(a1 + 8, r8(a1 + 8) | 0xB); /* (B) prepare for digger rotation to diag/vert */
	w8(a1 + 1, 0); /* hover thingies fire on */
	w8(a1 + 6, r8(a1 + 6) & 0xF0);
	w8(a1 + 6, r8(a1 + 6) | 0xD); /* (D) Robotnik face normal */
	w16(Boss_Countdown, 0x64);
	w16(Boss_Y_vel, (u16)-0xC0); /* move up */

Obj57_Main_Sub6_Standard:
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	Obj57_HandleHits();
	a1 = Ani_obj57;
	AnimateBoss();
	Obj57_TransferPositions();
	Obj57_Main_Display();
}

/* loc_3130A: */
void Obj57_TransferPositions(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d1, r16(a0 + y_pos));
	w16(a0 + sub3_x_pos, W(d0));
	w16(a0 + sub3_y_pos, W(d1));
	w16(a0 + sub4_x_pos, W(d0));
	w16(a0 + sub4_y_pos, W(d1));
	if (r8(a0 + boss_defeated) != 0) { /* if boss defeated */
		Obj57_FallApart();
		return;
	}
	w16(a0 + sub5_x_pos, W(d0));
	w16(a0 + sub5_y_pos, W(d1));
	w16(a0 + sub2_x_pos, W(d0));
	w16(a0 + sub2_y_pos, W(d1));
	w16(a0 + obj57_sub5_y_pos2, W(d1));
	w16(a0 + obj57_sub2_y_pos2, W(d1));
	if (BTST(r8(a0 + render_flags), render_flags_x_flip)) {
		w16(a0 + sub5_x_pos, r16(a0 + sub5_x_pos) + 0x28);
		return;
	}
	w16(a0 + sub5_x_pos, r16(a0 + sub5_x_pos) - 0x28);
}

/* loc_31358: make the digger thingies fall down */
void Obj57_FallApart(void)
{
	if ((s16)r16(Boss_Countdown) > 0x78)
		return;
	w16(a0 + sub5_x_pos, r16(a0 + sub5_x_pos) - 1);
	if (fix.mcz_boss_drill_fall_direction) {
		/* This properly makes the left drill fall the opposite direction. */
		if (BTST(r8(a0 + render_flags), render_flags_x_flip)) /* is Eggman facing right? */
			w16(a0 + sub5_x_pos, r16(a0 + sub5_x_pos) + 2);
	}
	d0 = r32(a0 + obj57_sub5_y_pos2);
	SETW(d1, r16(a0 + obj57_sub5_y_vel));
	w16(a0 + obj57_sub5_y_vel, r16(a0 + obj57_sub5_y_vel) + 0x38);
	d1 = EXT16(W(d1));
	d1 <<= 8;
	d0 += d1;
	w32(a0 + obj57_sub5_y_pos2, d0);
	w16(a0 + sub5_y_pos, r16(a0 + obj57_sub5_y_pos2));
	if ((s16)r16(a0 + sub5_y_pos) >= 0x6F0)
		w16(a0 + obj57_sub5_y_vel, 0);
	/* second one */
	w16(a0 + sub2_x_pos, r16(a0 + sub2_x_pos) + 1);
	if (fix.mcz_boss_drill_fall_direction) {
		/* This properly makes the right drill fall the opposite direction. */
		if (BTST(r8(a0 + render_flags), render_flags_x_flip)) /* is Eggman facing right? */
			w16(a0 + sub5_x_pos, r16(a0 + sub5_x_pos) - 2);
	}
	d0 = r32(a0 + obj57_sub2_y_pos2);
	SETW(d1, r16(a0 + obj57_sub2_y_vel));
	w16(a0 + obj57_sub2_y_vel, r16(a0 + obj57_sub2_y_vel) + 0x38);
	d1 = EXT16(W(d1));
	d1 <<= 8;
	d0 += d1;
	w32(a0 + obj57_sub2_y_pos2, d0);
	w16(a0 + sub2_y_pos, r16(a0 + obj57_sub2_y_pos2));
	if ((s16)r16(a0 + sub2_y_pos) < 0x6F0)
		return;
	w16(a0 + obj57_sub2_y_vel, 0);
}

/* loc_313C6: decide whether stone or spike */
void Obj57_SpawnStoneSpike(void)
{
	SETB(d1, r8(Vint_runcount + 3)); /* not so random number? */
	SETB(d2, 0);
	SETB(d1, B(d1) & 0x1F);
	if (B(d1) != 0) {
		SETB(d1, B(d1) & 7);
		if (B(d1) != 0)
			return;
		SETB(d2, 0xFF);
	}

	/* loc_313DA: Obj57_LoadStoneSpike: */
	do {
		RandomNumber();
		SWAP(d1);
		SETW(d1, W(d1) & 0x1FF);
		SETW(d1, W(d1) + 0x20F0);
	} while ((s16)W(d1) > 0x2230);
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_MCZBoss); /* load obj57 */
	w8(a1 + boss_subtype, 4);
	w16(a1 + x_pos, W(d1));
	w16(a1 + y_pos, 0x5F0);
	w32(a1 + mappings, Obj57_MapUnc_316EC);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtUnc_FallingRocks, 0, 0));
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
	w8(a1 + priority, 3);
	w8(a1 + mapping_frame, 0xD);
	if (B(d2) != 0)
		return; /* stone */
	w8(a1 + mapping_frame, 0x14); /* spike */
	w8(a1 + collision_flags, col_4x16 | col_hurt);
}

/* loc_3143A: */
void Obj57_HandleHits(void)
{
	Obj57_HandleHits_Main();
	if (r8(a0 + boss_invulnerable_time) != 0x1F)
		return;
	a1 = Boss_AnimationArray;
	w8(a1 + 7, 0xC0); /* face grin when hit */
}

/* loc_31452: called from routine $A and $C */
void Obj57_AddSinusOffset(void)
{
	SETB(d0, r8(a0 + boss_sine_count)); /* sinus offset something */
	CalcSine();
	SETW(d0, (u16)((s16)W(d0) >> 6));
	SETW(d0, W(d0) + r16(Boss_Y_pos));
	w16(a0 + y_pos, W(d0));
	w16(a0 + x_pos, r16(Boss_X_pos));
	w8(a0 + boss_sine_count, r8(a0 + boss_sine_count) + 2); /* increment frame counter for sinus offset */
	Obj57_HandleHits_Main();
}

/* loc_31470: */
void Obj57_HandleHits_Main(void)
{
	if (r8(a0 + boss_routine) >= 8)
		return; /* skip if boss already defeated */
	if (r8(a0 + boss_hitcount2) == 0) {
		Obj57_FinalDefeat();
		return;
	}
	if (r8(a0 + collision_flags) != 0)
		return;
	if (r8(a0 + boss_invulnerable_time) == 0) {
		w8(a0 + boss_invulnerable_time, 0x20); /* set invincibility timer */
		SETW(d0, SndID_BossHit);
		PlaySound();
	}
	a1 = Normal_palette_line2 + 2;
	d0 = 0;
	if (r16(a1) == 0)
		SETW(d0, 0xEEE);
	w16(a1, W(d0));
	w8(a0 + boss_invulnerable_time, r8(a0 + boss_invulnerable_time) - 1);
	if (r8(a0 + boss_invulnerable_time) != 0)
		return;
	w8(a0 + collision_flags, col_48x48);
}

/* loc_314B8: */
void Obj57_FinalDefeat(void)
{
	d0 = 100;
	AddPoints();
	w16(Boss_Countdown, 0xB3);
	w8(a0 + boss_routine, 8); /* routine boss defeated */
	d0 = PLCID_Capsule;
	LoadPLC();
}

/* loc_314D2: boss defeated, standing still, exploding */
void Obj57_Main_Sub8(void)
{
	s16 result;

	w8(a0 + boss_defeated, 0xFF);
	w8(Screen_Shaking_Flag, 0);
	result = (s16)(r16(Boss_Countdown) - 1); /* countdown initially $B3 */
	w16(Boss_Countdown, (u16)result);
	if (result >= 0) { /* branch if countdown finished */
		w8(a0 + sub4_mapframe, 0x13); /* burnt face */
		w8(a0 + mainspr_mapframe, 7);
		Boss_LoadExplosion();
		goto Obj57_Main_Sub8_Standard;
	}
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
	w16(Boss_X_vel, 0);
	w16(Boss_Y_vel, 0);
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* next routine */
	w8(a0 + sub4_mapframe, 0x12); /* face grin when hit */
	w16(Boss_Countdown, (u16)-0x12);

Obj57_Main_Sub8_Standard:
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	Obj57_TransferPositions();
	Obj57_Main_Display();
}

/* loc_31526: slowly hovering down, no explosions */
void Obj57_Main_SubA(void)
{
	s16 result;

	result = (s16)(r16(Boss_Countdown) + 1); /* countdown initially -$12 */
	w16(Boss_Countdown, (u16)result);
	if (result == 0)
		goto clear_y_vel; /* reset y_vel */
	if (result > 0)
		goto phase2;
	if (r16(Boss_Y_pos) < 0x620)
		w16(Boss_Countdown, r16(Boss_Countdown) - 1);
	w16(Boss_Y_vel, r16(Boss_Y_vel) + 0x10); /* add gravity */
	goto Obj57_Main_SubA_Standard;

clear_y_vel:
	w16(Boss_Y_vel, 0);
	goto Obj57_Main_SubA_Standard;

phase2:
	if (r16(Boss_Countdown) < 0x18)
		goto ascend; /* accelerate boss upwards */
	if (r16(Boss_Countdown) == 0x18)
		goto stop_ascent; /* reset y_vel, PlayLevelMusic */
	if (r16(Boss_Countdown) < 0x20)
		goto Obj57_Main_SubA_Standard;
	a1 = Boss_AnimationArray;
	w8(a1 + 7, 0xD); /* face grin when hit */
	if (fix.mcz_boss_anim_wrong_register) {
		w8(a1 + 0, 2);
	} else {
		/* This should be 'a1' instead of 'a2'. A random part of RAM gets
		 * written to instead. */
		w8(a2 + 0, 2);
	}
	w8(a1 + 1, 0); /* hover thingies fire off */
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2);
	goto Obj57_Main_SubA_Standard;

ascend:
	w16(Boss_Y_vel, r16(Boss_Y_vel) - 8);
	goto Obj57_Main_SubA_Standard;

stop_ascent:
	w16(Boss_Y_vel, 0);
	PlayLevelMusic();
	LoadPLC_AnimalExplosion();

Obj57_Main_SubA_Standard: /* loc_3158A: */
	Boss_MoveObject();
	Obj57_AddSinusOffset();
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	Obj57_TransferPositions();
	Obj57_Main_Display();
}

/* loc_315A6: moving away fast */
void Obj57_Main_SubC(void)
{
	w16(Boss_X_vel, 0x400);
	w16(Boss_Y_vel, (u16)-0x40); /* escape to the right */
	if (r16(Camera_Max_X_pos) != 0x2240) {
		w16(Camera_Max_X_pos, r16(Camera_Max_X_pos) + 2);
		goto Obj57_Main_SubC_Standard;
	}
	if (!BTST(r8(a0 + render_flags), render_flags_on_screen)) {
		DeleteObject(); /* JmpTo56_DeleteObject: if off screen */
		return;
	}

Obj57_Main_SubC_Standard: /* loc_315C6: */
	Boss_MoveObject();
	Obj57_AddSinusOffset();
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	a1 = Ani_obj57;
	AnimateBoss();
	Obj57_TransferPositions();
	Obj57_Main_Display();
}

/* loc_315F2: Spikes & Stones */
void Obj57_FallingStuff(void)
{
	ObjectMoveAndFall();
	w16(a0 + sub2_y_pos, r16(a0 + sub2_y_pos) - 0x28); /* decrease gravity */
	if ((s16)r16(a0 + y_pos) > 0x6F0) { /* if below boundary, delete */
		DeleteObject(); /* JmpTo57_DeleteObject */
		return;
	}
	DisplaySprite();
}

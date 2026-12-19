/*
 * Object 51 - CNZ boss. s2.asm: Obj51 (Sprite_318F0) .. loc_32080
 * (Obj51_Init, loc_319D6, loc_31A04 .. loc_31E76, loc_31F24 .. loc_32080).
 */
#include "s2.h"

/* FIX: boss_multisprite_priority - Multi-sprite bosses display through 'priority', which sub3_y_pos overwrites, so they land on the wrong layer */
/* FIX: cnz_boss_height_clash - Obj51_Init sets mainspr_height, which shares its slot with boss_invulnerable_time (no hit sound, long invulnerability on the first hit) */
/* FIX: cnz_boss_generator_fall - The CNZ boss's electricity generators fall the same way whichever way Eggman faces */

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

static bool btst8(u32 addr, int bit) { return (r8(addr) >> bit) & 1; }
static void bset8(u32 addr, int bit) { w8(addr, r8(addr) | (u8)(1 << bit)); }
static void bclr8(u32 addr, int bit) { w8(addr, r8(addr) & (u8)~(1 << bit)); }

/* The multi-sprite display, stock or fixed. */
static void Obj51_Display(void)
{
	if (fix.boss_multisprite_priority) {
		/* Multi-sprite objects cannot use the 'priority' SST value, so they
		 * must use 'DisplaySprite3' instead of 'DisplaySprite'.
		 * This object's 'priority' is overwritten by 'sub3_y_pos', causing it
		 * to display on the wrong layer. */
		SETW(d0, object_display_list_size * 3);
		DisplaySprite3();
	} else {
		DisplaySprite(); /* JmpTo39_DisplaySprite */
	}
}

/* Sprite_318F0: */
void Obj51(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + boss_subtype));
	index = W(d0);
	SETW(d1, r16(Obj51_Index + EXT16(W(d0))));
	switch (index) {
	case 0: Obj51_Init(); break;
	case 2: loc_31A04(); break;
	case 4: loc_31F24(); break;
	default: not_yet_fatal("Obj51: boss_subtype outside Obj51_Index");
	}
}

/* loc_31904: */
void Obj51_Init(void)
{
	w32(a0 + mappings, Obj51_MapUnc_320EA);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CNZBoss_Fudge, 0, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	if (!fix.boss_multisprite_priority) {
		/* Multi-sprite objects cannot use the 'priority' SST as it is
		 * overwritten by 'sub3_y_pos'. */
		w8(a0 + priority, 3);
	}
	w16(a0 + x_pos, 0x2A46);
	w16(a0 + y_pos, 0x654);
	w8(a0 + mainspr_mapframe, 0);
	w8(a0 + mainspr_width, 64 / 2);
	if (!fix.cnz_boss_height_clash) {
		/* This instruction is pointless, as bit 4 of 'render_flags' is never
		 * set anyway. Also, it clashes with 'boss_invulnerable_time', as they
		 * use the same SST slot. This causes this boss to behave in numerous
		 * strange ways when it is first hit: no hit sound plays, the boss is
		 * invulnerable for much longer than it should be, and Eggman takes a
		 * while to react and show his hurt face. */
		w8(a0 + mainspr_height, 256 / 2);
	}
	w8(a0 + boss_subtype, r8(a0 + boss_subtype) + 2);
	w8(a0 + boss_routine, 0);
	bset8(a0 + render_flags, render_flags_multi_sprite);
	w8(a0 + mainspr_childsprites, 4);
	w8(a0 + collision_flags, col_48x48);
	w8(a0 + boss_hitcount2, 8);
	w16(Boss_X_pos, r16(a0 + x_pos));
	w16(Boss_Y_pos, r16(a0 + y_pos));
	w16(a0 + sub2_x_pos, r16(a0 + x_pos));
	w16(a0 + sub2_y_pos, r16(a0 + y_pos));
	w8(a0 + sub2_mapframe, 5);
	w16(a0 + sub3_x_pos, r16(a0 + x_pos));
	w16(a0 + sub3_y_pos, r16(a0 + y_pos));
	w8(a0 + sub3_mapframe, 1);
	w16(a0 + sub4_x_pos, r16(a0 + x_pos));
	w16(a0 + sub4_y_pos, r16(a0 + y_pos));
	w8(a0 + sub4_mapframe, 6);
	w16(a0 + sub5_x_pos, r16(a0 + x_pos));
	w16(a0 + sub5_y_pos, r16(a0 + y_pos));
	w8(a0 + sub5_mapframe, 2);
	w8(a0 + objoff_38, 0);
	w16(Boss_Y_vel, 0);
	w16(Boss_X_vel, (u16)-0x180);
	w8(a0 + objoff_2D, 0);
	w16(Boss_Countdown, 1);
	loc_319D6();
}

void loc_319D6(void)
{
	static const u8 init[10] = { 8, 0, 1, 0, 0x10, 0, 3, 0, 2, 0 };
	int i;

	a2 = Boss_AnimationArray;
	for (i = 0; i < 10; i++) {
		w8(a2, init[i]);
		a2 += 1;
	}
}

void loc_31A04(void)
{
	u16 index;

	if (r8(Boss_CollisionRoutine) != 0) {
		SETB(d0, r8(Vint_runcount + 3));
		SETB(d0, B(d0) & 0x1F);
		if (B(d0) == 0) {
			SETB(d0, SndID_CNZBossZap);
			PlaySound();
		}
	}
	/* loc_31A1C: */
	d0 = 0;
	SETB(d0, r8(a0 + boss_routine));
	index = W(d0);
	SETW(d1, r16(off_31A2A + EXT16(W(d0))));
	switch (index) {
	case 0x0: loc_31A36(); break;
	case 0x2: loc_31BA8(); break;
	case 0x4: loc_31C22(); break;
	case 0x6: loc_31D5C(); break;
	case 0x8: loc_31DCC(); break;
	case 0xA: loc_31E2A(); break;
	default: not_yet_fatal("Obj51: boss_routine outside off_31A2A");
	}
}

void loc_31A36(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + objoff_38));
	index = W(d0);
	SETW(d0, r16(off_31A44 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_31A48(); break;
	case 2: loc_31A78(); break;
	default: not_yet_fatal("Obj51: objoff_38 outside off_31A44");
	}
}

void loc_31A48(void)
{
	if ((s16)r16(Boss_X_pos) <= 0x28C0) {
		w16(Boss_X_pos, 0x28C0);
		w16(Boss_Y_vel, 0);
		w16(Boss_X_vel, 0x180);
		w8(a0 + objoff_38, 2);
		bset8(a0 + render_flags, render_flags_x_flip);
		w8(a0 + objoff_2D, 0);
	}
	/* BranchTo_loc_31AA4: */
	loc_31AA4();
}

void loc_31A78(void)
{
	if ((s16)r16(Boss_X_pos) >= 0x29C0) {
		w16(Boss_X_pos, 0x29C0);
		w16(Boss_Y_vel, 0);
		w16(Boss_X_vel, (u16)-0x180);
		w8(a0 + objoff_38, 0);
		bclr8(a0 + render_flags, render_flags_x_flip);
		w8(a0 + objoff_2D, 0);
	}
	loc_31AA4();
}

void loc_31AA4(void)
{
	Boss_MoveObject();
	if (r8(a0 + objoff_3F) != 0) {
		w8(a0 + objoff_3F, r8(a0 + objoff_3F) - 1);
		loc_31B46();
		return;
	}
	/* loc_31AB6: */
	SETW(d0, r16(MainCharacter + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + 0x10);
	if (W(d0) >= 0x20) {
		loc_31B46();
		return;
	}
	if (r16(MainCharacter + y_pos) < 0x6B0) {
		loc_31B06();
		return;
	}
	if (r8(a0 + objoff_2D) >= 3) {
		loc_31B46();
		return;
	}
	w8(a0 + objoff_2D, r8(a0 + objoff_2D) + 1);
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2);
	w8(Boss_AnimationArray, 8);
	w8(Boss_AnimationArray + 3, 0);
	w8(Boss_AnimationArray + 9, 0);
	w8(Boss_CollisionRoutine, 0);
	loc_31BF2();
	w16(Boss_Countdown, 0x50);
	loc_31C08();
}

void loc_31B06(void)
{
	if (r16(MainCharacter + y_pos) < 0x67C) {
		loc_31B46();
		return;
	}
	w8(a0 + mainspr_mapframe, 0xF);
	w8(Boss_CollisionRoutine, 2);
	w8(Boss_AnimationArray + 3, 0x20);
	w8(Boss_AnimationArray + 9, 0x20);
	w8(Boss_AnimationArray, 9);
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 4);
	w16(Boss_X_vel, 0);
	w16(Boss_Y_vel, 0x180);
	w8(a0 + objoff_3E, 0);
	loc_31C08();
}

void loc_31B46(void)
{
	w16(Boss_Countdown, r16(Boss_Countdown) + 1);
	SETW(d0, r16(Boss_Countdown));
	SETW(d0, W(d0) & 0x3F);
	if (W(d0) != 0) {
		loc_31C08();
		return;
	}
	if (btst8(Boss_Countdown + 1, 6)) {
		w8(a0 + mainspr_mapframe, 0xF);
		w8(Boss_CollisionRoutine, 2);
		w8(Boss_AnimationArray + 3, 0x20);
		w8(Boss_AnimationArray + 9, 0x20);
		w8(Boss_AnimationArray, 9);
		loc_31C08();
		return;
	}
	/* loc_31B86: */
	w8(a0 + mainspr_mapframe, 0xC);
	w8(Boss_CollisionRoutine, 1);
	w8(Boss_AnimationArray + 3, 0);
	w8(Boss_AnimationArray + 9, 0);
	w8(Boss_AnimationArray, 4);
	loc_31C08();
}

void loc_31BA8(void)
{
	w8(Boss_CollisionRoutine, 0);
	w16(Boss_Countdown, r16(Boss_Countdown) - 1);
	if (r16(Boss_Countdown) == 0) {
		w8(Boss_AnimationArray + 3, 0x20);
		w8(Boss_AnimationArray + 9, 0x20);
		loc_31C08();
		return;
	}
	/* loc_31BC6: */
	if ((s16)r16(Boss_Countdown) > -0x14) {
		loc_31C08();
		return;
	}
	w8(Boss_AnimationArray + 3, 0);
	w8(Boss_AnimationArray + 9, 0);
	w8(a0 + boss_routine, 0);
	w16(Boss_Countdown, 0xFFFF);
	w8(a0 + objoff_3F, 0x40);
	loc_31C08();
}

void loc_31BF2(void)
{
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_CNZBoss); /* load obj51 */
	w8(a1 + boss_subtype, 4);
	w32(a1 + objoff_34, a0);
	/* return_31C06: */
}

void loc_31C08(void)
{
	loc_31CDC();
	loc_31E76();
	loc_31C92();
	a1 = Ani_obj51;
	AnimateBoss();
	Obj51_Display();
}

void loc_31C22(void)
{
	Boss_MoveObject();
	if (r8(a0 + objoff_3E) == 0) {
		if (r16(a0 + y_pos) < 0x680) {
			loc_31C08();
			return;
		}
		w16(Boss_X_vel, 0);
		w16(Boss_Y_vel, (u16)-0x180);
		w8(a0 + objoff_3E, 0xFF);
		w8(Boss_CollisionRoutine, 1);
		w8(Boss_AnimationArray + 3, 0);
		w8(Boss_AnimationArray + 9, 0);
		w8(Boss_AnimationArray, 4);
		loc_31C08();
		return;
	}
	/* loc_31C60: */
	if (r16(a0 + y_pos) >= 0x654) {
		loc_31C08();
		return;
	}
	w8(a0 + boss_routine, 0);
	w16(Boss_Y_vel, 0);
	w16(Boss_X_vel, (u16)-0x180);
	if (btst8(a0 + render_flags, render_flags_x_flip)) {
		w16(Boss_X_vel, 0x180);
		w8(a0 + mainspr_mapframe, 0xC);
	}
	/* BranchTo_loc_31C08: */
	loc_31C08();
}

void loc_31C92(void)
{
	if (r8(a0 + boss_invulnerable_time) == 48 - 1) {
		a1 = Boss_AnimationArray;
		w8(a1 + 6, r8(a1 + 6) & 0xF0);
		w8(a1 + 6, r8(a1 + 6) | 6);
		return;
	}
	/* loc_31CAC: */
	if (r8(MainCharacter + routine) != 4) {
		if (r8(Sidekick + routine) != 4)
			return;
	}
	/* loc_31CBC: */
	a1 = Boss_AnimationArray;
	SETB(d0, r8(a1 + 6));
	SETB(d0, B(d0) & 0xF);
	if (B(d0) == 6)
		return;
	w8(a1 + 6, r8(a1 + 6) & 0xF0);
	w8(a1 + 6, r8(a1 + 6) | 5);
	/* return_31CDA: */
}

void loc_31CDC(void)
{
	SETB(d0, r8(a0 + boss_sine_count));
	CalcSine();
	SETW(d0, (u16)((s16)W(d0) >> 6));
	SETW(d0, W(d0) + r16(Boss_Y_pos));
	w16(a0 + y_pos, W(d0));
	w16(a0 + x_pos, r16(Boss_X_pos));
	w8(a0 + boss_sine_count, r8(a0 + boss_sine_count) + 2);
	if (r8(a0 + boss_routine) >= 6)
		return;
	if (r8(a0 + boss_hitcount2) == 0) {
		loc_31D42();
		return;
	}
	if (r8(a0 + collision_flags) != 0)
		return;
	if (r8(a0 + boss_invulnerable_time) == 0) {
		w8(a0 + boss_invulnerable_time, 48);
		SETW(d0, SndID_BossHit);
		PlaySound();
	}
	/* loc_31D24: */
	a1 = Normal_palette_line2 + 2;
	d0 = 0;
	if (r16(a1) == 0)
		SETW(d0, 0xEEE);
	/* loc_31D32: */
	w16(a1, W(d0));
	w8(a0 + boss_invulnerable_time, r8(a0 + boss_invulnerable_time) - 1);
	if (r8(a0 + boss_invulnerable_time) != 0)
		return;
	w8(a0 + collision_flags, col_48x48);
	/* return_31D40: */
}

void loc_31D42(void)
{
	d0 = 100;
	AddPoints();
	w16(Boss_Countdown, 0xB3);
	w8(a0 + boss_routine, 6);
	d0 = PLCID_Capsule;
	LoadPLC();
}

void loc_31D5C(void)
{
	w8(a0 + boss_defeated, 0xFF);
	w16(Boss_Countdown, r16(Boss_Countdown) - 1);
	if ((s16)r16(Boss_Countdown) >= 0) {
		w8(Boss_CollisionRoutine, 0);
		w8(a0 + mainspr_mapframe, 0);
		w8(a0 + collision_property, 0xB);
		Boss_LoadExplosion();
	} else {
		/* loc_31D7E: */
		bset8(a0 + render_flags, render_flags_x_flip);
		w16(Boss_X_vel, 0);
		w16(Boss_Y_vel, 0);
		w8(a0 + boss_routine, r8(a0 + boss_routine) + 2);
		a1 = Boss_AnimationArray;
		w8(a1 + 6, r8(a1 + 6) & 0xF0);
		w8(a1 + 6, r8(a1 + 6) | 3);
		w8(a1 + 0, 8);
		w8(Level_Layout + 0xC54, 0xDD);
		w8(Screen_redraw_flag, 1);
		w16(Boss_Countdown, (u16)-0x12);
	}
	/* loc_31DB8: */
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	loc_31E76();
	Obj51_Display();
}

void loc_31DCC(void)
{
	w16(Boss_Countdown, r16(Boss_Countdown) + 1);
	if (r16(Boss_Countdown) == 0) {
		/* loc_31DDC: */
		w16(Boss_Y_vel, 0);
	} else if ((s16)r16(Boss_Countdown) < 0) {
		w16(Boss_Y_vel, r16(Boss_Y_vel) + 0x18);
	} else {
		/* loc_31DE2: */
		if (r16(Boss_Countdown) < 0x18) {
			/* loc_31DFA: */
			w16(Boss_Y_vel, r16(Boss_Y_vel) - 8);
		} else if (r16(Boss_Countdown) == 0x18) {
			/* loc_31E02: */
			w16(Boss_Y_vel, 0);
			PlayLevelMusic();
			LoadPLC_AnimalExplosion();
		} else if (r16(Boss_Countdown) >= 0x20) {
			w8(a0 + boss_routine, r8(a0 + boss_routine) + 2);
		}
	}
	/* loc_31E0E: */
	Boss_MoveObject();
	loc_31CDC();
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	loc_31E76();
	Obj51_Display();
}

void loc_31E2A(void)
{
	w16(Boss_X_vel, 0x400);
	w16(Boss_Y_vel, (u16)-0x40);
	if (r16(Camera_Max_X_pos) != 0x2B20) {
		w16(Camera_Max_X_pos, r16(Camera_Max_X_pos) + 2);
	} else {
		/* loc_31E44: */
		if (!btst8(a0 + render_flags, render_flags_on_screen)) {
			DeleteObject(); /* JmpTo58_DeleteObject */
			return;
		}
	}
	/* loc_31E4A: */
	Boss_MoveObject();
	loc_31CDC();
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	loc_31E76();
	a1 = Ani_obj51;
	AnimateBoss();
	Obj51_Display();
}

void loc_31E76(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d1, r16(a0 + y_pos));
	w16(a0 + sub3_x_pos, W(d0));
	w16(a0 + sub3_y_pos, W(d1));
	w16(a0 + sub4_x_pos, W(d0));
	w16(a0 + sub4_y_pos, W(d1));
	if (r8(a0 + boss_defeated) == 0) {
		w16(a0 + sub5_x_pos, W(d0));
		w16(a0 + sub5_y_pos, W(d1));
		w16(a0 + sub2_x_pos, W(d0));
		w16(a0 + sub2_y_pos, W(d1));
		w16(a0 + objoff_3A, W(d1));
		w16(a0 + objoff_34, W(d1));
		return;
	}
	/* loc_31EAE: */
	if ((s16)r16(Boss_Countdown) > 0x78)
		return;
	w16(a0 + sub5_x_pos, r16(a0 + sub5_x_pos) - 1);
	if (fix.cnz_boss_generator_fall) {
		/* This properly makes the left electricity generator fall the opposite direction. */
		if (btst8(a0 + render_flags, render_flags_x_flip)) /* is Eggman facing right? */
			w16(a0 + sub5_x_pos, r16(a0 + sub5_x_pos) + 2);
	}
	d0 = r32(a0 + objoff_3A);
	SETW(d1, r16(a0 + objoff_2E));
	w16(a0 + objoff_2E, r16(a0 + objoff_2E) + 0x38);
	d1 = EXT16(W(d1));
	d1 <<= 8;
	d0 += d1;
	w32(a0 + objoff_3A, d0);
	w16(a0 + sub5_y_pos, r16(a0 + objoff_3A));
	if ((s16)r16(a0 + sub5_y_pos) >= 0x6F0)
		w16(a0 + objoff_2E, 0);
	/* loc_31EE8: */
	if ((s16)r16(Boss_Countdown) > 60)
		return;
	w16(a0 + sub2_x_pos, r16(a0 + sub2_x_pos) + 1);
	if (fix.cnz_boss_generator_fall) {
		/* This properly makes the right electricity generator fall the opposite direction. */
		if (btst8(a0 + render_flags, render_flags_x_flip)) /* is Eggman facing right? */
			w16(a0 + sub2_x_pos, r16(a0 + sub2_x_pos) - 2);
	}
	d0 = r32(a0 + objoff_34);
	SETW(d1, r16(a0 + objoff_30));
	w16(a0 + objoff_30, r16(a0 + objoff_30) + 0x38);
	d1 = EXT16(W(d1));
	d1 <<= 8;
	d0 += d1;
	w32(a0 + objoff_34, d0);
	w16(a0 + sub2_y_pos, r16(a0 + objoff_34));
	if ((s16)r16(a0 + sub2_y_pos) < 0x6F0)
		return;
	w16(a0 + objoff_30, 0);
	/* return_31F22: */
}

void loc_31F24(void)
{
	u16 index;

	a1 = r32(a0 + objoff_34); /* a1=object */
	if (r8(a1 + boss_routine) >= 6) {
		DeleteObject(); /* JmpTo59_DeleteObject */
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_31F40 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_31F48(); break;
	case 2: loc_31F96(); break;
	case 4: loc_31FDC(); break;
	case 6: loc_32080(); break;
	default: not_yet_fatal("Obj51: routine_secondary outside off_31F40");
	}
}

void loc_31F48(void)
{
	w32(a0 + mappings, Obj51_MapUnc_320EA);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CNZBoss_Fudge, 0, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 7);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	a1 = r32(a0 + objoff_34); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w16(a0 + y_pos, r16(a0 + y_pos) + 0x30);
	w8(a0 + y_radius, 16 / 2);
	w8(a0 + x_radius, 16 / 2);
	w8(a0 + boss_sine_count, 0x12);
	w8(a0 + collision_flags, col_8x8 | col_hurt);
}

void loc_31F96(void)
{
	a1 = r32(a0 + objoff_34); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	SETW(d0, r16(a0 + objoff_28));
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
	SETW(d0, W(d0) + 1);
	if ((s16)W(d0) >= 0x2E)
		SETW(d0, 0x2E);
	w16(a0 + objoff_28, W(d0));
	if (r16(Boss_Countdown) != 0) {
		DisplaySprite();
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + x_vel, 0);
	w16(a0 + y_vel, 0);
	DisplaySprite();
}

void loc_31FDC(void)
{
	loc_31FF8();
	ObjCheckFloorDist();
	if ((s16)W(d1) >= 0) {
		DisplaySprite();
		return;
	}
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	loc_32030();
	DisplaySprite();
}

void loc_31FF8(void)
{
	d2 = 0;
	SETW(d2, r16(a0 + x_pos));
	SWAP(d2);
	d3 = 0;
	SETW(d3, r16(a0 + y_pos));
	SWAP(d3);
	SETW(d0, r16(a0 + x_vel));
	d0 = EXT16(W(d0));
	d0 <<= 8;
	d2 += d0;
	SETW(d0, r16(a0 + y_vel));
	d0 = EXT16(W(d0));
	d0 <<= 8;
	d3 += d0;
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x38);
	SWAP(d2);
	w16(a0 + x_pos, W(d2));
	SWAP(d3);
	w16(a0 + y_pos, W(d3));
}

void loc_32030(void)
{
	SETB(d0, SndID_BossExplosion);
	PlaySound();
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CNZBoss_Fudge, 0, 0));
	w8(a0 + anim, 7);
	w16(a0 + y_vel, (u16)-0x300);
	w16(a0 + x_vel, (u16)-0x100);
	w8(a0 + boss_subtype, 4);
	w8(a0 + routine_secondary, 6);
	w8(a0 + collision_flags, col_8x8 | col_hurt);
	if (!AllocateObjectAfterCurrent())
		return;
	d0 = 0;
	SETW(d1, bytesToLcnt(object_size));
	/* loc_3206E: */
	do {
		w32(a1 + EXT16(W(d0)), r32(a0 + EXT16(W(d0))));
		SETW(d0, W(d0) + 4);
	} while (dbf(&d1));
	if (object_size & 3)
		w16(a1 + EXT16(W(d0)), r16(a0 + EXT16(W(d0))));
	w16(a1 + x_vel, (u16)-r16(a1 + x_vel));
	/* return_3207E: */
}

void loc_32080(void)
{
	loc_31FF8();
	a1 = Ani_obj51;
	AnimateSprite();
	if (r16(a0 + y_pos) < 0x705) {
		DisplaySprite();
		return;
	}
	DeleteObject();
}

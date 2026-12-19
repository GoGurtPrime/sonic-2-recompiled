/*
 * Object 52 - HTZ boss. s2.asm: Obj52 (Sprite_2FC50) .. loc_30210, with
 * loc_2FCEA, loc_2FEDE, Obj52_LavaBall_Move, loc_300A4, Obj52_Defeat,
 * Obj52_CreateSmoke.
 */
#include "s2.h"

/* FIX: htz_boss_mainspr_height - Obj52_Init sets mainspr_height, which shares its SST slot with boss_invulnerable_time (harmless here, it is cleared right after) */
/* FIX: htz_boss_flamethrower_defeat - loc_2FDAA checks for hits before AnimateBoss, so defeating the HTZ boss as the flamethrower finishes makes Obj52_Mobile read past off_2FD0E and crash */

#define BTST8(addr, bit) ((r8(addr) >> (bit)) & 1)

void Obj52_Init(void);
void loc_2FCEA(void);
void Obj52_Mobile(void);
void Obj52_Mobile_Raise(void);
void Obj52_Mobile_Flamethrower(void);
void loc_2FDAA(void);
void Obj52_Mobile_Hover(void);
void Obj52_Mobile_BeginLower(void);
void Obj52_Mobile_Lower(void);
void loc_2FEDE(void);
void Obj52_FlameThrower(void);
void loc_2FF02(void);
void loc_2FF50(void);
void Obj52_LavaBall(void);
void loc_2FF78(void);
void loc_30008(void);
void Obj52_LavaBall_Move(void);
void loc_300A4(void);
void Obj52_Defeat(void);
void Obj52_Mobile_Defeated(void);
void Obj52_Mobile_UpdateExplosion(void);
void loc_30142(void);
void Obj52_Mobile_Flee(void);
void Obj52_CreateSmoke(void);
void loc_30210(void);

/* Sprite_2FC50: */
void Obj52(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + boss_subtype));
	SETW(d1, r16(Obj52_Index + EXT16(W(d0))));
	/* off_2FC5E: */
	switch (W(d0)) {
	case 0x0: Obj52_Init(); break;
	case 0x2: Obj52_Mobile(); break;
	case 0x4: Obj52_FlameThrower(); break;
	case 0x6: Obj52_LavaBall(); break;
	case 0x8: loc_30210(); break;
	default:  not_yet_fatal("Obj52: boss_subtype outside Obj52_Index");
	}
}

/* loc_2FC68: */
void Obj52_Init(void)
{
	w32(a0 + mappings, Obj52_MapUnc_302BC);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Eggpod_2, 0, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + mainspr_width, 288 / 2);
	if (!fix.htz_boss_mainspr_height) {
		/* This instruction is pointless, as bit 4 of 'render_flags' is never
		 * set anyway. Also, it clashes with 'boss_invulnerable_time', as they
		 * use the same SST slot. Unlike the Casino Night Zone boss, this does
		 * not result in any bugs, because 'boss_invulnerable_time' is cleared
		 * right after this. */
		w8(a0 + mainspr_height, 288 / 2);
	}
	w8(a0 + priority, 4);
	w16(a0 + x_pos, 0x3040);
	w16(a0 + y_pos, 0x580);
	w8(a0 + boss_defeated, 1);
	w8(a0 + mainspr_mapframe, 1);
	w8(a0 + boss_subtype, r8(a0 + boss_subtype) + 2);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_multi_sprite);
	w8(a0 + collision_flags, col_64x56);
	w8(a0 + boss_hitcount2, 8);
	w16(Boss_Y_vel, (u16)-0xE0);
	w16(Boss_X_pos, r16(a0 + x_pos));
	w16(Boss_Y_pos, r16(a0 + y_pos));
	w8(a0 + boss_invulnerable_time, 0);
	w16(a0 + sub2_x_pos, r16(a0 + x_pos));
	w16(a0 + sub2_y_pos, r16(a0 + y_pos));
	w8(a0 + sub2_mapframe, 2);
	loc_2FCEA();
}

void loc_2FCEA(void)
{
	a2 = Boss_AnimationArray;
	w8(a2, 6);
	a2 += 1;
	w8(a2, 0);
	a2 += 1;
	w8(a2, 0x10);
	a2 += 1;
	w8(a2, 0);
	a2 += 1;
}

/* loc_2FD00: */
void Obj52_Mobile(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + boss_routine));
	SETW(d1, r16(off_2FD0E + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj52_Mobile_Raise(); break;
	case 0x2: Obj52_Mobile_Flamethrower(); break;
	case 0x4: Obj52_Mobile_BeginLower(); break;
	case 0x6: Obj52_Mobile_Lower(); break;
	case 0x8: Obj52_Mobile_Defeated(); break;
	default:  not_yet_fatal("Obj52: boss_routine outside off_2FD0E");
	}
}

/* loc_2FD18: */
void Obj52_Mobile_Raise(void)
{
	w8(Boss_CollisionRoutine, 0);
	Boss_MoveObject();
	if (r8(a0 + boss_defeated) != 0)
		goto loc_2FD32;
	if ((s16)r16(Boss_Y_pos) > 0x518)
		goto loc_2FD50;
	goto loc_2FD3A;

loc_2FD32:
	if ((s16)r16(Boss_Y_pos) > 0x4FC)
		goto loc_2FD50;

loc_2FD3A:
	w16(Boss_Y_vel, 0);
	w8(a0 + boss_sine_count, 4);
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2);
	w8(a0 + objoff_3E, 60);

loc_2FD50:
	w16(a0 + y_pos, r16(Boss_Y_pos));
	loc_300A4();
	DisplaySprite();
}

/* loc_2FD5E: */
void Obj52_Mobile_Flamethrower(void)
{
	w8(a0 + objoff_3E, r8(a0 + objoff_3E) - 1);
	if ((s8)r8(a0 + objoff_3E) >= 0) {
		Obj52_Mobile_Hover();
		return;
	}
	w8(Boss_CollisionRoutine, 1);
	w8(a0 + mainspr_childsprites, 1);
	if (r8(a0 + objoff_3E) != (u8)-0x18) {
		Obj52_Mobile_Hover();
		return;
	}
	if (AllocateObject()) {
		w8(a1 + id, ObjID_HTZBoss); /* load obj52 */
		w8(a1 + boss_subtype, 4);
		w8(a1 + render_flags, r8(a0 + render_flags));
		w8(a1 + render_flags, r8(a1 + render_flags) & 1 << render_flags_x_flip);
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w8(a0 + objoff_3E, 0x2F);
	}
	loc_2FDAA();
}

void loc_2FDAA(void)
{
	if (!fix.htz_boss_flamethrower_defeat) {
		/* This branch is in the wrong place. Should the player defeat Eggman
		 * right as the flamethrower finishes, AnimateBoss will increment
		 * `boss_routine` by 2, making Obj52_Mobile read an invalid entry from
		 * off_2FD0E and crash the game. */
		loc_300A4();
	}
	loc_2FEDE();
	a1 = Ani_obj52;
	AnimateBoss();
	if (fix.htz_boss_flamethrower_defeat) {
		/* See above. */
		loc_300A4();
	}
	DisplaySprite();
}

/* loc_2FDC0: */
void Obj52_Mobile_Hover(void)
{
	SETB(d0, r8(a0 + boss_sine_count));
	CalcSine();
	SETW(d1, (u16)((s16)W(d1) >> 7));
	SETW(d1, W(d1) + r16(Boss_Y_pos));
	w16(a0 + y_pos, W(d1));
	w8(a0 + boss_sine_count, r8(a0 + boss_sine_count) + 4);
	loc_2FDAA();
}

/* loc_2FDDA: */
void Obj52_Mobile_BeginLower(void)
{
	w8(Boss_CollisionRoutine, 0);
	w8(a0 + mainspr_childsprites, 0);
	w8(Boss_AnimationArray + 2, 0x10);
	w8(Boss_AnimationArray + 3, 0);
	w8(a0 + objoff_3E, r8(a0 + objoff_3E) - 1);
	if (r8(a0 + objoff_3E) != 0) {
		Obj52_Mobile_Hover();
		return;
	}
	w16(Boss_Y_vel, 0xE0);
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2);
	loc_2FEDE();
	DisplaySprite();
}

/* loc_2FE0E: */
void Obj52_Mobile_Lower(void)
{
	Boss_MoveObject();
	if (r8(a0 + boss_defeated) != 0)
		goto loc_2FE22;
	if ((s16)r16(Boss_Y_pos) < 0x538)
		goto loc_2FE58;
	goto Obj52_CreateLavaBall;

loc_2FE22:
	if ((s16)r16(Boss_Y_pos) < 0x548)
		goto loc_2FE58;

Obj52_CreateLavaBall: /* loc_2FE2A */
	if (r8(a0 + objoff_38) != 0)
		goto loc_2FE58;
	w8(a0 + objoff_38, 0xFF);
	if (!AllocateObject())
		goto loc_2FE58;
	w8(a1 + id, ObjID_HTZBoss); /* load obj52 */
	w8(a1 + boss_subtype, 6);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	SETB(d0, SndID_LavaBall);
	PlaySound();

loc_2FE58:
	if (r8(a0 + boss_defeated) != 0)
		goto loc_2FE6E;
	if ((s16)r16(Boss_Y_pos) < 0x5A0)
		goto loc_2FED0;
	w16(Boss_Y_pos, 0x5A0);
	goto loc_2FE7C;

loc_2FE6E:
	if ((s16)r16(Boss_Y_pos) < 0x580)
		goto loc_2FED0;
	w16(Boss_Y_pos, 0x580);

loc_2FE7C:
	w16(Boss_Y_vel, (u16)-0xE0);
	w8(a0 + boss_routine, 0);
	w8(a0 + objoff_38, 0);
	SETW(d0, r16(MainCharacter + x_pos));
	SETW(d0, W(d0) - 0x2FC0);
	if ((s16)W(d0) < 0)
		goto loc_2FEA8;
	w16(Boss_Y_pos, 0x580);
	w16(a0 + x_pos, 0x3040);
	w8(a0 + boss_defeated, 0xFF);
	goto loc_2FEB8;

loc_2FEA8:
	w16(a0 + x_pos, 0x2F40);
	w16(Boss_Y_pos, 0x5A0);
	w8(a0 + boss_defeated, 0);

loc_2FEB8:
	SETW(d0, r16(a0 + x_pos));
	if ((s16)W(d0) > (s16)r16(MainCharacter + x_pos))
		goto loc_2FECA;
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
	goto loc_2FED0;

loc_2FECA:
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip));

loc_2FED0:
	w16(a0 + y_pos, r16(Boss_Y_pos));
	loc_300A4();
	DisplaySprite();
}

void loc_2FEDE(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d1, r16(a0 + y_pos));
	w16(a0 + sub2_x_pos, W(d0));
	w16(a0 + sub2_y_pos, W(d1));
}

/* loc_2FEF0: */
void Obj52_FlameThrower(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_2FEFE + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_2FF02(); break;
	case 0x2: loc_2FF50(); break;
	default:  not_yet_fatal("Obj52: routine_secondary outside off_2FEFE");
	}
}

void loc_2FF02(void)
{
	w32(a0 + mappings, Obj52_MapUnc_302BC);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HTZBoss, 0, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim, 5);
	w8(a0 + collision_flags, col_8x8 | col_hurt);
	w16(a0 + y_pos, r16(a0 + y_pos) - 0x1C);
	SETW(d0, -0x70);
	SETW(d1, -4);
	if (BTST8(a0 + render_flags, render_flags_x_flip)) {
		SETW(d0, -W(d0));
		SETW(d1, -W(d1));
	}
	/* loc_2FF46: */
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	w16(a0 + x_vel, W(d1));
}

void loc_2FF50(void)
{
	SETW(d1, r16(a0 + x_vel));
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d1));
	a1 = Ani_obj52;
	AnimateSprite();
	MarkObjGone();
}

/* loc_2FF66: */
void Obj52_LavaBall(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_2FF74 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_2FF78(); break;
	case 0x2: loc_30008(); break;
	default:  not_yet_fatal("Obj52: routine_secondary outside off_2FF74");
	}
}

void loc_2FF78(void)
{
	a1 = a0;
	d2 = 0;
	d1 = 1;
	goto loc_2FF94;

loc_2FF80:
	if (!AllocateObject())
		return; /* return_30006 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));

loc_2FF94:
	w8(a1 + id, ObjID_HTZBoss); /* load obj52 */
	w8(a1 + boss_subtype, 6);
	w32(a1 + mappings, Obj52_MapUnc_302BC);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_HTZBoss, 0, 0));
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
	w8(a1 + priority, 3);
	w8(a1 + routine_secondary, r8(a1 + routine_secondary) + 2);
	w8(a1 + anim, 7);
	w8(a1 + collision_flags, col_16x16 | col_hurt);
	w8(a1 + objoff_2E, B(d2));
	w8(a1 + y_radius, 16 / 2);
	w8(a1 + x_radius, 16 / 2);
	w16(a1 + objoff_2A, r16(a1 + x_pos));
	SETW(d0, 0x1C00);
	if (W(d2) == 0)
		SETW(d0, -W(d0));
	/* loc_2FFE8: */
	w16(a1 + x_vel, W(d0));
	w16(a1 + y_vel, (u16)-0x5400);
	if (r16(a1 + x_pos) != 0x2F40)
		w16(a1 + y_vel, (u16)-0x6400);
	/* loc_30000: */
	SETW(d2, W(d2) + 1);
	if (dbf(&d1))
		goto loc_2FF80;
	/* return_30006: */
}

void loc_30008(void)
{
	Obj52_LavaBall_Move();
	ObjCheckFloorDist();
	if ((s16)W(d1) >= 0)
		goto loc_30064;
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w8(a0 + id, ObjID_LavaBubble); /* load 0bj20 */
	w8(a0 + routine, 0xA);
	w8(a0 + anim, 2);
	w8(a0 + mapping_frame, 4);
	w16(a0 + y_vel, 0);
	w32(a0 + mappings, Obj20_MapUnc_23294);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HtzFireball1, 0, 1));
	Adjust2PArtPointer();
	w8(a0 + mapping_frame, 0);
	w16(a0 + objoff_32, 9);
	w8(a0 + objoff_36, 3);
	SETB(d0, SndID_FireBurn);
	PlaySound();
	Obj20();
	return;

loc_30064:
	a1 = Ani_obj52;
	AnimateSprite();
	MarkObjGone();
}

/* loc_30072: */
void Obj52_LavaBall_Move(void)
{
	d2 = r32(a0 + objoff_2A);
	d3 = r32(a0 + y_pos);
	SETW(d0, r16(a0 + x_vel));
	d0 = EXT16(W(d0));
	d0 <<= 4;
	d2 += d0;
	SETW(d0, r16(a0 + y_vel));
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x380);
	d0 = EXT16(W(d0));
	d0 <<= 4;
	d3 += d0;
	w32(a0 + objoff_2A, d2);
	w32(a0 + y_pos, d3);
	w16(a0 + x_pos, r16(a0 + objoff_2A));
}

void loc_300A4(void)
{
	if (r8(a0 + boss_routine) >= 8)
		return;
	if (r8(a0 + boss_hitcount2) == 0) {
		Obj52_Defeat();
		return;
	}
	if (r8(a0 + collision_flags) != 0)
		return;
	if (r8(a0 + boss_invulnerable_time) == 0) {
		w8(a0 + boss_invulnerable_time, 32);
		SETW(d0, SndID_BossHit);
		PlaySound();
	}
	/* loc_300CE: */
	a1 = Normal_palette_line2 + 2;
	d0 = 0;
	if (r16(a1) == 0)
		SETW(d0, 0xEEE);
	/* loc_300DC: */
	w16(a1, W(d0));
	w8(a0 + boss_invulnerable_time, r8(a0 + boss_invulnerable_time) - 1);
	if (r8(a0 + boss_invulnerable_time) != 0)
		return;
	w8(a0 + collision_flags, col_64x56);
	/* return_300EA: */
}

/* loc_300EC: */
void Obj52_Defeat(void)
{
	d0 = 100;
	AddPoints();
	w16(Boss_Countdown, 0xB3);
	w8(a0 + boss_routine, 8);
	d0 = PLCID_Capsule;
	LoadPLC();
}

/* loc_30106: */
void Obj52_Mobile_Defeated(void)
{
	w8(a0 + mainspr_childsprites, 0);
	w16(Boss_Countdown, r16(Boss_Countdown) - 1);
	if ((s16)r16(Boss_Countdown) < 0) {
		loc_30142();
		return;
	}
	if ((s16)r16(Boss_Countdown) > 0x1E) {
		Obj52_Mobile_UpdateExplosion();
		return;
	}
	w8(a0 + mainspr_mapframe, 0x10);
	Boss_LoadExplosion();
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 0x1F);
	if (B(d0) != 0) {
		DisplaySprite();
		return;
	}
	Obj52_CreateSmoke();
	DisplaySprite();
}

/* loc_3013A: */
void Obj52_Mobile_UpdateExplosion(void)
{
	Boss_LoadExplosion();
	DisplaySprite();
}

void loc_30142(void)
{
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 0x1F);
	if (B(d0) == 0)
		Obj52_CreateSmoke();
	Obj52_Mobile_Flee();
}

/* loc_30152: */
void Obj52_Mobile_Flee(void)
{
	if ((s16)r16(Boss_Countdown) > -0x3C) {
		DisplaySprite();
		return;
	}
	if (r8(Boss_defeated_flag) == 0) {
		PlayLevelMusic();
		LoadPLC_AnimalExplosion();
		w8(Boss_defeated_flag, 1);
	}
	/* loc_30170: */
	w16(a0 + y_pos, r16(a0 + y_pos) + 2);
	if (r16(Camera_Max_X_pos) >= 0x3160)
		goto loc_30182;
	w16(Camera_Max_X_pos, r16(Camera_Max_X_pos) + 2);
	goto BranchTo_JmpTo36_DisplaySprite;

loc_30182:
	if (!BTST8(a0 + render_flags, render_flags_on_screen))
		goto loc_301AA;
	if (r8(a0 + boss_defeated) != 0)
		goto loc_3019C;
	if ((s16)r16(a0 + y_pos) > 0x578)
		goto loc_301AA;
	DisplaySprite();
	return;

loc_3019C:
	if ((s16)r16(a0 + y_pos) > 0x588)
		goto loc_301AA;

BranchTo_JmpTo36_DisplaySprite:
	DisplaySprite();
	return;

loc_301AA:
	w16(Camera_Max_X_pos, 0x3160);
	DeleteObject();
}

/* loc_301B4: */
void Obj52_CreateSmoke(void)
{
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_HTZBoss); /* load obj52 */
	w8(a1 + boss_subtype, 8);
	w32(a1 + mappings, Obj52_MapUnc_30258);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_BossSmoke_2, 0, 0));
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
	w8(a1 + priority, 1);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + objoff_2A, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) - 0x28);
	w16(a1 + x_vel, (u16)-0x60);
	w16(a1 + y_vel, (u16)-0xC0);
	w8(a1 + mapping_frame, 0);
	w8(a1 + anim_frame_duration, 0x11);
	/* return_3020E: */
}

void loc_30210(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		goto loc_3022A;
	w8(a0 + anim_frame_duration, 0x11);
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
	if (r8(a0 + mapping_frame) == 4) {
		DeleteObject();
		return;
	}

loc_3022A:
	d2 = r32(a0 + objoff_2A);
	d3 = r32(a0 + y_pos);
	SETW(d0, r16(a0 + x_vel));
	d0 = EXT16(W(d0));
	d0 <<= 8;
	d2 += d0;
	SETW(d0, r16(a0 + y_vel));
	d0 = EXT16(W(d0));
	d0 <<= 8;
	d3 += d0;
	w32(a0 + objoff_2A, d2);
	w16(a0 + x_pos, r16(a0 + objoff_2A));
	w32(a0 + y_pos, d3);
	DisplaySprite();
}

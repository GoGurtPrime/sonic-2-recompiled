/*
 * Object 54 - MTZ boss, and Object 53 - the shield orbs that surround it.
 * s2.asm: Obj54 (Sprite_32288) .. Obj54_Defeated, Obj53 (Sprite_32940) ..
 * Obj53_Burst, Obj54_Laser .. Obj54_LaserShooter.
 */
#include "s2.h"

/* FIX: boss_multisprite_priority - Multi-sprite bosses display through 'priority', which sub3_y_pos overwrites, so they land on the wrong layer */
/* FIX: mtz_orb_pop_on_hit - An MTZ boss orb clone pops when the player hits the floor rather than when the player is hit */
/* FIX: mtz_orb_double_routine - A clone defeated by Tails two frames after Sonic was hit advances its routine twice and crashes */

static bool btst8(u32 addr, int bit) { return (r8(addr) >> bit) & 1; }
/* bset / bclr / bchg return the bit's old value (the Z flag is its inverse) */
static bool bset8(u32 addr, int bit) { bool old = btst8(addr, bit); w8(addr, r8(addr) | (u8)(1 << bit)); return old; }
static bool bclr8(u32 addr, int bit) { bool old = btst8(addr, bit); w8(addr, r8(addr) & (u8)~(1 << bit)); return old; }
static bool bchg8(u32 addr, int bit) { bool old = btst8(addr, bit); w8(addr, r8(addr) ^ (u8)(1 << bit)); return old; }


static void Obj53_Animate_Part2(void);

/* The multi-sprite display, stock or fixed. */
static void Obj54_DisplayMulti(void)
{
	if (fix.boss_multisprite_priority) {
		/* Multi-sprite objects cannot use the 'priority' SST value, so they
		 * must use 'DisplaySprite3' instead of 'DisplaySprite'.
		 * This object's 'priority' is overwritten by 'sub3_y_pos', causing it
		 * to display on the wrong layer. */
		SETW(d0, object_display_list_size * 3);
		DisplaySprite3();
	} else {
		DisplaySprite(); /* JmpTo40_DisplaySprite */
	}
}

/* Sprite_32288: */
void Obj54(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + boss_subtype));
	index = W(d0);
	SETW(d1, r16(Obj54_Index + EXT16(W(d0))));
	switch (index) {
	case 0: Obj54_Init(); break;
	case 2: Obj54_Main(); break;
	case 4: Obj54_Laser(); break;
	case 6: Obj54_LaserShooter(); break;
	default: not_yet_fatal("Obj54: boss_subtype outside Obj54_Index");
	}
}

/* loc_3229E: */
void Obj54_Init(void)
{
	w32(a0 + mappings, Obj54_MapUnc_32DC6);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_MTZBoss, 0, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	if (!fix.boss_multisprite_priority) {
		/* Multi-sprite objects cannot use the 'priority' SST as it is
		 * overwritten by 'sub3_y_pos'. */
		w8(a0 + priority, 3);
	}
	w16(a0 + x_pos, 0x2B50);
	w16(a0 + y_pos, 0x380);
	w8(a0 + mainspr_mapframe, 2);
	w8(a0 + boss_subtype, r8(a0 + boss_subtype) + 2); /* => Obj54_Main */
	bset8(a0 + render_flags, render_flags_multi_sprite);
	w8(a0 + mainspr_childsprites, 2);
	w8(a0 + collision_flags, col_48x48);
	w8(a0 + boss_hitcount2, 8);
	w8(a0 + objoff_3E, 7);
	w16(Boss_X_pos, r16(a0 + x_pos));
	w16(Boss_Y_pos, r16(a0 + y_pos));
	w16(Boss_X_vel, 0);
	w16(Boss_Y_vel, 0x100);
	w8(a0 + mainspr_width, 64 / 2);
	w8(a0 + objoff_2B, 0);
	w8(a0 + objoff_2C, 0);
	w8(a0 + boss_sine_count, 0x40);
	w8(a0 + objoff_33, 0x27);
	w8(a0 + objoff_39, 0x27);
	w16(a0 + sub2_x_pos, r16(a0 + x_pos));
	w16(a0 + sub2_y_pos, r16(a0 + y_pos));
	w8(a0 + sub2_mapframe, 0xC);
	w16(a0 + sub3_x_pos, r16(a0 + x_pos));
	w16(a0 + sub3_y_pos, r16(a0 + y_pos));
	w8(a0 + sub3_mapframe, 0);
	if (AllocateObject()) {
		w8(a1 + id, ObjID_MTZBoss); /* load obj54 */
		w8(a1 + boss_subtype, 6); /* => Obj54_LaserShooter */
		w8(a1 + mapping_frame, 0x13);
		w32(a1 + mappings, Obj54_MapUnc_32DC6);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_MTZBoss, 0, 0));
		w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
		w8(a1 + priority, 6);
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w32(a1 + objoff_34, a0);
		w8(a1 + width_pixels, 64 / 2);
		if (AllocateObject()) {
			w8(a1 + id, ObjID_MTZBossOrb); /* load obj53 */
			w32(a1 + objoff_34, a0);
		}
	}
	a2 = Boss_AnimationArray;
	w8(a2, 0x10); a2 += 1;
	w8(a2, 0); a2 += 1;
	w8(a2, 3); a2 += 1;
	w8(a2, 0); a2 += 1;
	w8(a2, 1); a2 += 1;
	w8(a2, 0); a2 += 1;
}

/* loc_323BA: */
void Obj54_Main(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + boss_routine));
	index = W(d0);
	SETW(d1, r16(Obj54_MainSubStates + EXT16(W(d0))));
	switch (index) {
	case 0x00: Obj54_MainSub0(); break;
	case 0x02: Obj54_MainSub2(); break;
	case 0x04: Obj54_MainSub4(); break;
	case 0x06: Obj54_MainSub6(); break;
	case 0x08: Obj54_MainSub8(); break;
	case 0x0A: Obj54_MainSubA(); break;
	case 0x0C: Obj54_MainSubC(); break;
	case 0x0E: Obj54_MainSubE(); break;
	case 0x10: Obj54_MainSub10(); break;
	case 0x12: Obj54_MainSub12(); break;
	default: not_yet_fatal("Obj54: boss_routine outside Obj54_MainSubStates");
	}
}

/* loc_323DC: */
void Obj54_MainSub0(void)
{
	Boss_MoveObject();
	w16(a0 + y_pos, r16(Boss_Y_pos));
	if (r16(Boss_Y_pos) >= 0x4A0) {
		w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj54_MainSub2 */
		w16(Boss_Y_vel, 0);
		w16(Boss_X_vel, (u16)-0x100);
		bclr8(a0 + objoff_2B, 7);
		bclr8(a0 + render_flags, render_flags_x_flip);
		SETW(d0, r16(MainCharacter + x_pos));
		if (W(d0) >= r16(Boss_X_pos)) {
			w16(Boss_X_vel, 0x100);
			bset8(a0 + objoff_2B, 7);
			bset8(a0 + render_flags, render_flags_x_flip);
		}
	}
	Obj54_AnimateFace();
	a1 = Ani_obj53;
	AnimateBoss();
	Obj54_AlignSprites();
	Obj54_DisplayMulti();
}

/* loc_3243C: */
void Obj54_Float(void)
{
	SETB(d0, r8(a0 + boss_sine_count));
	CalcSine();
	SETW(d0, (u16)((s16)W(d0) >> 6));
	SETW(d0, W(d0) + r16(Boss_Y_pos));
	w16(a0 + y_pos, W(d0));
	w8(a0 + boss_sine_count, r8(a0 + boss_sine_count) + 4);
}

/* loc_32456: */
void Obj54_MainSub2(void)
{
	Boss_MoveObject();
	if (!btst8(a0 + objoff_2B, 7)) {
		if (r16(Boss_X_pos) >= 0x2AD0) {
			Obj54_MoveAndShow();
			return;
		}
		bchg8(a0 + objoff_2B, 7);
		w16(Boss_X_vel, 0x100);
		bset8(a0 + render_flags, render_flags_x_flip);
		if (!bset8(a0 + objoff_2B, 6)) {
			Obj54_MoveAndShow();
			return;
		}
		w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj54_MainSub4 */
		w16(Boss_Y_vel, (u16)-0x100);
		Obj54_MoveAndShow();
		return;
	}
	if (r16(Boss_X_pos) < 0x2BD0) {
		Obj54_MoveAndShow();
		return;
	}
	bchg8(a0 + objoff_2B, 7);
	w16(Boss_X_vel, (u16)-0x100);
	bclr8(a0 + render_flags, render_flags_x_flip);
	if (!bset8(a0 + objoff_2B, 6)) {
		Obj54_MoveAndShow();
		return;
	}
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj54_MainSub4 */
	w16(Boss_Y_vel, (u16)-0x100);
	Obj54_MoveAndShow();
}

/* loc_324BC: */
void Obj54_MoveAndShow(void)
{
	w16(a0 + x_pos, r16(Boss_X_pos));
	Obj54_Float();
	Obj54_Display();
}

/* loc_324C6: */
void Obj54_Display(void)
{
	Obj54_AnimateFace();
	a1 = Ani_obj53;
	AnimateBoss();
	Obj54_AlignSprites();
	Obj54_DisplayMulti();
}

/* loc_324DC: */
void Obj54_MainSub4(void)
{
	Boss_MoveObject();
	if (r16(Boss_Y_pos) < 0x470)
		w16(Boss_Y_vel, 0);
	if (!btst8(a0 + objoff_2B, 7)) {
		if (r16(Boss_X_pos) < 0x2B50)
			w16(Boss_X_vel, 0);
	} else {
		if (r16(Boss_X_pos) >= 0x2B50)
			w16(Boss_X_vel, 0);
	}
	SETW(d0, r16(Boss_X_vel));
	SETW(d0, W(d0) | r16(Boss_Y_vel));
	if (W(d0) == 0)
		w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj54_MainSub6 */
	/* BranchTo_Obj54_MoveAndShow: */
	Obj54_MoveAndShow();
}

/* loc_32524: */
void Obj54_MainSub6(void)
{
	if (r8(a0 + objoff_33) < 0x68) {
		w8(a0 + objoff_33, r8(a0 + objoff_33) + 1);
		w8(a0 + objoff_39, r8(a0 + objoff_39) + 1);
	} else {
		w8(a0 + objoff_39, r8(a0 + objoff_39) - 1);
		if (r8(a0 + objoff_39) == 0)
			w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj54_MainSub8 */
	}
	/* BranchTo2_Obj54_MoveAndShow: */
	Obj54_MoveAndShow();
}

/* loc_32544: */
void Obj54_MainSub8(void)
{
	if (r8(a0 + objoff_33) >= 0x27) {
		w8(a0 + objoff_33, r8(a0 + objoff_33) - 1);
	} else {
		w8(a0 + objoff_39, r8(a0 + objoff_39) + 1);
		if (r8(a0 + objoff_39) >= 0x27) {
			w16(Boss_Y_vel, 0x100);
			w8(a0 + boss_routine, 0); /* => Obj54_MainSub0 */
			bclr8(a0 + objoff_2B, 6);
		}
	}
	/* BranchTo3_Obj54_MoveAndShow: */
	Obj54_MoveAndShow();
}

/* loc_32574: */
void Obj54_MainSubA(void)
{
	if (r8(a0 + objoff_39) != 0)
		w8(a0 + objoff_39, r8(a0 + objoff_39) - 1);
	else
		w8(a0 + objoff_3A, 0xFF);
	if (r8(a0 + objoff_33) >= 0x27)
		w8(a0 + objoff_33, r8(a0 + objoff_33) - 1);
	Boss_MoveObject();
	if (r16(Boss_Y_pos) < 0x420)
		w16(Boss_Y_vel, 0);
	if (r8(a0 + objoff_2C) == 0) {
		if (r8(a0 + objoff_3A) != 0)
			w8(a0 + objoff_3A, 0x80);
		w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj54_MainSubC */
	}
	/* BranchTo4_Obj54_MoveAndShow: */
	Obj54_MoveAndShow();
}

/* loc_325BE: */
void Obj54_MainSubC(void)
{
	if (r8(a0 + objoff_3E) != 0) {
		if (r8(a0 + objoff_3A) == 0) {
			if (r8(a0 + objoff_39) < 0x27) {
				w8(a0 + objoff_39, r8(a0 + objoff_39) + 1);
			} else {
				w16(Boss_Y_vel, 0x100);
				w8(a0 + boss_routine, 0); /* => Obj54_MainSub0 */
				bclr8(a0 + objoff_2B, 6);
			}
		}
	} else {
		w16(Boss_Y_vel, (u16)-0x180);
		w16(Boss_X_vel, (u16)-0x100);
		bclr8(a0 + render_flags, render_flags_x_flip);
		if (btst8(a0 + objoff_2B, 7)) {
			w16(Boss_X_vel, 0x100);
			bset8(a0 + render_flags, render_flags_x_flip);
		}
		w8(a0 + boss_routine, 0xE); /* => Obj54_MainSubE */
		w8(a0 + objoff_2E, 0);
		bclr8(a0 + objoff_2B, 6);
		w8(a0 + objoff_2F, 0);
	}
	/* BranchTo5_Obj54_MoveAndShow: */
	Obj54_MoveAndShow();
}

/* loc_3262E: */
void Obj54_MainSubE(void)
{
	u16 index;

	if (r8(a0 + objoff_2F) != 0) {
		w8(a0 + objoff_2F, r8(a0 + objoff_2F) - 1);
		Obj54_Display();
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + objoff_2E));
	index = W(d0);
	SETW(d1, r16(off_3264A + EXT16(W(d0))));
	switch (index) {
	case 0: loc_32650(); break;
	case 2: loc_326B8(); break;
	case 4: loc_32704(); break;
	default: not_yet_fatal("Obj54: objoff_2E outside off_3264A");
	}
}

void loc_32650(void)
{
	Boss_MoveObject();
	if (r16(Boss_Y_pos) < 0x420)
		w16(Boss_Y_vel, 0);
	if (!btst8(a0 + objoff_2B, 7)) {
		if (r16(Boss_X_pos) < 0x2AF0) {
			w8(a0 + objoff_2E, r8(a0 + objoff_2E) + 2);
			w16(Boss_Y_vel, 0x180);
			w8(a0 + objoff_2D, 3);
			w16(Boss_Countdown, 0x1E);
			bset8(a0 + render_flags, render_flags_x_flip);
		}
	} else {
		if (r16(Boss_X_pos) >= 0x2BB0) {
			w8(a0 + objoff_2E, r8(a0 + objoff_2E) + 2);
			w16(Boss_Y_vel, 0x180);
			w8(a0 + objoff_2D, 3);
			w16(Boss_Countdown, 0x1E);
			bclr8(a0 + render_flags, render_flags_x_flip);
		}
	}
	/* BranchTo6_Obj54_MoveAndShow: */
	Obj54_MoveAndShow();
}

void loc_326B8(void)
{
	Boss_MoveObject();
	if (r16(Boss_Y_pos) >= 0x4A0) {
		w16(Boss_Y_vel, (u16)-0x180);
		w8(a0 + objoff_2E, r8(a0 + objoff_2E) + 2);
		bchg8(a0 + objoff_2B, 7);
	} else if (!btst8(a0 + objoff_2B, 7)) {
		if (r16(Boss_X_pos) < 0x2AD0)
			w16(Boss_X_vel, 0);
	} else {
		if (r16(Boss_X_pos) >= 0x2BD0)
			w16(Boss_X_vel, 0);
	}
	Obj54_FireLaser();
	Obj54_MoveAndShow();
}

void loc_32704(void)
{
	Boss_MoveObject();
	if (r16(Boss_Y_pos) < 0x470) {
		w16(Boss_X_vel, 0x100);
		if (!btst8(a0 + objoff_2B, 7))
			w16(Boss_X_vel, (u16)-0x100);
	}
	if (r16(Boss_Y_pos) < 0x420) {
		w16(Boss_Y_vel, 0);
		w8(a0 + objoff_2E, 0);
	}
	Obj54_FireLaser();
	Obj54_MoveAndShow();
}

/* loc_32740: */
void Obj54_FireLaser(void)
{
	w16(Boss_Countdown, r16(Boss_Countdown) - 1);
	if (r16(Boss_Countdown) != 0)
		return;
	if (r8(a0 + objoff_2D) == 0)
		return;
	w8(a0 + objoff_2D, r8(a0 + objoff_2D) - 1);
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_MTZBoss); /* load obj54 */
	w8(a1 + boss_subtype, 4); /* => Obj54_Laser */
	w32(a1 + objoff_34, a0);
	w16(Boss_Countdown, 0x1E);
	w8(a0 + objoff_2F, 0x10);
}

/* loc_32774: */
void Obj54_AlignSprites(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d1, r16(a0 + y_pos));
	w16(a0 + sub2_x_pos, W(d0));
	w16(a0 + sub2_y_pos, W(d1));
	w16(a0 + sub3_x_pos, W(d0));
	w16(a0 + sub3_y_pos, W(d1));
}

/* loc_3278E: */
void Obj54_AnimateFace(void)
{
	Obj54_CheckHit();
	if (r8(a0 + boss_invulnerable_time) == 0x3F) {
		w8(a0 + objoff_38, 0xFF);
		a1 = Boss_AnimationArray;
		w8(a1 + 2, r8(a1 + 2) & 0xF0);
		w8(a1 + 2, r8(a1 + 2) | 5);
		if (r8(a0 + objoff_3E) != 0) {
			w8(a0 + boss_routine, 0xA); /* => Obj54_MainSubA */
			w16(Boss_Y_vel, (u16)-0x180);
			w8(a0 + objoff_3E, r8(a0 + objoff_3E) - 1);
			w16(Boss_X_vel, 0);
		}
		w16(Boss_X_vel, 0);
		return;
	}
	if (r8(MainCharacter + routine) != 4) {
		if (r8(Sidekick + routine) != 4)
			return;
	}
	a1 = Boss_AnimationArray;
	SETB(d0, r8(a1 + 2));
	SETB(d0, B(d0) & 0xF);
	if (B(d0) == 4)
		return;
	w8(a1 + 2, r8(a1 + 2) & 0xF0);
	w8(a1 + 2, r8(a1 + 2) | 4);
}

/* loc_32802: */
void Obj54_MainSub10(void)
{
	w16(Boss_Countdown, r16(Boss_Countdown) - 1);
	if (r16(Boss_Countdown) >= 60) {
		if ((s16)(u16)(r16(Boss_Countdown) - 60) >= 0) {
			Boss_LoadExplosion();
			a1 = Boss_AnimationArray;
			w8(a1 + 2, 7);
		} else {
			bset8(a0 + render_flags, render_flags_x_flip);
			w16(Boss_X_vel, 0);
			w16(Boss_Y_vel, 0);
			w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj54_MainSub12 */
			w16(Boss_Countdown, (u16)-0x12);
			a1 = Boss_AnimationArray;
			w8(a1 + 2, 3);
			PlayLevelMusic();
		}
	}
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	a1 = Ani_obj53;
	AnimateBoss();
	Obj54_AlignSprites();
	Obj54_DisplayMulti();
}

/* loc_32864: */
void Obj54_MainSub12(void)
{
	w16(Boss_X_vel, 0x400);
	w16(Boss_Y_vel, (u16)-0x40);
	if (r16(Camera_Max_X_pos) < 0x2BF0) {
		w16(Camera_Max_X_pos, r16(Camera_Max_X_pos) + 2);
	} else if (!btst8(a0 + render_flags, render_flags_on_screen)) {
		DeleteObject(); /* JmpTo60_DeleteObject */
		return;
	}
	if (r8(Boss_defeated_flag) == 0) {
		w8(Boss_defeated_flag, 1);
		LoadPLC_AnimalExplosion();
	}
	Boss_MoveObject();
	loc_328C0();
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	a1 = Ani_obj53;
	AnimateBoss();
	Obj54_AlignSprites();
	Obj54_DisplayMulti();
}

void loc_328C0(void)
{
	SETB(d0, r8(a0 + boss_sine_count));
	CalcSine();
	SETW(d0, (u16)((s16)W(d0) >> 6));
	SETW(d0, W(d0) + r16(Boss_Y_pos));
	w16(a0 + y_pos, W(d0));
	w16(a0 + x_pos, r16(Boss_X_pos));
	w8(a0 + boss_sine_count, r8(a0 + boss_sine_count) + 2);
	Obj54_CheckHit();
}

/* loc_328DE: */
void Obj54_CheckHit(void)
{
	if (r8(a0 + boss_routine) >= 0x10)
		return;
	if (r8(a0 + boss_hitcount2) == 0) {
		Obj54_Defeated();
		return;
	}
	if (r8(a0 + collision_flags) != 0)
		return;
	if (r8(a0 + boss_invulnerable_time) == 0) {
		w8(a0 + boss_invulnerable_time, 0x40);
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
	/* return_32924: */
}

/* loc_32926: */
void Obj54_Defeated(void)
{
	d0 = 100;
	AddPoints();
	w16(Boss_Countdown, 0xEF);
	w8(a0 + boss_routine, 0x10); /* => Obj54_MainSub10 */
	d0 = PLCID_Capsule;
	LoadPLC();
}

/* ----------------------------------------------------------------------------
 * Object 53 - Shield orbs that surround MTZ boss
 * ----------------------------------------------------------------------------
 * Sprite_32940: */
void Obj53(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj53_Index + EXT16(W(d0))));
	switch (index) {
	case 0: Obj53_Init(); break;
	case 2: Obj53_Main(); break;
	case 4: Obj53_BreakAway(); break;
	case 6: Obj53_BounceAround(); break;
	case 8: Obj53_Burst(); break;
	default: not_yet_fatal("Obj53: routine outside Obj53_Index");
	}
}

/* loc_32958: */
void Obj53_Init(void)
{
	a1 = a0;
	d3 = 6;
	d2 = 0;
	goto first;
	do {
		if (!AllocateObject())
			return;
first:
		w8(a1 + width_pixels, 64 / 2);
		w32(a1 + objoff_34, r32(a0 + objoff_34));
		w8(a1 + id, ObjID_MTZBossOrb); /* load obj53 */
		w32(a1 + mappings, Obj54_MapUnc_32DC6);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_MTZBoss, 0, 0));
		w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
		w8(a1 + priority, 3);
		w8(a1 + routine, r8(a1 + routine) + 2); /* => Obj53_Main */
		w8(a1 + mapping_frame, 5);
		w8(a1 + objoff_28, r8(byte_329CC + EXT16(W(d2))));
		w8(a1 + objoff_3B, r8(byte_329CC + EXT16(W(d2))));
		w8(a1 + objoff_3A, r8(byte_329D3 + EXT16(W(d2))));
		w8(a1 + objoff_29, 0x40);
		w8(a1 + collision_flags, col_12x12 | col_hurt);
		w8(a1 + collision_property, 2);
		w8(a1 + objoff_3C, 0);
		SETW(d2, W(d2) + 1);
	} while (dbf(&d3));
}

/* loc_329DA: */
void Obj53_Main(void)
{
	a1 = r32(a0 + objoff_34); /* a1=object */
	w16(a0 + objoff_2A, r16(a1 + y_pos));
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 4);
	w16(a0 + objoff_38, r16(a1 + x_pos));
	if (r8(a1 + objoff_38) == 0) {
		Obj53_ClearBossCollision();
		return;
	}
	w8(a1 + objoff_38, 0);
	w8(a1 + objoff_2C, r8(a1 + objoff_2C) + 1);
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj53_BreakAway */
	w8(a0 + objoff_32, 60);
	w8(a0 + anim, 2);
	w16(a0 + y_vel, (u16)-0x400);
	SETW(d1, (u16)-0x80);
	SETW(d0, r16(MainCharacter + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if ((s16)W(d0) < 0)
		SETW(d1, -W(d1));
	if (r16(a0 + x_pos) < 0x2AF0)
		SETW(d1, 0x80);
	if (r16(a0 + x_pos) >= 0x2BB0)
		SETW(d1, (u16)-0x80);
	bclr8(a0 + render_flags, render_flags_x_flip);
	if ((s16)W(d1) >= 0)
		bset8(a0 + render_flags, render_flags_x_flip);
	w16(a0 + x_vel, W(d1));
	Obj53_OrbitBoss();
	Obj53_SetAnimPriority();
	DisplaySprite();
}

/* loc_32A56: */
void Obj53_ClearBossCollision(void)
{
	if (r8(a0 + collision_property) != 2)
		w8(a1 + collision_flags, col_none);
	Obj53_OrbitBoss();
	Obj53_SetAnimPriority();
	DisplaySprite(); /* JmpTo40_DisplaySprite */
}

/* loc_32A70: */
void Obj53_OrbitBoss(void)
{
	SETB(d0, r8(a0 + objoff_29));
	CalcSine();
	SETW(d3, W(d0));
	d1 = 0;
	SETB(d1, r8(a1 + objoff_33));
	d0 = (u32)((s32)(s16)W(d0) * (s32)(s16)W(d1));
	SETW(d5, W(d0));
	SETW(d4, W(d0));
	SETB(d2, r8(a1 + objoff_39));
	if (r8(a1 + objoff_3A) != 0)
		SETW(d2, 0x10);
	d2 = (u32)((s32)(s16)W(d2) * (s32)(s16)W(d3));
	SETW(d6, r16(a0 + objoff_38));
	SETB(d0, r8(a0 + objoff_28));
	CalcSine();
	d5 = (u32)((s32)(s16)W(d5) * (s32)(s16)W(d0));
	d5 = d5 << 16 | d5 >> 16;
	SETW(d5, W(d5) + W(d6));
	w16(a0 + x_pos, W(d5));
	d4 = (u32)((s32)(s16)W(d4) * (s32)(s16)W(d1));
	d4 = d4 << 16 | d4 >> 16;
	w16(a0 + objoff_30, W(d4));
	SETW(d6, r16(a0 + objoff_2A));
	SETB(d0, r8(a0 + objoff_3B));
	if (r8(a1 + objoff_3A) != 0)
		SETB(d0, r8(a0 + objoff_3C));
	CalcSine();
	d2 = (u32)((s32)(s16)W(d2) * (s32)(s16)W(d0));
	d2 = d2 << 16 | d2 >> 16;
	SETW(d2, W(d2) + W(d6));
	w16(a0 + y_pos, W(d2));
	w8(a0 + objoff_28, r8(a0 + objoff_28) + 4);
	if (r8(a1 + objoff_3A) == 0) {
		w8(a0 + objoff_3B, r8(a0 + objoff_3B) + 8);
		return;
	}
	if (r8(a1 + objoff_3A) != 0xFF) {
		if (r8(a1 + objoff_3A) == 0x80) {
			w8(a0 + objoff_3C, r8(a0 + objoff_3C) - 2);
			if ((s8)r8(a0 + objoff_3C) >= 0)
				return;
			w8(a0 + objoff_3C, 0);
		}
		w8(a1 + objoff_3A, 0);
		return;
	}
	if (r8(a0 + objoff_3C) >= 0x40)
		return;
	w8(a0 + objoff_3C, r8(a0 + objoff_3C) + 2);
	/* return_32B18: */
}

/* loc_32B1A: */
void Obj53_SetAnimPriority(void)
{
	SETW(d0, r16(a0 + objoff_30));
	if ((s16)W(d0) >= 0) {
		if ((s16)W(d0) >= 0xC) {
			w8(a0 + mapping_frame, 3);
			w8(a0 + priority, 1);
			return;
		}
		w8(a0 + mapping_frame, 4);
		w8(a0 + priority, 2);
		return;
	}
	if ((s16)W(d0) >= -0xC) {
		w8(a0 + mapping_frame, 4);
		w8(a0 + priority, 6);
		return;
	}
	w8(a0 + mapping_frame, 5);
	w8(a0 + priority, 7);
}

/* loc_32B64: */
void Obj53_BreakAway(void)
{
	if ((s8)r8(a0 + objoff_32) >= 0) {
		w8(a0 + objoff_32, r8(a0 + objoff_32) - 1);
		if ((s8)r8(a0 + objoff_32) < 0)
			w8(a0 + collision_flags, col_24x24 | col_special);
	}
	ObjectMoveAndFall();
	w16(a0 + y_vel, r16(a0 + y_vel) - 0x20);
	if ((s16)r16(a0 + y_vel) >= 0x180)
		w16(a0 + y_vel, 0x180);
	if (r16(a0 + y_pos) >= 0x4AC) {
		w16(a0 + y_pos, 0x4AC);
		w16(a0 + objoff_2E, 0x4AC);
		w8(a0 + objoff_2C, 1);
		w8(a0 + routine, r8(a0 + routine) + 2);
		Obj53_FaceLeader();
	}
	Obj53_Animate();
}

/* the anonymous subroutine Obj53_Animate calls first */
static void Obj53_CheckPop(void)
{
	if (fix.mtz_orb_pop_on_hit) {
		/* This makes the clone instantly pop when a player is hit, rather
		 * than when the player hits the floor. */
		if ((s8)r8(a0 + collision_property) > -1)
			return;
	} else {
		if ((s8)r8(a0 + collision_property) > -2)
			return;
	}
	w8(a0 + mapping_frame, 0x14);
	w8(a0 + anim, 6);
	w8(a0 + routine, r8(a0 + routine) + 2);
}

/* loc_32BB0: */
void Obj53_Animate(void)
{
	Obj53_CheckPop();
	Obj53_Animate_Part2();
}

static void Obj53_Animate_Part2(void)
{
	a1 = Ani_obj53;
	AnimateSprite();
	DisplaySprite();
}

/* loc_32BDC: */
void Obj53_BounceAround(void)
{
	if ((s8)r8(a0 + objoff_32) >= 0) {
		w8(a0 + objoff_32, r8(a0 + objoff_32) - 1);
		if ((s8)r8(a0 + objoff_32) < 0)
			w8(a0 + collision_flags, col_24x24 | col_special);
	}
	Obj53_CheckPlayerHit();
	if (r8(a0 + mapping_frame) != 0xB) {
		if (fix.mtz_orb_double_routine) {
			Obj53_Animate_Part2();
		} else {
			/* If Tails defeats one of the clones two frames after Sonic has been
			 * hit by one, the game will crash due to incrementing routine twice. */
			Obj53_Animate();
		}
		return;
	}
	SETB(d0, r8(a0 + objoff_2C));
	CalcSine();
	SETW(d0, -W(d0));
	SETW(d0, (u16)((s16)W(d0) >> 2));
	SETW(d0, W(d0) + r16(a0 + objoff_2E));
	if (W(d0) >= 0x4AC) {
		w16(a0 + y_pos, 0x4AC);
		Obj53_FaceLeader();
		w8(a0 + objoff_2C, 1);
		DisplaySprite();
		return;
	}
	w16(a0 + y_pos, W(d0));
	w8(a0 + objoff_2C, r8(a0 + objoff_2C) + 1);
	if (!btst8(a0 + objoff_2C, 0)) {
		DisplaySprite();
		return;
	}
	d0 = (u32)-1;
	if (btst8(a0 + render_flags, render_flags_x_flip))
		SETW(d0, -W(d0));
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	DisplaySprite();
}

/* loc_32C4C: */
void Obj53_FaceLeader(void)
{
	SETW(d0, r16(MainCharacter + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if ((s16)W(d0) < 0) {
		bclr8(a0 + render_flags, render_flags_x_flip);
		return;
	}
	bset8(a0 + render_flags, render_flags_x_flip);
}

/* loc_32C66: */
void Obj53_CheckPlayerHit(void)
{
	if (r8(MainCharacter + routine) == 4 || r8(Sidekick + routine) == 4) {
		w8(a0 + mapping_frame, 0x14);
		w8(a0 + anim, 6);
	}
	if ((s8)r8(a0 + collision_property) > -2)
		return;
	w8(a0 + mapping_frame, 0x14);
	w8(a0 + anim, 6);
}

/* loc_32C98: */
void Obj53_Burst(void)
{
	SETB(d0, SndID_BossExplosion);
	PlaySound();
	a1 = r32(a0 + objoff_34); /* a1=object */
	w8(a1 + objoff_2C, r8(a1 + objoff_2C) - 1);
	DeleteObject(); /* JmpTo61_DeleteObject */
}

/* loc_32CAE: */
void Obj54_Laser(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d0, r16(off_32CBC + EXT16(W(d0))));
	switch (index) {
	case 0: Obj54_Laser_Init(); break;
	case 2: Obj54_Laser_Main(); break;
	default: not_yet_fatal("Obj54_Laser: routine_secondary outside off_32CBC");
	}
}

/* loc_32CC0: */
void Obj54_Laser_Init(void)
{
	w32(a0 + mappings, Obj54_MapUnc_32DC6);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_MTZBoss, 0, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 5);
	w8(a0 + mapping_frame, 0x12);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj54_Laser_Main */
	a1 = r32(a0 + objoff_34); /* a1=object */
	w8(a0 + width_pixels, 160 / 2);
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w16(a0 + y_pos, r16(a0 + y_pos) + 7);
	w16(a0 + x_pos, r16(a0 + x_pos) - 4);
	SETW(d0, (u16)-0x400);
	if (btst8(a1 + render_flags, render_flags_x_flip)) {
		SETW(d0, -W(d0));
		w16(a0 + x_pos, r16(a0 + x_pos) + 8);
	}
	w16(a0 + x_vel, W(d0));
	w8(a0 + collision_flags, col_64x16 | col_hurt);
	SETB(d0, SndID_LaserBurst);
	PlaySound();
	Obj54_Laser_Main();
}

/* loc_32D2C: */
void Obj54_Laser_Main(void)
{
	ObjectMove();
	if (r16(a0 + x_pos) < 0x2AB0) {
		DeleteObject();
		return;
	}
	if (r16(a0 + x_pos) >= 0x2BF0) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* loc_32D48: */
void Obj54_LaserShooter(void)
{
	a1 = r32(a0 + objoff_34); /* a1=object */
	if (r8(a1 + id) != ObjID_MTZBoss) {
		DeleteObject();
		return;
	}
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	bclr8(a0 + render_flags, render_flags_x_flip);
	if (btst8(a1 + render_flags, render_flags_x_flip))
		bset8(a0 + render_flags, render_flags_x_flip);
	DisplaySprite();
}

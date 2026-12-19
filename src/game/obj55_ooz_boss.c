/*
 * Object 55 - OOZ boss. s2.asm: Obj55 (Sprite_32F90) .. Obj55_Wave_End
 * (main vehicle, laser shooter, spiked chain, laser and floor wave).
 *
 * Obj55_status = objoff_2A, Obj55_anim_frame_duration = objoff_2C,
 * Obj55_shot_count = objoff_38, Obj55_laser_pos = objoff_3E,
 * Obj55_Wave_delay = objoff_32, Obj55_Wave_parent = objoff_34,
 * Obj55_Wave_count = objoff_36
 */
#include "s2.h"

/* FIX: boss_multisprite_priority - Multi-sprite bosses display through 'priority', which sub3_y_pos overwrites, so they land on the wrong layer */
/* FIX: ooz_boss_chain_routine - Defeating the OOZ boss on the frame it is fully submerged gives the spiked chain an out-of-bounds routine and crashes */

static bool btst8(u32 addr, int bit) { return (r8(addr) >> bit) & 1; }
static void bset8(u32 addr, int bit) { w8(addr, r8(addr) | (u8)(1 << bit)); }
static void bclr8(u32 addr, int bit) { w8(addr, r8(addr) & (u8)~(1 << bit)); }
static void bchg8(u32 addr, int bit) { w8(addr, r8(addr) ^ (u8)(1 << bit)); }

/* The multi-sprite display, stock or fixed. */
static void Obj55_DisplayMulti(void)
{
	if (fix.boss_multisprite_priority) {
		/* Multi-sprite objects cannot use the 'priority' SST value, so they
		 * must use 'DisplaySprite3' instead of 'DisplaySprite'.
		 * This object's 'priority' is overwritten by 'sub3_y_pos', causing it
		 * to display on the wrong layer. */
		SETW(d0, object_display_list_size * 3);
		DisplaySprite3();
	} else {
		DisplaySprite(); /* JmpTo41_DisplaySprite */
	}
}

/* Sprite_32F90: */
void Obj55(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + boss_subtype));
	index = W(d0);
	SETW(d1, r16(Obj55_Index + EXT16(W(d0))));
	switch (index) {
	case 0: Obj55_Init(); break;
	case 2: Obj55_Main(); break;
	case 4: Obj55_LaserShooter(); break;
	case 6: Obj55_SpikeChain(); break;
	case 8: Obj55_Laser(); break;
	default: not_yet_fatal("Obj55: boss_subtype outside Obj55_Index");
	}
}

/* loc_32FA8: */
void Obj55_Init(void)
{
	w32(a0 + mappings, Obj55_MapUnc_33756);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_OOZBoss, 0, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	if (!fix.boss_multisprite_priority) {
		/* Multi-sprite objects cannot use the 'priority' SST as it is
		 * overwritten by 'sub3_y_pos'. */
		w8(a0 + priority, 3);
	}
	bset8(a0 + render_flags, render_flags_multi_sprite); /* object consists of multiple sprites */
	w8(a0 + mainspr_childsprites, 0);
	w8(a0 + boss_subtype, r8(a0 + boss_subtype) + 2); /* => Obj55_Main */
	w8(a0 + collision_flags, col_48x48);
	w8(a0 + boss_hitcount2, 8);
	w8(a0 + mainspr_width, 128 / 2);
}

/* loc_32FE6: */
void Obj55_Main(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + boss_routine));
	index = W(d0);
	SETW(d1, r16(Obj55_Main_Index + EXT16(W(d0))));
	switch (index) {
	case 0: Obj55_Main_Init(); break;
	case 2: Obj55_Main_Surface(); break;
	case 4: Obj55_Main_Wait(); break;
	case 6: Obj55_Main_Dive(); break;
	case 8: Obj55_Main_Defeated(); break;
	default: not_yet_fatal("Obj55: boss_routine outside Obj55_Main_Index");
	}
}

/* loc_32FFE: */
void Obj55_Main_Init(void)
{
	w16(Boss_X_pos, 0x2940);
	bclr8(a0 + render_flags, render_flags_x_flip); /* face right */
	SETW(d1, r16(MainCharacter + x_pos));
	if (W(d1) < 0x293A) /* is player on the left side of the arena? */
		bchg8(a0 + render_flags, render_flags_x_flip); /* face left */
	w16(a0 + y_pos, 0x2D0);
	w16(Boss_Y_pos, 0x2D0);
	w8(a0 + mainspr_mapframe, 8);
	w8(a0 + mainspr_childsprites, 1);
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj55_Main_Surface */
	w16(Boss_Y_vel, (u16)-0x80);
	w8(a0 + collision_flags, col_48x48);
	w16(a0 + sub2_x_pos, r16(a0 + x_pos));
	w16(a0 + sub2_y_pos, r16(a0 + y_pos));
	w8(a0 + boss_sine_count, 0);
	w8(a0 + Obj55_status, 0);
	w8(a0 + sub2_mapframe, 8);
	a2 = Boss_AnimationArray;
	w8(a2, 5); a2 += 1;
	w8(a2, 0); a2 += 1;
	w8(a2, 1); a2 += 1;
	w8(a2, 0);
	w8(Boss_CollisionRoutine, 0);
}

/* loc_33078: */
void Obj55_Main_Surface(void)
{
	Boss_MoveObject();
	w16(a0 + x_pos, r16(Boss_X_pos));
	Obj55_HoverPos();
	if (r16(Boss_Y_pos) >= 0x290) { /* has boss reached its target position? */
		Obj55_Main_End();
		return;
	}
	w16(Boss_Y_pos, 0x290);
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj55_Main_Wait */
	w16(Boss_Countdown, 0xA8);
	if (btst8(a0 + Obj55_status, 7)) { /* was boss hit? */
		Obj55_Main_End();
		return;
	}
	a2 = Boss_AnimationArray;
	w8(a2, 0x10); a2 += 1;
	w8(a2, 0);
	Obj55_Main_End();
}

/* loc_330BA: */
void Obj55_Main_Wait(void)
{
	if (!btst8(a0 + Obj55_status, 7)) { /* was boss hit? */
		Obj55_HoverPos();
		w16(Boss_Countdown, r16(Boss_Countdown) - 1); /* hover in place for a while */
		if ((s16)r16(Boss_Countdown) >= 0) {
			Obj55_Main_End();
			return;
		}
		a2 = Boss_AnimationArray;
		w8(a2, 5); a2 += 1;
		w8(a2, 0);
	}
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj55_Main_Dive */
	w16(Boss_Y_vel, (u16)-0x40); /* bob up a little before diving */
	Obj55_Main_End();
}

/* loc_330EA: does the hovering effect */
void Obj55_HoverPos(void)
{
	SETB(d0, r8(a0 + boss_sine_count));
	CalcSine();
	SETW(d1, (u16)((s16)W(d1) >> 7));
	SETW(d1, W(d1) + r16(Boss_Y_pos));
	w16(a0 + y_pos, W(d1));
	w8(a0 + boss_sine_count, r8(a0 + boss_sine_count) + 4);
}

/* loc_33104: */
void Obj55_Main_Dive(void)
{
	Boss_MoveObject();
	w16(a0 + y_pos, r16(Boss_Y_pos));
	w16(a0 + x_pos, r16(Boss_X_pos));
	if (btst8(a0 + Obj55_status, 6)) { /* is boss done rising? */
		Obj55_Main_Dive_Part2();
		return;
	}
	if (r16(Boss_Y_pos) >= 0x28C) {
		Obj55_Main_End();
		return;
	}
	w16(Boss_Y_pos, 0x28C);
	w16(Boss_Y_vel, 0x80);
	w8(a0 + Obj55_status, r8(a0 + Obj55_status) | 0x40); /* set diving bit */
	Obj55_Main_End();
}

/* loc_3313C: */
void Obj55_Main_Dive_Part2(void)
{
	if (r16(Boss_Y_pos) >= 0x2D0) { /* has boss reached its target position? */
		w16(Boss_Y_pos, 0x2D0);
		w8(a0 + boss_routine, 0);
		w8(a0 + boss_subtype, r8(a0 + boss_subtype) + 2); /* => Obj55_LaserShooter */
		if (btst8(a0 + Obj55_status, 7)) /* was boss hit? */
			w8(a0 + boss_subtype, r8(a0 + boss_subtype) + 2); /* => Obj55_SpikeChain */
	}
	Obj55_Main_End();
}

/* loc_3315E: */
void Obj55_Main_End(void)
{
	Obj55_HandleHits();
	a1 = Ani_obj55;
	AnimateBoss();
	Obj55_AlignSprites();
	Obj55_DisplayMulti();
}

/* loc_33174: */
void Obj55_HandleHits(void)
{
	Boss_HandleHits();
	if (r8(a0 + boss_invulnerable_time) == 0x1F) {
		a1 = Boss_AnimationArray;
		w8(a1, r8(a1) & 0xF0);
		w8(a1, r8(a1) | 3);
		w8(a0 + Obj55_status, r8(a0 + Obj55_status) | 0x80); /* set boss hit bit */
	}
	/* return_33192: */
	if (fix.ooz_boss_chain_routine) {
		/* If the player defeats Eggman on the exact frame he is fully submerged,
		 * the game will crash due to the spiked chain having its routine set to
		 * 8, which is out-of-bounds for it. */
		if (r8(a0 + boss_routine) >= 8) /* is boss exploding or retreating? */
			w8(a0 + boss_subtype, 2); /* => Obj55_Main */
	}
}

/* loc_33194: */
void Obj55_AlignSprites(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d1, r16(a0 + y_pos));
	w16(a0 + sub2_x_pos, W(d0));
	w16(a0 + sub2_y_pos, W(d1));
}

/* loc_331A6: */
void Obj55_Main_Defeated(void)
{
	w16(Normal_palette_line2 + 2, 0); /* set color to black */
	w16(Boss_Countdown, r16(Boss_Countdown) - 1); /* wait for a while */
	if ((s16)r16(Boss_Countdown) < 0) {
		Obj55_Main_Defeated_Part2();
		return;
	}
	if (r16(Boss_Countdown) >= 0x1E) {
		Obj55_Explode();
		return;
	}
	w8(a0 + mainspr_mapframe, 0xB); /* use defeated animation */
	Obj55_DisplayMulti();
}

/* loc_331C2: */
void Obj55_Explode(void)
{
	Boss_LoadExplosion();
	Obj55_DisplayMulti();
}

/* loc_331CA: */
void Obj55_Main_Defeated_Part2(void)
{
	if (r8(Boss_defeated_flag) == 0) { /* has boss been defeated? */
		PlayLevelMusic();
		LoadPLC_AnimalExplosion();
		w8(Boss_defeated_flag, 1);
	}
	Obj55_ReleaseCamera();
}

/* loc_331DE: */
void Obj55_ReleaseCamera(void)
{
	if (r16(Camera_Max_X_pos) >= 0x2A20) { /* has camera reached its destination? */
		Obj55_ChkDelete();
		return;
	}
	w16(Camera_Max_X_pos, r16(Camera_Max_X_pos) + 2); /* else, move camera some more */
	Obj55_Defeated_Sink();
}

/* loc_331EC: */
void Obj55_ChkDelete(void)
{
	w16(Camera_Max_X_pos, 0x2A20);
	if (r16(a0 + y_pos) >= 0x2D0) { /* has boss reached its target position? */
		DeleteObject(); /* BranchTo_JmpTo62_DeleteObject */
		return;
	}
	Obj55_Defeated_Sink();
}

/* loc_331FA: */
void Obj55_Defeated_Sink(void)
{
	w16(a0 + y_pos, r16(a0 + y_pos) + 1);
	Obj55_AlignSprites();
	Obj55_DisplayMulti();
}

/* loc_3320A: */
void Obj55_LaserShooter(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + boss_routine));
	index = W(d0);
	SETW(d1, r16(Obj55_LaserShooter_Index + EXT16(W(d0))));
	switch (index) {
	case 0: Obj55_LaserShooter_Init(); break;
	case 2: Obj55_LaserShooter_Rise(); break;
	case 4: Obj55_LaserShooter_ChooseTarget(); break;
	case 6: Obj55_LaserShooter_Aim(); break;
	case 8: Obj55_LaserShooter_Lower(); break;
	default: not_yet_fatal("Obj55: boss_routine outside Obj55_LaserShooter_Index");
	}
}

/* loc_33222: */
void Obj55_LaserShooter_Init(void)
{
	w16(Normal_palette_line2 + 2, 0); /* reset palette flash */
	w16(Boss_X_pos, 0x2940);
	bclr8(a0 + render_flags, render_flags_x_flip);
	SETW(d1, r16(MainCharacter + x_pos));
	if (W(d1) >= 0x293A) /* is player left from center? */
		bchg8(a0 + render_flags, render_flags_x_flip);
	w16(Boss_Y_pos, 0x2B0);
	w16(a0 + y_pos, 0x2B0);
	w8(a0 + boss_routine, 2); /* => Obj55_LaserShooter_Rise */
	w8(a0 + collision_flags, col_32x16 | col_hurt);
	w8(a0 + mainspr_mapframe, 5);
	d0 = 7;
	d2 = 7;
	d4 = 0;
	SETW(d5, r16(Boss_Y_pos));
	do { /* initialize chain */
		SETW(d5, W(d5) + 0xF);
		w8(a0 + sub2_mapframe + EXT16(W(d4)), B(d0));
		w16(a0 + sub2_y_pos + EXT16(W(d4)), W(d5));
		SETW(d4, W(d4) + next_subspr);
	} while (dbf(&d2));
	w8(a0 + mainspr_childsprites, 8);
	w16(Boss_Y_vel, (u16)-0x80);
	w8(a0 + Obj55_laser_pos, 0);
	w8(Boss_CollisionRoutine, 1);
}

/* loc_33296: */
void Obj55_LaserShooter_Rise(void)
{
	Boss_MoveObject();
	if (r16(Boss_Y_pos) >= 0x240) { /* has laser shooter reached its destination? */
		Obj55_LaserShooter_End();
		return;
	}
	w16(Boss_Y_pos, 0x240);
	w16(Boss_Y_vel, 0);
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj55_LaserShooter_ChooseTarget */
	w16(Boss_Countdown, 0x80);
	w8(a0 + Obj55_shot_count, 3); /* prepare to shoot 3 lasers */
	Obj55_LaserShooter_End();
}

/* loc_332C6: */
void Obj55_LaserShooter_ChooseTarget(void)
{
	w8(a0 + Obj55_anim_frame_duration, r8(a0 + Obj55_anim_frame_duration) - 1); /* is firing animation finished? */
	if (r8(a0 + Obj55_anim_frame_duration) == 0)
		w8(a0 + mainspr_mapframe, 5); /* reset animation frame to not firing */
	w16(Boss_Countdown, r16(Boss_Countdown) - 1); /* wait for a while */
	if (r16(Boss_Countdown) != 0) {
		Obj55_LaserShooter_End();
		return;
	}
	w8(a0 + Obj55_shot_count, r8(a0 + Obj55_shot_count) - 1); /* decrement number of shots left */
	if ((s8)r8(a0 + Obj55_shot_count) < 0) {
		Obj55_LaserShooter_DoneShooting();
		return;
	}
	RandomNumber();
	do { /* find first valid firing position */
		SETB(d0, B(d0) + 1); /* next position */
		SETW(d0, W(d0) & 3); /* limit to 4 possible values */
	} while (btst8(a0 + Obj55_laser_pos, B(d0) & 7)); /* was a laser already shot in this position? */
	bset8(a0 + Obj55_laser_pos, B(d0) & 7); /* set posion as used */
	SETW(d0, W(d0) + W(d0));
	w16(Boss_Countdown, r16(Obj55_LaserTargets + EXT16(W(d0)))); /* set target positon */
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj55_LaserShooter_Aim */
	Obj55_MoveTowardTarget();
	Obj55_LaserShooter_End();
}

/* loc_3330C: */
void Obj55_LaserShooter_DoneShooting(void)
{
	w16(Boss_Y_vel, 0x80);
	w8(a0 + boss_routine, 8); /* => Obj55_LaserShooter_Lower */
	Obj55_LaserShooter_End();
}

/* loc_33324: */
void Obj55_LaserShooter_Aim(void)
{
	Boss_MoveObject();
	SETW(d0, r16(Boss_Countdown));
	if ((s16)r16(Boss_Y_vel) < 0) { /* is laser shooter moving up? */
		Obj55_LaserShooter_Aim_MovingUp();
		return;
	}
	if (W(d0) < r16(Boss_Y_pos)) { /* has laser shooter reached its destination? */
		Obj55_LaserShooter_Fire();
		return;
	}
	Obj55_LaserShooter_End();
}

/* loc_3333C: */
void Obj55_LaserShooter_Aim_MovingUp(void)
{
	if (W(d0) < r16(Boss_Y_pos)) { /* has laser shooter reached its destination? */
		Obj55_LaserShooter_End();
		return;
	}
	Obj55_LaserShooter_Fire();
}

/* loc_33342: */
void Obj55_LaserShooter_Fire(void)
{
	w16(Boss_Y_vel, 0);
	w8(a0 + Obj55_anim_frame_duration, 8);
	w8(a0 + mainspr_mapframe, 6); /* use firing frame */
	if (!AllocateObject()) {
		Obj55_LaserShooter_End();
		return;
	}
	w8(a1 + id, ObjID_OOZBoss); /* load obj55 */
	w8(a1 + boss_subtype, 8); /* => Obj55_Laser */
	w32(a1 + Obj55_Wave_parent, a0);
	SETB(d0, SndID_LaserBurst);
	PlaySound();
	w8(a0 + boss_routine, 4); /* => Obj55_LaserShooter_ChooseTarget */
	w16(Boss_Countdown, 0x28);
	w16(Boss_Y_vel, (u16)-0x80);
	Obj55_LaserShooter_End();
}

/* loc_33388: */
void Obj55_LaserShooter_Lower(void)
{
	w8(a0 + Obj55_anim_frame_duration, r8(a0 + Obj55_anim_frame_duration) - 1); /* is firing animation finished? */
	if (r8(a0 + Obj55_anim_frame_duration) == 0)
		w8(a0 + mainspr_mapframe, 5); /* reset animation frame to not firing */
	Boss_MoveObject();
	if (r16(Boss_Y_pos) < 0x2B0) { /* has laser shooter reached its destination? */
		Obj55_LaserShooter_End();
		return;
	}
	w16(Boss_Y_pos, 0x2B0);
	w16(Boss_Y_vel, 0);
	w8(a0 + boss_routine, 0);
	w8(a0 + boss_subtype, 2); /* => Obj55_Main_Init */
}

/* loc_333BA: */
void Obj55_LaserShooter_End(void)
{
	Obj55_LaserShooter_FacePlayer();
	Obj55_LaserShooter_Wind();
	Obj55_DisplayMulti();
}

/* loc_333C6: sets the laser shooter's y velocity so that it moves toward its target */
void Obj55_MoveTowardTarget(void)
{
	SETW(d0, r16(Boss_Countdown));
	SETW(d0, W(d0) - r16(Boss_Y_pos));
	if ((s16)W(d0) >= 0) { /* branch, if laser shooter is below target */
		Obj55_LaserShooter_MoveUp();
		return;
	}
	w16(Boss_Y_vel, (u16)-0x80);
}

/* loc_333D8: */
void Obj55_LaserShooter_MoveUp(void)
{
	w16(Boss_Y_vel, 0x80);
}

/* loc_333E0: */
void Obj55_LaserShooter_FacePlayer(void)
{
	bool less;

	SETW(d0, r16(MainCharacter + x_pos));
	less = (s16)W(d0) < (s16)r16(a0 + x_pos); /* blt after sub.w */
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if (less) { /* branch, if player is to the left */
		Obj55_LaserShooter_FaceLeft();
		return;
	}
	less = (s16)W(d0) < 8;
	SETW(d0, W(d0) - 8); /* allow an 8 pixel margin */
	if (less)
		return;
	bset8(a0 + render_flags, render_flags_x_flip);
	/* return_333F6: */
}

/* loc_333F8: */
void Obj55_LaserShooter_FaceLeft(void)
{
	bool greater = (s32)(s16)W(d0) + 8 > 0; /* bgt after addi.w */
	SETW(d0, W(d0) + 8); /* allow an 8 pixel margin */
	if (greater)
		return;
	bclr8(a0 + render_flags, render_flags_x_flip);
}

/* loc_33406: creates the twisting effect */
void Obj55_LaserShooter_Wind(void)
{
	SETW(d5, r16(Boss_X_pos));
	SETW(d6, r16(Boss_Y_pos));
	SETB(d3, r8(a0 + boss_sine_count));
	SETB(d0, B(d3));
	Obj55_LaserShooter_CalcSineRelative();
	w16(a0 + x_pos, W(d1));
	w16(a0 + y_pos, W(d0));
	w8(a0 + boss_sine_count, r8(a0 + boss_sine_count) + 2);
	d2 = 7;
	d4 = 0;
	do {
		SETW(d6, W(d6) + 0xF);
		SETB(d3, B(d3) - 0x10);
		Obj55_LaserShooter_CalcSineRelative();
		w16(a0 + sub2_x_pos + EXT16(W(d4)), W(d1));
		w16(a0 + sub2_y_pos + EXT16(W(d4)), W(d0));
		SETW(d4, W(d4) + next_subspr);
	} while (dbf(&d2));
}

/* loc_33446: */
void Obj55_LaserShooter_CalcSineRelative(void)
{
	SETB(d0, B(d3));
	CalcSine();
	SETW(d1, (u16)((s16)W(d1) >> 4));
	SETW(d1, W(d1) + W(d5));
	SETW(d0, (u16)((s16)W(d0) >> 6));
	SETW(d0, W(d0) + W(d6));
}

/* loc_33456: */
void Obj55_SpikeChain(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + boss_routine));
	index = W(d0);
	SETW(d1, r16(Obj55_SpikeChain_Index + EXT16(W(d0))));
	switch (index) {
	case 0: Obj55_SpikeChain_Init(); break;
	case 2: Obj55_SpikeChain_Main(); break;
	default: not_yet_fatal("Obj55: boss_routine outside Obj55_SpikeChain_Index");
	}
}

/* loc_33468: */
void Obj55_SpikeChain_Init(void)
{
	w16(Normal_palette_line2 + 2, 0); /* reset palette flash */
	w16(Boss_X_pos, 0x28C0);
	bclr8(a0 + render_flags, render_flags_x_flip);
	SETW(d1, r16(MainCharacter + x_pos));
	if (W(d1) >= 0x293A) { /* is player on the left side of the arena? */
		w16(Boss_X_pos, 0x29C0);
		bset8(a0 + render_flags, render_flags_x_flip);
	}
	w16(Boss_Y_pos, 0x2A0);
	w8(a0 + mainspr_mapframe, 2);
	w8(a0 + collision_flags, col_32x16 | col_hurt);
	w8(a0 + boss_routine, r8(a0 + boss_routine) + 2); /* => Obj55_SpikeChain_Main */
	w8(a0 + mainspr_width, 256 / 2);
	w8(a0 + boss_sine_count, 0);
	d0 = 7;
	d1 = 7;
	d2 = 0;
	do {
		w8(a0 + sub2_mapframe + EXT16(W(d2)), B(d1));
		SETW(d2, W(d2) + next_subspr);
	} while (dbf(&d0));
	w8(a0 + mainspr_childsprites, 8);
	w8(Boss_CollisionRoutine, 2);
}

/* loc_334CC: */
void Obj55_SpikeChain_Main(void)
{
	Obj55_SpikeChain_Move();
	if (r8(a0 + boss_sine_count) < 0xFE) { /* has chain reached a certain angle? */
		Obj55_SpikeChain_End();
		return;
	}
	w8(a0 + boss_routine, 0);
	w8(a0 + boss_subtype, 4); /* => Obj55_LaserShooter_Init */
}

/* loc_334E6: */
void Obj55_SpikeChain_End(void)
{
	Obj55_SpikeChain_SetAnimFrame();
	Obj55_DisplayMulti();
}

/* loc_334EE: */
void Obj55_SpikeChain_Move(void)
{
	SETB(d0, r8(a0 + boss_sine_count));
	SETB(d0, B(d0) + 0x40);
	SETB(d3, B(d0));
	Obj55_SpikeChain_Rotate();
	w16(a0 + x_pos, W(d1));
	w16(a0 + y_pos, W(d0));
	w8(a0 + boss_sine_count, r8(a0 + boss_sine_count) + 1);
	d2 = 7;
	d4 = 0;
	do {
		SETB(d3, B(d3) - 6);
		Obj55_SpikeChain_Rotate();
		w16(a0 + sub2_x_pos + EXT16(W(d4)), W(d1));
		w16(a0 + sub2_y_pos + EXT16(W(d4)), W(d0));
		SETW(d4, W(d4) + next_subspr);
	} while (dbf(&d2));
}

/* loc_33526: */
void Obj55_SpikeChain_Rotate(void)
{
	SETB(d0, B(d3));
	CalcSine();
	d1 = (u32)((s32)(s16)W(d1) * 0x68);
	d1 = (u32)((s32)d1 >> 8);
	if (!btst8(a0 + render_flags, render_flags_x_flip))
		SETW(d1, -W(d1));
	SETW(d1, W(d1) + r16(Boss_X_pos));
	d0 = (u32)((s32)(s16)W(d0) * 0x68);
	d0 = (u32)((s32)d0 >> 8);
	SETW(d0, W(d0) + r16(Boss_Y_pos));
}

/* loc_3354C: */
void Obj55_SpikeChain_SetAnimFrame(void)
{
	SETB(d0, r8(a0 + boss_sine_count));
	d1 = 0x15;
	if (B(d0) >= 0x52) {
		d1 = 3;
		if (B(d0) >= 0x6B) {
			d1 = 2;
			if (B(d0) >= (u8)-0x6E)
				d1 = 4;
		}
	}
	w8(a0 + mainspr_mapframe, B(d1));
}

/* loc_33570: */
void Obj55_Laser(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d0, r16(Obj55_Laser_Index + EXT16(W(d0))));
	switch (index) {
	case 0: Obj55_Laser_Init(); break;
	case 2: Obj55_Laser_Main(); break;
	case 4: Obj55_Wave(); break;
	case 6: DeleteObject(); break; /* BranchTo2_JmpTo62_DeleteObject */
	default: not_yet_fatal("Obj55: routine_secondary outside Obj55_Laser_Index");
	}
}

/* loc_33586: */
void Obj55_Laser_Init(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj55_Laser_Main */
	w32(a0 + mappings, Obj55_MapUnc_33756);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_OOZBoss, 0, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	a1 = r32(a0 + Obj55_Wave_parent); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w8(a0 + mapping_frame, 0xC);
	SETW(d0, (u16)-0x20);
	w16(a0 + x_vel, (u16)-0x400);
	if (btst8(a1 + render_flags, render_flags_x_flip)) {
		SETW(d0, -W(d0));
		w16(a0 + x_vel, (u16)-r16(a0 + x_vel));
	}
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	w8(a0 + collision_flags, col_32x4 | col_hurt);
}

/* loc_335DE: */
void Obj55_Laser_Main(void)
{
	Obj55_Laser_ChkGround();
	ObjectMove();
	if (r16(a0 + x_pos) < 0x2870) { /* has laser moved off screen going left? */
		DeleteObject();
		return;
	}
	if (r16(a0 + x_pos) >= 0x2A10) { /* has laser moved off screen going right? */
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* loc_335FE: checks if laser hit the ground */
void Obj55_Laser_ChkGround(void)
{
	if (r16(a0 + y_pos) < 0x250) /* is laser on ground level? */
		return;
	if ((s16)r16(a0 + x_vel) < 0) { /* is laser moving left? */
		Obj55_Laser_ChkGroundLeft();
		return;
	}
	SETW(d0, r16(a0 + x_pos));
	if (W(d0) >= 0x2980)
		return;
	if (W(d0) < 0x297C)
		return;
	SETW(d1, 0x2988); /* wave's start position */
	Obj55_Laser_CreateWave();
}

/* loc_33628: */
void Obj55_Laser_ChkGroundLeft(void)
{
	SETW(d0, r16(a0 + x_pos));
	if (W(d0) < 0x2900)
		return;
	if (W(d0) >= 0x2904)
		return;
	SETW(d1, 0x28F8); /* wave's start position */
	Obj55_Laser_CreateWave();
}

/* loc_33640: */
void Obj55_Laser_CreateWave(void)
{
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_OOZBoss); /* load obj55 */
	w8(a1 + boss_subtype, 8);
	w8(a1 + routine_secondary, 4); /* => Obj55_Wave */
	w8(a1 + collision_flags, col_16x16 | col_hurt);
	w8(a1 + anim, 2);
	w8(a1 + mapping_frame, 0xD);
	w16(a1 + y_vel, 0);
	w32(a1 + mappings, Obj55_MapUnc_33756);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_OOZBoss, 0, 0));
	Adjust2PArtPointer(); /* JmpTo63_Adjust2PArtPointer (on a0, as the original) */
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
	w8(a1 + priority, 2);
	w16(a1 + Obj55_Wave_delay, 5);
	w8(a1 + Obj55_Wave_count, 7);
	w16(a1 + x_vel, r16(a0 + x_vel));
	w16(a1 + x_pos, W(d1));
	w16(a1 + y_pos, 0x250);
	SETB(d0, SndID_LaserFloor);
	PlaySound();
	/* return_336B0: */
}

/* loc_336B2: */
void Obj55_Wave(void)
{
	w16(a0 + Obj55_Wave_delay, r16(a0 + Obj55_Wave_delay) - 1);
	if ((s16)r16(a0 + Obj55_Wave_delay) >= 0)
		goto Obj55_Wave_End;
	w16(a0 + Obj55_Wave_delay, 0xC7);
	w8(a0 + Obj55_Wave_count, r8(a0 + Obj55_Wave_count) - 1);
	if ((s8)r8(a0 + Obj55_Wave_count) < 0)
		goto Obj55_Wave_End;
	if (!AllocateObjectAfterCurrent())
		goto Obj55_Wave_End;
	d0 = 0;
	SETW(d1, bytesToLcnt(object_size));
	do { /* make new object a copy of this one */
		w32(a1 + EXT16(W(d0)), r32(a0 + EXT16(W(d0))));
		SETW(d0, W(d0) + 4);
	} while (dbf(&d1));
	if (object_size & 3)
		w16(a1 + EXT16(W(d0)), r16(a0 + EXT16(W(d0))));
	w16(a1 + Obj55_Wave_delay, 5);
	w16(a1 + anim, (2 << 8) | (0 << 0));
	SETW(d0, 0x10); /* place new wave object 16 pixels next to current one */
	if ((s16)r16(a1 + x_vel) < 0) /* is object going left? */
		SETW(d0, -W(d0)); /* flip offset */
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0)); /* set position */
	SETB(d0, SndID_LaserFloor);
	PlaySound();

Obj55_Wave_End:
	a1 = Ani_obj55;
	AnimateSprite();
	MarkObjGone();
}

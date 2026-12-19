/*
 * Special stage: Sonic, Tails, Tails' tails and their shadows.
 * s2.asm: Obj09 .. SSAnglePos, Obj63, Obj10 .. LoadSSTailsDynPLC, Obj88,
 * LoadSSTailsTailsDynPLC.
 */
#include "s2.h"

/* FIX: ss_ctrl_record_clear - Taking control of Tails in a special stage does not clear the recorded controller buffer, because the pointer is never advanced */

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

static bool btst(u32 address, int bit)
{
	return (r8(address) >> bit) & 1;
}

/* returns the previous state of the bit, as the Z flag does (inverted) */
static bool bset(u32 address, int bit)
{
	u8 value = r8(address);
	w8(address, value | (1 << bit));
	return (value >> bit) & 1;
}

static void bclr(u32 address, int bit)
{
	w8(address, r8(address) & ~(1 << bit));
}

static void bchg(u32 address, int bit)
{
	w8(address, r8(address) ^ (1 << bit));
}

/* divu.w: 32-bit by 16-bit, remainder in the high word. On overflow the
 * register is left alone. (A zero divisor would trap on the 68000; here it
 * also leaves the register alone.) */
static void divu_w(u32 *reg, u16 divisor)
{
	if (divisor == 0)
		return;
	u32 quotient = *reg / divisor;
	if (quotient > 0xFFFF)
		return;
	*reg = ((*reg % divisor) << 16) | quotient;
}

#define MULS(reg, value) ((reg) = (u32)((s32)(s16)W(reg) * (s16)(value)))

void loc_33908(void);
void Obj09_Init(void);
void Obj09_MdNormal(void);
void Obj09_Hurt(void);
void SSHurt_Animation(void);
void LoadSSSonicDynPLC(void);
void LoadSSPlayerDynPLC(void);
void SSSonic_Jump(void);
void SSPlayer_Jump(void);
void Obj09_MdJump(void);
void Obj09_MdAir(void);
void SSObjectMoveAndFall(void);
void SSPlayer_ChgJumpDir(void);
void SSPlayer_JumpAngle(void);
void SSPlayer_JumpAngle_above_screen(void);
void loc_33D02(void);
void SSPlayer_DoLevelCollision(void);
void SSPlayer_Collision(void);
void SSPlayerSwapPositions(void);
void SSPlayer_SetAnimation(void);
void SSPlayer_Animate(void);
void SSPlayer_Move(void);
void SSPlayer_Traction(void);
void SSObjectMove(void);
void SSAnglePos(void);
void loc_340CC(void);
void loc_341BA(void);
void Obj10_Init(void);
void Obj10_MdNormal(void);
void Obj10_Hurt(void);
void SSTailsCPU_Control(void);
void LoadSSTailsDynPLC(void);
void Obj10_MdJump(void);
void Obj10_MdAir(void);
void LoadSSTailsTailsDynPLC(void);

/* ----------------------------------------------------------------------------
 * Object 09 - Sonic in Special Stage
 * ---------------------------------------------------------------------------- */
/* Sprite_338EC: */
void Obj09(void)
{
	loc_33908();
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj09_Index + W(d0)));
	switch (W(d0)) {
	case 0: Obj09_Init(); break;
	case 2: Obj09_MdNormal(); break;
	case 4: Obj09_MdJump(); break;
	case 8: Obj09_MdAir(); break;
	default: not_yet_fatal("Obj09: invalid routine"); break; /* 6 - invalid */
	}
}

void loc_33908(void)
{
	a1 = SS_Ctrl_Record_Buf_End;

	d0 = (u32)(bytesToWcnt(SS_Ctrl_Record_Buf_End - SS_Ctrl_Record_Buf) - 1);
	do {
		u16 value = r16(a1 - 4);
		a1 -= 2;
		w16(a1, value);
	} while (dbf(&d0));

	a1 -= 2;
	w16(a1, r16(Ctrl_1_Logical));
}

/* loc_3391C: */
void Obj09_Init(void)
{
	w8(a0 + routine, 2);
	d0 = 0;
	w32(a0 + ss_x_pos, d0);
	SETW(d1, 0x80);
	w16(a0 + ss_y_pos, W(d1));
	w16(a0 + ss_y_sub, W(d0));
	SETW(d0, W(d0) + r16(SS_Offset_X));
	w16(a0 + x_pos, W(d0));
	SETW(d1, W(d1) + r16(SS_Offset_Y));
	w16(a0 + y_pos, W(d1));
	w8(a0 + y_radius, 28 / 2);
	w8(a0 + x_radius, 14 / 2);
	w32(a0 + mappings, Obj09_MapUnc_34212);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialSonic, 1, 0));
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 3);
	w16(a0 + ss_z_pos, 0x6E);
	w8(SS_Swap_Positions_Flag, 0);
	w16(a0 + ss_init_flip_timer, 0x400);
	w8(a0 + angle, 0x40);
	w8(Sonic_LastLoadedDPLC, 1);
	w8(a0 + ss_slide_timer, 0);
	bclr(a0 + status, status_player_ss_slowing);
	w8(a0 + collision_property, 0);
	w8(a0 + ss_dplc_timer, 0);
	a1 = SpecialStageShadow_Sonic;
	w8(a1 + id, ObjID_SSShadow); /* load obj63 (shadow) at $FFFFB140 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) + 0x18);
	w32(a1 + mappings, Obj63_MapUnc_34492);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialFlatShadow, 3, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 4);
	w32(a1 + ss_parent, a0);
	LoadSSSonicDynPLC();
}

void Obj09_MdNormal(void)
{
	if (r8(a0 + routine_secondary) != 0) {
		Obj09_Hurt();
		return;
	}
	a2 = Ctrl_1_Held_Logical;
	SSPlayer_Move();
	SSPlayer_Traction();
	SSPlayerSwapPositions();
	SSObjectMove();
	SSAnglePos();
	SSSonic_Jump();
	SSPlayer_SetAnimation();
	a1 = off_341E4;
	SSPlayer_Animate();
	SSPlayer_Collision();
	LoadSSSonicDynPLC();
}

void Obj09_Hurt(void)
{
	SSHurt_Animation();
	SSPlayerSwapPositions();
	SSObjectMove();
	SSAnglePos();
	LoadSSSonicDynPLC();
}

void SSHurt_Animation(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + ss_hurt_timer));
	SETB(d0, B(d0) + 8);
	w8(a0 + ss_hurt_timer, B(d0));
	if (B(d0) == 0) {
		w8(a0 + routine_secondary, 0);
		w8(a0 + ss_dplc_timer, 0x1E);
	}
	SETB(d0, B(d0) + r8(a0 + angle));
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	SETB(d0, B(d0) - 0x10);
	SETB(d0, B(d0) >> 5);
	SETW(d0, W(d0) + W(d0));
	w8(a0 + mapping_frame, r8(byte_33A92 + EXT16(W(d0))));
	SETB(d0, r8(byte_33A92 + 1 + EXT16(W(d0))));
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d0));
	SETB(d0, r8(a0 + ss_hurt_timer));
	SETB(d0, B(d0) - 8);
	if (B(d0) != 0)
		return;
	w8(a0 + collision_property, B(d0));
	if (a0 == MainCharacter) {
		if (r16(Ring_count) == 0)
			return;
	} else {
		if (r16(Ring_count_2P) == 0)
			return;
	}
	if (!SSAllocateObject())
		return;
	w32(a1 + ss_parent, a0);
	w8(a1 + id, ObjID_SSRingSpill); /* load obj5B */
}

void LoadSSSonicDynPLC(void)
{
	SETB(d0, r8(a0 + ss_dplc_timer));
	if (B(d0) != 0) {
		SETB(d0, B(d0) - 1);
		w8(a0 + ss_dplc_timer, B(d0));
		SETB(d0, B(d0) & 1);
		if (B(d0) != 0)
			return;
	}
	DisplaySprite();
	a3 = dword_33AA2;
	a4 = Sonic_LastLoadedDPLC;
	SETW(d4, tiles_to_bytes(ArtTile_ArtNem_SpecialSonic));
	d1 = 0;
	LoadSSPlayerDynPLC();
}

void LoadSSPlayerDynPLC(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + mapping_frame));
	if (B(d0) == r8(a4))
		return;
	w8(a4, B(d0));
	d6 = 0;
	if ((s8)B(d0) < 4)
		goto loc_33AFE;
	SETW(d6, W(d6) + 4);
	if ((s8)B(d0) < 0xC)
		goto loc_33AFE;
	SETW(d6, W(d6) + 4);
	if ((s8)B(d0) < 0x10)
		goto loc_33AFE;
	SETB(d6, B(d6) + 4);

loc_33AFE:
	d6 = r32(a3 + EXT16(W(d6)));
	SETW(d0, W(d0) + W(d1));
	SETW(d0, W(d0) + W(d0));
	a2 = Obj09_MapRUnc_345FA;
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d5, W(d5) - 1);
	if (W(d5) & 0x8000)
		return;

	/* SSPLC_ReadEntry: */
	do {
		d1 = 0;
		SETW(d1, r16(a2));
		a2 += 2;
		SETW(d3, W(d1));
		SETW(d3, W(d3) >> 8);
		SETW(d3, W(d3) & 0xF0);
		SETW(d3, W(d3) + 0x10);
		SETW(d1, W(d1) & 0xFFF);
		SETW(d1, W(d1) << 1);
		d1 += d6;
		SETW(d2, W(d4));
		SETW(d4, W(d4) + W(d3));
		SETW(d4, W(d4) + W(d3));
		QueueDMATransfer();
	} while (dbf(&d5));
}

void SSSonic_Jump(void)
{
	a2 = Ctrl_1_Press_Logical;
	SSPlayer_Jump();
}

void SSPlayer_Jump(void)
{
	SETB(d0, r8(a2));
	SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask));
	if (B(d0) == 0)
		return;
	SETW(d2, 0x780);
	d0 = 0;
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) + 0x80);
	CalcSine();
	MULS(d1, W(d2));
	d1 = (u32)((s32)d1 >> 8);
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d1));
	MULS(d0, W(d2));
	d0 = (u32)((s32)d0 >> 7);
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d0));
	bset(a0 + status, status_player_ss_jumping);
	w8(a0 + routine, 4);
	w8(a0 + anim, 3);
	d0 = 0;
	w8(a0 + anim_frame_duration, B(d0));
	w8(a0 + anim_frame, B(d0));
	w8(a0 + collision_property, B(d0));
	if (r8(SS_2p_Flag) != 0)
		goto loc_33B9E;
	if (r16(Player_mode) != 0)
		goto loc_33BA2;

loc_33B9E:
	w8(SS_Swap_Positions_Flag, ~r8(SS_Swap_Positions_Flag));

loc_33BA2:
	SETW(d0, SndID_Jump);
	PlaySound();
}

void Obj09_MdJump(void)
{
	a2 = Ctrl_1_Held_Logical;
	SSPlayer_ChgJumpDir();
	SSObjectMoveAndFall();
	SSPlayer_JumpAngle();
	SSPlayer_DoLevelCollision();
	SSPlayerSwapPositions();
	SSAnglePos();
	a1 = off_341E4;
	SSPlayer_Animate();
	LoadSSSonicDynPLC();
}

void Obj09_MdAir(void)
{
	a2 = Ctrl_1_Held_Logical;
	SSPlayer_ChgJumpDir();
	SSObjectMoveAndFall();
	SSPlayer_JumpAngle();
	SSPlayer_DoLevelCollision();
	SSPlayerSwapPositions();
	SSAnglePos();
	SSPlayer_SetAnimation();
	a1 = off_341E4;
	SSPlayer_Animate();
	LoadSSSonicDynPLC();
}

void SSObjectMoveAndFall(void)
{
	d2 = r32(a0 + ss_x_pos);
	d3 = r32(a0 + ss_y_pos);
	SETW(d0, r16(a0 + x_vel));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 8;
	d2 += d0;
	SETW(d0, r16(a0 + y_vel));
	w16(a0 + y_vel, r16(a0 + y_vel) + 0xA8); /* Apply gravity */
	d0 = (u32)EXT16(W(d0));
	d0 <<= 8;
	d3 += d0;
	w32(a0 + ss_x_pos, d2);
	w32(a0 + ss_y_pos, d3);
}

void SSPlayer_ChgJumpDir(void)
{
	SETB(d0, r8(a2));
	if (B(d0) & (1 << button_left)) {
		w16(a0 + x_vel, r16(a0 + x_vel) - 0x40);
		return;
	}
	if (B(d0) & (1 << button_right)) {
		w16(a0 + x_vel, r16(a0 + x_vel) + 0x40);
		return;
	}
}

void SSPlayer_JumpAngle(void)
{
	d2 = 0;
	d3 = 0;
	SETW(d2, r16(a0 + ss_y_pos));
	if (W(d2) & 0x8000) {
		SSPlayer_JumpAngle_above_screen();
		return;
	}
	SETW(d3, r16(a0 + ss_x_pos));
	if (W(d3) & 0x8000) {
		SETW(d3, -W(d3));
		if (W(d3) >= W(d2)) {
			d2 <<= 5;
			divu_w(&d2, W(d3));
			SETW(d2, W(d2) - 0x80);
			SETW(d2, -W(d2));
			w8(a0 + angle, B(d2));
			return;
		}
		d3 <<= 5;
		divu_w(&d3, W(d2));
		SETW(d3, W(d3) + 0x40);
		w8(a0 + angle, B(d3));
		return;
	}
	if (W(d3) < W(d2)) {
		d3 <<= 5;
		divu_w(&d3, W(d2));
		SETW(d3, W(d3) - 0x40);
		SETW(d3, -W(d3));
		w8(a0 + angle, B(d3));
		return;
	}
	if (W(d3) == W(d2) && W(d3) == 0) {
		w8(a0 + angle, 0x40);
		return;
	}
	d2 <<= 5;
	divu_w(&d2, W(d3));
	w8(a0 + angle, B(d2));
}

void SSPlayer_JumpAngle_above_screen(void)
{
	SETW(d2, -W(d2));
	SETW(d3, r16(a0 + ss_x_pos));
	if (W(d3) & 0x8000) {
		SETW(d3, -W(d3));
		if (W(d3) < W(d2)) {
			d3 <<= 5;
			divu_w(&d3, W(d2));
			SETW(d3, W(d3) - 0xC0);
			SETW(d3, -W(d3));
			w8(a0 + angle, B(d3));
			return;
		}
		d2 <<= 5;
		divu_w(&d2, W(d3));
		SETW(d2, W(d2) + 0x80);
		w8(a0 + angle, B(d2));
		return;
	}
	if (W(d3) >= W(d2)) {
		d2 <<= 5;
		divu_w(&d2, W(d3));
		SETW(d2, W(d2) - 0x100);
		SETW(d2, -W(d2));
		w8(a0 + angle, B(d2));
		return;
	}
	d3 <<= 5;
	divu_w(&d3, W(d2));
	SETW(d3, W(d3) + 0xC0);
	w8(a0 + angle, B(d3));
}

void loc_33D02(void)
{
	d6 = 0;
	d0 = 0;
	SETW(d0, r16(a1 + ss_x_pos));
	if (W(d0) & 0x8000) {
		SETB(d6, 0xFF);
		SETW(d0, -W(d0));
	}

	/* loc_33D10: */
	d0 <<= 7;
	divu_w(&d0, r16(a1 + ss_z_pos));
	SETB(d0, r8(byte_33D32 + EXT16(W(d0))));
	if (B(d6) == 0) {
		SETB(d0, B(d0) - 0x80);
		SETB(d0, -B(d0));
	}

	/* loc_33D24: */
	if (r16(a1 + ss_y_pos) & 0x8000)
		SETB(d0, -B(d0));

	/* loc_33D2C: */
	w8(a0 + angle, B(d0));
}

void SSPlayer_DoLevelCollision(void)
{
	SETW(d0, r16(a0 + ss_y_pos));
	if ((s16)W(d0) <= 0)
		return;
	MULS(d0, W(d0));
	SETW(d1, r16(a0 + ss_x_pos));
	MULS(d1, W(d1));
	SETW(d0, W(d0) + W(d1));
	SETW(d1, r16(a0 + ss_z_pos));
	d1 = (u32)W(d1) * (u32)W(d1);
	if (d0 < d1)
		return;
	w8(a0 + routine, 2);
	bclr(a0 + status, status_player_ss_jumping);
	d0 = 0;
	w16(a0 + x_vel, W(d0));
	w16(a0 + y_vel, W(d0));
	w16(a0 + inertia, W(d0)); /* This makes player stop on ground */
	w8(a0 + ss_slide_timer, B(d0));
	bset(a0 + status, status_player_ss_slowing);
	SSObjectMove();
	SSAnglePos();
}

void SSPlayer_Collision(void)
{
	if (r8(a0 + collision_property) == 0)
		return;
	w8(a0 + collision_property, 0);
	if (r8(a0 + ss_dplc_timer) != 0)
		return;
	w8(a0 + inertia, 0); /* clears only high byte, leaving a bit of speed */
	if (a0 == MainCharacter) {
		w8(SS_Swap_Positions_Flag, 0xFF);
		if (r16(Ring_count) == 0)
			goto loc_33E38;
	} else {
		w8(SS_Swap_Positions_Flag, 0);
		if (r16(Ring_count_2P) == 0)
			goto loc_33E38;
	}
	SETW(d0, SndID_RingSpill);
	PlaySound();

loc_33E38:
	w8(a0 + routine_secondary, 2); /* hurt state */
	w8(a0 + ss_hurt_timer, 0);
}

void SSPlayerSwapPositions(void)
{
	if (r16(Player_mode) != 0)
		return;
	SETW(d0, r16(a0 + ss_z_pos));
	if (a0 != MainCharacter)
		goto loc_33E5E;
	if (r8(SS_Swap_Positions_Flag) == 0)
		goto loc_33E6E;
	goto loc_33E64;

loc_33E5E:
	if (r8(SS_Swap_Positions_Flag) != 0)
		goto loc_33E6E;

loc_33E64:
	if (W(d0) == 0x80)
		return;
	SETW(d0, W(d0) + 1);
	goto loc_33E76;

loc_33E6E:
	if (W(d0) == 0x6E)
		return;
	SETW(d0, W(d0) - 1);

loc_33E76:
	w16(a0 + ss_z_pos, W(d0));
	if (W(d0) >= 0x77)
		goto loc_33E88;
	w8(a0 + priority, 3);
	return;

loc_33E88:
	w8(a0 + priority, 2);
}

void SSPlayer_SetAnimation(void)
{
	if (btst(a0 + status, status_player_ss_jumping)) {
		w8(a0 + anim, 3);
		w8(a0 + status, r8(a0 + status) & (u8)~(1 << status_player_ss_x_flip | 1 << status_player_ss_y_flip));
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) - 0x10);
	SETB(d0, B(d0) >> 5);
	SETB(d1, B(d0));
	SETW(d0, W(d0) + W(d0));
	SETB(d2, r8(byte_33E90 + EXT16(W(d0))));
	if (B(d2) == r8(a0 + anim)) {
		if (B(d1) == r8(a0 + ss_last_angle_index))
			return;
	}
	w8(a0 + ss_last_angle_index, B(d1));
	w8(a0 + anim, B(d2));
	SETB(d0, r8(byte_33E90 + 1 + EXT16(W(d0))));
	w8(a0 + status, r8(a0 + status) & (u8)~(1 << status_player_ss_x_flip | 1 << status_player_ss_y_flip));
	w8(a0 + status, r8(a0 + status) | B(d0));
	if (B(d1) == 1)
		goto loc_33EF8;
	if (B(d1) != 5)
		return;

loc_33EF8:
	w16(a0 + ss_init_flip_timer, 0x400);
}

void SSPlayer_Animate(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + anim));
	if (B(d0) != r8(a0 + prev_anim)) {
		w8(a0 + anim_frame, 0);
		w8(a0 + prev_anim, B(d0));
		w8(a0 + anim_frame_duration, 0);
	}

	/* SSAnim_Do: */
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if (!(r8(a0 + anim_frame_duration) & 0x80))
		return; /* SSAnim_Delay */
	SETW(d0, W(d0) + W(d0));
	a1 += EXT16(r16(a1 + EXT16(W(d0))));
	SETB(d0, r8(SS_player_anim_frame_timer));
	SETB(d0, B(d0) >> 1);
	w8(a0 + anim_frame_duration, B(d0));
	if (r8(a0 + anim) == 0) {
		s8 timer = (s8)r8(a0 + ss_flip_timer);
		w8(a0 + ss_flip_timer, (u8)timer - 1);
		if (!(timer > 1)) { /* bgt after the subtraction */
			bchg(a0 + status, status_player_ss_x_flip);
			bchg(a0 + render_flags, render_flags_x_flip);
			w8(a0 + ss_flip_timer, r8(a0 + ss_init_flip_timer));
		}
	}
	d1 = 0;
	SETB(d1, r8(a0 + anim_frame));
	SETB(d0, r8(a1 + 1 + EXT16(W(d1))));
	if (B(d0) & 0x80) {
		w8(a0 + anim_frame, 0);
		SETB(d0, r8(a1 + 1));
	}
	SETB(d0, B(d0) & 0x7F);
	w8(a0 + mapping_frame, B(d0));
	SETB(d1, r8(a0 + status));
	SETB(d1, B(d1) & (1 << status_player_ss_x_flip | 1 << status_player_ss_y_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d1));
	w8(a0 + anim_frame, r8(a0 + anim_frame) + 1);
}

void SSPlayer_Move(void)
{
	SETW(d2, r16(a0 + inertia));
	SETB(d0, r8(a2));
	if (B(d0) & (1 << button_left))
		goto SSPlayer_MoveLeft;
	if (B(d0) & (1 << button_right))
		goto SSPlayer_MoveRight;
	if (!bset(a0 + status, status_player_ss_slowing))
		w8(a0 + ss_slide_timer, 0x1E);
	SETB(d0, r8(a0 + angle));
	if (B(d0) & 0x80)
		goto other;
	SETB(d0, B(d0) - 0x38);
	if (B(d0) >= 0x10)
		goto other;
	SETW(d1, W(d2));
	SETW(d1, (s16)W(d1) >> 3);
	SETW(d2, W(d2) - W(d1));
	goto store;
other:
	SETW(d1, W(d2));
	SETW(d1, (s16)W(d1) >> 3);
	SETW(d2, W(d2) - W(d1));
store:
	w16(a0 + inertia, W(d2));
	SETB(d0, r8(a0 + ss_slide_timer));
	if (B(d0) != 0) {
		SETB(d0, B(d0) - 1);
		w8(a0 + ss_slide_timer, B(d0));
	}
	return;

SSPlayer_MoveLeft:
	SETW(d2, W(d2) + 0x60);
	if ((s16)W(d2) > 0x600)
		SETW(d2, 0x600);
	goto set;

SSPlayer_MoveRight:
	SETW(d2, W(d2) - 0x60);
	if ((s16)W(d2) < -0x600)
		SETW(d2, (u16)-0x600);
set:
	w16(a0 + inertia, W(d2));
	bclr(a0 + status, status_player_ss_slowing);
	w8(a0 + ss_slide_timer, 0);
}

void SSPlayer_Traction(void)
{
	if (r8(a0 + ss_slide_timer) == 0) {
		SETB(d0, r8(a0 + angle));
		CalcSine();
		MULS(d1, 0x50);
		d1 = (u32)((s32)d1 >> 8);
		w16(a0 + inertia, r16(a0 + inertia) + W(d1));
	}
	SETB(d0, r8(a0 + angle));
	if (!(B(d0) & 0x80))
		return;
	SETB(d0, B(d0) + 4);
	if (B(d0) < (u8)-0x78)
		return;
	/* mvabs.w inertia(a0),d0 */
	SETW(d0, r16(a0 + inertia));
	if (W(d0) & 0x8000)
		SETW(d0, -W(d0));
	if (W(d0) >= 0x100)
		return;
	w8(a0 + routine, 8);
}

void SSObjectMove(void)
{
	d0 = 0;
	d1 = 0;
	SETW(d2, r16(a0 + inertia));
	if (W(d2) & 0x8000) {
		SETW(d2, -W(d2));
		SETW(d2, W(d2) >> 8);
		w8(a0 + angle, r8(a0 + angle) - B(d2));
	} else {
		SETW(d2, W(d2) >> 8);
		w8(a0 + angle, r8(a0 + angle) + B(d2));
	}
	SETB(d0, r8(a0 + angle));
	CalcSine();
	MULS(d1, r16(a0 + ss_z_pos));
	d1 = (u32)((s32)d1 >> 8);
	w16(a0 + ss_x_pos, W(d1));
	MULS(d0, r16(a0 + ss_z_pos));
	d0 = (u32)((s32)d0 >> 8);
	w16(a0 + ss_y_pos, W(d0));
}

void SSAnglePos(void)
{
	SETW(d0, r16(a0 + ss_x_pos));
	MULS(d0, 0xCC);
	d0 = (u32)((s32)d0 >> 8);
	SETW(d0, W(d0) + r16(SS_Offset_X));
	w16(a0 + x_pos, W(d0));
	SETW(d0, r16(a0 + ss_y_pos));
	SETW(d0, W(d0) + r16(SS_Offset_Y));
	w16(a0 + y_pos, W(d0));
}

/* ----------------------------------------------------------------------------
 * Object 63 - Character shadow from Special Stage
 * ---------------------------------------------------------------------------- */
/* Sprite_340A4: */
void Obj63(void)
{
	a1 = r32(a0 + ss_parent); /* a1=object */
	if (a1 == MainCharacter) {
		a1 = MainCharacter; /* a1=character */
		loc_340CC();
		DisplaySprite();
		return;
	}

	/* loc_340BC: */
	a1 = Sidekick; /* a1=object */
	loc_340CC();
	loc_341BA();
	DisplaySprite();
}

void loc_340CC(void)
{
	if (r8(a1 + routine) == 2)
		goto loc_34108;
	loc_33D02();
	SETB(d0, r8(a0 + angle));
	CalcSine();
	MULS(d1, r16(a1 + ss_z_pos));
	MULS(d1, 0xCC);
	SWAP(d1);
	SETW(d1, W(d1) + r16(SS_Offset_X));
	w16(a0 + x_pos, W(d1));
	MULS(d0, r16(a1 + ss_z_pos));
	d0 = (u32)((s32)d0 >> 8);
	SETW(d0, W(d0) + r16(SS_Offset_Y));
	w16(a0 + y_pos, W(d0));
	goto loc_3411A;

loc_34108:
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w8(a0 + angle, r8(a1 + angle));

loc_3411A:
	d0 = 0;
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) - 0x10);
	SETB(d0, B(d0) >> 5);
	SETB(d1, B(d0));
	SETW(d0, W(d0) << 3);
	a2 = word_3417A;
	a2 += EXT16(W(d0));
	w16(a0 + art_tile, r16(a2));
	a2 += 2;
	SETW(d0, r16(a2));
	a2 += 2;
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	SETW(d0, r16(a2));
	a2 += 2;
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
	w8(a0 + mapping_frame, r8(a2));
	a2 += 1;
	SETB(d0, r8(a0 + render_flags));
	SETB(d0, B(d0) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	SETB(d0, B(d0) | r8(a2));
	a2 += 1;
	w8(a0 + render_flags, B(d0));
	if (!(r8(a0 + angle) & 0x80))
		return;
	if (B(d1) == 3)
		goto loc_34164;
	if (B(d1) != 7)
		goto loc_3416A;

loc_34164:
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 3);

loc_3416A:
	SETW(d1, r16(SS_Offset_Y));
	SETW(d1, W(d1) - r16(a0 + y_pos));
	SETW(d1, W(d1) + W(d1));
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
}

void loc_341BA(void)
{
	if (r8(a1 + anim) != 1)
		return;
	SETB(d1, r8(a1 + status));
	SETW(d1, W(d1) & (1 << status_npc_x_flip | 1 << status_npc_y_flip));
	if (B(d1) >= 1 << status_npc_y_flip)
		return;
	SETB(d0, r8(byte_341E2 + EXT16(W(d1))));
	SETW(d0, EXT8(B(d0)));
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	w16(a0 + y_pos, r16(a0 + y_pos) - 4);
}

/* ----------------------------------------------------------------------------
 * Object 10 - Tails in Special Stage
 * ---------------------------------------------------------------------------- */
/* Sprite_347EC: */
void Obj10(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj10_Index + W(d0)));
	switch (W(d0)) {
	case 0: Obj10_Init(); break;
	case 2: Obj10_MdNormal(); break;
	case 4: Obj10_MdJump(); break;
	case 8: Obj10_MdAir(); break;
	default: not_yet_fatal("Obj10: invalid routine"); break; /* 3 - invalid */
	}
}

/* loc_34804: */
void Obj10_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	d0 = 0;
	w16(a0 + ss_x_pos, W(d0));
	SETW(d1, 0x80);
	w16(a0 + ss_y_pos, W(d1));
	SETW(d0, W(d0) + r16(SS_Offset_X));
	w16(a0 + x_pos, W(d0));
	SETW(d1, W(d1) + r16(SS_Offset_Y));
	w16(a0 + y_pos, W(d1));
	w8(a0 + y_radius, 28 / 2);
	w8(a0 + x_radius, 14 / 2);
	w32(a0 + mappings, Obj10_MapUnc_34B3E);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialTails, 2, 0));
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 2);
	w16(a0 + ss_z_pos, 0x80);
	if (r16(Player_mode) != 0) {
		w8(a0 + priority, 3);
		w16(a0 + ss_z_pos, 0x6E);
	}

	/* loc_34864: */
	w16(a0 + ss_init_flip_timer, 0x400);
	w8(a0 + angle, 0x40);
	w8(Tails_LastLoadedDPLC, 1);
	w8(a0 + collision_property, 0);
	w8(a0 + ss_dplc_timer, 0);
	LoadSSTailsDynPLC();
	a1 = SpecialStageShadow_Tails;
	w8(a1 + id, ObjID_SSShadow); /* load obj63 (shadow) at $FFFFB180 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) + 0x18);
	w32(a1 + mappings, Obj63_MapUnc_34492);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialFlatShadow, 3, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 4);
	w32(a1 + ss_parent, a0);
	a1 = SpecialStageTails_Tails;
	w8(a1 + id, ObjID_SSTailsTails); /* load obj88 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w32(a1 + mappings, Obj88_MapUnc_34DA8);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialTails_Tails, 2, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, r8(a0 + priority));
	w8(a1 + priority, r8(a1 + priority) - 1);
	w32(a1 + ss_parent, a0);
	a0 = a1;
	w8(TailsTails_LastLoadedDPLC, 1);
	w8(a0 + ss_dplc_timer, 0);
	a0 = r32(a0 + ss_parent); /* load 0bj address */
}

void Obj10_MdNormal(void)
{
	if (r8(a0 + routine_secondary) != 0) {
		Obj10_Hurt();
		return;
	}
	SSTailsCPU_Control();
	a2 = Ctrl_2_Held_Logical;
	if (r16(Player_mode) != 0)
		a2 = Ctrl_1_Held_Logical;
	SSPlayer_Move();
	SSPlayer_Traction();
	d0 = 1;
	SSPlayerSwapPositions();
	SSObjectMove();
	SSAnglePos();
	a2 = Ctrl_2_Press_Logical;
	if (r16(Player_mode) != 0)
		a2 = Ctrl_1_Press_Logical;
	SSPlayer_Jump();
	SSPlayer_SetAnimation();
	a1 = off_34B1C;
	SSPlayer_Animate();
	SSPlayer_Collision();
	LoadSSTailsDynPLC();
}

void Obj10_Hurt(void)
{
	SSHurt_Animation();
	SSPlayerSwapPositions();
	SSObjectMove();
	SSAnglePos();
	LoadSSTailsDynPLC();
}

void SSTailsCPU_Control(void)
{
	if (r8(SS_2p_Flag) != 0)
		return;
	if (r16(Player_mode) != 0)
		return;

	SETB(d0, r8(Ctrl_2_Held_Logical));
	SETB(d0, B(d0) & (button_up_mask | button_down_mask | button_left_mask | button_right_mask
	                  | button_B_mask | button_C_mask | button_A_mask));
	if (B(d0) != 0) {
		d0 = 0;
		d1 = (u32)((SS_Ctrl_Record_Buf_End - SS_Ctrl_Record_Buf) / (4 * 2) - 1);
		a1 = SS_Ctrl_Record_Buf;
		do {
			if (fix.ss_ctrl_record_clear) {
				w32(a1, d0);
				a1 += 4;
				w32(a1, d0);
				a1 += 4;
			} else {
				/* The pointer does not increment, preventing the 'SS_Ctrl_Record_Buf'
				 * buffer from being cleared! */
				w32(a1, d0);
				w32(a1, d0);
			}
		} while (dbf(&d1));
		w16(Tails_control_counter, 0xB4);
		return;
	}

	if (r16(Tails_control_counter) != 0) {
		w16(Tails_control_counter, r16(Tails_control_counter) - 1);
		return;
	}

	a1 = SS_Ctrl_Record_Buf_End - 2; /* Last value */
	w16(Ctrl_2_Logical, r16(a1));
}

void LoadSSTailsDynPLC(void)
{
	SETB(d0, r8(a0 + ss_dplc_timer));
	if (B(d0) != 0) {
		SETB(d0, B(d0) - 1);
		w8(a0 + ss_dplc_timer, B(d0));
		SETB(d0, B(d0) & 1);
		if (B(d0) != 0)
			return;
	}
	DisplaySprite();
	a3 = dword_349B8;
	a4 = Tails_LastLoadedDPLC;
	SETW(d4, tiles_to_bytes(ArtTile_ArtNem_SpecialTails));
	d1 = 0x12;
	LoadSSPlayerDynPLC();
}

void Obj10_MdJump(void)
{
	a2 = Ctrl_2_Held_Logical;
	if (r16(Player_mode) != 0)
		a2 = Ctrl_1_Held_Logical;
	SSPlayer_ChgJumpDir();
	SSObjectMoveAndFall();
	SSPlayer_DoLevelCollision();
	SSPlayerSwapPositions();
	SSAnglePos();
	SSPlayer_JumpAngle();
	a1 = off_34B1C;
	SSPlayer_Animate();
	LoadSSTailsDynPLC();
}

void Obj10_MdAir(void)
{
	a2 = Ctrl_2_Held_Logical;
	if (r16(Player_mode) != 0)
		a2 = Ctrl_1_Held_Logical;
	SSPlayer_ChgJumpDir();
	SSObjectMoveAndFall();
	SSPlayer_JumpAngle();
	SSPlayer_DoLevelCollision();
	SSPlayerSwapPositions();
	SSAnglePos();
	SSPlayer_SetAnimation();
	a1 = off_34B1C;
	SSPlayer_Animate();
	LoadSSTailsDynPLC();
}

/* ----------------------------------------------------------------------------
 * Object 88 - Tails' tails in Special Stage
 * ---------------------------------------------------------------------------- */
/* Sprite_34A5C: */
void Obj88(void)
{
	a1 = r32(a0 + ss_parent); /* load obj address of Tails */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w8(a0 + render_flags, r8(a1 + render_flags));
	w8(a0 + status, r8(a1 + status));
	w8(a0 + anim, r8(a1 + anim));
	SETB(d0, r8(a1 + priority));
	SETB(d0, B(d0) - 1);
	w8(a0 + priority, B(d0));
	if (r8(a0 + anim) >= 3)
		return;
	a1 = Ani_obj88;
	AnimateSprite();
	LoadSSTailsTailsDynPLC();
}

void LoadSSTailsTailsDynPLC(void)
{
	a1 = r32(a0 + ss_parent); /* load obj address of Tails */
	SETB(d0, r8(a1 + ss_dplc_timer));
	if (B(d0) != 0) {
		SETB(d0, B(d0) & 1);
		if (B(d0) != 0)
			return;
	}
	DisplaySprite();
	d0 = 0;
	SETB(d0, r8(a0 + mapping_frame));
	if (B(d0) == r8(TailsTails_LastLoadedDPLC))
		return;
	w8(TailsTails_LastLoadedDPLC, B(d0));
	d6 = 0;
	if ((s8)B(d0) < 7)
		goto loc_34AE4;
	SETW(d6, W(d6) + 4);
	if ((s8)B(d0) < 0xE)
		goto loc_34AE4;
	SETW(d6, W(d6) + 4);

loc_34AE4:
	d6 = r32(dword_34AA0 + EXT16(W(d6)));
	SETW(d0, W(d0) + 0x24);
	SETW(d0, W(d0) + W(d0));
	a2 = Obj09_MapRUnc_345FA;
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	SETW(d2, tiles_to_bytes(ArtTile_ArtNem_SpecialTails_Tails));
	d1 = 0;
	SETW(d1, r16(a2));
	a2 += 2;
	SETW(d3, W(d1));
	SETW(d3, W(d3) >> 8);
	SETW(d3, W(d3) & 0xF0);
	SETW(d3, W(d3) + 0x10);
	SETW(d1, W(d1) & 0xFFF);
	SETW(d1, W(d1) << 1);
	d1 += d6;
	QueueDMATransfer();
}

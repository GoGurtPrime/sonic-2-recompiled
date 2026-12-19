/*
 * Object 02 - Tails, and Object 05 - Tails' tails.
 * s2.asm: Obj02 ... LoadTailsDynPLC, Obj05 (control, the AI that follows
 * Sonic in a one-player game (TailsCPU_*), the four movement modes, jumping,
 * rolling, the spin dash, slopes, collision with the level while airborne,
 * hurt/death/respawn, water, the position record, Tails_Animate and the
 * dynamic pattern loaders).
 *
 * The animation scripts (TailsAniData, Obj05AniData), Obj05AniSelection, the
 * spin dash speed table and the DPLC table are data, and are read from the
 * ROM image.
 *
 * Three routines in here leave their caller by popping the return address
 * (addq.l #4,sp): Tails_CheckSpindash, Tails_UpdateSpindash and Tails_Jump.
 * Tails_CheckSpindash and Tails_Jump return true when they did that, and
 * their callers (Obj02_MdNormal, Obj02_MdRoll) return at once.
 * Tails_UpdateSpindash always does it, so it is void and
 * Tails_CheckSpindash returns true after calling it.
 *
 * FIX: tails_roll_deceleration - Tails brakes while rolling as Sonic did in Sonic 1, not as Sonic does in this game
 * FIX: tails_cpu_resets_chain_bonus - AI Tails ruins the player's badnik combo when he touches the floor
 * FIX: tails_tails_push_check - Tails' tails animate as if he is pushing whenever he merely stands next to something
 */
#include "s2.h"

bool Tails_Jump(void);
bool Tails_CheckSpindash(void);

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* muls.w source,dn */
#define MULS(r, source) ((r) = (u32)((s32)(s16)W(r) * (s32)(s16)(source)))
/* asr.l #count,dn */
#define ASR_L(r, count) ((r) = (u32)((s32)(r) >> (count)))

/* btst #bit,(address) */
static bool btst(u32 address, int bit)
{
	return (r8(address) >> bit) & 1;
}

/* bset #bit,(address): set the bit, and say whether it was set already */
static bool bset(u32 address, int bit)
{
	u8 value = r8(address);
	w8(address, value | (1 << bit));
	return (value >> bit) & 1;
}

/* bclr #bit,(address): clear the bit, and say whether it was set */
static bool bclr(u32 address, int bit)
{
	u8 value = r8(address);
	w8(address, value & ~(1 << bit));
	return (value >> bit) & 1;
}

/* asr.w (address): returns the result, for the flags */
static u16 asr_mem(u32 address)
{
	u16 value = (u16)((s16)r16(address) >> 1);
	w16(address, value);
	return value;
}

/* The camera bias code that follows four of the routines below:
 *	cmpi.w	#(screen_height/2)-16,(Camera_Y_pos_bias_P2).w
 *	beq.s	(done)
 *	bhs.s	+
 *	addq.w	#4,(Camera_Y_pos_bias_P2).w
 * +	subq.w	#2,(Camera_Y_pos_bias_P2).w */
static void ResetCameraBiasP2(void)
{
	if (r16(Camera_Y_pos_bias_P2) == (screen_height / 2) - 16) /* is screen in its default position? */
		return;                                                /* if yes, branch. */
	if (!(r16(Camera_Y_pos_bias_P2) >= (screen_height / 2) - 16)) /* depending on the sign of the difference, */
		w16(Camera_Y_pos_bias_P2, r16(Camera_Y_pos_bias_P2) + 4); /* either add 2 */
	w16(Camera_Y_pos_bias_P2, r16(Camera_Y_pos_bias_P2) - 2);     /* or subtract 2 */
}

/* ===========================================================================
 * ---------------------------------------------------------------------------
 * Object 02 - Tails
 * ---------------------------------------------------------------------------
 * tails_maxspeed, tails_acceleration, tails_deceleration and tails_jumpspeed
 * come from s2_symbols.h.
 * --------------------------------------------------------------------------- */
/* Sprite_1B8A4: Object_Tails: */
void Obj02(void)
{
	/* a0=character */
	if (r16(Player_mode) == 2) {
		w16(Tails_Min_X_pos, r16(Camera_Min_X_pos));
		w16(Tails_Max_X_pos, r16(Camera_Max_X_pos));
		w16(Tails_Max_Y_pos, r16(Camera_Max_Y_pos));
	}
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj02_Index + EXT16(W(d0))));
	/* off_1B8CC: Obj02_States: Obj02_Index: */
	switch (W(d0)) {
	case 0:   Obj02_Init(); break;       /*  0 */
	case 2:   Obj02_Control(); break;    /*  2 */
	case 4:   Obj02_Hurt(); break;       /*  4 */
	case 6:   Obj02_Dead(); break;       /*  6 */
	case 8:   Obj02_Gone(); break;       /*  8 */
	case 0xA: Obj02_Respawning(); break; /* $A */
	default:  not_yet_fatal("Obj02: routine outside Obj02_Index"); break;
	}
}

/* loc_1B8D8: Obj02_Main: */
void Obj02_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj02_Normal */
	w8(a0 + y_radius, 30 / 2);              /* this sets Tails' collision height (2*pixels) to less than Sonic's height */
	w8(a0 + x_radius, 18 / 2);
	w32(a0 + mappings, MapUnc_Tails);
	w8(a0 + priority, 2);
	w8(a0 + width_pixels, 48 / 2);
	w8(a0 + render_flags, 1 << render_flags_on_screen | 1 << render_flags_level_fg); /* render_flags(Tails) = $80 | initial render_flags(Sonic) */
	w16(Tails_top_speed, tails_maxspeed);        /* set Tails' top speed */
	w16(Tails_acceleration, tails_acceleration); /* set Tails' acceleration */
	w16(Tails_deceleration, tails_deceleration); /* set Tails' deceleration */
	if (r16(Player_mode) != 2)
		goto Obj02_Init_2Pmode;
	if (r8(Last_star_pole_hit) != 0)
		goto Obj02_Init_Continued;
	/* only happens when not starting at a checkpoint: */
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtUnc_Tails, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + top_solid_bit, 0xC);
	w8(a0 + lrb_solid_bit, 0xD);
	w16(Saved_x_pos, r16(a0 + x_pos));
	w16(Saved_y_pos, r16(a0 + y_pos));
	w16(Saved_art_tile, r16(a0 + art_tile));
	w16(Saved_Solid_bits, r16(a0 + top_solid_bit));
	goto Obj02_Init_Continued;

/* loc_1B952: */
Obj02_Init_2Pmode:
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtUnc_Tails, 0, 0));
	Adjust2PArtPointer();
	w16(a0 + top_solid_bit, r16(MainCharacter + top_solid_bit));
	if ((s16)r16(MainCharacter + art_tile) < 0)
		w16(a0 + art_tile, r16(a0 + art_tile) | high_priority);
/* loc_1B96E: */
Obj02_Init_Continued:
	w16(Saved_x_pos_2P, r16(a0 + x_pos));
	w16(Saved_y_pos_2P, r16(a0 + y_pos));
	w16(Saved_art_tile_2P, r16(a0 + art_tile));
	w16(Saved_Solid_bits_2P, r16(a0 + top_solid_bit));
	w8(a0 + flips_remaining, 0);
	w8(a0 + flip_speed, 4);
	w8(a0 + air_left, 30);
	w16(Tails_CPU_routine, 0);       /* set AI state to TailsCPU_Init */
	w16(Tails_control_counter, 0);
	w16(Tails_respawn_counter, 0);
	w8(Tails_Tails + id, ObjID_TailsTails); /* load Obj05 (Tails' Tails) at $FFFFD000 */
	w16(Tails_Tails + parent, W(a0));       /* set its parent object to this */

	Obj02_Control();
}

/* ---------------------------------------------------------------------------
 * Normal state for Tails
 * --------------------------------------------------------------------------- */
/* loc_1B9B4: */
void Obj02_Control(void)
{
	if (a0 != MainCharacter) /* cmpa.w #MainCharacter,a0 */
		goto Obj02_Control_Joypad2;
	w16(Ctrl_2_Logical, r16(Ctrl_1_Logical));
	if (r8(Control_Locked) != 0)         /* are controls locked? */
		goto Obj02_Control_Part2;        /* if yes, branch */
	w16(Ctrl_2_Logical, r16(Ctrl_1));    /* copy new held buttons, to enable joypad control */
	w16(Ctrl_1_Logical, r16(Ctrl_1));
	goto Obj02_Control_Part2;

/* loc_1B9D4: */
Obj02_Control_Joypad2:
	if (r8(Control_Locked_P2) == 0)
		w16(Ctrl_2_Logical, r16(Ctrl_2));
	if (r16(Two_player_mode) != 0)
		goto Obj02_Control_Part2;
	TailsCPU_Control();
/* loc_1B9EA: */
Obj02_Control_Part2:
	if (!btst(a0 + obj_control, 0)) { /* is Tails flying, or interacting with another object that holds him in place or controls his movement somehow? */
		d0 = 0;
		SETB(d0, r8(a0 + status));
		SETW(d0, W(d0) & (1 << status_player_in_air | 1 << status_player_rolling)); /* %0000 %0110 */
		SETW(d1, r16(Obj02_Modes + EXT16(W(d0))));
		/* run Tails' movement control code */
		/* secondary states under state Obj02_Normal */
		/* off_1BA4E: Obj02_Modes: */
		switch (W(d0)) {
		case 0: Obj02_MdNormal(); break; /* 0 - not airborne or rolling */
		case 2: Obj02_MdAir(); break;    /* 2 - airborne */
		case 4: Obj02_MdRoll(); break;   /* 4 - rolling */
		case 6: Obj02_MdJump(); break;   /* 6 - jumping */
		}
	}

	if (r16(Camera_Min_Y_pos) == (u16)-0x100)     /* is vertical wrapping enabled? */
		w16(a0 + y_pos, r16(a0 + y_pos) & 0x7FF); /* perform wrapping of Sonic's y position */

	Tails_Display();
	Tails_RecordPos();
	Tails_Water();
	w8(a0 + next_tilt, r8(Primary_Angle));
	w8(a0 + tilt, r8(Secondary_Angle));
	if (r8(WindTunnel_flag) != 0
	    && r8(a0 + anim) == 0)
		w8(a0 + anim, r8(a0 + prev_anim));

	Tails_Animate();
	if ((s8)r8(a0 + obj_control) >= 0)
		TouchResponse();

	LoadTailsDynPLC();
}

/* ||||||||||||||| S U B R O U T I N E ||||||||||||||||||||||||||||||||||||||| */

/* loc_1BA56: */
void Tails_Display(void)
{
	SETW(d0, r16(a0 + invulnerable_time));
	if (W(d0) != 0) {
		bool carry;
		w16(a0 + invulnerable_time, r16(a0 + invulnerable_time) - 1);
		carry = (W(d0) >> 2) & 1;
		SETW(d0, W(d0) >> 3);
		if (!carry)
			goto Obj02_ChkInvinc;
	}
	/* loc_1BA64: Obj02_Display: */
	DisplaySprite();

/* loc_1BA6A: */
Obj02_ChkInvinc: /* Checks if invincibility has expired and disables it if it has. */
	if (!btst(a0 + status_secondary, status_secondary_invincible))
		goto Obj02_ChkShoes;
	if (r16(a0 + invincibility_time) == 0)
		goto Obj02_ChkShoes;
	w16(a0 + invincibility_time, r16(a0 + invincibility_time) - 1);
	if (r16(a0 + invincibility_time) != 0)
		goto Obj02_ChkShoes;
	if (r8(Current_Boss_ID) != 0)  /* Don't change music if in a boss fight */
		goto Obj02_RmvInvin;
	if (r8(a0 + air_left) < 12)    /* Don't change music if drowning */
		goto Obj02_RmvInvin;
	SETW(d0, r16(Level_Music));
	PlayMusic();
/* loc_1BA96: */
Obj02_RmvInvin:
	bclr(a0 + status_secondary, status_secondary_invincible);
/* loc_1BA9C: */
Obj02_ChkShoes: /* Checks if Speed Shoes have expired and disables them if they have. */
	if (!btst(a0 + status_secondary, status_secondary_speed_shoes))
		return;
	if (r16(a0 + speedshoes_time) == 0)
		return;
	w16(a0 + speedshoes_time, r16(a0 + speedshoes_time) - 1);
	if (r16(a0 + speedshoes_time) != 0)
		return;
	w16(Tails_top_speed, tails_maxspeed);
	w16(Tails_acceleration, tails_acceleration);
	w16(Tails_deceleration, tails_deceleration);
	/* Obj02_RmvSpeed: */
	bclr(a0 + status_secondary, status_secondary_speed_shoes);
	SETW(d0, MusID_SlowDown); /* Slow down tempo */
	PlayMusic();
	/* return_1BAD2: Obj02_ExitChk: */
}

/* ---------------------------------------------------------------------------
 * Tails' AI code for the Sonic and Tails mode 1-player game
 * --------------------------------------------------------------------------- */

/* ||||||||||||||| S U B R O U T I N E ||||||||||||||||||||||||||||||||||||||| */

/* loc_1BAD4: */
void TailsCPU_Control(void) /* a0=Tails */
{
	SETB(d0, r8(Ctrl_2_Held)); /* did the real player 2 hit something? */
	SETB(d0, B(d0) & (button_up_mask | button_down_mask | button_left_mask | button_right_mask
	                  | button_B_mask | button_C_mask | button_A_mask));
	if (B(d0) != 0)                        /* if not, branch */
		w16(Tails_control_counter, 600);   /* give player 2 control for 10 seconds (minimum) */

	a1 = MainCharacter; /* a1=character ; a1=Sonic */
	SETW(d0, r16(Tails_CPU_routine));
	{
		u16 state = W(d0);
		SETW(d0, r16(TailsCPU_States + EXT16(W(d0))));
		/* off_1BAF4: TailsCPU_States: */
		switch (state) {
		case 0: TailsCPU_Init(); break;     /* 0 */
		case 2: TailsCPU_Spawning(); break; /* 2 */
		case 4: TailsCPU_Flying(); break;   /* 4 */
		case 6: TailsCPU_Normal(); break;   /* 6 */
		case 8: TailsCPU_Panic(); break;    /* 8 */
		default: not_yet_fatal("TailsCPU_Control: routine outside TailsCPU_States"); break;
		}
	}
}

/* ===========================================================================
 * initial AI State
 * --------------------------------------------------------------------------- */
/* loc_1BAFE: */
void TailsCPU_Init(void)
{
	w16(Tails_CPU_routine, 6); /* => TailsCPU_Normal */
	w8(a0 + obj_control, 0);
	w8(a0 + anim, AniIDSonAni_Walk);
	w16(a0 + x_vel, 0);
	w16(a0 + y_vel, 0);
	w16(a0 + inertia, 0);
	w8(a0 + status, 0);
	w16(Tails_respawn_counter, 0);
}

/* ===========================================================================
 * AI State where Tails is waiting to respawn
 * --------------------------------------------------------------------------- */
/* loc_1BB30: */
void TailsCPU_Spawning(void)
{
	SETB(d0, r8(Ctrl_2_Held_Logical));
	SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask | button_start_mask));
	if (B(d0) != 0)
		goto TailsCPU_Respawn;
	SETW(d0, r16(Level_frame_counter));
	SETW(d0, W(d0) & 0x3F);
	if (W(d0) != 0)
		return;
	if (r8(a1 + obj_control) != 0)
		return;
	SETB(d0, r8(a1 + status));
	SETB(d0, B(d0) & (1 << status_player_in_air | 1 << status_player_rolljumping
	                  | 1 << status_player_underwater | 1 << status_player_prevent_tails_respawn));
	if (B(d0) != 0)
		return;
/* loc_1BB54: */
TailsCPU_Respawn:
	w16(Tails_CPU_routine, 4); /* => TailsCPU_Flying */
	SETW(d0, r16(a1 + x_pos));
	w16(a0 + x_pos, W(d0));
	w16(Tails_CPU_target_x, W(d0));
	SETW(d0, r16(a1 + y_pos));
	w16(Tails_CPU_target_y, W(d0));
	SETW(d0, W(d0) - 0xC0);
	w16(a0 + y_pos, W(d0));
	w16(a0 + art_tile, r16(a0 + art_tile) | high_priority);
	w8(a0 + spindash_flag, 0);
	w16(a0 + spindash_counter, 0);
	/* return_1BB88: */
}

/* ===========================================================================
 * AI State where Tails pretends to be a helicopter
 * --------------------------------------------------------------------------- */
/* loc_1BB8A: */
void TailsCPU_Flying(void)
{
	if (btst(a0 + render_flags, render_flags_on_screen))
		goto TailsCPU_FlyingOnscreen;
	w16(Tails_respawn_counter, r16(Tails_respawn_counter) + 1);
	if (r16(Tails_respawn_counter) < 0x12C)
		goto TailsCPU_Flying_Part2;
	w16(Tails_respawn_counter, 0);
	w16(Tails_CPU_routine, 2); /* => TailsCPU_Spawning */
	w8(a0 + obj_control, 0x81);
	w8(a0 + status, 1 << status_player_in_air);
	w16(a0 + x_pos, 0);
	w16(a0 + y_pos, 0);
	w8(a0 + anim, AniIDTailsAni_Fly);
	return;

/* loc_1BBC8: */
TailsCPU_FlyingOnscreen:
	w16(Tails_respawn_counter, 0);
/* loc_1BBCE: */
TailsCPU_Flying_Part2:
	a2 = Sonic_Pos_Record_Buf;
	SETW(d2, 0x10);
	SETB(d2, B(d2) << 2);
	SETB(d2, B(d2) + 4);
	SETW(d3, r16(Sonic_Pos_Record_Index));
	SETB(d3, B(d3) - B(d2));
	w16(Tails_CPU_target_x, r16(a2 + EXT16(W(d3))));
	w16(Tails_CPU_target_y, r16(a2 + 2 + EXT16(W(d3))));
	if (r8(Water_flag) != 0) {
		SETW(d0, r16(Water_Level_1));
		SETW(d0, W(d0) - 0x10);
		if (!((s16)W(d0) >= (s16)r16(Tails_CPU_target_y)))
			w16(Tails_CPU_target_y, W(d0));
	}
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) - r16(Tails_CPU_target_x));
	if (W(d0) == 0)
		goto loc_1BC54;
	SETW(d2, W(d0)); /* mvabs.w d0,d2 */
	if ((s16)W(d2) < 0)
		SETW(d2, -W(d2));
	SETW(d2, W(d2) >> 4);
	if (!(W(d2) < 0xC))
		d2 = 0xC;
	SETB(d1, r8(a1 + x_vel)); /* mvabs.b x_vel(a1),d1 */
	if ((s8)B(d1) < 0)
		SETB(d1, -B(d1));
	SETB(d2, B(d2) + B(d1));
	SETW(d2, W(d2) + 1);
	if ((s16)W(d0) < 0)
		goto loc_1BC40;
	bset(a0 + status, status_player_x_flip);
	if (!(W(d2) < W(d0))) {
		SETW(d2, W(d0));
		d0 = 0;
	}
	SETW(d2, -W(d2));
	goto loc_1BC50;

loc_1BC40:
	bclr(a0 + status, status_player_x_flip);
	SETW(d0, -W(d0));
	if (W(d2) < W(d0))
		goto loc_1BC50;
	SETB(d2, B(d0));
	d0 = 0;

loc_1BC50:
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d2));

loc_1BC54:
	d2 = 1;
	SETW(d1, r16(a0 + y_pos));
	SETW(d1, W(d1) - r16(Tails_CPU_target_y));
	if (W(d1) == 0)
		goto loc_1BC68;
	if ((s16)W(d1) < 0)
		goto loc_1BC64;
	SETW(d2, -W(d2));

loc_1BC64:
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d2));

loc_1BC68:
	a2 = Sonic_Stat_Record_Buf;
	SETB(d2, r8(a2 + 2 + EXT16(W(d3))));
	SETB(d2, B(d2) & 0xD2);
	if (B(d2) != 0)
		return;
	SETW(d1, W(d1) | W(d0));
	if (W(d1) != 0)
		return;
	w16(Tails_CPU_routine, 6); /* => TailsCPU_Normal */
	w8(a0 + obj_control, 0);
	w8(a0 + anim, AniIDSonAni_Walk);
	w16(a0 + x_vel, 0);
	w16(a0 + y_vel, 0);
	w16(a0 + inertia, 0);
	w8(a0 + status, 1 << status_player_in_air);
	w16(a0 + move_lock, 0);
	w16(a0 + art_tile, r16(a0 + art_tile) & drawing_mask);
	if ((s8)r8(a1 + art_tile) < 0)
		w16(a0 + art_tile, r16(a0 + art_tile) | high_priority);
	w8(a0 + top_solid_bit, r8(a1 + top_solid_bit));
	w8(a0 + lrb_solid_bit, r8(a1 + lrb_solid_bit));
	if (r8(a1 + anim) == AniIDSonAni_Spindash)
		return;
	SETB(d0, r8(a0 + spindash_flag));
	if (B(d0) == 0)
		return;
	w8(a1 + spindash_flag, B(d0));
	loc_212C4();
	/* return_1BCDE: */
}

/* ===========================================================================
 * AI State where Tails follows the player normally
 * --------------------------------------------------------------------------- */
/* loc_1BCE0: */
void TailsCPU_Normal(void)
{
	if (r8(MainCharacter + routine) < 6)  /* is Sonic dead? */
		goto TailsCPU_Normal_SonicOK;     /* if not, branch */
	/* Sonic's dead; fly down to his corpse */
	w16(Tails_CPU_routine, 4); /* => TailsCPU_Flying */
	w8(a0 + spindash_flag, 0);
	w16(a0 + spindash_counter, 0);
	w8(a0 + obj_control, 0x81);
	w8(a0 + status, 1 << status_player_in_air);
	w8(a0 + anim, AniIDTailsAni_Fly);
	return;

/* loc_1BD0E: */
TailsCPU_Normal_SonicOK:
	TailsCPU_CheckDespawn();
	if (r16(Tails_control_counter) != 0)     /* if CPU has control */
		goto TailsCPU_Normal_HumanControl;   /* (if not, branch) */
	if ((s8)r8(a0 + obj_control) < 0)        /* and Tails isn't fully object controlled (&$80) */
		goto TailsCPU_Normal_HumanControl;   /* (if not, branch) */
	if (r16(a0 + move_lock) != 0             /* and Tails' movement is locked (usually because he just fell down a slope) */
	    && r16(a0 + inertia) == 0)           /* and Tails is stopped, then... */
		w16(Tails_CPU_routine, 8);           /* => TailsCPU_Panic */

	a1 = Sonic_Pos_Record_Buf;
	SETW(d1, 0x10);
	SETB(d1, B(d1) << 2);
	SETB(d1, B(d1) + 4);
	SETW(d0, r16(Sonic_Pos_Record_Index));
	SETB(d0, B(d0) - B(d1));
	SETW(d2, r16(a1 + EXT16(W(d0))));     /* d2 = earlier x position of Sonic */
	SETW(d3, r16(a1 + 2 + EXT16(W(d0)))); /* d3 = earlier y position of Sonic */
	a1 = Sonic_Stat_Record_Buf;
	SETW(d1, r16(a1 + EXT16(W(d0))));     /* d1 = earlier input of Sonic */
	SETB(d4, r8(a1 + 2 + EXT16(W(d0))));  /* d4 = earlier status of Sonic */
	SETW(d0, W(d1));
	if (btst(a0 + status, status_player_pushing)   /* is Tails pushing against something? */
	    && !((d4 >> status_player_pushing) & 1))   /* was Sonic pushing against something? */
		goto TailsCPU_Normal_FilterAction_Part2;   /* if not, branch elsewhere */

	/* either Tails isn't pushing, or Tails and Sonic are both pushing */
	SETW(d2, W(d2) - r16(a0 + x_pos));
	if (W(d2) == 0)
		goto TailsCPU_Normal_Stand; /* branch if Tails is already lined up horizontally with Sonic */
	if ((s16)W(d2) >= 0)
		goto TailsCPU_Normal_FollowRight;
	SETW(d2, -W(d2));

	/* Tails wants to go left because that's where Sonic is */
	/* loc_1BD76: TailsCPU_Normal_FollowLeft: */
	if (!(W(d2) < 0x10)) {
		SETW(d1, W(d1) & (u16)~(((button_left_mask | button_right_mask) << 8) | (button_left_mask | button_right_mask))); /* AND out Sonic's left/right input... */
		SETW(d1, W(d1) | ((button_left_mask << 8) | button_left_mask)); /* ...and give Tails his own */
	}
	if (r16(a0 + inertia) == 0)
		goto TailsCPU_Normal_FilterAction;
	if (!btst(a0 + status, status_player_x_flip))
		goto TailsCPU_Normal_FilterAction;
	w16(a0 + x_pos, r16(a0 + x_pos) - 1);
	goto TailsCPU_Normal_FilterAction;

/* Tails wants to go right because that's where Sonic is */
/* loc_1BD98: */
TailsCPU_Normal_FollowRight:
	if (!(W(d2) < 0x10)) {
		SETW(d1, W(d1) & (u16)~(((button_left_mask | button_right_mask) << 8) | (button_left_mask | button_right_mask))); /* AND out Sonic's left/right input */
		SETW(d1, W(d1) | ((button_right_mask << 8) | button_right_mask)); /* ...and give Tails his own */
	}
	if (r16(a0 + inertia) == 0)
		goto TailsCPU_Normal_FilterAction;
	if (btst(a0 + status, status_player_x_flip))
		goto TailsCPU_Normal_FilterAction;
	w16(a0 + x_pos, r16(a0 + x_pos) + 1);
	goto TailsCPU_Normal_FilterAction;

/* Tails is happy where he is */
/* loc_1BDBA: */
TailsCPU_Normal_Stand:
	bclr(a0 + status, status_player_x_flip);
	SETB(d0, B(d4));
	SETB(d0, B(d0) & 1);
	if (B(d0) == 0)
		goto TailsCPU_Normal_FilterAction;
	bset(a0 + status, status_player_x_flip);

/* Filter the action we chose depending on a few things */
/* loc_1BDCE: */
TailsCPU_Normal_FilterAction:
	if (r8(Tails_CPU_jumping) != 0) {
		SETW(d1, W(d1) | ((button_B_mask | button_C_mask | button_A_mask) << 8));
		if (btst(a0 + status, status_player_in_air))
			goto TailsCPU_Normal_SendAction;
		w8(Tails_CPU_jumping, 0);
	}
	SETW(d0, r16(Level_frame_counter));
	SETW(d0, W(d0) & 0xFF);
	if (W(d0) != 0) {
		if (W(d2) >= 0x40)
			goto TailsCPU_Normal_SendAction;
	}
	SETW(d3, W(d3) - r16(a0 + y_pos));
	if (W(d3) == 0)
		goto TailsCPU_Normal_SendAction;
	if ((s16)W(d3) >= 0)
		goto TailsCPU_Normal_SendAction;
	SETW(d3, -W(d3));
	if (W(d3) < 0x20)
		goto TailsCPU_Normal_SendAction;
/* loc_1BE06: */
TailsCPU_Normal_FilterAction_Part2:
	SETB(d0, r8(Level_frame_counter + 1));
	SETB(d0, B(d0) & 0x3F);
	if (B(d0) != 0)
		goto TailsCPU_Normal_SendAction;
	if (r8(a0 + anim) == AniIDSonAni_Duck)
		goto TailsCPU_Normal_SendAction;
	SETW(d1, W(d1) | (((button_B_mask | button_C_mask | button_A_mask) << 8) | (button_B_mask | button_C_mask | button_A_mask)));
	w8(Tails_CPU_jumping, 1);

/* Send the action we chose by storing it into player 2's input */
/* loc_1BE22: */
TailsCPU_Normal_SendAction:
	w16(Ctrl_2_Logical, W(d1));
	return;

/* Follow orders from controller 2
 * and decrease the counter to when the CPU will regain control */
/* loc_1BE28: */
TailsCPU_Normal_HumanControl:
	if (r16(Tails_control_counter) != 0)  /* don't decrease if it's already 0 */
		w16(Tails_control_counter, r16(Tails_control_counter) - 1);
}

/* loc_1BE34: */
void TailsCPU_Despawn(void)
{
	w16(Tails_control_counter, 0);
	w16(Tails_respawn_counter, 0);
	w16(Tails_CPU_routine, 2); /* => TailsCPU_Spawning */
	w8(a0 + obj_control, 0x81);
	w8(a0 + status, 1 << status_player_in_air);
	w16(a0 + x_pos, 0x4000);
	w16(a0 + y_pos, 0);
	w8(a0 + anim, AniIDTailsAni_Fly);
}

/* sub_1BE66: */
void TailsCPU_CheckDespawn(void)
{
	if (btst(a0 + render_flags, render_flags_on_screen))
		goto TailsCPU_ResetRespawnTimer;
	if (!btst(a0 + status, status_player_on_object))
		goto TailsCPU_TickRespawnTimer;

	d0 = 0;
	SETB(d0, r8(a0 + interact));
	SETW(d0, W(d0) << object_size_bits);
	d0 += Object_RAM;
	a3 = d0; /* a3=object */
	SETB(d0, r8(Tails_interact_ID));
	if (B(d0) != r8(a3 + id))
		goto BranchTo_TailsCPU_Despawn;

/* loc_1BE8C: */
TailsCPU_TickRespawnTimer:
	w16(Tails_respawn_counter, r16(Tails_respawn_counter) + 1);
	if (r16(Tails_respawn_counter) < 0x12C)
		goto TailsCPU_UpdateObjInteract;

BranchTo_TailsCPU_Despawn:
	TailsCPU_Despawn();
	return;

/* loc_1BE9C: */
TailsCPU_ResetRespawnTimer:
	w16(Tails_respawn_counter, 0);
/* loc_1BEA2: */
TailsCPU_UpdateObjInteract:
	d0 = 0;
	SETB(d0, r8(a0 + interact));
	SETW(d0, W(d0) << object_size_bits);
	d0 += Object_RAM;
	a3 = d0; /* a3=object */
	w8(Tails_interact_ID, r8(a3 + id));
}

/* ===========================================================================
 * AI State where Tails stops, drops, and spindashes in Sonic's direction
 * --------------------------------------------------------------------------- */
/* loc_1BEB8: */
void TailsCPU_Panic(void)
{
	TailsCPU_CheckDespawn();
	if (r16(Tails_control_counter) != 0)
		return;
	if (r16(a0 + move_lock) != 0)
		return;
	if (r8(a0 + spindash_flag) != 0)
		goto TailsCPU_Panic_ChargingDash;

	if (r16(a0 + inertia) != 0)
		return;
	bclr(a0 + status, status_player_x_flip);
	SETW(d0, r16(a0 + x_pos));
	{
		bool carry = W(d0) < r16(a1 + x_pos);
		SETW(d0, W(d0) - r16(a1 + x_pos));
		if (!carry)
			bset(a0 + status, status_player_x_flip);
	}
	w16(Ctrl_2_Logical, (button_down_mask << 8) | button_down_mask);
	SETB(d0, r8(Level_frame_counter + 1));
	SETB(d0, B(d0) & 0x7F);
	if (B(d0) == 0)
		goto TailsCPU_Panic_ReleaseDash;

	if (r8(a0 + anim) != AniIDSonAni_Duck)
		return;
	w16(Ctrl_2_Logical, ((button_down_mask | button_B_mask | button_C_mask | button_A_mask) << 8)
	                    | (button_down_mask | button_B_mask | button_C_mask | button_A_mask));
	return;

/* loc_1BF0C: */
TailsCPU_Panic_ChargingDash:
	w16(Ctrl_2_Logical, (button_down_mask << 8) | button_down_mask);
	SETB(d0, r8(Level_frame_counter + 1));
	SETB(d0, B(d0) & 0x7F);
	if (B(d0) != 0)
		goto TailsCPU_Panic_RevDash;

/* loc_1BF1C: */
TailsCPU_Panic_ReleaseDash:
	w16(Ctrl_2_Logical, 0);
	w16(Tails_CPU_routine, 6); /* => TailsCPU_Normal */
	return;

/* loc_1BF2A: */
TailsCPU_Panic_RevDash:
	SETB(d0, B(d0) & 0x1F);
	if (B(d0) != 0)
		return;
	w16(Ctrl_2_Logical, r16(Ctrl_2_Logical) | (((button_B_mask | button_C_mask | button_A_mask) << 8)
	                                           | (button_B_mask | button_C_mask | button_A_mask)));
	/* return_1BF36: */
}
/* End of function TailsCPU_Control */

/* ---------------------------------------------------------------------------
 * Subroutine to record Tails' previous positions for invincibility stars
 * --------------------------------------------------------------------------- */

/* loc_1BF38: */
void Tails_RecordPos(void)
{
	SETW(d0, r16(Tails_Pos_Record_Index));
	a1 = Tails_Pos_Record_Buf;
	a1 = a1 + EXT16(W(d0));
	w16(a1, r16(a0 + x_pos));
	a1 += 2;
	w16(a1, r16(a0 + y_pos));
	a1 += 2;
	w8(Tails_Pos_Record_Index + 1, r8(Tails_Pos_Record_Index + 1) + 4);
}

/* ---------------------------------------------------------------------------
 * Subroutine for Tails when he's underwater
 * --------------------------------------------------------------------------- */

/* loc_1BF52: */
void Tails_Water(void)
{
	if (r8(Water_flag) == 0) /* does level have water? */
		return;

	/* loc_1BF5A: Obj02_InWater: */
	SETW(d0, r16(Water_Level_1));
	if ((s16)W(d0) >= (s16)r16(a0 + y_pos)) /* is Sonic above the water? */
		goto Obj02_OutWater;

	if (bset(a0 + status, status_player_underwater)) /* set underwater flag */
		return;                                      /* if already underwater, branch */

	a1 = a0;
	ResumeMusic();
	w8(Tails_BreathingBubbles + id, ObjID_SmallBubbles); /* load Obj0A (tail's breathing bubbles) at $FFFFD0C0 */
	w8(Tails_BreathingBubbles + subtype, 0x81);
	w32(Tails_BreathingBubbles + obj0a_character, a0);   /* set its parent to be this (obj0A uses $3C instead of $3E for some reason) */
	w16(Tails_top_speed, tails_maxspeed / 2);
	w16(Tails_acceleration, tails_acceleration / 2);
	w16(Tails_deceleration, tails_deceleration / 2);
	asr_mem(a0 + x_vel);
	asr_mem(a0 + y_vel);
	if (asr_mem(a0 + y_vel) == 0)
		return;
	w16(Tails_Dust + anim, (1 << 8) | (0 << 0)); /* splash animation */
	SETW(d0, SndID_Splash);                      /* splash sound */
	PlaySound();
	return;

/* loc_1BFB2: */
Obj02_OutWater:
	if (!bclr(a0 + status, status_player_underwater)) /* unset underwater flag */
		return;                                       /* if already above water, branch */

	a1 = a0;
	ResumeMusic();
	w16(Tails_top_speed, tails_maxspeed);
	w16(Tails_acceleration, tails_acceleration);
	w16(Tails_deceleration, tails_deceleration);

	if (r8(a0 + routine) != 4)                 /* is Tails falling back from getting hurt? */
		w16(a0 + y_vel, r16(a0 + y_vel) << 1); /* if yes, branch (past this asl) */
	if (r16(a0 + y_vel) == 0)
		return;
	w16(Tails_Dust + anim, (1 << 8) | (0 << 0)); /* splash animation */
	a1 = a0;
	ResumeMusic();
	if ((s16)r16(a0 + y_vel) <= -0x1000)
		w16(a0 + y_vel, (u16)-0x1000); /* limit upward y velocity exiting the water */
	SETW(d0, SndID_Splash);            /* splash sound */
	PlaySound();
}

/* ===========================================================================
 * ---------------------------------------------------------------------------
 * Start of subroutine Obj02_MdNormal
 * Called if Tails is neither airborne nor rolling this frame
 * --------------------------------------------------------------------------- */
/* loc_1C00A: */
void Obj02_MdNormal(void)
{
	if (Tails_CheckSpindash()) /* (it popped the return address) */
		return;
	if (Tails_Jump())          /* (it popped the return address) */
		return;
	Tails_SlopeResist();
	Tails_Move();
	Tails_Roll();
	Tails_LevelBound();
	ObjectMove();
	AnglePos();
	Tails_SlopeRepel();
}

/* Start of subroutine Obj02_MdAir
 * Called if Tails is airborne, but not in a ball (thus, probably not jumping) */
/* loc_1C032: Obj02_MdJump */
void Obj02_MdAir(void)
{
	Tails_JumpHeight();
	Tails_ChgJumpDir();
	Tails_LevelBound();
	ObjectMoveAndFall();
	if (btst(a0 + status, status_player_underwater)) /* is Tails underwater? */
		w16(a0 + y_vel, r16(a0 + y_vel) - 0x28);     /* reduce gravity by $28 ($38-$28=$10) */
	Tails_JumpAngle();
	Tails_DoLevelCollision();
}

/* Start of subroutine Obj02_MdRoll
 * Called if Tails is in a ball, but not airborne (thus, probably rolling) */
/* loc_1C05C: */
void Obj02_MdRoll(void)
{
	if (r8(a0 + pinball_mode) == 0) {
		if (Tails_Jump()) /* (it popped the return address) */
			return;
	}
	Tails_RollRepel();
	Tails_RollSpeed();
	Tails_LevelBound();
	ObjectMove();
	AnglePos();
	Tails_SlopeRepel();
}

/* Start of subroutine Obj02_MdJump
 * Called if Tails is in a ball and airborne (he could be jumping but not necessarily)
 * Notes: This is identical to Obj02_MdAir, at least at this outer level.
 *        Why they gave it a separate copy of the code, I don't know. */
/* loc_1C082: Obj02_MdJump2: */
void Obj02_MdJump(void)
{
	Tails_JumpHeight();
	Tails_ChgJumpDir();
	Tails_LevelBound();
	ObjectMoveAndFall();
	if (btst(a0 + status, status_player_underwater)) /* is Tails underwater? */
		w16(a0 + y_vel, r16(a0 + y_vel) - 0x28);     /* reduce gravity by $28 ($38-$28=$10) */
	Tails_JumpAngle();
	Tails_DoLevelCollision();
}

/* ---------------------------------------------------------------------------
 * Subroutine to make Tails walk/run
 * --------------------------------------------------------------------------- */

/* loc_1C0AC: */
void Tails_Move(void)
{
	bool carry;

	SETW(d6, r16(Tails_top_speed));
	SETW(d5, r16(Tails_acceleration));
	SETW(d4, r16(Tails_deceleration));
	if (btst(a0 + status_secondary, status_secondary_sliding))
		goto Obj02_Traction;
	if (r16(a0 + move_lock) != 0)
		goto Obj02_ResetScr;
	if (btst(Ctrl_2_Held_Logical, button_left))  /* is left being pressed? */
		Tails_MoveLeft();
	/* loc_1C0D4: Obj02_NotLeft: */
	if (btst(Ctrl_2_Held_Logical, button_right)) /* is right being pressed? */
		Tails_MoveRight();
	/* loc_1C0E0: Obj02_NotRight: */
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) + 0x20);
	SETB(d0, B(d0) & 0xC0);     /* is Tails on a slope? */
	if (B(d0) != 0)
		goto Obj02_ResetScr;    /* if yes, branch */
	if (r16(a0 + inertia) != 0) /* is Tails moving? */
		goto Obj02_ResetScr;    /* if yes, branch */
	bclr(a0 + status, status_player_pushing);
	w8(a0 + anim, AniIDSonAni_Wait); /* use "standing" animation */
	if (!btst(a0 + status, status_player_on_object))
		goto Tails_Balance;
	d0 = 0;
	SETB(d0, r8(a0 + interact));
	SETW(d0, W(d0) << object_size_bits);
	a1 = Object_RAM;          /* a1=character */
	a1 = a1 + EXT16(W(d0));   /* a1=object */
	if (btst(a1 + status, status_npc_no_balancing))
		goto Tails_Lookup;
	d1 = 0;
	SETB(d1, r8(a1 + width_pixels));
	SETW(d2, W(d1));
	SETW(d2, W(d2) + W(d2));
	SETW(d2, W(d2) - 4);
	SETW(d1, W(d1) + r16(a0 + x_pos));
	SETW(d1, W(d1) - r16(a1 + x_pos));
	if ((s16)W(d1) < 4)
		goto Tails_BalanceOnObjLeft;
	if ((s16)W(d1) >= (s16)W(d2))
		goto Tails_BalanceOnObjRight;
	goto Tails_Lookup;

/* balancing checks for Tails */
/* loc_1C142: */
Tails_Balance:
	ChkFloorEdge();
	if ((s16)W(d1) < 0xC)
		goto Tails_Lookup;
	if (r8(a0 + next_tilt) != 3)
		goto Tails_BalanceLeft;
/* loc_1C156: */
Tails_BalanceOnObjRight:
	bclr(a0 + status, status_player_x_flip);
	goto Tails_BalanceDone;

/* loc_1C15E: */
Tails_BalanceLeft:
	if (r8(a0 + tilt) != 3)
		goto Tails_Lookup;
/* loc_1C166: */
Tails_BalanceOnObjLeft:
	bset(a0 + status, status_player_x_flip);
/* loc_1C16C: */
Tails_BalanceDone:
	w8(a0 + anim, AniIDSonAni_Balance);
	goto Obj02_ResetScr;

/* loc_1C174: */
Tails_Lookup:
	if (!btst(Ctrl_2_Held_Logical, button_up)) /* is up being pressed? */
		goto Tails_Duck;                       /* if not, branch */
	w8(a0 + anim, AniIDSonAni_LookUp);         /* use "looking up" animation */
	w16(Tails_Look_delay_counter, r16(Tails_Look_delay_counter) + 1);
	if (r16(Tails_Look_delay_counter) < 0x78)
		goto Obj02_ResetScr_Part2;
	w16(Tails_Look_delay_counter, 0x78);
	if (r16(Camera_Y_pos_bias_P2) == 0xC8)
		goto Obj02_UpdateSpeedOnGround;
	w16(Camera_Y_pos_bias_P2, r16(Camera_Y_pos_bias_P2) + 2);
	goto Obj02_UpdateSpeedOnGround;

/* loc_1C1A2: */
Tails_Duck:
	if (!btst(Ctrl_2_Held_Logical, button_down)) /* is down being pressed? */
		goto Obj02_ResetScr;                     /* if not, branch */
	w8(a0 + anim, AniIDSonAni_Duck);             /* use "ducking" animation */
	w16(Tails_Look_delay_counter, r16(Tails_Look_delay_counter) + 1);
	if (r16(Tails_Look_delay_counter) < 0x78)
		goto Obj02_ResetScr_Part2;
	w16(Tails_Look_delay_counter, 0x78);
	if (r16(Camera_Y_pos_bias_P2) == 8)
		goto Obj02_UpdateSpeedOnGround;
	w16(Camera_Y_pos_bias_P2, r16(Camera_Y_pos_bias_P2) - 2);
	goto Obj02_UpdateSpeedOnGround;

/* moves the screen back to its normal position after looking up or down */
/* loc_1C1D0: */
Obj02_ResetScr:
	w16(Tails_Look_delay_counter, 0);
/* loc_1C1D6: */
Obj02_ResetScr_Part2:
	ResetCameraBiasP2();

/* ---------------------------------------------------------------------------
 * updates Tails' speed on the ground
 * --------------------------------------------------------------------------- */
/* loc_1C1E8: */
Obj02_UpdateSpeedOnGround:
	SETB(d0, r8(Ctrl_2_Held_Logical));
	SETB(d0, B(d0) & (button_left_mask | button_right_mask)); /* is left/right pressed? */
	if (B(d0) != 0)
		goto Obj02_Traction; /* if yes, branch */
	SETW(d0, r16(a0 + inertia));
	if (W(d0) == 0)
		goto Obj02_Traction;
	if ((s16)W(d0) < 0)
		goto Obj02_SettleLeft;

	/* slow down when facing right and not pressing a direction */
	/* Obj02_SettleRight: */
	carry = W(d0) < W(d5);
	SETW(d0, W(d0) - W(d5));
	if (carry)
		SETW(d0, 0);
	w16(a0 + inertia, W(d0));
	goto Obj02_Traction;

/* slow down when facing left and not pressing a direction */
/* loc_1C208: */
Obj02_SettleLeft:
	carry = (u32)W(d0) + W(d5) > 0xFFFF;
	SETW(d0, W(d0) + W(d5));
	if (carry)
		SETW(d0, 0);
	w16(a0 + inertia, W(d0));

/* increase or decrease speed on the ground */
/* loc_1C214: */
Obj02_Traction:
	SETB(d0, r8(a0 + angle));
	CalcSine();
	MULS(d1, r16(a0 + inertia));
	ASR_L(d1, 8);
	w16(a0 + x_vel, W(d1));
	MULS(d0, r16(a0 + inertia));
	ASR_L(d0, 8);
	w16(a0 + y_vel, W(d0));

	Obj02_CheckWallsOnGround();
}

/* stops Tails from running through walls that meet the ground */
/* loc_1C232: */
void Obj02_CheckWallsOnGround(void)
{
	if (fix.wall_run_through_upside_down) {
		/* These lines were added in S3K to fix an oversight where Tails could
		 * run through walls if he is upside-down, or moving on a wall when
		 * his angle was exactly $80 (most noticeable in Carnival Night in S3A). */
		SETB(d0, r8(a0 + angle));
		SETB(d0, B(d0) & 0x3F); /* is Tails standing on a flat surface in any of the four quadrants? */
		if (B(d0) == 0)
			goto noearlyexit;   /* if yes, branch */
	}
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) + 0x40);
	if ((s8)B(d0) < 0)
		return;
noearlyexit:
	SETB(d1, 0x40);
	if (r16(a0 + inertia) == 0)
		return;
	if ((s16)r16(a0 + inertia) >= 0)
		SETW(d1, -W(d1));
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) + B(d1));
	{
		u16 saved = W(d0); /* move.w d0,-(sp) */
		CalcRoomInFront();
		SETW(d0, saved);   /* move.w (sp)+,d0 */
	}
	if ((s16)W(d1) >= 0)
		return;
	SETW(d1, W(d1) << 8);
	SETB(d0, B(d0) + 0x20);
	SETB(d0, B(d0) & 0xC0);
	if (B(d0) == 0)
		goto loc_1C29E;
	if (B(d0) == 0x40)
		goto loc_1C28C;
	if (B(d0) == 0x80)
		goto loc_1C286;
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d1));
	bset(a0 + status, status_player_pushing);
	w16(a0 + inertia, 0);
	return;

loc_1C286:
	w16(a0 + y_vel, r16(a0 + y_vel) - W(d1));
	return;

loc_1C28C:
	w16(a0 + x_vel, r16(a0 + x_vel) - W(d1));
	bset(a0 + status, status_player_pushing);
	w16(a0 + inertia, 0);
	return;

loc_1C29E:
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d1));
	/* return_1C2A2: */
}
/* End of subroutine Tails_Move */

/* loc_1C2A4: */
void Tails_MoveLeft(void)
{
	bool carry;

	SETW(d0, r16(a0 + inertia));
	if (W(d0) != 0 && (s16)W(d0) >= 0)
		goto Tails_TurnLeft; /* if Tails is already moving to the right, branch */

	if (!bset(a0 + status, status_player_x_flip)) {
		bclr(a0 + status, status_player_pushing);
		w8(a0 + prev_anim, AniIDSonAni_Run); /* force walking animation to restart if it's already in-progress */
	}
	SETW(d0, W(d0) - W(d5)); /* add acceleration to the left */
	SETW(d1, W(d6));
	SETW(d1, -W(d1));
	if (!((s16)W(d0) > (s16)W(d1))) {    /* compare new speed with top speed; if new speed is less than the maximum, branch */
		SETW(d0, W(d0) + W(d5));         /* remove this frame's acceleration change */
		if (!((s16)W(d0) <= (s16)W(d1))) /* compare speed with top speed; if speed was already greater than the maximum, branch */
			SETW(d0, W(d1));             /* limit speed on ground going left */
	}
	w16(a0 + inertia, W(d0));
	w8(a0 + anim, AniIDSonAni_Walk); /* use walking animation */
	return;

/* loc_1C2DE: */
Tails_TurnLeft:
	carry = W(d0) < W(d4);
	SETW(d0, W(d0) - W(d4));
	if (carry)
		SETW(d0, (u16)-0x80);
	w16(a0 + inertia, W(d0));
	if (fix.skid_speed_asymmetry) {
		SETB(d1, r8(a0 + angle));
		SETB(d1, B(d1) + 0x20);
		SETB(d1, B(d1) & 0xC0);
		if (B(d1) != 0)
			return;
	} else {
		/* These three instructions partially overwrite the inertia value in
		 * 'd0'! This causes the character to trigger their skidding
		 * animation at different speeds depending on whether they're going
		 * right or left. To fix this, make these instructions use 'd1'
		 * instead. */
		SETB(d0, r8(a0 + angle));
		SETB(d0, B(d0) + 0x20);
		SETB(d0, B(d0) & 0xC0);
		if (B(d0) != 0)
			return;
	}
	if ((s16)W(d0) < 0x400)
		return;
	w8(a0 + anim, AniIDSonAni_Stop); /* use "stopping" animation */
	bclr(a0 + status, status_player_x_flip);
	SETW(d0, SndID_Skidding);
	PlaySound();
	if (r8(a0 + air_left) < 12)
		return; /* if he's drowning, branch to not make dust */
	w8(Tails_Dust + routine, 6);
	w8(Tails_Dust + mapping_frame, 0x15);
	/* return_1C328: */
}

/* loc_1C32A: */
void Tails_MoveRight(void)
{
	bool carry;

	SETW(d0, r16(a0 + inertia));
	if ((s16)W(d0) < 0)
		goto Tails_TurnRight;
	if (bclr(a0 + status, status_player_x_flip)) {
		bclr(a0 + status, status_player_pushing);
		w8(a0 + prev_anim, AniIDSonAni_Run); /* force walking animation to restart if it's already in-progress */
	}
	SETW(d0, W(d0) + W(d5));             /* add acceleration to the right */
	if (!((s16)W(d0) < (s16)W(d6))) {    /* compare new speed with top speed; if new speed is less than the maximum, branch */
		SETW(d0, W(d0) - W(d5));         /* remove this frame's acceleration change */
		if (!((s16)W(d0) >= (s16)W(d6))) /* compare speed with top speed; if speed was already greater than the maximum, branch */
			SETW(d0, W(d6));             /* limit speed on ground going right */
	}
	w16(a0 + inertia, W(d0));
	w8(a0 + anim, AniIDSonAni_Walk); /* use walking animation */
	return;

/* loc_1C35E: */
Tails_TurnRight:
	carry = (u32)W(d0) + W(d4) > 0xFFFF;
	SETW(d0, W(d0) + W(d4));
	if (carry)
		SETW(d0, 0x80);
	w16(a0 + inertia, W(d0));
	if (fix.skid_speed_asymmetry) {
		SETB(d1, r8(a0 + angle));
		SETB(d1, B(d1) + 0x20);
		SETB(d1, B(d1) & 0xC0);
		if (B(d1) != 0)
			return;
	} else {
		/* These three instructions partially overwrite the inertia value in
		 * 'd0'! (see Tails_TurnLeft) */
		SETB(d0, r8(a0 + angle));
		SETB(d0, B(d0) + 0x20);
		SETB(d0, B(d0) & 0xC0);
		if (B(d0) != 0)
			return;
	}
	if ((s16)W(d0) > -0x400)
		return;
	w8(a0 + anim, AniIDSonAni_Stop); /* use "stopping" animation */
	bset(a0 + status, status_player_x_flip);
	SETW(d0, SndID_Skidding);        /* use "stopping" sound */
	PlaySound();
	if (r8(a0 + air_left) < 12)
		return; /* if he's drowning, branch to not make dust */
	w8(Tails_Dust + routine, 6);
	w8(Tails_Dust + mapping_frame, 0x15);
	/* return_1C3A8: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to change Tails' speed as he rolls
 * --------------------------------------------------------------------------- */

/* loc_1C3AA: */
void Tails_RollSpeed(void)
{
	bool carry;

	SETW(d6, r16(Tails_top_speed));
	SETW(d6, W(d6) << 1);
	SETW(d5, r16(Tails_acceleration));
	SETW(d5, (u16)((s16)W(d5) >> 1)); /* natural roll deceleration = 1/2 normal acceleration */
	if (fix.tails_roll_deceleration) {
		/* Matches 'Sonic_RollSpeed'. */
		SETW(d4, 0x20);
	} else {
		/* This code is outdated, matching the behaviour of Sonic in Sonic 1
		 * rather than in this game. */
		SETW(d4, r16(Tails_deceleration));
		SETW(d4, (u16)((s16)W(d4) >> 2)); /* controlled roll deceleration...
		                                   * interestingly, Tails is much worse at this than Sonic when underwater */
	}
	if (btst(a0 + status_secondary, status_secondary_sliding))
		goto Obj02_Roll_ResetScr;
	if (r16(a0 + move_lock) != 0)
		goto Tails_ApplyRollSpeed;
	if (btst(Ctrl_2_Held_Logical, button_left))  /* is left being pressed? */
		Tails_RollLeft();
	if (btst(Ctrl_2_Held_Logical, button_right)) /* is right being pressed? */
		Tails_RollRight();

/* loc_1C3E2: */
Tails_ApplyRollSpeed:
	SETW(d0, r16(a0 + inertia));
	if (W(d0) == 0)
		goto Tails_CheckRollStop;
	if ((s16)W(d0) < 0)
		goto Tails_ApplyRollSpeedLeft;

	/* Tails_ApplyRollSpeedRight: */
	carry = W(d0) < W(d5);
	SETW(d0, W(d0) - W(d5));
	if (carry)
		SETW(d0, 0);
	w16(a0 + inertia, W(d0));
	goto Tails_CheckRollStop;

/* loc_1C3F8: */
Tails_ApplyRollSpeedLeft:
	carry = (u32)W(d0) + W(d5) > 0xFFFF;
	SETW(d0, W(d0) + W(d5));
	if (carry)
		SETW(d0, 0);
	w16(a0 + inertia, W(d0));

/* loc_1C404 */
Tails_CheckRollStop:
	if (r16(a0 + inertia) != 0)
		goto Obj02_Roll_ResetScr;
	if (r8(a0 + pinball_mode) != 0) /* note: the spindash flag has a different meaning when Tails is already rolling -- it's used to mean he's not allowed to stop rolling */
		goto Tails_KeepRolling;
	bclr(a0 + status, status_player_rolling);
	w8(a0 + y_radius, 30 / 2); /* sets standing height to only slightly higher than rolling height, unlike Sonic */
	w8(a0 + x_radius, 18 / 2);
	w8(a0 + anim, AniIDSonAni_Wait);
	w16(a0 + y_pos, r16(a0 + y_pos) - 1);
	goto Obj02_Roll_ResetScr;

/* magically gives Tails an extra push if he's going to stop rolling where it's not allowed
 * (such as in an S-curve in HTZ or a stopper chamber in CNZ) */
/* loc_1C42E: */
Tails_KeepRolling:
	w16(a0 + inertia, 0x400);
	if (!btst(a0 + status, status_player_x_flip))
		goto Obj02_Roll_ResetScr;
	w16(a0 + inertia, -r16(a0 + inertia));

/* resets the screen to normal while rolling, like Obj02_ResetScr */
/* loc_1C440: */
Obj02_Roll_ResetScr:
	ResetCameraBiasP2();

	/* loc_1C452: Tails_SetRollSpeed: */
	SETB(d0, r8(a0 + angle));
	CalcSine();
	MULS(d0, r16(a0 + inertia));
	ASR_L(d0, 8);
	w16(a0 + y_vel, W(d0)); /* set y velocity based on $14 and angle */
	MULS(d1, r16(a0 + inertia));
	ASR_L(d1, 8);
	if ((s16)W(d1) > 0x1000)
		SETW(d1, 0x1000);        /* limit Tails' speed rolling right */
	if ((s16)W(d1) < -0x1000)
		SETW(d1, (u16)-0x1000);  /* limit Tails' speed rolling left */
	w16(a0 + x_vel, W(d1)); /* set x velocity based on $14 and angle */
	Obj02_CheckWallsOnGround();
}

/* loc_1C488: */
void Tails_RollLeft(void)
{
	bool carry;

	SETW(d0, r16(a0 + inertia));
	if (W(d0) != 0 && (s16)W(d0) >= 0)
		goto Tails_BrakeRollingRight;
	bset(a0 + status, status_player_x_flip);
	w8(a0 + anim, AniIDSonAni_Roll); /* use "rolling" animation */
	return;

/* loc_1C49E: */
Tails_BrakeRollingRight:
	carry = W(d0) < W(d4);
	SETW(d0, W(d0) - W(d4)); /* reduce rightward rolling speed */
	if (carry)
		SETW(d0, (u16)-0x80);
	w16(a0 + inertia, W(d0));
}

/* loc_1C4AC: */
void Tails_RollRight(void)
{
	bool carry;

	SETW(d0, r16(a0 + inertia));
	if ((s16)W(d0) < 0)
		goto Tails_BrakeRollingLeft;
	bclr(a0 + status, status_player_x_flip);
	w8(a0 + anim, AniIDSonAni_Roll); /* use "rolling" animation */
	return;

/* loc_1C4C0: */
Tails_BrakeRollingLeft:
	carry = (u32)W(d0) + W(d4) > 0xFFFF;
	SETW(d0, W(d0) + W(d4)); /* reduce leftward rolling speed */
	if (carry)
		SETW(d0, 0x80);
	w16(a0 + inertia, W(d0));
}

/* ---------------------------------------------------------------------------
 * Subroutine for moving Tails left or right when he's in the air
 * --------------------------------------------------------------------------- */

/* loc_1C4CE: */
void Tails_ChgJumpDir(void)
{
	bool carry;

	SETW(d6, r16(Tails_top_speed));
	SETW(d5, r16(Tails_acceleration));
	SETW(d5, W(d5) << 1);
	if (btst(a0 + status, status_player_rolljumping)) /* did Tails jump from rolling? */
		goto Obj02_Jump_ResetScr;                     /* if yes, branch to skip midair control */
	SETW(d0, r16(a0 + x_vel));
	if (btst(Ctrl_2_Held_Logical, button_left)) { /* if not holding left, branch */
		bset(a0 + status, status_player_x_flip);
		SETW(d0, W(d0) - W(d5));         /* add acceleration to the left */
		SETW(d1, W(d6));
		SETW(d1, -W(d1));
		if (!((s16)W(d0) > (s16)W(d1)))  /* compare new speed with top speed; if new speed is less than the maximum, branch */
			SETW(d0, W(d1));             /* limit speed in air going left, even if Tails was already going faster (speed limit/cap) */
	}
	if (btst(Ctrl_2_Held_Logical, button_right)) { /* if not holding right, branch */
		bclr(a0 + status, status_player_x_flip);
		SETW(d0, W(d0) + W(d5));         /* accelerate right in the air */
		if (!((s16)W(d0) < (s16)W(d6)))  /* compare new speed with top speed; if new speed is less than the maximum, branch */
			SETW(d0, W(d6));             /* limit speed in air going right, even if Tails was already going faster (speed limit/cap) */
	}
	/* Obj02_JumpMove: */
	w16(a0 + x_vel, W(d0));

/* loc_1C518: Obj02_ResetScr2: */
Obj02_Jump_ResetScr:
	ResetCameraBiasP2();

	/* loc_1C52A: Tails_JumpPeakDecelerate: */
	if (r16(a0 + y_vel) < (u16)-0x400) /* is Tails moving faster than -$400 upwards? */
		return;                        /* if yes, return */
	SETW(d0, r16(a0 + x_vel));
	SETW(d1, W(d0));
	SETW(d1, (u16)((s16)W(d1) >> 5)); /* d1 = x_velocity / 32 */
	if (W(d1) == 0)
		return;                       /* return if d1 is 0 */
	if ((s16)W(d1) < 0)
		goto Tails_JumpPeakDecelerateLeft;

	/* Tails_JumpPeakDecelerateRight: */
	carry = W(d0) < W(d1);
	SETW(d0, W(d0) - W(d1)); /* reduce x velocity by d1 */
	if (carry)
		SETW(d0, 0);
	w16(a0 + x_vel, W(d0));
	return;

/* loc_1C54C: */
Tails_JumpPeakDecelerateLeft:
	carry = W(d0) < W(d1);
	SETW(d0, W(d0) - W(d1)); /* reduce x velocity by d1 */
	if (!carry)
		SETW(d0, 0);
	w16(a0 + x_vel, W(d0));
	/* return_1C558: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to prevent Tails from leaving the boundaries of a level
 * --------------------------------------------------------------------------- */

/* loc_1C55A: */
void Tails_LevelBound(void)
{
	d1 = r32(a0 + x_pos);
	SETW(d0, r16(a0 + x_vel));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 8;
	d1 += d0;
	SWAP(d1);
	SETW(d0, r16(Tails_Min_X_pos));
	SETW(d0, W(d0) + 0x10);
	if (W(d0) > W(d1))             /* has Tails touched the left boundary? */
		goto Tails_Boundary_Sides; /* if yes, branch */
	SETW(d0, r16(Tails_Max_X_pos));
	SETW(d0, W(d0) + screen_width - 24); /* screen width - Tails's width_pixels */
	if (r8(Current_Boss_ID) == 0)
		SETW(d0, W(d0) + 0x40);
	if (W(d0) <= W(d1))            /* has Tails touched the right boundary? */
		goto Tails_Boundary_Sides; /* if yes, branch */

/* loc_1C58C: */
Tails_Boundary_CheckBottom:
	SETW(d0, r16(Tails_Max_Y_pos));
	if (fix.pit_death_while_camera_lowers) {
		/* The original code does not consider that the camera boundary
		 * may be in the middle of lowering itself, which is why going
		 * down the S-tunnel in Green Hill Zone Act 1 fast enough can
		 * kill Sonic. */
		SETW(d1, r16(Camera_Max_Y_pos_target));
		if (!(W(d1) < W(d0)))
			SETW(d0, W(d1));
	}
	SETW(d0, W(d0) + screen_height);
	if (!((s16)W(d0) < (s16)r16(a0 + y_pos))) /* has Tails touched the bottom boundary? */
		return;
	/* Tails_Boundary_Bottom: */
	if (fix.killcharacter_dangling_a2) {
		/* a2 needs to be set here, otherwise KillCharacter
		 * will access a dangling pointer! */
		a2 = a0;
	}
	KillCharacter(); /* JmpTo2_KillCharacter */
	return;

/* loc_1C5A0: */
Tails_Boundary_Sides:
	w16(a0 + x_pos, W(d0));
	w16(a0 + x_pos + 2, 0); /* subpixel x */
	w16(a0 + x_vel, 0);
	w16(a0 + inertia, 0);
	goto Tails_Boundary_CheckBottom;
}

/* ---------------------------------------------------------------------------
 * Subroutine allowing Tails to start rolling when he's moving
 * --------------------------------------------------------------------------- */

/* loc_1C5B8: */
void Tails_Roll(void)
{
	if (btst(a0 + status_secondary, status_secondary_sliding))
		return;
	SETW(d0, r16(a0 + inertia)); /* mvabs.w inertia(a0),d0 */
	if ((s16)W(d0) < 0)
		SETW(d0, -W(d0));
	if (W(d0) < 0x80)            /* is Tails moving at $80 speed or faster? */
		return;                  /* if not, branch */
	SETB(d0, r8(Ctrl_2_Held_Logical));
	SETB(d0, B(d0) & (button_left_mask | button_right_mask)); /* is left/right being pressed? */
	if (B(d0) != 0)
		return;                  /* if yes, branch */
	if (!btst(Ctrl_2_Held_Logical, button_down)) /* is down being pressed? */
		return;
	/* return_1C5DE: Obj02_NoRoll: */

	/* loc_1C5E0: Obj02_ChkRoll: */
	if (btst(a0 + status, status_player_rolling)) /* is Tails already rolling? */
		return;

	/* loc_1C5EA: Obj02_DoRoll: */
	bset(a0 + status, status_player_rolling);
	w8(a0 + y_radius, 28 / 2);
	w8(a0 + x_radius, 14 / 2);
	w8(a0 + anim, AniIDSonAni_Roll); /* use "rolling" animation */
	w16(a0 + y_pos, r16(a0 + y_pos) + 1);
	SETW(d0, SndID_Roll);
	PlaySound();                     /* play rolling sound */
	if (r16(a0 + inertia) != 0)
		return;
	w16(a0 + inertia, 0x200);
	/* return_1C61C: */
}

/* ---------------------------------------------------------------------------
 * Subroutine allowing Tails to jump
 * Returns true when Tails jumped: the original then pops the return address,
 * so the caller must return at once.
 * --------------------------------------------------------------------------- */

/* loc_1C61E: */
bool Tails_Jump(void)
{
	SETB(d0, r8(Ctrl_2_Press_Logical));
	SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask)); /* is A, B or C pressed? */
	if (B(d0) == 0)
		return false;       /* if not, return */
	d0 = 0;
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) + 0x80);
	CalcRoomOverHead();
	if ((s16)W(d1) < 6)     /* does Tails have enough room to jump? */
		return false;       /* if not, branch */
	SETW(d2, tails_jumpspeed);
	if (btst(a0 + status, status_player_underwater)) /* Test if underwater */
		SETW(d2, tails_jumpspeed - 0x300);           /* set lower jump speed if underwater */
	d0 = 0;
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) - 0x40);
	CalcSine();
	MULS(d1, W(d2));
	ASR_L(d1, 8);
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d1)); /* make Tails jump (in X... this adds nothing on level ground) */
	MULS(d0, W(d2));
	ASR_L(d0, 8);
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d0)); /* make Tails jump (in Y) */
	bset(a0 + status, status_player_in_air);
	bclr(a0 + status, status_player_pushing);
	/* addq.l #4,sp: every path from here returns true */
	w8(a0 + jumping, 1);
	w8(a0 + stick_to_convex, 0);
	SETW(d0, SndID_Jump);
	PlaySound(); /* play jumping sound */
	if (!fix.rolljump_standing_hitbox) {
		/* These lines are a remnant of the victory animation that would play
		 * when jumping at the end of a stage in the Sonic 1 prototype. Not only
		 * are these two lines now useless, they also cause Tails to incorrectly
		 * reset to his standing collision when roll-jumping. */
		w8(a0 + y_radius, 30 / 2);
		w8(a0 + x_radius, 18 / 2);
	}
	if (btst(a0 + status, status_player_rolling))
		goto Tails_RollJump;
	w8(a0 + y_radius, 28 / 2);
	w8(a0 + x_radius, 14 / 2);
	w8(a0 + anim, AniIDSonAni_Roll); /* use "jumping" animation */
	bset(a0 + status, status_player_rolling);
	w16(a0 + y_pos, r16(a0 + y_pos) + 1);
	/* return_1C6C2: */
	return true;

/* loc_1C6C4: */
Tails_RollJump:
	bset(a0 + status, status_player_rolljumping); /* set the rolling+jumping flag */
	return true;
}

/* loc_1C6CC: */
void Tails_JumpHeight(void)
{
	if (r8(a0 + jumping) == 0) /* is Tails jumping? */
		goto Tails_UpVelCap;   /* if not, branch */

	SETW(d1, (u16)-0x400);
	if (btst(a0 + status, status_player_underwater)) /* is Tails underwater? */
		SETW(d1, (u16)-0x200);
	if ((s16)W(d1) <= (s16)r16(a0 + y_vel)) /* is Tails going up faster than d1? */
		return;                             /* if not, branch */
	SETB(d0, r8(Ctrl_2_Held_Logical));
	SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask)); /* is a jump button pressed? */
	if (B(d0) != 0)
		return;                 /* if yes, branch */
	w16(a0 + y_vel, W(d1));     /* immediately reduce Tails's upward speed to d1 */
	return;

/* loc_1C6F8: */
Tails_UpVelCap:
	if (r8(a0 + pinball_mode) != 0)     /* is Tails charging a spindash or in a rolling-only area? */
		return;                         /* if yes, return */
	if ((s16)r16(a0 + y_vel) >= -0xFC0) /* is Tails moving up really fast? */
		return;                         /* if not, return */
	w16(a0 + y_vel, (u16)-0xFC0);       /* cap upward speed */
	/* return_1C70C: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to check for starting to charge a spindash
 * Returns true when it popped the return address (a spin dash was started
 * or is charging): the caller must return at once.
 * --------------------------------------------------------------------------- */

/* loc_1C70E: */
bool Tails_CheckSpindash(void)
{
	if (r8(a0 + spindash_flag) != 0) {
		Tails_UpdateSpindash(); /* (it always pops the return address) */
		return true;
	}
	if (r8(a0 + anim) != AniIDSonAni_Duck)
		return false;
	SETB(d0, r8(Ctrl_2_Press_Logical));
	SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask));
	if (B(d0) == 0)
		return false;
	w8(a0 + anim, AniIDSonAni_Spindash);
	SETW(d0, SndID_SpindashRev);
	PlaySound();
	/* addq.l #4,sp */
	w8(a0 + spindash_flag, 1);
	w16(a0 + spindash_counter, 0);
	if (!(r8(a0 + air_left) < 12))  /* if he's drowning, branch to not make dust */
		w8(Tails_Dust + anim, 2);

	/* loc_1C754: */
	Tails_LevelBound();
	AnglePos();
	/* return_1C75C: */
	return true;
}

/* ---------------------------------------------------------------------------
 * Subrouting to update an already-charging spindash
 * (always pops the return address)
 * --------------------------------------------------------------------------- */

/* loc_1C75E: */
void Tails_UpdateSpindash(void)
{
	SETB(d0, r8(Ctrl_2_Held_Logical));
	if ((B(d0) >> button_down) & 1)
		goto Tails_ChargingSpindash;

	/* unleash the charged spindash and start rolling quickly: */
	w8(a0 + y_radius, 28 / 2);
	w8(a0 + x_radius, 14 / 2);
	w8(a0 + anim, AniIDSonAni_Roll);
	w16(a0 + y_pos, r16(a0 + y_pos) + 1); /* add the difference between Tails' rolling and standing heights */
	w8(a0 + spindash_flag, 0);
	d0 = 0;
	SETB(d0, r8(a0 + spindash_counter));
	SETW(d0, W(d0) + W(d0));
	w16(a0 + inertia, r16(Tails_SpindashSpeeds + EXT16(W(d0)))); /* word_1C7CE */

	/* Determine how long to lag the camera for.
	 * Notably, the faster Tails goes, the less the camera lags.
	 * This is seemingly to prevent Tails from going off-screen. */
	SETW(d0, r16(a0 + inertia));
	SETW(d0, W(d0) - 0x800); /* $800 is the lowest spin dash speed */
	if (fix.spindash_camera_jerk) {
		/* To fix a bug in 'ScrollHoriz', we need an extra variable, so this
		 * code has been modified to make the delay value only a single byte.
		 * The lower byte has been repurposed to hold a copy of the position
		 * array index at the time that the spin dash was released.
		 * This is used by the fixed 'ScrollHoriz'. */
		SETW(d0, W(d0) >> 7);
		SETW(d0, -W(d0));
		SETW(d0, W(d0) + 0x20);
		w8(Horiz_scroll_delay_val_P2, B(d0));
		/* Back up the position array index for later. */
		w8(Horiz_scroll_delay_val_P2 + 1, r8(Tails_Pos_Record_Index + 1));
	} else {
		SETW(d0, W(d0) + W(d0));
		SETW(d0, W(d0) & 0x1F00); /* This line is not necessary, as none of the removed bits are ever set in the first place */
		SETW(d0, -W(d0));
		SETW(d0, W(d0) + 0x2000);
		w16(Horiz_scroll_delay_val_P2, W(d0));
	}

	if (btst(a0 + status, status_player_x_flip))
		w16(a0 + inertia, -r16(a0 + inertia));
	bset(a0 + status, status_player_rolling);
	w8(Tails_Dust + anim, 0);
	SETW(d0, SndID_SpindashRelease); /* spindash zoom sound */
	PlaySound();
	goto loc_1C828;

/* loc_1C7E0: */
Tails_ChargingSpindash: /* If still charging the dash... */
	if (r16(a0 + spindash_counter) != 0) {
		bool carry;
		SETW(d0, r16(a0 + spindash_counter));
		SETW(d0, W(d0) >> 5);
		carry = r16(a0 + spindash_counter) < W(d0);
		w16(a0 + spindash_counter, r16(a0 + spindash_counter) - W(d0));
		if (carry)
			w16(a0 + spindash_counter, 0);
	}

	/* loc_1C7F8: */
	SETB(d0, r8(Ctrl_2_Press_Logical));
	SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask));
	if (B(d0) == 0)
		goto loc_1C828;
	w16(a0 + anim, (AniIDSonAni_Spindash << 8) | (AniIDSonAni_Walk << 0));
	SETW(d0, SndID_SpindashRev);
	PlaySound();
	w16(a0 + spindash_counter, r16(a0 + spindash_counter) + 0x200);
	if (r16(a0 + spindash_counter) < 0x800)
		goto loc_1C828;
	w16(a0 + spindash_counter, 0x800);

loc_1C828:
	/* addq.l #4,sp */
	ResetCameraBiasP2();

	/* loc_1C83C: */
	Tails_LevelBound();
	AnglePos();
}

/* ---------------------------------------------------------------------------
 * Subroutine to slow Tails walking up a slope
 * --------------------------------------------------------------------------- */

/* loc_1C846: */
void Tails_SlopeResist(void)
{
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) + 0x60);
	if (B(d0) >= 0xC0)
		return;
	SETB(d0, r8(a0 + angle));
	CalcSine();
	MULS(d0, 0x20);
	ASR_L(d0, 8);
	if (r16(a0 + inertia) == 0)
		return;
	if ((s16)r16(a0 + inertia) < 0)
		goto loc_1C876;
	if (W(d0) != 0)
		w16(a0 + inertia, r16(a0 + inertia) + W(d0)); /* change Tails' $14 */
	return;

loc_1C876:
	w16(a0 + inertia, r16(a0 + inertia) + W(d0));
	/* return_1C87A: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to push Tails down a slope while he's rolling
 * --------------------------------------------------------------------------- */

/* loc_1C87C: */
void Tails_RollRepel(void)
{
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) + 0x60);
	if (B(d0) >= (u8)-0x40)
		return;
	SETB(d0, r8(a0 + angle));
	CalcSine();
	MULS(d0, 0x50);
	ASR_L(d0, 8);
	if ((s16)r16(a0 + inertia) < 0)
		goto loc_1C8AC;
	if ((s16)W(d0) < 0)
		ASR_L(d0, 2);

	/* loc_1C8A6: */
	w16(a0 + inertia, r16(a0 + inertia) + W(d0));
	return;

loc_1C8AC:
	if ((s16)W(d0) >= 0)
		ASR_L(d0, 2);

	/* loc_1C8B2: */
	w16(a0 + inertia, r16(a0 + inertia) + W(d0));
	/* return_1C8B6: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to push Tails down a slope
 * --------------------------------------------------------------------------- */

/* loc_1C8B8: */
void Tails_SlopeRepel(void)
{
	/* nop */
	if (r8(a0 + stick_to_convex) != 0)
		return;
	if (r16(a0 + move_lock) != 0)
		goto loc_1C8F4;
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) + 0x20);
	SETB(d0, B(d0) & 0xC0);
	if (B(d0) == 0)
		return;
	SETW(d0, r16(a0 + inertia)); /* mvabs.w inertia(a0),d0 */
	if ((s16)W(d0) < 0)
		SETW(d0, -W(d0));
	if (W(d0) >= 0x280)
		return;
	w16(a0 + inertia, 0);
	bset(a0 + status, status_player_in_air);
	w16(a0 + move_lock, 0x1E);
	/* return_1C8F2: */
	return;

loc_1C8F4:
	w16(a0 + move_lock, r16(a0 + move_lock) - 1);
}

/* ---------------------------------------------------------------------------
 * Subroutine to return Tails' angle to 0 as he jumps
 * --------------------------------------------------------------------------- */

/* loc_1C8FA: */
void Tails_JumpAngle(void)
{
	bool carry;

	SETB(d0, r8(a0 + angle)); /* get Tails' angle */
	if (B(d0) == 0)
		goto do_flip;         /* if already 0, branch (Tails_JumpFlip) */
	if ((s8)B(d0) >= 0)
		goto loc_1C90A;       /* if higher than 0, branch */

	carry = B(d0) > 0xFF - 2;
	SETB(d0, B(d0) + 2);      /* increase angle */
	if (carry)
		d0 = 0;
	/* BranchTo_Tails_JumpAngleSet */
	goto Tails_JumpAngleSet;

loc_1C90A:
	carry = B(d0) < 2;
	SETB(d0, B(d0) - 2);      /* decrease angle */
	if (carry)
		d0 = 0;

/* loc_1C910: */
Tails_JumpAngleSet:
	w8(a0 + angle, B(d0));
	/* continue straight to Tails_JumpFlip */
do_flip:
	Tails_JumpFlip();
}

/* ---------------------------------------------------------------------------
 * Updates Tails' secondary angle if he's tumbling
 * --------------------------------------------------------------------------- */

/* loc_1C914: */
void Tails_JumpFlip(void)
{
	bool carry;

	SETB(d0, r8(a0 + flip_angle));
	if (B(d0) == 0)
		return;
	if ((s16)r16(a0 + inertia) < 0)
		goto Tails_JumpLeftFlip;
/* loc_1C920: */
Tails_JumpRightFlip:
	SETB(d1, r8(a0 + flip_speed));
	carry = (unsigned)B(d0) + B(d1) > 0xFF;
	SETB(d0, B(d0) + B(d1));
	if (!carry)
		goto Tails_JumpFlipSet;
	carry = r8(a0 + flips_remaining) < 1;
	w8(a0 + flips_remaining, r8(a0 + flips_remaining) - 1);
	if (!carry)
		goto Tails_JumpFlipSet;
	w8(a0 + flips_remaining, 0);
	d0 = 0;
	/* BranchTo_Tails_JumpFlipSet */
	goto Tails_JumpFlipSet;

/* loc_1C938: */
Tails_JumpLeftFlip:
	if (r8(a0 + flip_turned) != 0)
		goto Tails_JumpRightFlip;
	SETB(d1, r8(a0 + flip_speed));
	carry = B(d0) < B(d1);
	SETB(d0, B(d0) - B(d1));
	if (!carry)
		goto Tails_JumpFlipSet;
	carry = r8(a0 + flips_remaining) < 1;
	w8(a0 + flips_remaining, r8(a0 + flips_remaining) - 1);
	if (!carry)
		goto Tails_JumpFlipSet;
	w8(a0 + flips_remaining, 0);
	d0 = 0;
/* loc_1C954: */
Tails_JumpFlipSet:
	w8(a0 + flip_angle, B(d0));
	/* return_1C958: */
}

/* ---------------------------------------------------------------------------
 * Subroutine for Tails to interact with the floor and walls when he's in the air
 * --------------------------------------------------------------------------- */

/* loc_1C95A: Tails_Floor: */
void Tails_DoLevelCollision(void)
{
	w32(Collision_addr, Primary_Collision);
	if (r8(a0 + top_solid_bit) != 0xC)
		w32(Collision_addr, Secondary_Collision);
	SETB(d5, r8(a0 + lrb_solid_bit));
	SETW(d1, r16(a0 + x_vel));
	SETW(d2, r16(a0 + y_vel));
	CalcAngle();
	SETB(d0, B(d0) - 0x20);
	SETB(d0, B(d0) & 0xC0);
	if (B(d0) == 0x40)
		goto Tails_HitLeftWall;
	if (B(d0) == 0x80)
		goto Tails_HitCeilingAndWalls;
	if (B(d0) == 0xC0)
		goto Tails_HitRightWall;
	CheckLeftWallDist();
	if ((s16)W(d1) < 0) {
		w16(a0 + x_pos, r16(a0 + x_pos) - W(d1));
		w16(a0 + x_vel, 0); /* stop Tails since he hit a wall */
	}
	CheckRightWallDist();
	if ((s16)W(d1) < 0) {
		w16(a0 + x_pos, r16(a0 + x_pos) + W(d1));
		w16(a0 + x_vel, 0); /* stop Tails since he hit a wall */
	}
	Sonic_CheckFloor();
	if ((s16)W(d1) >= 0)
		return;
	SETB(d2, r8(a0 + y_vel));
	SETB(d2, B(d2) + 8);
	SETB(d2, -B(d2));
	if (!((s8)B(d1) >= (s8)B(d2))) {
		if ((s8)B(d0) < (s8)B(d2))
			return;
	}
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w8(a0 + angle, B(d3));
	Tails_ResetOnFloor();
	SETB(d0, B(d3));
	SETB(d0, B(d0) + 0x20);
	SETB(d0, B(d0) & 0x40);
	if (B(d0) != 0)
		goto loc_1CA18;
	SETB(d0, B(d3));
	SETB(d0, B(d0) + 0x10);
	SETB(d0, B(d0) & 0x20);
	if (B(d0) == 0)
		goto loc_1CA0A;
	asr_mem(a0 + y_vel);
	goto loc_1CA2C;

loc_1CA0A:
	w16(a0 + y_vel, 0);
	w16(a0 + inertia, r16(a0 + x_vel));
	return;

loc_1CA18:
	w16(a0 + x_vel, 0); /* stop Tails since he hit a wall */
	if ((s16)r16(a0 + y_vel) <= 0xFC0)
		goto loc_1CA2C;
	w16(a0 + y_vel, 0xFC0);

loc_1CA2C:
	w16(a0 + inertia, r16(a0 + y_vel));
	if ((s8)B(d3) >= 0)
		return;
	w16(a0 + inertia, -r16(a0 + inertia));
	/* return_1CA3A: */
	return;

/* loc_1CA3C: */
Tails_HitLeftWall:
	CheckLeftWallDist();
	if ((s16)W(d1) >= 0)
		goto Tails_HitCeiling; /* branch if distance is positive (not inside wall) */
	w16(a0 + x_pos, r16(a0 + x_pos) - W(d1));
	w16(a0 + x_vel, 0);        /* stop Tails since he hit a wall */
	w16(a0 + inertia, r16(a0 + y_vel));
	return;

/* loc_1CA56: */
Tails_HitCeiling:
	Sonic_CheckCeiling();
	if ((s16)W(d1) >= 0)
		goto Tails_HitFloor;   /* branch if distance is positive (not inside ceiling) */
	w16(a0 + y_pos, r16(a0 + y_pos) - W(d1));
	if ((s16)r16(a0 + y_vel) >= 0)
		return;
	w16(a0 + y_vel, 0);        /* stop Tails in y since he hit a ceiling */
	/* return_1CA6E: */
	return;

/* loc_1CA70: */
Tails_HitFloor:
	if ((s16)r16(a0 + y_vel) < 0)
		return;
	Sonic_CheckFloor();
	if ((s16)W(d1) >= 0)
		return;
	if (fix.air_floor_clip_from_below) {
		/* See explanation in Sonic_HitFloor */
		SETB(d2, r8(a0 + y_vel)); /* get Tails' fall speed at the time of impact (upper byte only, pixel delta) */
		SETB(d2, B(d2) + 8);      /* increase it by one tile */
		SETB(d2, -B(d2));         /* mirror it */
		if (!((s8)B(d1) >= (s8)B(d2))) { /* is result bigger than distance to floor? */
			if ((s8)B(d0) < (s8)B(d2))   /* is result bigger than distance to floor? (sloped variant) */
				return;                  /* if not, branch */
		}
	}
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w8(a0 + angle, B(d3));
	Tails_ResetOnFloor();
	w16(a0 + y_vel, 0);
	w16(a0 + inertia, r16(a0 + x_vel));
	/* return_1CA96: */
	return;

/* loc_1CA98: */
Tails_HitCeilingAndWalls:
	CheckLeftWallDist();
	if ((s16)W(d1) < 0) {
		w16(a0 + x_pos, r16(a0 + x_pos) - W(d1));
		w16(a0 + x_vel, 0); /* stop Tails since he hit a wall */
	}
	CheckRightWallDist();
	if ((s16)W(d1) < 0) {
		w16(a0 + x_pos, r16(a0 + x_pos) + W(d1));
		w16(a0 + x_vel, 0); /* stop Tails since he hit a wall */
	}
	Sonic_CheckCeiling();
	if ((s16)W(d1) >= 0)
		return;
	w16(a0 + y_pos, r16(a0 + y_pos) - W(d1));
	SETB(d0, B(d3));
	SETB(d0, B(d0) + 0x20);
	SETB(d0, B(d0) & 0x40);
	if (B(d0) != 0)
		goto loc_1CADC;
	w16(a0 + y_vel, 0); /* stop Tails in y since he hit a ceiling */
	return;

loc_1CADC:
	w8(a0 + angle, B(d3));
	Tails_ResetOnFloor();
	w16(a0 + inertia, r16(a0 + y_vel));
	if ((s8)B(d3) >= 0)
		return;
	w16(a0 + inertia, -r16(a0 + inertia));
	/* return_1CAF2: */
	return;

/* loc_1CAF4: */
Tails_HitRightWall:
	CheckRightWallDist();
	if ((s16)W(d1) >= 0)
		goto Tails_HitCeiling2;
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d1));
	w16(a0 + x_vel, 0); /* stop Tails since he hit a wall */
	w16(a0 + inertia, r16(a0 + y_vel));
	return;

/* identical to Tails_HitCeiling... */
/* loc_1CB0E: */
Tails_HitCeiling2:
	Sonic_CheckCeiling();
	if ((s16)W(d1) >= 0)
		goto Tails_HitFloor2;
	w16(a0 + y_pos, r16(a0 + y_pos) - W(d1));
	if ((s16)r16(a0 + y_vel) >= 0)
		return;
	w16(a0 + y_vel, 0); /* stop Tails in y since he hit a ceiling */
	/* return_1CB26: */
	return;

/* identical to Tails_HitFloor... */
/* loc_1CB28: */
Tails_HitFloor2:
	if ((s16)r16(a0 + y_vel) < 0)
		return;
	Sonic_CheckFloor();
	if ((s16)W(d1) >= 0)
		return;
	if (fix.air_floor_clip_from_below) {
		/* See explanation in Sonic_HitFloor */
		SETB(d2, r8(a0 + y_vel)); /* get Tails' fall speed at the time of impact (upper byte only, pixel delta) */
		SETB(d2, B(d2) + 8);      /* increase it by one tile */
		SETB(d2, -B(d2));         /* mirror it */
		if (!((s8)B(d1) >= (s8)B(d2))) { /* is result bigger than distance to floor? */
			if ((s8)B(d0) < (s8)B(d2))   /* is result bigger than distance to floor? (sloped variant) */
				return;                  /* if not, branch */
		}
	}
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w8(a0 + angle, B(d3));
	Tails_ResetOnFloor();
	w16(a0 + y_vel, 0);
	w16(a0 + inertia, r16(a0 + x_vel));
	/* return_1CB4E: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to reset Tails' mode when he lands on the floor
 * --------------------------------------------------------------------------- */

/* loc_1CB50: */
void Tails_ResetOnFloor(void)
{
	if (r8(a0 + pinball_mode) != 0) {
		Tails_ResetOnFloor_Part3();
		return;
	}
	w8(a0 + anim, AniIDSonAni_Walk);
	Tails_ResetOnFloor_Part2();
}

/* loc_1CB5C: */
void Tails_ResetOnFloor_Part2(void)
{
	if (btst(a0 + status, status_player_rolling)) {
		bclr(a0 + status, status_player_rolling);
		w8(a0 + y_radius, 30 / 2);       /* this slightly increases Tails' collision height to standing */
		w8(a0 + x_radius, 18 / 2);
		w8(a0 + anim, AniIDSonAni_Walk); /* use running/walking/standing animation */
		w16(a0 + y_pos, r16(a0 + y_pos) - 1); /* move Tails up 1 pixel so the increased height doesn't push him slightly into the ground */
	}
	Tails_ResetOnFloor_Part3();
}

/* loc_1CB80: */
void Tails_ResetOnFloor_Part3(void)
{
	bclr(a0 + status, status_player_in_air);
	bclr(a0 + status, status_player_pushing);
	bclr(a0 + status, status_player_rolljumping);
	w8(a0 + jumping, 0);
	/* Without this check (fixBugs), AI Tails will ruin the player's
	 * combo when he touches the floor. */
	if (!fix.tails_cpu_resets_chain_bonus || r16(Player_mode) == 2)
		w16(Chain_Bonus_counter, 0);
	w8(a0 + flip_angle, 0);
	w8(a0 + flip_turned, 0);
	w8(a0 + flips_remaining, 0);
	w16(Tails_Look_delay_counter, 0);
	if (r8(a0 + anim) != AniIDSonAni_Hang2)
		return;
	w8(a0 + anim, AniIDSonAni_Walk);
	/* return_1CBC4: */
}

/* ===========================================================================
 * ---------------------------------------------------------------------------
 * Tails when he gets hurt
 * --------------------------------------------------------------------------- */
/* loc_1CBC6: */
void Obj02_Hurt(void)
{
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x30);
	if (btst(a0 + status, status_player_underwater))
		w16(a0 + y_vel, r16(a0 + y_vel) - 0x20);
	if (r16(Camera_Min_Y_pos) == (u16)-0x100)
		w16(a0 + y_pos, r16(a0 + y_pos) & 0x7FF);
	Tails_HurtStop();
	Tails_LevelBound();
	Tails_RecordPos();
	Tails_Animate();
	LoadTailsDynPLC();
	DisplaySprite();
}

/* loc_1CC08: */
void Tails_HurtStop(void)
{
	if (fix.killcharacter_dangling_a2) {
		/* a2 needs to be set here, otherwise KillCharacter
		 * will access a dangling pointer! */
		a2 = a0;
	}
	SETW(d0, r16(Tails_Max_Y_pos));
	if (fix.pit_death_while_camera_lowers) {
		/* The original code does not consider that the camera boundary
		 * may be in the middle of lowering itself, which is why going
		 * down the S-tunnel in Green Hill Zone Act 1 fast enough can
		 * kill Sonic. */
		SETW(d1, r16(Camera_Max_Y_pos_target));
		if (!(W(d1) < W(d0)))
			SETW(d0, W(d1));
	}
	SETW(d0, W(d0) + screen_height);
	if ((s16)W(d0) < (s16)r16(a0 + y_pos)) {
		KillCharacter(); /* JmpTo2_KillCharacter */
		return;
	}
	Tails_DoLevelCollision();
	if (btst(a0 + status, status_player_in_air))
		return;
	d0 = 0;
	w16(a0 + y_vel, W(d0));
	w16(a0 + x_vel, W(d0));
	w16(a0 + inertia, W(d0));
	w8(a0 + obj_control, B(d0));
	w8(a0 + anim, AniIDSonAni_Walk);
	w8(a0 + routine, 2); /* => Obj02_Control */
	w16(a0 + invulnerable_time, 0x78);
	w8(a0 + spindash_flag, 0);
	/* return_1CC4E: */
}

/* ---------------------------------------------------------------------------
 * Tails when he dies
 * .
 * --------------------------------------------------------------------------- */

/* loc_1CC50: */
void Obj02_Dead(void)
{
	Obj02_CheckGameOver();
	ObjectMoveAndFall();
	Tails_RecordPos();
	Tails_Animate();
	LoadTailsDynPLC();
	DisplaySprite();
}

/* loc_1CC6C: */
void Obj02_CheckGameOver(void)
{
	if (r16(Player_mode) == 2) { /* is it a Tails Alone game? */
		CheckGameOver();         /* if yes, branch... goodness, code reuse */
		return;
	}
	w8(Scroll_lock_P2, 1);
	w8(a0 + spindash_flag, 0);
	SETW(d0, r16(Tails_Max_Y_pos));
	SETW(d0, W(d0) + 0x100);
	if ((s16)W(d0) >= (s16)r16(a0 + y_pos))
		return;
	w8(a0 + routine, 2);
	if (r16(Two_player_mode) != 0)
		goto Obj02_CheckGameOver_2Pmode;
	TailsCPU_Despawn();
	return;

/* loc_1CCA2: */
Obj02_CheckGameOver_2Pmode:
	w8(Update_HUD_lives_2P, r8(Update_HUD_lives_2P) + 1);
	w8(Life_count_2P, r8(Life_count_2P) - 1);
	if (r8(Life_count_2P) != 0) {
		Obj02_ResetLevel();
		return;
	}
	w16(a0 + restart_countdown, 0);
	w8(GameOver_GameText + id, ObjID_GameOver); /* load Obj39 */
	w8(GameOver_OverText + id, ObjID_GameOver); /* load Obj39 */
	w8(GameOver_OverText + mapping_frame, 1);
	w16(GameOver_GameText + parent, W(a0));
	w8(Time_Over_flag_2P, 0);
	Obj02_Finished();
}

/* loc_1CCCC: */
void Obj02_Finished(void)
{
	w8(Update_HUD_timer, 0);
	w8(Update_HUD_timer_2P, 0);
	w8(a0 + routine, 8);
	SETW(d0, MusID_GameOver);
	PlayMusic();
	d0 = PLCID_GameOver;
	LoadPLC();
}

/* ===========================================================================
 * ---------------------------------------------------------------------------
 * Tails when the level is restarted
 * --------------------------------------------------------------------------- */
/* loc_1CCEC: */
void Obj02_ResetLevel(void)
{
	/* (gameRevision 1) */
	if (r8(Time_Over_flag) == 0)
		goto Obj02_ResetLevel_Part2;
	if (r8(Time_Over_flag_2P) == 0)
		goto Obj02_ResetLevel_Part3;
	w16(a0 + restart_countdown, 0);
	w8(Update_HUD_timer, 0);
	w8(Update_HUD_timer_2P, 0);
	w8(a0 + routine, 8);
	return;

Obj02_ResetLevel_Part2:
	if (r8(Time_Over_flag_2P) == 0)
		goto Obj02_ResetLevel_Part3;
	w16(a0 + restart_countdown, 0);
	w8(TimeOver_TimeText + id, ObjID_TimeOver); /* load Obj39 */
	w8(TimeOver_OverText + id, ObjID_TimeOver); /* load Obj39 */
	w8(TimeOver_TimeText + mapping_frame, 2);
	w8(TimeOver_OverText + mapping_frame, 3);
	w16(TimeOver_TimeText + parent, W(a0));
	Obj02_Finished();
	return;

Obj02_ResetLevel_Part3:
	w8(Scroll_lock_P2, 0);
	w8(a0 + routine, 0xA); /* => Obj02_Respawning */
	w16(a0 + x_pos, r16(Saved_x_pos_2P));
	w16(a0 + y_pos, r16(Saved_y_pos_2P));
	w16(a0 + art_tile, r16(Saved_art_tile_2P));
	w16(a0 + top_solid_bit, r16(Saved_Solid_bits_2P));
	w16(Ring_count_2P, 0);
	w8(Extra_life_flags_2P, 0);
	w8(a0 + obj_control, 0);
	w8(a0 + anim, 5);
	w16(a0 + x_vel, 0);
	w16(a0 + y_vel, 0);
	w16(a0 + inertia, 0);
	w8(a0 + status, 1 << status_player_in_air);
	w16(a0 + move_lock, 0);
	/* return_1CD8E: */
}

/* ===========================================================================
 * ---------------------------------------------------------------------------
 * Tails when he's offscreen and waiting for the level to restart
 * --------------------------------------------------------------------------- */
/* loc_1CD90: */
void Obj02_Gone(void)
{
	if (r16(a0 + restart_countdown) != 0) {
		w16(a0 + restart_countdown, r16(a0 + restart_countdown) - 1);
		if (r16(a0 + restart_countdown) == 0)
			w16(Level_Inactive_flag, 1);
	}
}

/* ===========================================================================
 * ---------------------------------------------------------------------------
 * Tails when he's waiting for the camera to scroll back to where he respawned
 * --------------------------------------------------------------------------- */
/* loc_1CDA4: */
void Obj02_Respawning(void)
{
	if (r16(Camera_X_pos_diff_P2) == 0
	    && r16(Camera_Y_pos_diff_P2) == 0)
		w8(a0 + routine, 2);
	Tails_Animate();
	LoadTailsDynPLC();
	DisplaySprite();
}

/* ---------------------------------------------------------------------------
 * Subroutine to animate Tails' sprites
 * See also: AnimateSprite and Sonic_Animate
 * --------------------------------------------------------------------------- */

/* loc_1CDC4: */
void Tails_Animate(void)
{
	a1 = TailsAniData;
	Tails_Animate_Part2();
}

/* loc_1CDCA: */
void Tails_Animate_Part2(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + anim));
	if (B(d0) != r8(a0 + prev_anim)) {    /* has animation changed? */
		w8(a0 + prev_anim, B(d0));        /* set previous animation */
		w8(a0 + anim_frame, 0);           /* reset animation frame */
		w8(a0 + anim_frame_duration, 0);  /* reset frame duration */
		bclr(a0 + status, status_player_pushing);
	}
	/* loc_1CDEC: TAnim_Do: */
	SETW(d0, W(d0) + W(d0));
	a1 += EXT16(r16(a1 + EXT16(W(d0)))); /* calculate address of appropriate animation script */
	SETB(d0, r8(a1));
	if ((s8)B(d0) < 0)
		goto TAnim_WalkRunZoom;          /* if animation is walk/run/roll/jump, branch */
	SETB(d1, r8(a0 + status));
	SETB(d1, B(d1) & (1 << status_player_x_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d1));
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1); /* subtract 1 from frame duration */
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return;                          /* if time remains, branch (TAnim_Delay) */
	w8(a0 + anim_frame_duration, B(d0)); /* load frame duration */
	TAnim_Do2();
	return;

/* loc_1CE5C: */
TAnim_WalkRunZoom: /* a0=character */
	/* note: for some reason SAnim_WalkRun doesn't need to do this here... */
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1); /* subtract 1 from Tails' frame duration */
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return;                 /* if time remains, branch (TAnim_Delay) */

	SETB(d0, B(d0) + 1);        /* is the end flag = $FF? */
	if (B(d0) != 0)
		goto TAnim_Roll;        /* if not, branch */
	d0 = 0;                     /* is animation walking/running? */
	SETB(d0, r8(a0 + flip_angle)); /* if not, branch */
	if (B(d0) != 0)
		goto TAnim_Tumble;
	d1 = 0;
	SETB(d0, r8(a0 + angle));   /* get Tails' angle */
	if (!((s8)B(d0) < 0) && B(d0) != 0)
		SETB(d0, B(d0) - 1);
	SETB(d2, r8(a0 + status));
	SETB(d2, B(d2) & (1 << status_player_x_flip)); /* is Tails mirrored horizontally? */
	if (B(d2) == 0)             /* if yes, branch */
		SETB(d0, ~B(d0));       /* reverse angle */
	SETB(d0, B(d0) + 0x10);     /* add $10 to angle */
	if ((s8)B(d0) < 0)          /* if angle is $0-$7F, branch */
		d1 = 1 << render_flags_x_flip | 1 << render_flags_y_flip;
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	SETB(d2, B(d2) ^ B(d1));
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d2));
	if (btst(a0 + status, status_player_pushing))
		goto TAnim_Push;
	SETB(d0, B(d0) >> 4);       /* divide angle by 16 */
	SETB(d0, B(d0) & 6);        /* angle must be 0, 2, 4 or 6 */
	SETW(d2, r16(a0 + inertia)); /* mvabs.w inertia(a0),d2: get Tails' "speed" for animation purposes */
	if ((s16)W(d2) < 0)
		SETW(d2, -W(d2));
	if (btst(a0 + status_secondary, status_secondary_sliding))
		SETW(d2, W(d2) + W(d2));
	SETB(d3, B(d0));
	SETB(d3, B(d3) + B(d3));
	SETB(d3, B(d3) + B(d3));
	a1 = TailsAni_Walk;

	if (W(d2) < 0x600)          /* is Tails going pretty fast? */
		goto TAnim_SpeedSelected; /* if not, branch */
	a1 = TailsAni_Run;
	SETB(d1, B(d0));
	SETB(d1, B(d1) >> 1);
	SETB(d0, B(d0) + B(d1));
	SETB(d0, B(d0) + B(d0));
	SETB(d3, B(d0));

	if (W(d2) < 0x700)          /* is Tails going really fast? */
		goto TAnim_SpeedSelected; /* if not, branch */
	a1 = TailsAni_HaulAss;

/* loc_1CEEE: */
TAnim_SpeedSelected:
	SETW(d2, -W(d2));
	SETW(d2, W(d2) + 0x800);
	if ((s16)W(d2) < 0)
		d2 = 0;
	SETW(d2, W(d2) >> 8);
	w8(a0 + anim_frame_duration, B(d2)); /* modify frame duration */
	TAnim_Do2();
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + B(d3));
	return;

/* loc_1CF08 */
TAnim_Tumble:
	SETB(d0, r8(a0 + flip_angle));
	d1 = 0;
	SETB(d2, r8(a0 + status));
	SETB(d2, B(d2) & (1 << status_player_x_flip));
	if (B(d2) != 0)
		goto TAnim_Tumble_Left;
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	SETB(d0, B(d0) + 0xB);
	d0 = ((d0 % 0x16) << 16) | (u16)(d0 / 0x16); /* divu.w #$16,d0 */
	SETB(d0, B(d0) + 0x75);
	w8(a0 + mapping_frame, B(d0));
	w8(a0 + anim_frame_duration, 0);
	return;

/* loc_1CF36 */
TAnim_Tumble_Left:
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	if (r8(a0 + flip_turned) != 0) {
		w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
		SETB(d0, B(d0) + 0xB);
	} else {
		w8(a0 + render_flags, r8(a0 + render_flags) | (1 << render_flags_x_flip | 1 << render_flags_y_flip));
		SETB(d0, -B(d0));
		SETB(d0, B(d0) + 0x8F);
	}
	d0 = ((d0 % 0x16) << 16) | (u16)(d0 / 0x16); /* divu.w #$16,d0 */
	SETB(d0, B(d0) + 0x75);
	w8(a0 + mapping_frame, B(d0));
	w8(a0 + anim_frame_duration, 0);
	return;

/* loc_1CF6E: */
TAnim_Roll:
	SETB(d0, B(d0) + 1);        /* is the end flag = $FE? */
	if (B(d0) != 0)
		goto TAnim_GetTailFrame; /* if not, branch */
	SETW(d2, r16(a0 + inertia)); /* mvabs.w inertia(a0),d2 */
	if ((s16)W(d2) < 0)
		SETW(d2, -W(d2));
	a1 = TailsAni_Roll2;
	if (!(W(d2) >= 0x600))
		a1 = TailsAni_Roll;
	SETW(d2, -W(d2));
	SETW(d2, W(d2) + 0x400);
	if ((s16)W(d2) < 0)
		d2 = 0;
	SETW(d2, W(d2) >> 8);
	w8(a0 + anim_frame_duration, B(d2));
	SETB(d1, r8(a0 + status));
	SETB(d1, B(d1) & (1 << status_player_x_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d1));
	TAnim_Do2();
	return;

/* loc_1CFB2 */
TAnim_Push:
	SETW(d2, r16(a0 + inertia));
	if (!((s16)W(d2) < 0))
		SETW(d2, -W(d2));
	SETW(d2, W(d2) + 0x800);
	if ((s16)W(d2) < 0)
		d2 = 0;
	SETW(d2, W(d2) >> 6);
	w8(a0 + anim_frame_duration, B(d2));
	a1 = TailsAni_Push;
	SETB(d1, r8(a0 + status));
	SETB(d1, B(d1) & (1 << status_player_x_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d1));
	TAnim_Do2();
	return;

/* loc_1CFE4: */
TAnim_GetTailFrame:
	SETW(d1, r16(a2 + x_vel));
	SETW(d2, r16(a2 + y_vel));
	CalcAngle();
	d1 = 0;
	SETB(d2, r8(a0 + status));
	SETB(d2, B(d2) & (1 << status_player_x_flip));
	if (B(d2) != 0)
		goto loc_1D002;
	SETB(d0, ~B(d0));
	goto loc_1D006;

loc_1D002:
	SETB(d0, B(d0) + 0x80);

loc_1D006:
	SETB(d0, B(d0) + 0x10);
	if ((s8)B(d0) < 0)
		d1 = 1 << render_flags_x_flip | 1 << render_flags_y_flip;
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	SETB(d2, B(d2) ^ B(d1));
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d2));
	SETB(d0, B(d0) >> 3);
	SETB(d0, B(d0) & 0xC);
	SETB(d3, B(d0));
	a1 = Obj05Ani_Directional;
	w8(a0 + anim_frame_duration, 3);
	TAnim_Do2();
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + B(d3));
}

/* loc_1CE12: */
void TAnim_Do2(void)
{
	d1 = 0;
	SETB(d1, r8(a0 + anim_frame));              /* load current frame number */
	SETB(d0, r8(a1 + 1 + EXT16(W(d1))));        /* read sprite number from script */
	if (B(d0) >= 0xF0)
		goto TAnim_End_FF;                      /* if animation is complete, branch */
/* loc_1CE22: */
TAnim_Next:
	w8(a0 + mapping_frame, B(d0));              /* load sprite number */
	w8(a0 + anim_frame, r8(a0 + anim_frame) + 1); /* go to next frame */
	/* return_1CE2A: TAnim_Delay: */
	return;

/* loc_1CE2C: */
TAnim_End_FF:
	SETB(d0, B(d0) + 1);                        /* is the end flag = $FF? */
	if (B(d0) != 0)
		goto TAnim_End_FE;                      /* if not, branch */
	w8(a0 + anim_frame, 0);                     /* restart the animation */
	SETB(d0, r8(a1 + 1));                       /* read sprite number */
	goto TAnim_Next;

/* loc_1CE3C: */
TAnim_End_FE:
	SETB(d0, B(d0) + 1);                        /* is the end flag = $FE? */
	if (B(d0) != 0)
		goto TAnim_End_FD;                      /* if not, branch */
	SETB(d0, r8(a1 + 2 + EXT16(W(d1))));        /* read the next byte in the script */
	w8(a0 + anim_frame, r8(a0 + anim_frame) - B(d0)); /* jump back d0 bytes in the script */
	SETB(d1, B(d1) - B(d0));
	SETB(d0, r8(a1 + 1 + EXT16(W(d1))));        /* read sprite number */
	goto TAnim_Next;

/* loc_1CE50: */
TAnim_End_FD:
	SETB(d0, B(d0) + 1);                        /* is the end flag = $FD? */
	if (B(d0) != 0)
		return;                                 /* if not, branch (TAnim_End) */
	w8(a0 + anim, r8(a1 + 2 + EXT16(W(d1))));   /* read next byte, run that animation */
	/* return_1CE5A: TAnim_End: */
}

/* ---------------------------------------------------------------------------
 * Tails' Tails pattern loading subroutine
 * --------------------------------------------------------------------------- */

/* loc_1D184: */
void LoadTailsTailsDynPLC(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + mapping_frame));
	if (B(d0) == r8(TailsTails_LastLoadedDPLC))
		return;
	w8(TailsTails_LastLoadedDPLC, B(d0));
	a2 = MapRUnc_Tails;
	SETW(d0, W(d0) + W(d0));
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d5, W(d5) - 1);
	if ((s16)W(d5) < 0)
		return;
	SETW(d4, tiles_to_bytes(ArtTile_ArtUnc_Tails_Tails));
	TPLC_ReadEntry();
}

/* ---------------------------------------------------------------------------
 * Tails pattern loading subroutine
 * --------------------------------------------------------------------------- */

/* loc_1D1AC: */
void LoadTailsDynPLC(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + mapping_frame)); /* load frame number */
	LoadTailsDynPLC_Part2();
}

/* loc_1D1B2: */
void LoadTailsDynPLC_Part2(void)
{
	if (B(d0) == r8(Tails_LastLoadedDPLC))
		return;
	w8(Tails_LastLoadedDPLC, B(d0));
	a2 = MapRUnc_Tails;
	SETW(d0, W(d0) + W(d0));
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d5, W(d5) - 1);
	if ((s16)W(d5) < 0)
		return;
	SETW(d4, tiles_to_bytes(ArtTile_ArtUnc_Tails));
	TPLC_ReadEntry();
}

/* loc_1D1D2: */
void TPLC_ReadEntry(void)
{
	do {
		d1 = 0;
		SETW(d1, r16(a2));
		a2 += 2;
		SETW(d3, W(d1));
		SETW(d3, W(d3) >> 8);
		SETW(d3, W(d3) & 0xF0);
		SETW(d3, W(d3) + 0x10);
		SETW(d1, W(d1) & 0xFFF);
		d1 <<= 5;
		d1 += ArtUnc_Tails;
		SETW(d2, W(d4));
		SETW(d4, W(d4) + W(d3));
		SETW(d4, W(d4) + W(d3));
		QueueDMATransfer();
	} while (dbf(&d5)); /* repeat for number of entries */
	/* return_1D1FE: */
}

/* ===========================================================================
 * ----------------------------------------------------------------------------
 * Object 05 - Tails' tails
 * ---------------------------------------------------------------------------- */
/* Sprite_1D200: */
void Obj05(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj05_Index + EXT16(W(d0))));
	/* off_1D20E: Obj05_States: Obj05_Index: */
	switch (W(d0)) {
	case 0:  Obj05_Init(); break; /* 0 */
	case 2:  Obj05_Main(); break; /* 2 */
	default: not_yet_fatal("Obj05: routine outside Obj05_Index"); break;
	}
}

/* Obj05_parent_prev_anim = objoff_30 */

/* loc_1D212 */
void Obj05_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj05_Main */
	w32(a0 + mappings, MapUnc_Tails);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtUnc_Tails_Tails, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + priority, 2);
	w8(a0 + width_pixels, 48 / 2);
	w8(a0 + render_flags, 1 << render_flags_level_fg);

	Obj05_Main();
}

/* loc_1D23A: */
void Obj05_Main(void)
{
	a2 = EXT16(r16(a0 + parent)); /* a2=character */
	w8(a0 + angle, r8(a2 + angle));
	w8(a0 + status, r8(a2 + status));
	w16(a0 + x_pos, r16(a2 + x_pos));
	w16(a0 + y_pos, r16(a2 + y_pos));
	w16(a0 + art_tile, r16(a0 + art_tile) & drawing_mask);
	if ((s16)r16(a2 + art_tile) < 0)
		w16(a0 + art_tile, r16(a0 + art_tile) | high_priority);
	d0 = 0;
	SETB(d0, r8(a2 + anim));
	if (fix.tails_tails_push_check) {
		/* Tails doesn't actually have to be pushing against something for his
		 * tails to animate as if he is. This is because bit 5 of 'status' is
		 * set whenever Tails is stood next to something: he doesn't
		 * necessarily have to be pushing against it. To fix this, we have to
		 * check if Tails is displaying any of his pushing sprites. This is
		 * exactly how this bug is fixed in Sonic 3 & Knuckles. */
		if (!(r8(a2 + mapping_frame) < 0x63)
		    && !(r8(a2 + mapping_frame) > 0x66))
			d0 = 4;
	} else {
		if (btst(a2 + status, status_player_pushing))
			d0 = 4;
	}
	/* This is here so Obj05Ani_Flick works
	 * It changes anim(a0) itself, so we don't want the below code changing it as well */
	if (B(d0) != r8(a0 + Obj05_parent_prev_anim)) { /* Did Tails' animation change? */
		w8(a0 + Obj05_parent_prev_anim, B(d0));
		w8(a0 + anim, r8(Obj05AniSelection + EXT16(W(d0)))); /* If so, update Tails' tails' animation */
	}
	/* loc_1D288: .display: */
	a1 = Obj05AniData;
	Tails_Animate_Part2();
	LoadTailsTailsDynPLC();
	DisplaySprite();
}

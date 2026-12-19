/*
 * Object 01 - Sonic.
 * s2.asm: loc_19F4C, Obj01 ... LoadSonicDynPLC (control, the four movement
 * modes, jumping, rolling, the spin dash, slopes, collision with the level
 * while airborne, hurt/death/respawn, Super Sonic, water, the position
 * record, Sonic_Animate and the dynamic pattern loader).
 *
 * The animation scripts (SonicAniData, SuperSonicAniData), the spin dash
 * speed tables and the DPLC table are data, and are read from the ROM image.
 *
 * Three routines in here leave their caller by popping the return address
 * (addq.l #4,sp): Sonic_CheckSpindash, Sonic_UpdateSpindash and Sonic_Jump.
 * Sonic_CheckSpindash and Sonic_Jump return true when they did that, and
 * their callers (Obj01_MdNormal, Obj01_MdRoll) return at once.
 */
#include "s2.h"

/* routines outside this file that s2.h does not declare yet */
void DebugMode(void);
void TouchResponse(void);
void ResumeMusic(void);
void ObjectMove(void);
void ObjectMoveAndFall(void);
void CalcSine(void);
void CalcAngle(void);
void AnglePos(void);
void CalcRoomInFront(void);
void CalcRoomOverHead(void);
void Sonic_CheckFloor(void);
void Sonic_CheckCeiling(void);
void ChkFloorEdge(void);
void ChkFloorEdge_Part2(void);
void CheckLeftWallDist(void);
void CheckRightWallDist(void);
void Tails_ResetOnFloor_Part2(void);

/* routines in this file that are reached from outside it */
void Obj01(void);
void CheckGameOver(void);
void Sonic_Animate(void);
void LoadSonicDynPLC(void);
void Sonic_ResetOnFloor_Part2(void);

static void Obj01_Init(void);
static void Obj01_Control(void);
static void Obj01_Hurt(void);
static void Obj01_Dead(void);
static void Obj01_Gone(void);
static void Obj01_Respawning(void);
static void Obj01_MdNormal_Checks(void);
static void Obj01_MdAir(void);
static void Obj01_MdRoll(void);
static void Obj01_MdJump(void);
static void Sonic_Display(void);
static void Sonic_RecordPos(void);
static void Sonic_Water(void);
static void Sonic_Move(void);
static void Obj01_CheckWallsOnGround(void);
static void Sonic_MoveLeft(void);
static void Sonic_MoveRight(void);
static void Sonic_RollSpeed(void);
static void Sonic_RollLeft(void);
static void Sonic_RollRight(void);
static void Sonic_ChgJumpDir(void);
static void Sonic_LevelBound(void);
static void Sonic_Roll(void);
static bool Sonic_Jump(void);
static void Sonic_JumpHeight(void);
static void Sonic_CheckGoSuper(void);
static void Sonic_Super(void);
static bool Sonic_CheckSpindash(void);
static void Sonic_UpdateSpindash(void);
static void Sonic_SlopeResist(void);
static void Sonic_RollRepel(void);
static void Sonic_SlopeRepel(void);
static void Sonic_JumpAngle(void);
static void Sonic_JumpFlip(void);
static void Sonic_DoLevelCollision(void);
static void Sonic_ResetOnFloor(void);
static void Sonic_ResetOnFloor_Part3(void);
static void Sonic_HurtStop(void);
static void Sonic_HurtInstantRecover(void);

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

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

/* The tail of the routine before Obj01 (the two-player standing check). */
static void loc_19F4C(void)
{
	d4 = 0;
}

/* ===========================================================================
 * ---------------------------------------------------------------------------
 * Object 01 - Sonic
 * ---------------------------------------------------------------------------
 * son_maxspeed, son_acceleration, son_deceleration, son_jumpspeed,
 * supson_maxspeed, supson_acceleration and supson_deceleration come from
 * s2_symbols.h.
 * --------------------------------------------------------------------------- */
/* Sprite_19F50: Object_Sonic: */
void Obj01(void)
{
	(void)loc_19F4C;
	/* a0=character */
	if (r16(Debug_placement_mode) != 0) { /* is debug mode being used? */
		DebugMode();
		return;
	}
	/* loc_19F5C: Obj01_Normal: */
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj01_Index + EXT16(W(d0))));
	/* off_19F6A: Obj01_States: Obj01_Index: */
	switch (W(d0)) {
	case 0:   Obj01_Init(); break;       /*  0 - object init */
	case 2:   Obj01_Control(); break;    /*  2 - main mode */
	case 4:   Obj01_Hurt(); break;       /*  4 - while being knocked back from damage */
	case 6:   Obj01_Dead(); break;       /*  6 - while dying and falling off screen */
	case 8:   Obj01_Gone(); break;       /*  8 - after dying and waiting for the level to restart */
	case 0xA: Obj01_Respawning(); break; /* $A - while waiting for the camera to scroll to the respawn point */
	default:  not_yet_fatal("Obj01: routine outside Obj01_Index"); break;
	}
}

/* loc_19F76: Obj_01_Sub_0: Obj01_Main: */
static void Obj01_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);         /* => Obj01_Control */
	w8(a0 + y_radius, 38 / 2);                      /* this sets Sonic's collision height (2*pixels) */
	w8(a0 + x_radius, 18 / 2);                      /* this sets Sonic's Collision width (2*pixels) */
	w32(a0 + mappings, MapUnc_Sonic);               /* load Sonic's mappings */
	w8(a0 + priority, 2);                           /* set sprite priority */
	w8(a0 + width_pixels, 48 / 2);                  /* set render width */
	w8(a0 + render_flags, 1 << render_flags_level_fg); /* set to playfield-positioned mode */
	w16(Sonic_top_speed, son_maxspeed);             /* set Sonic's top speed */
	w16(Sonic_acceleration, son_acceleration);      /* set Sonic's acceleration */
	w16(Sonic_deceleration, son_deceleration);      /* set Sonic's deceleration */
	if (r8(Last_star_pole_hit) == 0) {              /* is Sonic starting at a checkpoint? */
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtUnc_Sonic, 0, 0)); /* load Sonic's art */
		Adjust2PArtPointer();                       /* adjust Sonic's art pointer if in 2-player mode */
		w8(a0 + top_solid_bit, 0xC);
		w8(a0 + lrb_solid_bit, 0xD);
		w16(Saved_x_pos, r16(a0 + x_pos));
		w16(Saved_y_pos, r16(a0 + y_pos));
		w16(Saved_art_tile, r16(a0 + art_tile));
		w16(Saved_Solid_bits, r16(a0 + top_solid_bit));
	}

	/* Obj01_Init_Continued: */
	w8(a0 + flips_remaining, 0); /* reset flips */
	w8(a0 + flip_speed, 4);      /* reset flip speed(?) */
	w8(Super_Sonic_flag, 0);     /* reset Super Sonic flag */
	w8(a0 + air_left, 30);       /* reset air count */
	w16(a0 + x_pos, r16(a0 + x_pos) - 0x20);
	w16(a0 + y_pos, r16(a0 + y_pos) + 4);
	w16(Sonic_Pos_Record_Index, 0);

	SETW(d2, 0x3F);
	do {
		Sonic_RecordPos();
		a1 -= 4;
		w32(a1, 0);
	} while (dbf(&d2));

	w16(a0 + x_pos, r16(a0 + x_pos) + 0x20);
	w16(a0 + y_pos, r16(a0 + y_pos) - 4);

	Obj01_Control();
}

/* ---------------------------------------------------------------------------
 * Normal state for Sonic
 * --------------------------------------------------------------------------- */
/* loc_1A030: Obj_01_Sub_2: */
static void Obj01_Control(void)
{
	if (r16(Debug_mode_flag) != 0               /* is debug cheat enabled? */
	    && btst(Ctrl_1_Press, button_B)) {      /* is button B pressed? */
		w16(Debug_placement_mode, 1);           /* change Sonic into a ring/item */
		w8(Control_Locked, 0);                  /* unlock control */
		return;
	}
	/* ----------------------------------------------------------------------- */
	if (r8(Control_Locked) == 0)                /* are controls locked? */
		w16(Ctrl_1_Logical, r16(Ctrl_1));       /* copy new held buttons, to enable joypad control */

	if (!btst(a0 + obj_control, 0)) { /* is Sonic interacting with another object that holds him in place or controls his movement somehow? */
		d0 = 0;
		SETB(d0, r8(a0 + status));
		SETW(d0, W(d0) & (1 << status_player_in_air | 1 << status_player_rolling)); /* %0000 %0110 */
		SETW(d1, r16(Obj01_Modes + EXT16(W(d0))));
		/* run Sonic's movement control code */
		/* secondary states under state Obj01_Control */
		/* off_1A0BE: Obj01_Modes: */
		switch (W(d0)) {
		case 0: Obj01_MdNormal_Checks(); break; /* 0 - not airborne or rolling */
		case 2: Obj01_MdAir(); break;           /* 2 - airborne */
		case 4: Obj01_MdRoll(); break;          /* 4 - rolling */
		case 6: Obj01_MdJump(); break;          /* 6 - jumping */
		}
	}

	if (r16(Camera_Min_Y_pos) == (u16)-0x100)           /* is vertical wrapping enabled? */
		w16(a0 + y_pos, r16(a0 + y_pos) & 0x7FF);       /* perform wrapping of Sonic's y position */

	Sonic_Display();   /* display Sonic sprite and handle power-up expiration */
	Sonic_Super();     /* handle Sonic in his Super form */
	Sonic_RecordPos(); /* record Sonic's previous position for invincibility stars and Tails */
	Sonic_Water();     /* handle Sonic while underwater */
	w8(a0 + next_tilt, r8(Primary_Angle)); /* update front collision hot spot */
	w8(a0 + tilt, r8(Secondary_Angle));    /* update rear collision hot spot */
	if (r8(WindTunnel_flag) != 0           /* is Sonic in a wind tunnel? */
	    && r8(a0 + anim) == 0)             /* is current animation null/id_Walk? */
		w8(a0 + anim, r8(a0 + prev_anim)); /*  make sure Sonic is in the correct animation while in a wind tunnel */

	Sonic_Animate();                       /* run Sonic's animation scripts */
	if ((s8)r8(a0 + obj_control) >= 0)     /* is object interactions ignore flag set? */
		TouchResponse();                   /* handle object interactions with Sonic */

	LoadSonicDynPLC();                     /* update Sonic's graphics if necessary */
}

/* ||||||||||||||| S U B R O U T I N E ||||||||||||||||||||||||||||||||||||||| */

/* loc_1A0C6: */
static void Sonic_Display(void)
{
	SETW(d0, r16(a0 + invulnerable_time)); /* get Sonic's remaining invulnerability frames after getting hurt */
	if (W(d0) != 0) {                      /* if there are none, branch */
		bool carry;
		w16(a0 + invulnerable_time, r16(a0 + invulnerable_time) - 1); /* decrease invulnerability frames */
		carry = (W(d0) >> 2) & 1;
		SETW(d0, W(d0) >> 3);              /* check every 3 or 4 frames */
		if (!carry)
			goto Obj01_ChkInvin;           /* don't render Sonic's sprite */
	}
	/* loc_1A0D4: Obj01_Display: */
	DisplaySprite();                       /* display Sonic sprite normally */

/* loc_1A0DA: */
Obj01_ChkInvin:
	if (!btst(a0 + status_secondary, status_secondary_invincible)) /* is Sonic invincible? */
		goto Obj01_ChkShoes;
	if (r16(a0 + invincibility_time) == 0) /* is there time remaining for invincibility? */
		goto Obj01_ChkShoes;
	w16(a0 + invincibility_time, r16(a0 + invincibility_time) - 1); /* subtract 1 from time */
	if (r16(a0 + invincibility_time) != 0)
		goto Obj01_ChkShoes;               /* if time remains, branch */
	if (r8(Current_Boss_ID) != 0)          /* is a boss fight active? */
		goto Obj01_RmvInvin;
	if (r8(a0 + air_left) < 12)            /* is drowning countdown active? */
		goto Obj01_RmvInvin;
	SETW(d0, r16(Level_Music));            /* load normal level music */
	PlayMusic();                           /* play normal level music */
/* loc_1A106: */
Obj01_RmvInvin:
	bclr(a0 + status_secondary, status_secondary_invincible); /* remove invincibility */
/* loc_1A10C: */
Obj01_ChkShoes:
	if (!btst(a0 + status_secondary, status_secondary_speed_shoes)) /* does Sonic have speed shoes? */
		return;
	if (r16(a0 + speedshoes_time) == 0)    /* is there time remaining for speed shoes? */
		return;
	w16(a0 + speedshoes_time, r16(a0 + speedshoes_time) - 1); /* subtract 1 from time */
	if (r16(a0 + speedshoes_time) != 0)
		return;                            /* if time remains, branch */
	w16(Sonic_top_speed, son_maxspeed);        /* restore Sonic's default top speed */
	w16(Sonic_acceleration, son_acceleration); /* restore Sonic's default acceleration */
	w16(Sonic_deceleration, son_deceleration); /* restore Sonic's default deceleration */
	if (r8(Super_Sonic_flag) != 0) {           /* is Sonic in his Super form? */
		w16(Sonic_top_speed, supson_maxspeed);        /* restore Super Sonic's top speed */
		w16(Sonic_acceleration, supson_acceleration); /* restore Super Sonic's acceleration */
		w16(Sonic_deceleration, supson_deceleration); /* restore Super Sonic's deceleration */
	}
	/* loc_1A14A: Obj01_RmvSpeed: */
	bclr(a0 + status_secondary, status_secondary_speed_shoes); /* remove speed shoes */
	SETW(d0, MusID_SlowDown); /* Slow down tempo */
	PlayMusic();              /* play music at normal speed */
	/* return_1A15A: Obj01_ExitChk: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to record Sonic's previous positions for invincibility stars
 * and input/status flags for Tails' AI to follow
 * --------------------------------------------------------------------------- */

/* loc_1A15C: */
static void Sonic_RecordPos(void)
{
	SETW(d0, r16(Sonic_Pos_Record_Index)); /* get current index for the tracking array */
	a1 = Sonic_Pos_Record_Buf;             /* load tracking array */
	a1 = a1 + EXT16(W(d0));                /* set pointer to current index */
	w16(a1, r16(a0 + x_pos));              /* store Sonic's current X-position */
	a1 += 2;
	w16(a1, r16(a0 + y_pos));              /* store Sonic's current Y-position */
	a1 += 2;
	w8(Sonic_Pos_Record_Index + 1, r8(Sonic_Pos_Record_Index + 1) + 4); /* advance to next tracking pointer (this is a byte, so it wraps from $FC back to $00) */

	a1 = Sonic_Stat_Record_Buf;
	a1 = a1 + EXT16(W(d0));
	w16(a1, r16(Ctrl_1_Logical));
	a1 += 2;
	w16(a1, r16(a0 + status)); /* Copies `status` AND the byte after it... */
	a1 += 2;
}

/* ---------------------------------------------------------------------------
 * Subroutine for Sonic when he's underwater
 * --------------------------------------------------------------------------- */

/* loc_1A186: */
static void Sonic_Water(void)
{
	if (r8(Water_flag) == 0) /* does level have water? */
		return;

	/* loc_1A18E: Obj01_InWater: */
	SETW(d0, r16(Water_Level_1));
	if ((s16)W(d0) >= (s16)r16(a0 + y_pos)) /* is Sonic above the water? */
		goto Obj01_OutWater;

	if (bset(a0 + status, status_player_underwater)) /* set underwater flag */
		return;                                      /* if already underwater, branch */

	a1 = a0;
	ResumeMusic(); /* replenish air (music won't resume here, we've only just entered water...) */
	w8(Sonic_BreathingBubbles + id, ObjID_SmallBubbles); /* load Obj0A (Sonic's breathing bubbles) at $FFFFD080 */
	w8(Sonic_BreathingBubbles + subtype, 0x81);          /* prepare subtype so it sets itself to Drown_Countdown */
	w32(Sonic_BreathingBubbles + obj0a_character, a0);
	w16(Sonic_top_speed, son_maxspeed / 2);        /* change Sonic's top speed */
	w16(Sonic_acceleration, son_acceleration / 2); /* change Sonic's acceleration */
	w16(Sonic_deceleration, son_deceleration / 2); /* change Sonic's deceleration */
	if (r8(Super_Sonic_flag) != 0) {               /* is Sonic in his Super form? */
		w16(Sonic_top_speed, supson_maxspeed / 2);        /* change Super Sonic's top speed */
		w16(Sonic_acceleration, supson_acceleration / 2); /* change Super Sonic's acceleration */
		w16(Sonic_deceleration, supson_deceleration / 2); /* change Super Sonic's deceleration */
	}
	asr_mem(a0 + x_vel);           /* half X-speed when entering water */
	asr_mem(a0 + y_vel);           /* divide Y-speed by 4 when entering water */
	if (asr_mem(a0 + y_vel) == 0)  /* (memory operands can only be shifted one bit at a time) */
		return;                    /* if Sonic's new Y-speed is 0, don't load splash object */
	w16(Sonic_Dust + anim, (1 << 8) | (0 << 0)); /* load splash animation from Obj08 */
	SETW(d0, SndID_Splash);        /* load splash sound */
	PlaySound();                   /* play splash sound */
	return;

/* loc_1A1FE: */
Obj01_OutWater:
	if (!bclr(a0 + status, status_player_underwater)) /* unset underwater flag */
		return;                                       /* if already above water, branch */

	a1 = a0;
	ResumeMusic(); /* replenish air and resume music if necessary */
	w16(Sonic_top_speed, son_maxspeed);        /* restore Sonic's default top speed */
	w16(Sonic_acceleration, son_acceleration); /* restore Sonic's default acceleration */
	w16(Sonic_deceleration, son_deceleration); /* restore Sonic's default deceleration */
	if (r8(Super_Sonic_flag) != 0) {           /* is Sonic in his Super form? */
		w16(Sonic_top_speed, supson_maxspeed);        /* restore Super Sonic's top speed */
		w16(Sonic_acceleration, supson_acceleration); /* restore Super Sonic's acceleration */
		w16(Sonic_deceleration, supson_deceleration); /* restore Super Sonic's deceleration */
	}
	if (r8(a0 + routine) != 4)                 /* is Sonic falling back from getting hurt? */
		w16(a0 + y_vel, r16(a0 + y_vel) << 1); /* double Y-speed while exiting water */
	if (r16(a0 + y_vel) == 0)                  /* test Sonic's Y-speed */
		return;                                /* branch if 0 */
	w16(Sonic_Dust + anim, (1 << 8) | (0 << 0)); /* load splash animation from Obj08 */
	a1 = a0;
	ResumeMusic(); /* (why is this repeated?) */
	if ((s16)r16(a0 + y_vel) <= -0x1000)       /* is Sonic's new Y-speed too fast? */
		w16(a0 + y_vel, (u16)-0x1000);         /* limit upward Y-speed */
	SETW(d0, SndID_Splash); /* load splash sound */
	PlaySound();            /* play splash sound */
}

/* ===========================================================================
 * ---------------------------------------------------------------------------
 * Start of subroutine Obj01_MdNormal
 * Called if Sonic is neither airborne nor rolling this frame
 * --------------------------------------------------------------------------- */
/* loc_1A26E: */
static void Obj01_MdNormal_Checks(void)
{
	/* If Sonic has been waiting for a while, and is tapping his foot
	 * impatiently, then make him blink once the player starts moving
	 * again. Likewise, if he's been waiting for so long that he's laying
	 * down, then make him play an animation of standing up. */
	SETB(d0, r8(Ctrl_1_Press_Logical));                             /* load currently pressed buttons */
	SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask)); /* is A, B, or C pressed? */
	if (B(d0) != 0)
		goto Obj01_MdNormal;
	if (r8(a0 + anim) == AniIDSonAni_Blink)  /* is Sonic's animation "Blink"? */
		goto Obj01_MdNormal_Skip;
	if (r8(a0 + anim) == AniIDSonAni_GetUp)  /* is Sonic's animation "GetUp"? */
		goto Obj01_MdNormal_Skip;
	if (r8(a0 + anim) != AniIDSonAni_Wait)   /* is Sonic's animation "Wait"? */
		goto Obj01_MdNormal;
	if (r8(a0 + anim_frame) < 0x1E)          /* is the animation frame $1E or higher? */
		goto Obj01_MdNormal;
	SETB(d0, r8(Ctrl_1_Held_Logical));       /* load currently held buttons */
	SETB(d0, B(d0) & (button_up_mask | button_down_mask | button_left_mask | button_right_mask
	                  | button_B_mask | button_C_mask | button_A_mask)); /* are the D-Pad or face buttons being held? */
	if (B(d0) == 0)
		goto Obj01_MdNormal_Skip;
	w8(a0 + anim, AniIDSonAni_Blink);        /* set Sonic's animation to "Blink" */
	if (r8(a0 + anim_frame) < 0xAC)          /* is the animation frame $AC or higher? */
		goto Obj01_MdNormal_Skip;
	w8(a0 + anim, AniIDSonAni_GetUp);        /* set Sonic's animation to "GetUp" */
	goto Obj01_MdNormal_Skip;                /* skip normal checks (beware the fixBugs below) */

/* loc_1A2B8: */
Obj01_MdNormal:
	if (Sonic_CheckSpindash()) /* check for spindash */
		return;                /* (it popped the return address) */
	if (Sonic_Jump())          /* check for jumping */
		return;                /* (it popped the return address) */
	Sonic_SlopeResist();       /* handle resistance from running up slopes */
	Sonic_Move();              /* handle Sonic's left/right movement */
	Sonic_Roll();              /* check for rolling */
	goto do_movement;

Obj01_MdNormal_Skip:
	/* Without the fix this label is the routine's rts (return_1A2DE), so
	 * Sonic is neither moved nor kept on the floor during these frames. */
	if (!fix.sonic_idle_anim_skips_physics)
		return;

do_movement:
	Sonic_LevelBound(); /* keep Sonic within level bounds and handle bottomless pits */
	ObjectMove();       /* update Sonic's position based on his current velocities */
	AnglePos();         /* update Sonic's current angle as he walks along the floor */
	Sonic_SlopeRepel(); /* handle Sonic detaching from walls if not fast enough */
}

/* Start of subroutine Obj01_MdAir
 * Called if Sonic is airborne, but not in a ball (thus, probably not jumping) */
/* loc_1A2E0: Obj01_MdJump */
static void Obj01_MdAir(void)
{
	Sonic_JumpHeight();  /* handle Sonic's jump height based on whether the jump button is still held */
	Sonic_ChgJumpDir();  /* handle midair direction adjustments while jumping */
	Sonic_LevelBound();  /* keep Sonic within level bounds and handle bottomless pits */
	ObjectMoveAndFall(); /* apply gravity and update Sonic's position based on his current velocities */
	if (btst(a0 + status, status_player_underwater)) /* is Sonic underwater? */
		w16(a0 + y_vel, r16(a0 + y_vel) - 0x28);     /* reduce gravity by $28 ($38-$28=$10) */
	Sonic_JumpAngle();        /* steadily return Sonic's angle while jumping to 0 */
	Sonic_DoLevelCollision(); /* handle collision with level while airborne */
}

/* Start of subroutine Obj01_MdRoll
 * Called if Sonic is in a ball, but not airborne (thus, probably rolling) */
/* loc_1A30A: */
static void Obj01_MdRoll(void)
{
	if (r8(a0 + pinball_mode) == 0) { /* is Sonic in pinball mode? */
		if (Sonic_Jump())             /* check for jumping */
			return;                   /* (it popped the return address) */
	}
	Sonic_RollRepel();  /* handle resistance from rolling up slopes */
	Sonic_RollSpeed();  /* update speed as Sonic rolls */
	Sonic_LevelBound(); /* keep Sonic within level bounds and handle bottomless pits */
	ObjectMove();       /* update Sonic's position based on his current velocities */
	AnglePos();         /* update Sonic's current angle as he walks along the floor */
	Sonic_SlopeRepel(); /* handle Sonic detaching from walls if not fast enough */
}

/* Start of subroutine Obj01_MdJump
 * Called if Sonic is in a ball and airborne (he could be jumping but not necessarily)
 * Notes: This is identical to Obj01_MdAir, at least at this outer level.
 *        Why they gave it a separate copy of the code, I don't know. */
/* loc_1A330: Obj01_MdJump2: */
static void Obj01_MdJump(void)
{
	Sonic_JumpHeight();  /* handle Sonic's jump height based on whether the jump button is still held */
	Sonic_ChgJumpDir();  /* handle midair direction adjustments while jumping */
	Sonic_LevelBound();  /* keep Sonic within level bounds and handle bottomless pits */
	ObjectMoveAndFall(); /* apply gravity and update Sonic's position based on his current velocities */
	if (btst(a0 + status, status_player_underwater)) /* is Sonic underwater? */
		w16(a0 + y_vel, r16(a0 + y_vel) - 0x28);     /* reduce gravity by $28 ($38-$28=$10) */
	Sonic_JumpAngle();        /* steadily return Sonic's angle while jumping to 0 */
	Sonic_DoLevelCollision(); /* handle collision with level while airborne */
}

/* ---------------------------------------------------------------------------
 * Subroutine to make Sonic walk/run
 * --------------------------------------------------------------------------- */

/* loc_1A35A: */
static void Sonic_Move(void)
{
	bool carry;

	SETW(d6, r16(Sonic_top_speed));    /* load Sonic's current top speed */
	SETW(d5, r16(Sonic_acceleration)); /* load Sonic's current acceleration */
	SETW(d4, r16(Sonic_deceleration)); /* load Sonic's current deceleration */
	if (btst(a0 + status_secondary, status_secondary_sliding)) /* is Sonic sliding? */
		goto Obj01_Traction;
	if (r16(a0 + move_lock) != 0)      /* is D-Pad input locked? */
		goto Obj01_ResetScr;
	if (btst(Ctrl_1_Held_Logical, button_left))  /* is left being pressed? */
		Sonic_MoveLeft();
	/* loc_1A382: Obj01_NotLeft: */
	if (btst(Ctrl_1_Held_Logical, button_right)) /* is right being pressed? */
		Sonic_MoveRight();
	/* loc_1A38E: Obj01_NotRight: */
	SETB(d0, r8(a0 + angle)); /* load Sonic's current angle */
	SETB(d0, B(d0) + 0x20);   /* rotate it 45 degrees clockwise */
	SETB(d0, B(d0) & 0xC0);   /* snap to nearest multiple of 90 degrees */
	if (B(d0) != 0)
		goto Obj01_ResetScr;  /* if Sonic is on a slope, then branch */
	if (r16(a0 + inertia) != 0) /* is Sonic moving? */
		goto Obj01_ResetScr;
	bclr(a0 + status, status_player_pushing); /* clear pushing flag */
	w8(a0 + anim, AniIDSonAni_Wait);          /* use "standing" animation */
	if (!btst(a0 + status, status_player_on_object)) /* is Sonic standing on a platform object? */
		goto Sonic_Balance;
	d0 = 0;                                   /* clear d0 */
	SETB(d0, r8(a0 + interact));              /* get OST index of object Sonic is currently standing on */
	SETW(d0, W(d0) << object_size_bits);      /* multiply by $40 */
	a1 = Object_RAM;                          /* load object space (a1=character) */
	a1 = a1 + EXT16(W(d0));                   /* load stood-on object (a1=object) */
	if (btst(a1 + status, status_npc_no_balancing))
		goto Sonic_Lookup;
	d1 = 0;                                   /* clear d1 */
	SETB(d1, r8(a1 + width_pixels));          /* get physical width of stood-on object */
	SETW(d2, W(d1));                          /* copy width */
	SETW(d2, W(d2) + W(d2));                  /* double it */
	SETW(d2, W(d2) - 2);                      /* minus 4 */
	SETW(d1, W(d1) + r16(a0 + x_pos));        /* get Sonic's current X-position */
	SETW(d1, W(d1) - r16(a1 + x_pos));        /* subtract stood-on object's X-position */
	if (r8(Super_Sonic_flag) != 0)            /* is Sonic in his Super form? */
		goto SuperSonic_Balance;
	if ((s16)W(d1) < 2)                       /* is Sonic within 2px of the objects left edge? */
		goto Sonic_BalanceOnObjLeft;
	if ((s16)W(d1) >= (s16)W(d2))             /* is Sonic within 2px of the objects right edge? */
		goto Sonic_BalanceOnObjRight;
	goto Sonic_Lookup;

/* loc_1A3FE: */
SuperSonic_Balance:
	if ((s16)W(d1) < 2)                       /* is Super Sonic within 2px of the objects left edge? */
		goto SuperSonic_BalanceOnObjLeft;
	if ((s16)W(d1) >= (s16)W(d2))             /* is Super Sonic within 2px of the objects right edge? */
		goto SuperSonic_BalanceOnObjRight;
	goto Sonic_Lookup;

/* balancing checks for when you're on the right edge of an object */
/* loc_1A410: */
Sonic_BalanceOnObjRight:
	if (!btst(a0 + status, status_player_x_flip)) { /* is Sonic facing right? */
		w8(a0 + anim, AniIDSonAni_Balance);   /* set Sonic's animation to "Balance" */
		SETW(d2, W(d2) + 6);
		if ((s16)W(d1) < (s16)W(d2))
			goto Obj01_ResetScr;
		w8(a0 + anim, AniIDSonAni_Balance2);  /* set Sonic's animation to "Balance2" */
		goto Obj01_ResetScr;
	}
	/* on right edge of object but facing left: */
	w8(a0 + anim, AniIDSonAni_Balance3);      /* set Sonic's animation to "Balance3" */
	SETW(d2, W(d2) + 6);
	if ((s16)W(d1) < (s16)W(d2))
		goto Obj01_ResetScr;
	w8(a0 + anim, AniIDSonAni_Balance4);      /* set Sonic's animation to "Balance4" */
	bclr(a0 + status, status_player_x_flip);  /* clear X-flip flag (face right) */
	goto Obj01_ResetScr;

/* balancing checks for when you're on the left edge of an object */
/* loc_1A44E: */
Sonic_BalanceOnObjLeft:
	if (btst(a0 + status, status_player_x_flip)) { /* is Sonic facing left? */
		w8(a0 + anim, AniIDSonAni_Balance);   /* set Sonic's animation to "Balance" */
		if ((s16)W(d1) >= -4)
			goto Obj01_ResetScr;
		w8(a0 + anim, AniIDSonAni_Balance2);  /* set Sonic's animation to "Balance2" */
		goto Obj01_ResetScr;
	}
	/* on left edge of object but facing right: */
	w8(a0 + anim, AniIDSonAni_Balance3);      /* set Sonic's animation to "Balance3" */
	if ((s16)W(d1) >= -4)
		goto Obj01_ResetScr;
	w8(a0 + anim, AniIDSonAni_Balance4);      /* set Sonic's animation to "Balance4" */
	bset(a0 + status, status_player_x_flip);  /* set X-flip flag (face left) */
	goto Obj01_ResetScr;

/* balancing checks for when you're on the edge of part of the level */
/* loc_1A48C: */
Sonic_Balance:
	ChkFloorEdge();                           /* get distance of Sonic to nearest floor */
	if ((s16)W(d1) < 0xC)                     /* is he within $C (12px) to floor? */
		goto Sonic_Lookup;                    /* if yes, don't do balance animation (would look awkward) */
	if (r8(Super_Sonic_flag) != 0)            /* is Sonic in his Super form? */
		goto SuperSonic_Balance2;
	if (r8(a0 + next_tilt) != 3)
		goto Sonic_BalanceLeft;
	if (!btst(a0 + status, status_player_x_flip)) { /* is Sonic facing right? */
		w8(a0 + anim, AniIDSonAni_Balance);   /* set Sonic's animation to "Balance" */
		SETW(d3, r16(a0 + x_pos));
		SETW(d3, W(d3) - 6);
		ChkFloorEdge_Part2();
		if ((s16)W(d1) < 0xC)
			goto Obj01_ResetScr;
		w8(a0 + anim, AniIDSonAni_Balance2);  /* set Sonic's animation to "Balance2" */
		goto Obj01_ResetScr;
	}
	/* on right edge but facing left: */
	w8(a0 + anim, AniIDSonAni_Balance3);      /* set Sonic's animation to "Balance3" */
	SETW(d3, r16(a0 + x_pos));
	SETW(d3, W(d3) - 6);
	ChkFloorEdge_Part2();
	if ((s16)W(d1) < 0xC)
		goto Obj01_ResetScr;
	w8(a0 + anim, AniIDSonAni_Balance4);      /* set Sonic's animation to "Balance4" */
	bclr(a0 + status, status_player_x_flip);
	goto Obj01_ResetScr;

Sonic_BalanceLeft:
	if (r8(a0 + tilt) != 3)
		goto Sonic_Lookup;
	if (btst(a0 + status, status_player_x_flip)) { /* is Sonic facing left? */
		w8(a0 + anim, AniIDSonAni_Balance);   /* set Sonic's animation to "Balance" */
		SETW(d3, r16(a0 + x_pos));
		SETW(d3, W(d3) + 6);
		ChkFloorEdge_Part2();
		if ((s16)W(d1) < 0xC)
			goto Obj01_ResetScr;
		w8(a0 + anim, AniIDSonAni_Balance2);  /* set Sonic's animation to "Balance2" */
		goto Obj01_ResetScr;
	}
	/* on left edge but facing right: */
	w8(a0 + anim, AniIDSonAni_Balance3);      /* set Sonic's animation to "Balance3" */
	SETW(d3, r16(a0 + x_pos));
	SETW(d3, W(d3) + 6);
	ChkFloorEdge_Part2();
	if ((s16)W(d1) < 0xC)
		goto Obj01_ResetScr;
	w8(a0 + anim, AniIDSonAni_Balance4);      /* set Sonic's animation to "Balance4" */
	bset(a0 + status, status_player_x_flip);  /* set X-flip flag (face left) */
	goto Obj01_ResetScr;

/* loc_1A55E: */
SuperSonic_Balance2:
	if (r8(a0 + next_tilt) != 3)
		goto loc_1A56E;

/* loc_1A566: */
SuperSonic_BalanceOnObjRight:
	bclr(a0 + status, status_player_x_flip);  /* clear X-flip flag (face right) */
	goto loc_1A57C;

loc_1A56E:
	if (r8(a0 + tilt) != 3)
		goto Sonic_Lookup;

/* loc_1A576: */
SuperSonic_BalanceOnObjLeft:
	bset(a0 + status, status_player_x_flip);  /* set X-flip flag (face left) */

loc_1A57C:
	w8(a0 + anim, AniIDSonAni_Balance);       /* set Sonic's animation to "Balance" */
	goto Obj01_ResetScr;

/* loc_1A584: */
Sonic_Lookup:
	if (!btst(Ctrl_1_Held_Logical, button_up)) /* is up being pressed? */
		goto Sonic_Duck;
	w8(a0 + anim, AniIDSonAni_LookUp);         /* use "looking up" animation */
	w16(Sonic_Look_delay_counter, r16(Sonic_Look_delay_counter) + 1);
	if (r16(Sonic_Look_delay_counter) < 0x78)
		goto Obj01_ResetScr_Part2;
	w16(Sonic_Look_delay_counter, 0x78);
	if (r16(Camera_Y_pos_bias) == 0xC8)
		goto Obj01_UpdateSpeedOnGround;
	w16(Camera_Y_pos_bias, r16(Camera_Y_pos_bias) + 2);
	goto Obj01_UpdateSpeedOnGround;

/* loc_1A5B2: */
Sonic_Duck:
	if (!btst(Ctrl_1_Held_Logical, button_down)) /* is down being pressed? */
		goto Obj01_ResetScr;
	w8(a0 + anim, AniIDSonAni_Duck);             /* use "ducking" animation */
	w16(Sonic_Look_delay_counter, r16(Sonic_Look_delay_counter) + 1);
	if (r16(Sonic_Look_delay_counter) < 0x78)
		goto Obj01_ResetScr_Part2;
	w16(Sonic_Look_delay_counter, 0x78);
	if (r16(Camera_Y_pos_bias) == 8)
		goto Obj01_UpdateSpeedOnGround;
	w16(Camera_Y_pos_bias, r16(Camera_Y_pos_bias) - 2);
	goto Obj01_UpdateSpeedOnGround;

/* ===========================================================================
 * moves the screen back to its normal position after looking up or down */
/* loc_1A5E0: */
Obj01_ResetScr:
	w16(Sonic_Look_delay_counter, 0);
/* loc_1A5E6: */
Obj01_ResetScr_Part2:
	if (r16(Camera_Y_pos_bias) == (screen_height / 2) - 16) /* is screen in its default position? */
		goto Obj01_UpdateSpeedOnGround;
	if (!(r16(Camera_Y_pos_bias) >= (screen_height / 2) - 16))  /* depending on the sign of the difference, */
		w16(Camera_Y_pos_bias, r16(Camera_Y_pos_bias) + 4);     /* either add 2 */
	w16(Camera_Y_pos_bias, r16(Camera_Y_pos_bias) - 2);         /* or subtract 2 */

/* ---------------------------------------------------------------------------
 * updates Sonic's speed on the ground
 * --------------------------------------------------------------------------- */
/* sub_1A5F8: */
Obj01_UpdateSpeedOnGround:
	if (r8(Super_Sonic_flag) != 0) /* is Sonic in his Super form? */
		SETW(d5, 0xC);             /* hardcoded Super Sonic deceleration override */

	SETB(d0, r8(Ctrl_1_Held_Logical));                         /* load currently held buttons */
	SETB(d0, B(d0) & (button_left_mask | button_right_mask));  /* is left/right pressed? */
	if (B(d0) != 0)
		goto Obj01_Traction;
	SETW(d0, r16(a0 + inertia));   /* get Sonic's current ground speed */
	if (W(d0) == 0)
		goto Obj01_Traction;       /* is he standing still? if yes, branch */
	if ((s16)W(d0) < 0)
		goto Obj01_SettleLeft;     /* is he moving to the left? if yes, branch */

	/* slow down when facing right and not pressing a direction */
	/* Obj01_SettleRight: */
	carry = W(d0) < W(d5);
	SETW(d0, W(d0) - W(d5));       /* reduce current rightward speed by acceleration */
	if (carry)                     /* if result is still to the right, branch */
		SETW(d0, 0);               /* reset speed to zero on sign change */
	w16(a0 + inertia, W(d0));      /* set Sonic's new ground speed */
	goto Obj01_Traction;           /* skip over */

/* slow down when facing left and not pressing a direction */
/* loc_1A624: */
Obj01_SettleLeft:
	carry = (u32)W(d0) + W(d5) > 0xFFFF;
	SETW(d0, W(d0) + W(d5));       /* reduce current leftward speed by acceleration */
	if (carry)                     /* if result is still to the left, branch */
		SETW(d0, 0);               /* reset speed to zero on sign change */
	w16(a0 + inertia, W(d0));      /* set Sonic's new ground speed */

/* increase or decrease speed on the ground */
/* loc_1A630: */
Obj01_Traction:
	SETB(d0, r8(a0 + angle));      /* get Sonic's current angle in relation to the floor */
	CalcSine();                    /* get sine and cosine values based on angle */
	d1 = (u32)((s32)(s16)W(d1) * (s32)(s16)r16(a0 + inertia)); /* multiply cosine value by current ground speed */
	d1 = (u32)((s32)d1 >> 8);      /* shift result up a byte */
	w16(a0 + x_vel, W(d1));        /* set new X-velocity */
	d0 = (u32)((s32)(s16)W(d0) * (s32)(s16)r16(a0 + inertia)); /* multiply sine value by current ground spee */
	d0 = (u32)((s32)d0 >> 8);      /* shift result up a byte */
	w16(a0 + y_vel, W(d0));        /* set new Y-velocity */

	Obj01_CheckWallsOnGround();
}

/* stops Sonic from running through walls that meet the ground */
/* loc_1A64E: */
static void Obj01_CheckWallsOnGround(void)
{
	u16 saved_d0;

	if (fix.wall_run_through_upside_down) {
		/* These lines were added in S3K to fix an oversight where Sonic could
		 * run through walls if he is upside-down, or moving on a wall when
		 * his angle was exactly $80 (most noticeable in Carnival Night in S3A). */
		SETB(d0, r8(a0 + angle)); /* get Sonic's current angle in relation to the floor */
		SETB(d0, B(d0) & 0x3F);   /* is Sonic standing on a flat surface in any of the four quadrants? */
		if (B(d0) == 0)
			goto noearlyexit;     /* if yes, branch */
	}
	SETB(d0, r8(a0 + angle));     /* get Sonic's current angle in relation to the floor */
	SETB(d0, B(d0) + 0x40);       /* rotate it by 90 degrees */
	if ((s8)B(d0) < 0)
		return;                   /* if Sonic is upside down, branch (to prevent potential collision issues with loops) */
noearlyexit:
	SETB(d1, 0x40);               /* Rotate 90 degrees clockwise */
	if (r16(a0 + inertia) == 0)   /* Check inertia */
		return;                   /* If not moving, don't do anything */
	if ((s16)r16(a0 + inertia) >= 0) /* If negative, branch */
		SETW(d1, -W(d1));         /* Otherwise, we want to rotate counterclockwise */
	SETB(d0, r8(a0 + angle));     /* get Sonic's current angle in relation to the floor */
	SETB(d0, B(d0) + B(d1));      /* rotate it by 90 degrees depending on directional speed */
	saved_d0 = W(d0);             /* backup d0 */
	CalcRoomInFront();            /* calculate distance to the wall in front of Sonic (if any) */
	SETW(d0, saved_d0);           /* restore d0 */
	if ((s16)W(d1) >= 0)          /* has Sonic touched a wall? */
		return;                   /* if not, branch */
	SETW(d1, W(d1) << 8);         /* convert diff to wall into 8.8 fixed point for adjusting velocity */
	SETB(d0, B(d0) + 0x20);       /* rotate angle by 45 degrees clockwise */
	SETB(d0, B(d0) & 0xC0);       /* snap angle to nearest multiple of 90 degrees */
	if (B(d0) == 0)
		goto loc_1A6BA;           /* if Sonic is facing down, branch */
	if (B(d0) == 0x40)            /* is Sonic facing left? */
		goto loc_1A6A8;
	if (B(d0) == 0x80)            /* is Sonic facing up? */
		goto loc_1A6A2;
	/* d0 is $C0, Sonic is facing right */
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d1)); /* adjust X-velocity to prevent Sonic from walking into the wall */
	bset(a0 + status, status_player_pushing); /* set pushing flag */
	w16(a0 + inertia, 0);                     /* clear ground speed */
	return;

loc_1A6A2: /* d0 is $80, Sonic is facing up */
	w16(a0 + y_vel, r16(a0 + y_vel) - W(d1)); /* adjust Y-velocity to prevent Sonic from walking into the ceiling */
	return;

loc_1A6A8: /* d0 is $40, Sonic is facing left */
	w16(a0 + x_vel, r16(a0 + x_vel) - W(d1)); /* adjust X-velocity to prevent Sonic from walking into the wall */
	bset(a0 + status, status_player_pushing); /* set pushing flag */
	w16(a0 + inertia, 0);                     /* clear ground speed */
	return;

loc_1A6BA: /* d0 is $00, Sonic is facing down */
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d1)); /* adjust Y-velocity to prevent Sonic from walking into the floor */
	/* return_1A6BE: */
}
/* End of subroutine Sonic_Move */

/* ||||||||||||||| S U B R O U T I N E ||||||||||||||||||||||||||||||||||||||| */

/* loc_1A6C0: */
static void Sonic_MoveLeft(void)
{
	bool carry;

	SETW(d0, r16(a0 + inertia)); /* get Sonic's current ground speed */
	if (W(d0) != 0 && (s16)W(d0) >= 0) /* is Sonic standing still? if yes, branch */
		goto Sonic_TurnLeft;           /* if Sonic is already moving to the right, branch */

	if (!bset(a0 + status, status_player_x_flip)) { /* set X-flip flag (Sonic is facing left) */
		/* if he already was facing left, branch */
		bclr(a0 + status, status_player_pushing);   /* clear pushing flag */
		w8(a0 + prev_anim, AniIDSonAni_Run);        /* force walking animation to restart if it's already in-progress */
	}
	SETW(d0, W(d0) - W(d5));     /* add acceleration to the left */
	SETW(d1, W(d6));             /* get current top speed */
	SETW(d1, -W(d1));            /* negate it for left-side check */
	if (!((s16)W(d0) > (s16)W(d1))) {   /* compare new speed with top speed */
		/* if new speed is less than the maximum, branch */
		SETW(d0, W(d0) + W(d5));        /* remove this frame's acceleration change */
		if (!((s16)W(d0) <= (s16)W(d1))) /* compare speed with top speed */
			SETW(d0, W(d1));            /* limit speed on ground going left */
		/* if speed was already greater than the maximum, branch */
	}
	w16(a0 + inertia, W(d0));        /* set new ground speed */
	w8(a0 + anim, AniIDSonAni_Walk); /* use walking animation */
	return;

/* loc_1A6FA: */
Sonic_TurnLeft:
	carry = W(d0) < W(d4);
	SETW(d0, W(d0) - W(d4));     /* apply deceleration to current speed */
	if (carry)                   /* if still decelerating, branch */
		SETW(d0, -0x80);         /* set minimum speed on sign change */
	w16(a0 + inertia, W(d0));    /* set new ground speed */
	if (fix.skid_speed_asymmetry) {
		SETB(d1, r8(a0 + angle)); /* get Sonic's current angle */
		SETB(d1, B(d1) + 0x20);   /* rotate by 45 degrees clockwise */
		SETB(d1, B(d1) & 0xC0);   /* snap to nearest multiple of 90 degrees */
		if (B(d1) != 0)
			return;               /* if Sonic is on a wall or ceiling, prevent stopping animation */
	} else {
		/* These three instructions partially overwrite the inertia value in
		 * 'd0'! This causes the character to trigger their skidding
		 * animation at different speeds depending on whether they're going
		 * right or left. To fix this, make these instructions use 'd1'
		 * instead. */
		SETB(d0, r8(a0 + angle)); /* get Sonic's current angle (and partially overwrite d0...) */
		SETB(d0, B(d0) + 0x20);   /* rotate by 45 degrees clockwise */
		SETB(d0, B(d0) & 0xC0);   /* snap to nearest multiple of 90 degrees */
		if (B(d0) != 0)
			return;               /* if Sonic is on a wall or ceiling, prevent stopping animation */
	}
	if ((s16)W(d0) < 0x400)       /* has Sonic changed direction while being really fast? */
		return;                   /* if not, don't play skidding animation/sound */
	w8(a0 + anim, AniIDSonAni_Stop);          /* use "stopping" animation */
	bclr(a0 + status, status_player_x_flip);  /* clear X-flip flag (Sonic is now facing right) */
	SETW(d0, SndID_Skidding);                 /* load skidding sound */
	PlaySound();                              /* play skidding sound */
	if (r8(a0 + air_left) < 12)               /* is Sonic drowning? */
		return;                               /* if yes, branch */
	w8(Sonic_Dust + routine, 6);              /* set Obj08's routine to skidding */
	w8(Sonic_Dust + mapping_frame, 0x15);     /* set skidding dust's frame */
	/* return_1A744: */
}

/* ||||||||||||||| S U B R O U T I N E ||||||||||||||||||||||||||||||||||||||| */

/* loc_1A746: */
static void Sonic_MoveRight(void)
{
	bool carry;

	SETW(d0, r16(a0 + inertia)); /* get Sonic's current ground speed */
	if ((s16)W(d0) < 0)
		goto Sonic_TurnRight;    /* if Sonic is already moving to the left, branch */
	if (bclr(a0 + status, status_player_x_flip)) { /* clear X-flip flag (Sonic is facing right) */
		/* if he already was facing right, branch */
		bclr(a0 + status, status_player_pushing);  /* clear pushing flag */
		w8(a0 + prev_anim, AniIDSonAni_Run);       /* force walking animation to restart if it's already in-progress */
	}
	SETW(d0, W(d0) + W(d5));     /* add acceleration to the right */
	if (!((s16)W(d0) < (s16)W(d6))) {    /* compare new speed with top speed */
		/* if new speed is less than the maximum, branch */
		SETW(d0, W(d0) - W(d5));         /* remove this frame's acceleration change */
		if (!((s16)W(d0) >= (s16)W(d6))) /* compare speed with top speed */
			SETW(d0, W(d6));             /* limit speed on ground going right */
		/* if speed was already greater than the maximum, branch */
	}
	w16(a0 + inertia, W(d0));        /* set new ground speed */
	w8(a0 + anim, AniIDSonAni_Walk); /* use walking animation */
	return;

/* loc_1A77A: */
Sonic_TurnRight:
	carry = (u32)W(d0) + W(d4) > 0xFFFF;
	SETW(d0, W(d0) + W(d4));     /* apply deceleration to current speed */
	if (carry)                   /* if still decelerating, branch */
		SETW(d0, 0x80);          /* set minimum speed on sign change */
	w16(a0 + inertia, W(d0));    /* set new ground speed */
	if (fix.skid_speed_asymmetry) {
		SETB(d1, r8(a0 + angle)); /* get Sonic's current angle */
		SETB(d1, B(d1) + 0x20);   /* rotate by 45 degrees clockwise */
		SETB(d1, B(d1) & 0xC0);   /* snap to nearest multiple of 90 degrees */
		if (B(d1) != 0)
			return;               /* if Sonic is on a wall or ceiling, prevent stopping animation */
	} else {
		/* These three instructions partially overwrite the inertia value in
		 * 'd0'! This causes the character to trigger their skidding
		 * animation at different speeds depending on whether they're going
		 * right or left. To fix this, make these instructions use 'd1'
		 * instead. */
		SETB(d0, r8(a0 + angle)); /* get Sonic's current angle (and partially overwrite d0...) */
		SETB(d0, B(d0) + 0x20);   /* rotate by 45 degrees clockwise */
		SETB(d0, B(d0) & 0xC0);   /* snap to nearest multiple of 90 degrees */
		if (B(d0) != 0)
			return;               /* if Sonic is on a wall or ceiling, prevent stopping animation */
	}
	if ((s16)W(d0) > -0x400)      /* has Sonic changed direction while being really fast? */
		return;                   /* if not, don't play skidding animation/sound */
	w8(a0 + anim, AniIDSonAni_Stop);          /* use "stopping" animation */
	bset(a0 + status, status_player_x_flip);  /* set X-flip flag (Sonic is now facing left) */
	SETW(d0, SndID_Skidding);                 /* load skidding sound */
	PlaySound();                              /* play skidding sound */
	if (r8(a0 + air_left) < 12)               /* is Sonic drowning? */
		return;                               /* if yes, branch */
	w8(Sonic_Dust + routine, 6);              /* set Obj08's routine to skidding */
	w8(Sonic_Dust + mapping_frame, 0x15);     /* set skidding dust's frame */
	/* return_1A7C4: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to change Sonic's speed as he rolls
 * --------------------------------------------------------------------------- */

/* loc_1A7C6: */
static void Sonic_RollSpeed(void)
{
	bool carry;

	SETW(d6, r16(Sonic_top_speed));
	SETW(d6, W(d6) << 1);
	SETW(d5, r16(Sonic_acceleration));
	SETW(d5, (s16)W(d5) >> 1); /* natural roll deceleration = 1/2 normal acceleration */
	SETW(d4, 0x20); /* controlled roll deceleration... interestingly,
	                 * this should be Sonic_deceleration/4 according to Tails_RollSpeed,
	                 * which means Sonic is much better than Tails at slowing down his rolling when he's underwater */
	if (btst(a0 + status_secondary, status_secondary_sliding))
		goto Obj01_Roll_ResetScr;
	if (r16(a0 + move_lock) != 0)
		goto Sonic_ApplyRollSpeed;
	if (btst(Ctrl_1_Held_Logical, button_left))  /* is left being pressed? */
		Sonic_RollLeft();
	if (btst(Ctrl_1_Held_Logical, button_right)) /* is right being pressed? */
		Sonic_RollRight();

/* loc_1A7FC: */
Sonic_ApplyRollSpeed:
	SETW(d0, r16(a0 + inertia));
	if (W(d0) == 0)
		goto Sonic_CheckRollStop;
	if ((s16)W(d0) < 0)
		goto Sonic_ApplyRollSpeedLeft;

	/* Sonic_ApplyRollSpeedRight: */
	carry = W(d0) < W(d5);
	SETW(d0, W(d0) - W(d5));
	if (carry)
		SETW(d0, 0);
	w16(a0 + inertia, W(d0));
	goto Sonic_CheckRollStop;

/* loc_1A812: */
Sonic_ApplyRollSpeedLeft:
	carry = (u32)W(d0) + W(d5) > 0xFFFF;
	SETW(d0, W(d0) + W(d5));
	if (carry)
		SETW(d0, 0);
	w16(a0 + inertia, W(d0));

/* loc_1A81E: */
Sonic_CheckRollStop:
	if (r16(a0 + inertia) != 0)
		goto Obj01_Roll_ResetScr;
	if (r8(a0 + pinball_mode) != 0) /* note: the spindash flag has a different meaning when Sonic's already rolling -- it's used to mean he's not allowed to stop rolling */
		goto Sonic_KeepRolling;
	bclr(a0 + status, status_player_rolling);
	w8(a0 + y_radius, 38 / 2);
	w8(a0 + x_radius, 18 / 2);
	w8(a0 + anim, AniIDSonAni_Wait);
	w16(a0 + y_pos, r16(a0 + y_pos) - 5);
	goto Obj01_Roll_ResetScr;

/* ---------------------------------------------------------------------------
 * magically gives Sonic an extra push if he's going to stop rolling where it's not allowed
 * (such as in an S-curve in HTZ or a stopper chamber in CNZ) */
/* loc_1A848: */
Sonic_KeepRolling:
	w16(a0 + inertia, 0x400);
	if (btst(a0 + status, status_player_x_flip))
		w16(a0 + inertia, -r16(a0 + inertia));

/* resets the screen to normal while rolling, like Obj01_ResetScr */
/* loc_1A85A: */
Obj01_Roll_ResetScr:
	if (r16(Camera_Y_pos_bias) == (screen_height / 2) - 16) /* is screen in its default position? */
		goto Sonic_SetRollSpeeds;
	if (!(r16(Camera_Y_pos_bias) >= (screen_height / 2) - 16))  /* depending on the sign of the difference, */
		w16(Camera_Y_pos_bias, r16(Camera_Y_pos_bias) + 4);     /* either add 2 */
	w16(Camera_Y_pos_bias, r16(Camera_Y_pos_bias) - 2);         /* or subtract 2 */

/* loc_1A86C: */
Sonic_SetRollSpeeds:
	SETB(d0, r8(a0 + angle));
	CalcSine();
	d0 = (u32)((s32)(s16)W(d0) * (s32)(s16)r16(a0 + inertia));
	d0 = (u32)((s32)d0 >> 8);
	w16(a0 + y_vel, W(d0)); /* set y velocity based on $14 and angle */
	d1 = (u32)((s32)(s16)W(d1) * (s32)(s16)r16(a0 + inertia));
	d1 = (u32)((s32)d1 >> 8);
	if ((s16)W(d1) > 0x1000)
		SETW(d1, 0x1000);   /* limit Sonic's speed rolling right */
	if ((s16)W(d1) < -0x1000)
		SETW(d1, -0x1000);  /* limit Sonic's speed rolling left */
	w16(a0 + x_vel, W(d1)); /* set x velocity based on $14 and angle */
	Obj01_CheckWallsOnGround();
}

/* ||||||||||||||| S U B R O U T I N E ||||||||||||||||||||||||||||||||||||||| */

/* loc_1A8A2: */
static void Sonic_RollLeft(void)
{
	bool carry;

	SETW(d0, r16(a0 + inertia));
	if (W(d0) != 0 && (s16)W(d0) >= 0)
		goto Sonic_BrakeRollingRight;
	bset(a0 + status, status_player_x_flip);
	w8(a0 + anim, AniIDSonAni_Roll); /* use "rolling" animation */
	return;

/* loc_1A8B8: */
Sonic_BrakeRollingRight:
	carry = W(d0) < W(d4);
	SETW(d0, W(d0) - W(d4)); /* reduce rightward rolling speed */
	if (carry)
		SETW(d0, -0x80);
	w16(a0 + inertia, W(d0));
}

/* ||||||||||||||| S U B R O U T I N E ||||||||||||||||||||||||||||||||||||||| */

/* loc_1A8C6: */
static void Sonic_RollRight(void)
{
	bool carry;

	SETW(d0, r16(a0 + inertia));
	if ((s16)W(d0) < 0)
		goto Sonic_BrakeRollingLeft;
	bclr(a0 + status, status_player_x_flip);
	w8(a0 + anim, AniIDSonAni_Roll); /* use "rolling" animation */
	return;

/* loc_1A8DA: */
Sonic_BrakeRollingLeft:
	carry = (u32)W(d0) + W(d4) > 0xFFFF;
	SETW(d0, W(d0) + W(d4)); /* reduce leftward rolling speed */
	if (carry)
		SETW(d0, 0x80);
	w16(a0 + inertia, W(d0));
}

/* ---------------------------------------------------------------------------
 * Subroutine for moving Sonic left or right when he's in the air
 * --------------------------------------------------------------------------- */

/* loc_1A8E8: */
static void Sonic_ChgJumpDir(void)
{
	bool carry;

	SETW(d6, r16(Sonic_top_speed));
	SETW(d5, r16(Sonic_acceleration));
	SETW(d5, W(d5) << 1);
	if (btst(a0 + status, status_player_rolljumping)) /* did Sonic jump from rolling? */
		goto Obj01_Jump_ResetScr;                     /* if yes, branch to skip midair control */
	SETW(d0, r16(a0 + x_vel));
	if (btst(Ctrl_1_Held_Logical, button_left)) { /* if not holding left, branch */
		bset(a0 + status, status_player_x_flip);
		SETW(d0, W(d0) - W(d5)); /* add acceleration to the left */
		SETW(d1, W(d6));
		SETW(d1, -W(d1));
		if (!((s16)W(d0) > (s16)W(d1))) /* compare new speed with top speed */
			SETW(d0, W(d1));     /* limit speed in air going left, even if Sonic was already going faster (speed limit/cap) */
	}
	if (btst(Ctrl_1_Held_Logical, button_right)) { /* if not holding right, branch */
		bclr(a0 + status, status_player_x_flip);
		SETW(d0, W(d0) + W(d5)); /* accelerate right in the air */
		if (!((s16)W(d0) < (s16)W(d6))) /* compare new speed with top speed */
			SETW(d0, W(d6));     /* limit speed in air going right, even if Sonic was already going faster (speed limit/cap) */
	}
	/* Obj01_JumpMove: */
	w16(a0 + x_vel, W(d0));

/* loc_1A932: Obj01_ResetScr2: */
Obj01_Jump_ResetScr:
	if (r16(Camera_Y_pos_bias) == (screen_height / 2) - 16) /* is screen in its default position? */
		goto Sonic_JumpPeakDecelerate;
	if (!(r16(Camera_Y_pos_bias) >= (screen_height / 2) - 16))  /* depending on the sign of the difference, */
		w16(Camera_Y_pos_bias, r16(Camera_Y_pos_bias) + 4);     /* either add 2 */
	w16(Camera_Y_pos_bias, r16(Camera_Y_pos_bias) - 2);         /* or subtract 2 */

/* loc_1A944: */
Sonic_JumpPeakDecelerate:
	if (r16(a0 + y_vel) < (u16)-0x400) /* is Sonic moving faster than -$400 upwards? */
		return;                        /* if yes, return */
	SETW(d0, r16(a0 + x_vel));
	SETW(d1, W(d0));
	SETW(d1, (s16)W(d1) >> 5); /* d1 = x_velocity / 32 */
	if (W(d1) == 0)
		return;                /* return if d1 is 0 */
	if ((s16)W(d1) < 0)
		goto Sonic_JumpPeakDecelerateLeft; /* branch if moving left */

	/* Sonic_JumpPeakDecelerateRight: */
	carry = W(d0) < W(d1);
	SETW(d0, W(d0) - W(d1));   /* reduce x velocity by d1 */
	if (carry)
		SETW(d0, 0);
	w16(a0 + x_vel, W(d0));
	return;

/* loc_1A966: */
Sonic_JumpPeakDecelerateLeft:
	carry = W(d0) < W(d1);
	SETW(d0, W(d0) - W(d1));   /* reduce x velocity by d1 */
	if (!carry)
		SETW(d0, 0);
	w16(a0 + x_vel, W(d0));
	/* return_1A972: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to prevent Sonic from leaving the boundaries of a level
 * --------------------------------------------------------------------------- */

/* loc_1A974: */
static void Sonic_LevelBound(void)
{
	d1 = r32(a0 + x_pos);
	SETW(d0, r16(a0 + x_vel));
	d0 = EXT16(W(d0));
	d0 <<= 8;
	d1 += d0;
	SWAP(d1);
	SETW(d0, r16(Camera_Min_X_pos));
	SETW(d0, W(d0) + 0x10);
	if (W(d0) > W(d1))             /* has Sonic touched the left boundary? */
		goto Sonic_Boundary_Sides;
	SETW(d0, r16(Camera_Max_X_pos));
	SETW(d0, W(d0) + screen_width - 24); /* screen width - Sonic's width_pixels */
	if (r8(Current_Boss_ID) == 0)
		SETW(d0, W(d0) + 0x40);
	if (W(d0) <= W(d1))            /* has Sonic touched the right boundary? */
		goto Sonic_Boundary_Sides;

/* loc_1A9A6: */
Sonic_Boundary_CheckBottom:
	SETW(d0, r16(Camera_Max_Y_pos));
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
	if ((s16)W(d0) < (s16)r16(a0 + y_pos)) /* has Sonic touched the bottom boundary? */
		goto Sonic_Boundary_Bottom;
	return;

Sonic_Boundary_Bottom:
	if (fix.killcharacter_dangling_a2) {
		/* a2 needs to be set here, otherwise KillCharacter
		 * will access a dangling pointer! */
		a2 = a0;
	}
	KillCharacter(); /* JmpTo_KillCharacter */
	return;

/* loc_1A9BA: */
Sonic_Boundary_Sides:
	w16(a0 + x_pos, W(d0));
	w16(a0 + x_pos + 2, 0); /* subpixel x */
	w16(a0 + x_vel, 0);
	w16(a0 + inertia, 0);
	goto Sonic_Boundary_CheckBottom;
}

/* ---------------------------------------------------------------------------
 * Subroutine allowing Sonic to start rolling when he's moving
 * --------------------------------------------------------------------------- */

/* loc_1A9D2: */
static void Sonic_Roll(void)
{
	if (btst(a0 + status_secondary, status_secondary_sliding))
		return;
	SETW(d0, r16(a0 + inertia)); /* mvabs.w inertia(a0),d0 */
	if ((s16)W(d0) < 0)
		SETW(d0, -W(d0));
	if (W(d0) < 0x80)            /* is Sonic moving at $80 speed or faster? */
		return;                  /* if not, branch */
	SETB(d0, r8(Ctrl_1_Held_Logical));
	SETB(d0, B(d0) & (button_left_mask | button_right_mask)); /* is left/right being pressed? */
	if (B(d0) != 0)
		return;                  /* if yes, branch */
	if (btst(Ctrl_1_Held_Logical, button_down)) /* is down being pressed? */
		goto Obj01_ChkRoll;
	/* return_1A9F8: Obj01_NoRoll: */
	return;

/* loc_1A9FA: */
Obj01_ChkRoll:
	if (!btst(a0 + status, status_player_rolling)) /* is Sonic already rolling? */
		goto Obj01_DoRoll;
	return;

/* loc_1AA04: */
Obj01_DoRoll:
	bset(a0 + status, status_player_rolling);
	w8(a0 + y_radius, 28 / 2);
	w8(a0 + x_radius, 14 / 2);
	w8(a0 + anim, AniIDSonAni_Roll); /* use "rolling" animation */
	w16(a0 + y_pos, r16(a0 + y_pos) + 5);
	SETW(d0, SndID_Roll);
	PlaySound();                     /* play rolling sound */
	if (r16(a0 + inertia) != 0)
		return;
	w16(a0 + inertia, 0x200);
	/* return_1AA36: */
}

/* ---------------------------------------------------------------------------
 * Subroutine allowing Sonic to jump
 *
 * Returns true if Sonic jumped: the original then pops the return address,
 * so the caller must return as well.
 * --------------------------------------------------------------------------- */

/* loc_1AA38: */
static bool Sonic_Jump(void)
{
	SETB(d0, r8(Ctrl_1_Press_Logical));
	SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask)); /* is A, B or C pressed? */
	if (B(d0) == 0)
		return false;            /* if not, return */
	d0 = 0;
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) + 0x80);
	CalcRoomOverHead();
	if ((s16)W(d1) < 6)          /* does Sonic have enough room to jump? */
		return false;            /* if not, branch */
	SETW(d2, son_jumpspeed);
	if (r8(Super_Sonic_flag) != 0)
		SETW(d2, son_jumpspeed + 0x180); /* set higher jump speed if super */
	if (btst(a0 + status, status_player_underwater)) /* Test if underwater */
		SETW(d2, son_jumpspeed - 0x300); /* set lower jump speed if underwater */
	d0 = 0;
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) - 0x40);
	CalcSine();
	d1 = (u32)((s32)(s16)W(d1) * (s32)(s16)W(d2));
	d1 = (u32)((s32)d1 >> 8);
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d1)); /* make Sonic jump (in X... this adds nothing on level ground) */
	d0 = (u32)((s32)(s16)W(d0) * (s32)(s16)W(d2));
	d0 = (u32)((s32)d0 >> 8);
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d0)); /* make Sonic jump (in Y) */
	bset(a0 + status, status_player_in_air);
	bclr(a0 + status, status_player_pushing);
	/* addq.l #4,sp */
	w8(a0 + jumping, 1);
	w8(a0 + stick_to_convex, 0);
	SETW(d0, SndID_Jump);
	PlaySound(); /* play jumping sound */
	if (!fix.rolljump_standing_hitbox) {
		/* These lines are a remnant of the victory animation that would play
		 * when jumping at the end of a stage in the Sonic 1 prototype. Not only
		 * are these two lines now useless, they also cause Sonic to incorrectly
		 * reset to his standing collision when roll-jumping. */
		w8(a0 + y_radius, 38 / 2);
		w8(a0 + x_radius, 18 / 2);
	}
	if (btst(a0 + status, status_player_rolling))
		goto Sonic_RollJump;
	w8(a0 + y_radius, 28 / 2);
	w8(a0 + x_radius, 14 / 2);
	w8(a0 + anim, AniIDSonAni_Roll); /* use "jumping" animation */
	bset(a0 + status, status_player_rolling);
	w16(a0 + y_pos, r16(a0 + y_pos) + 5);
	/* return_1AAE6: */
	return true;

/* loc_1AAE8: */
Sonic_RollJump:
	bset(a0 + status, status_player_rolljumping); /* set the rolling+jumping flag */
	return true;
}

/* ---------------------------------------------------------------------------
 * Subroutine letting Sonic control the height of the jump
 * when the jump button is released
 * --------------------------------------------------------------------------- */

/* loc_1AAF0: */
static void Sonic_JumpHeight(void)
{
	if (r8(a0 + jumping) == 0) /* is Sonic jumping? */
		goto Sonic_UpVelCap;   /* if not, branch */

	SETW(d1, -0x400);
	if (btst(a0 + status, status_player_underwater)) /* is Sonic underwater? */
		SETW(d1, -0x200);
	if (!((s16)W(d1) <= (s16)r16(a0 + y_vel))) { /* is Sonic going up faster than d1? */
		SETB(d0, r8(Ctrl_1_Held_Logical));
		SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask)); /* is a jump button pressed? */
		if (B(d0) == 0)
			w16(a0 + y_vel, W(d1)); /* immediately reduce Sonic's upward speed to d1 */
	}
	if (r8(a0 + y_vel) == 0)   /* is Sonic exactly at the height of his jump? */
		Sonic_CheckGoSuper();  /* if yes, test for turning into Super Sonic */
	return;

/* loc_1AB22: */
Sonic_UpVelCap:
	if (r8(a0 + pinball_mode) != 0) /* is Sonic charging a spindash or in a rolling-only area? */
		return;                     /* if yes, return */
	if ((s16)r16(a0 + y_vel) >= -0xFC0) /* is Sonic moving up really fast? */
		return;                     /* if not, return */
	w16(a0 + y_vel, (u16)-0xFC0);   /* cap upward speed */
	/* return_1AB36: */
}

/* ---------------------------------------------------------------------------
 * Subroutine called at the peak of a jump that transforms Sonic into Super Sonic
 * if he has enough rings and emeralds
 * --------------------------------------------------------------------------- */

/* loc_1AB38: test_set_SS: */
static void Sonic_CheckGoSuper(void)
{
	if (r8(Super_Sonic_flag) != 0) /* is Sonic already Super? */
		return;
	if (r8(Emerald_count) != 7)    /* does Sonic have exactly 7 emeralds? */
		return;
	if (r16(Ring_count) < 50)      /* does Sonic have at least 50 rings? */
		return;
#if gameRevision >= 2
	/* fixes a bug where the player can get stuck if transforming at the end of a level */
	if (r8(Update_HUD_timer) == 0) /* has Sonic reached the end of the act? */
		return;
#endif

	if (fix.super_transform_keeps_rolljump) {
		/* If Sonic was executing a roll-jump when he turned Super, then this
		 * will remove him from that state. The original code forgot to do
		 * this. */
		w8(a0 + status, r8(a0 + status) & (u8)~(1 << status_player_rolling | 1 << status_player_rolljumping)); /* Clear bits 2 and 4 */
		w8(a0 + y_radius, 38 / 2);
		w8(a0 + x_radius, 18 / 2);
	}
	w8(Super_Sonic_palette, 1);
	w8(Palette_timer, 0xF);
	w8(Super_Sonic_flag, 1);
	w8(a0 + obj_control, 0x81);
	w8(a0 + anim, AniIDSupSonAni_Transform);        /* use transformation animation */
	w8(SuperSonicStars + id, ObjID_SuperSonicStars); /* load Obj7E (Super Sonic stars object) at $FFFFD040 */
	w16(Sonic_top_speed, supson_maxspeed);
	w16(Sonic_acceleration, supson_acceleration);
	w16(Sonic_deceleration, supson_deceleration);
	w16(a0 + invincibility_time, 0);
	bset(a0 + status_secondary, status_secondary_invincible); /* make Sonic invincible */
	SETW(d0, SndID_SuperTransform);
	PlaySound(); /* Play transformation sound effect. */
	SETW(d0, MusID_SuperSonic);
	PlayMusic(); /* load the Super Sonic song and return */
	/* return_1ABA4: */
}

/* ---------------------------------------------------------------------------
 * Subroutine doing the extra logic for Super Sonic
 * --------------------------------------------------------------------------- */

/* loc_1ABA6: */
static void Sonic_Super(void)
{
	if (r8(Super_Sonic_flag) == 0) /* Ignore all this code if not Super Sonic */
		return;
	if (r8(Update_HUD_timer) == 0)
		goto Sonic_RevertToNormal; /* ? */
	w16(Super_Sonic_frame_count, r16(Super_Sonic_frame_count) - 1);
	if ((s16)r16(Super_Sonic_frame_count) >= 0)
		return;
	w16(Super_Sonic_frame_count, 60); /* Reset frame counter to 60 */
	if (r16(Ring_count) == 0)
		goto Sonic_RevertToNormal;
	w8(Update_HUD_rings, r8(Update_HUD_rings) | 1);
	if (r16(Ring_count) == 1 || r16(Ring_count) == 10 || r16(Ring_count) == 100)
		w8(Update_HUD_rings, r8(Update_HUD_rings) | 0x80);
	w16(Ring_count, r16(Ring_count) - 1);
	if (r16(Ring_count) != 0)
		return;

/* loc_1ABF2: */
Sonic_RevertToNormal:
	w8(Super_Sonic_palette, 2); /* Remove rotating palette */
	w16(Palette_frame, 0x28);
	w8(Super_Sonic_flag, 0);
	w8(a0 + prev_anim, AniIDSonAni_Run); /* Force Sonic's animation to restart */
	w16(a0 + invincibility_time, 1);     /* Remove invincibility */
	w16(Sonic_top_speed, son_maxspeed);
	w16(Sonic_acceleration, son_acceleration);
	w16(Sonic_deceleration, son_deceleration);
	if (!btst(a0 + status, status_player_underwater)) /* Check if underwater, return if not */
		return;
	w16(Sonic_top_speed, son_maxspeed / 2);
	w16(Sonic_acceleration, son_acceleration / 2);
	w16(Sonic_deceleration, son_deceleration / 2);
	/* return_1AC3C: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to check for starting to charge a spindash
 *
 * Returns true if a spin dash was started or is in progress: the original
 * then pops the return address, so the caller must return as well.
 * --------------------------------------------------------------------------- */

/* loc_1AC3E: */
static bool Sonic_CheckSpindash(void)
{
	if (r8(a0 + spindash_flag) != 0) {
		Sonic_UpdateSpindash(); /* (always pops the return address) */
		return true;
	}
	if (r8(a0 + anim) != AniIDSonAni_Duck)
		return false;
	SETB(d0, r8(Ctrl_1_Press_Logical));
	SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask));
	if (B(d0) == 0)
		return false;
	w8(a0 + anim, AniIDSonAni_Spindash);
	SETW(d0, SndID_SpindashRev);
	PlaySound();
	/* addq.l #4,sp */
	w8(a0 + spindash_flag, 1);
	w16(a0 + spindash_counter, 0);
	if (!(r8(a0 + air_left) < 12)) /* if he's drowning, branch to not make dust */
		w8(Sonic_Dust + anim, 2);
	Sonic_LevelBound();
	AnglePos();

	/* return_1AC8C: */
	return true;
}

/* ---------------------------------------------------------------------------
 * Subrouting to update an already-charging spindash
 *
 * Always pops the return address (at Obj01_Spindash_ResetScr); see
 * Sonic_CheckSpindash.
 * --------------------------------------------------------------------------- */

/* loc_1AC8E: */
static void Sonic_UpdateSpindash(void)
{
	SETB(d0, r8(Ctrl_1_Held_Logical));
	if (B(d0) & (1 << button_down))
		goto Sonic_ChargingSpindash;

	/* unleash the charged spindash and start rolling quickly: */
	w8(a0 + y_radius, 28 / 2);
	w8(a0 + x_radius, 14 / 2);
	w8(a0 + anim, AniIDSonAni_Roll);
	w16(a0 + y_pos, r16(a0 + y_pos) + 5); /* add the difference between Sonic's rolling and standing heights */
	w8(a0 + spindash_flag, 0);
	d0 = 0;
	SETB(d0, r8(a0 + spindash_counter));
	SETW(d0, W(d0) + W(d0));
	w16(a0 + inertia, r16(SpindashSpeeds + EXT16(W(d0))));
	if (r8(Super_Sonic_flag) != 0)
		w16(a0 + inertia, r16(SpindashSpeedsSuper + EXT16(W(d0))));

	/* Determine how long to lag the camera for.
	 * Notably, the faster Sonic goes, the less the camera lags.
	 * This is seemingly to prevent Sonic from going off-screen. */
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
		w8(Horiz_scroll_delay_val, B(d0));
		/* Back up the position array index for later. */
		w8(Horiz_scroll_delay_val + 1, r8(Sonic_Pos_Record_Index + 1));
	} else {
		SETW(d0, W(d0) + W(d0));
		SETW(d0, W(d0) & 0x1F00); /* This line is not necessary, as none of the removed bits are ever set in the first place */
		SETW(d0, -W(d0));
		SETW(d0, W(d0) + 0x2000);
		w16(Horiz_scroll_delay_val, W(d0));
	}

	if (btst(a0 + status, status_player_x_flip))
		w16(a0 + inertia, -r16(a0 + inertia));
	bset(a0 + status, status_player_rolling);
	w8(Sonic_Dust + anim, 0);
	SETW(d0, SndID_SpindashRelease); /* spindash zoom sound */
	PlaySound();
	goto Obj01_Spindash_ResetScr;

/* word_1AD0C: SpindashSpeeds:      $800 ... $C00 in steps of $80 (in the ROM)
 * word_1AD1E: SpindashSpeedsSuper: $B00 ... $F00 in steps of $80 (in the ROM) */

/* loc_1AD30: */
Sonic_ChargingSpindash: /* If still charging the dash... */
	if (r16(a0 + spindash_counter) != 0) {
		bool carry;
		SETW(d0, r16(a0 + spindash_counter));
		SETW(d0, W(d0) >> 5);
		carry = r16(a0 + spindash_counter) < W(d0);
		w16(a0 + spindash_counter, r16(a0 + spindash_counter) - W(d0));
		if (carry)
			w16(a0 + spindash_counter, 0);
	}
	SETB(d0, r8(Ctrl_1_Press_Logical));
	SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask));
	if (B(d0) == 0)
		goto Obj01_Spindash_ResetScr;
	w16(a0 + anim, (AniIDSonAni_Spindash << 8) | (AniIDSonAni_Walk << 0));
	SETW(d0, SndID_SpindashRev);
	PlaySound();
	w16(a0 + spindash_counter, r16(a0 + spindash_counter) + 0x200);
	if (r16(a0 + spindash_counter) < 0x800)
		goto Obj01_Spindash_ResetScr;
	w16(a0 + spindash_counter, 0x800);

/* loc_1AD78: */
Obj01_Spindash_ResetScr:
	/* addq.l #4,sp */
	if (r16(Camera_Y_pos_bias) == (screen_height / 2) - 16)
		goto loc_1AD8C;
	if (!(r16(Camera_Y_pos_bias) >= (screen_height / 2) - 16))
		w16(Camera_Y_pos_bias, r16(Camera_Y_pos_bias) + 4);
	w16(Camera_Y_pos_bias, r16(Camera_Y_pos_bias) - 2);

loc_1AD8C:
	Sonic_LevelBound();
	AnglePos();
}

/* ---------------------------------------------------------------------------
 * Subroutine to slow Sonic walking up a slope
 * --------------------------------------------------------------------------- */

/* loc_1AD96: */
static void Sonic_SlopeResist(void)
{
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) + 0x60);
	if (B(d0) >= 0xC0)
		return;
	SETB(d0, r8(a0 + angle));
	CalcSine();
	d0 = (u32)((s32)(s16)W(d0) * 0x20);
	d0 = (u32)((s32)d0 >> 8);
	if (r16(a0 + inertia) == 0)
		return;
	if ((s16)r16(a0 + inertia) < 0)
		goto loc_1ADC6;
	if (W(d0) != 0)
		w16(a0 + inertia, r16(a0 + inertia) + W(d0)); /* change Sonic's $14 */
	return;

loc_1ADC6:
	w16(a0 + inertia, r16(a0 + inertia) + W(d0));
	/* return_1ADCA: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to push Sonic down a slope while he's rolling
 * --------------------------------------------------------------------------- */

/* loc_1ADCC: */
static void Sonic_RollRepel(void)
{
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) + 0x60);
	if (B(d0) >= 0xC0)
		return;
	SETB(d0, r8(a0 + angle));
	CalcSine();
	d0 = (u32)((s32)(s16)W(d0) * 0x50);
	d0 = (u32)((s32)d0 >> 8);
	if ((s16)r16(a0 + inertia) < 0)
		goto loc_1ADFC;
	if ((s16)W(d0) < 0)
		d0 = (u32)((s32)d0 >> 2);

	/* loc_1ADF6: */
	w16(a0 + inertia, r16(a0 + inertia) + W(d0));
	return;

loc_1ADFC:
	if ((s16)W(d0) >= 0)
		d0 = (u32)((s32)d0 >> 2);

	/* loc_1AE02: */
	w16(a0 + inertia, r16(a0 + inertia) + W(d0));
	/* return_1AE06: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to push Sonic down a slope
 * --------------------------------------------------------------------------- */

/* loc_1AE08: */
static void Sonic_SlopeRepel(void)
{
	/* nop */
	if (r8(a0 + stick_to_convex) != 0)
		return;
	if (r16(a0 + move_lock) != 0)
		goto loc_1AE44;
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

	/* return_1AE42: */
	return;

loc_1AE44:
	w16(a0 + move_lock, r16(a0 + move_lock) - 1);
}

/* ---------------------------------------------------------------------------
 * Subroutine to return Sonic's angle to 0 as he jumps
 * --------------------------------------------------------------------------- */

/* loc_1AE4A: */
static void Sonic_JumpAngle(void)
{
	bool carry;

	SETB(d0, r8(a0 + angle)); /* get Sonic's angle */
	if (B(d0) == 0)
		goto do_flip;         /* if already 0, branch */
	if ((s8)B(d0) >= 0)
		goto loc_1AE5A;       /* if higher than 0, branch */

	carry = B(d0) > 0xFD;
	SETB(d0, B(d0) + 2);      /* increase angle */
	if (carry)
		d0 = 0;

	/* BranchTo_Sonic_JumpAngleSet */
	goto Sonic_JumpAngleSet;

loc_1AE5A:
	carry = B(d0) < 2;
	SETB(d0, B(d0) - 2);      /* decrease angle */
	if (carry)
		d0 = 0;

/* loc_1AE60: */
Sonic_JumpAngleSet:
	w8(a0 + angle, B(d0));
	/* continue straight to Sonic_JumpFlip */
do_flip:
	Sonic_JumpFlip();
}

/* ---------------------------------------------------------------------------
 * Updates Sonic's secondary angle if he's tumbling
 * --------------------------------------------------------------------------- */

/* loc_1AE64: */
static void Sonic_JumpFlip(void)
{
	bool carry;

	SETB(d0, r8(a0 + flip_angle));
	if (B(d0) == 0)
		return;
	if ((s16)r16(a0 + inertia) < 0)
		goto Sonic_JumpLeftFlip;
/* loc_1AE70: */
Sonic_JumpRightFlip:
	SETB(d1, r8(a0 + flip_speed));
	carry = (u32)B(d0) + B(d1) > 0xFF;
	SETB(d0, B(d0) + B(d1));
	if (!carry)
		goto Sonic_JumpFlipSet; /* BranchTo_Sonic_JumpFlipSet */
	carry = r8(a0 + flips_remaining) < 1;
	w8(a0 + flips_remaining, r8(a0 + flips_remaining) - 1);
	if (!carry)
		goto Sonic_JumpFlipSet; /* BranchTo_Sonic_JumpFlipSet */
	w8(a0 + flips_remaining, 0);
	d0 = 0;

	/* BranchTo_Sonic_JumpFlipSet */
	goto Sonic_JumpFlipSet;

/* loc_1AE88: */
Sonic_JumpLeftFlip:
	if (r8(a0 + flip_turned) != 0)
		goto Sonic_JumpRightFlip;
	SETB(d1, r8(a0 + flip_speed));
	carry = B(d0) < B(d1);
	SETB(d0, B(d0) - B(d1));
	if (!carry)
		goto Sonic_JumpFlipSet;
	carry = r8(a0 + flips_remaining) < 1;
	w8(a0 + flips_remaining, r8(a0 + flips_remaining) - 1);
	if (!carry)
		goto Sonic_JumpFlipSet;
	w8(a0 + flips_remaining, 0);
	d0 = 0;
/* loc_1AEA4: */
Sonic_JumpFlipSet:
	w8(a0 + flip_angle, B(d0));
	/* return_1AEA8: */
}

/* ---------------------------------------------------------------------------
 * Subroutine for Sonic to interact with the floor and walls when he's in the air
 * --------------------------------------------------------------------------- */

/* loc_1AEAA: Sonic_Floor: */
static void Sonic_DoLevelCollision(void)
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
		goto Sonic_HitLeftWall;
	if (B(d0) == 0x80)
		goto Sonic_HitCeilingAndWalls;
	if (B(d0) == 0xC0)
		goto Sonic_HitRightWall;
	CheckLeftWallDist();
	if ((s16)W(d1) < 0) {
		w16(a0 + x_pos, r16(a0 + x_pos) - W(d1));
		w16(a0 + x_vel, 0); /* stop Sonic since he hit a wall */
	}
	CheckRightWallDist();
	if ((s16)W(d1) < 0) {
		w16(a0 + x_pos, r16(a0 + x_pos) + W(d1));
		w16(a0 + x_vel, 0); /* stop Sonic since he hit a wall */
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
	Sonic_ResetOnFloor();
	SETB(d0, B(d3));
	SETB(d0, B(d0) + 0x20);
	SETB(d0, B(d0) & 0x40);
	if (B(d0) != 0)
		goto loc_1AF68;
	SETB(d0, B(d3));
	SETB(d0, B(d0) + 0x10);
	SETB(d0, B(d0) & 0x20);
	if (B(d0) == 0)
		goto loc_1AF5A;
	asr_mem(a0 + y_vel);
	goto loc_1AF7C;

loc_1AF5A:
	w16(a0 + y_vel, 0);
	w16(a0 + inertia, r16(a0 + x_vel));
	return;

loc_1AF68:
	w16(a0 + x_vel, 0); /* stop Sonic since he hit a wall */
	if ((s16)r16(a0 + y_vel) > 0xFC0)
		w16(a0 + y_vel, 0xFC0);

loc_1AF7C:
	w16(a0 + inertia, r16(a0 + y_vel));
	if ((s8)B(d3) >= 0)
		return;
	w16(a0 + inertia, -r16(a0 + inertia));

	/* return_1AF8A: */
	return;

/* loc_1AF8C: */
Sonic_HitLeftWall:
	CheckLeftWallDist();
	if ((s16)W(d1) >= 0)
		goto Sonic_HitCeiling; /* branch if distance is positive (not inside wall) */
	w16(a0 + x_pos, r16(a0 + x_pos) - W(d1));
	w16(a0 + x_vel, 0); /* stop Sonic since he hit a wall */
	w16(a0 + inertia, r16(a0 + y_vel));
	return;

/* loc_1AFA6: */
Sonic_HitCeiling:
	Sonic_CheckCeiling();
	if ((s16)W(d1) >= 0)
		goto Sonic_HitFloor; /* branch if distance is positive (not inside ceiling) */
	w16(a0 + y_pos, r16(a0 + y_pos) - W(d1));
	if ((s16)r16(a0 + y_vel) >= 0)
		return;
	w16(a0 + y_vel, 0); /* stop Sonic in y since he hit a ceiling */

	/* return_1AFBE: */
	return;

/* loc_1AFC0: */
Sonic_HitFloor:
	if ((s16)r16(a0 + y_vel) < 0)
		return;
	Sonic_CheckFloor();
	if ((s16)W(d1) >= 0)
		return;
	if (fix.air_floor_clip_from_below) {
		/* When Sonic is moving down and a floor collision is detected, there exists
		 * a check that makes it so that he doesn't clip on top of a surface that
		 * he's too far below from. However, said check doesn't exist for when Sonic
		 * is moving left or right. The effects of this can easily be seen if you
		 * place a solid object on a top solid surface and hit the object from the bottom,
		 * where Sonic's Y movement will be cancelled out, causing him to start checking
		 * for floor collision, which makes him clip onto the surface. */
		SETB(d2, r8(a0 + y_vel)); /* get Sonic's fall speed at the time of impact (upper byte only, pixel delta) */
		SETB(d2, B(d2) + 8);      /* increase it by one tile */
		SETB(d2, -B(d2));         /* mirror it */
		if (!((s8)B(d1) >= (s8)B(d2))) { /* is result bigger than distance to floor? */
			if ((s8)B(d0) < (s8)B(d2))   /* is result bigger than distance to floor? (sloped variant) */
				return;                  /* if not, branch */
		}
		/* .landed: */
	}
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w8(a0 + angle, B(d3));
	Sonic_ResetOnFloor();
	w16(a0 + y_vel, 0);
	w16(a0 + inertia, r16(a0 + x_vel));

	/* return_1AFE6: */
	return;

/* loc_1AFE8: */
Sonic_HitCeilingAndWalls:
	CheckLeftWallDist();
	if ((s16)W(d1) < 0) {
		w16(a0 + x_pos, r16(a0 + x_pos) - W(d1));
		w16(a0 + x_vel, 0); /* stop Sonic since he hit a wall */
	}
	CheckRightWallDist();
	if ((s16)W(d1) < 0) {
		w16(a0 + x_pos, r16(a0 + x_pos) + W(d1));
		w16(a0 + x_vel, 0); /* stop Sonic since he hit a wall */
	}
	Sonic_CheckCeiling();
	if ((s16)W(d1) >= 0)
		return;
	w16(a0 + y_pos, r16(a0 + y_pos) - W(d1));
	SETB(d0, B(d3));
	SETB(d0, B(d0) + 0x20);
	SETB(d0, B(d0) & 0x40);
	if (B(d0) != 0)
		goto loc_1B02C;
	w16(a0 + y_vel, 0); /* stop Sonic in y since he hit a ceiling */
	return;

loc_1B02C:
	w8(a0 + angle, B(d3));
	Sonic_ResetOnFloor();
	w16(a0 + inertia, r16(a0 + y_vel));
	if ((s8)B(d3) >= 0)
		return;
	w16(a0 + inertia, -r16(a0 + inertia));

	/* return_1B042: */
	return;

/* loc_1B044: */
Sonic_HitRightWall:
	CheckRightWallDist();
	if ((s16)W(d1) >= 0)
		goto Sonic_HitCeiling2;
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d1));
	w16(a0 + x_vel, 0); /* stop Sonic since he hit a wall */
	w16(a0 + inertia, r16(a0 + y_vel));
	return;

/* identical to Sonic_HitCeiling... */
/* loc_1B05E: */
Sonic_HitCeiling2:
	Sonic_CheckCeiling();
	if ((s16)W(d1) >= 0)
		goto Sonic_HitFloor2;
	w16(a0 + y_pos, r16(a0 + y_pos) - W(d1));
	if ((s16)r16(a0 + y_vel) >= 0)
		return;
	w16(a0 + y_vel, 0); /* stop Sonic in y since he hit a ceiling */

	/* return_1B076: */
	return;

/* identical to Sonic_HitFloor... */
/* loc_1B078: */
Sonic_HitFloor2:
	if ((s16)r16(a0 + y_vel) < 0)
		return;
	Sonic_CheckFloor();
	if ((s16)W(d1) >= 0)
		return;
	if (fix.air_floor_clip_from_below) {
		/* See explanation in Sonic_HitFloor */
		SETB(d2, r8(a0 + y_vel)); /* get Sonic's fall speed at the time of impact (upper byte only, pixel delta) */
		SETB(d2, B(d2) + 8);      /* increase it by one tile */
		SETB(d2, -B(d2));         /* mirror it */
		if (!((s8)B(d1) >= (s8)B(d2))) { /* is result bigger than distance to floor? */
			if ((s8)B(d0) < (s8)B(d2))   /* is result bigger than distance to floor? (sloped variant) */
				return;                  /* if not, branch */
		}
		/* .landed: */
	}
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w8(a0 + angle, B(d3));
	Sonic_ResetOnFloor();
	w16(a0 + y_vel, 0);
	w16(a0 + inertia, r16(a0 + x_vel));
	/* return_1B09E: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to reset Sonic's mode when he lands on the floor
 * --------------------------------------------------------------------------- */

/* loc_1B0A0: */
static void Sonic_ResetOnFloor(void)
{
	if (r8(a0 + pinball_mode) != 0) {
		Sonic_ResetOnFloor_Part3();
		return;
	}
	w8(a0 + anim, AniIDSonAni_Walk);
	Sonic_ResetOnFloor_Part2();
}

/* loc_1B0AC: */
void Sonic_ResetOnFloor_Part2(void)
{
	/* some routines outside of Tails' code can call Sonic_ResetOnFloor_Part2
	 * when they mean to call Tails_ResetOnFloor_Part2, so fix that here */
	if (r8(a0 + id) != ObjID_Sonic) { /* is this object ID Sonic (obj01)? */
		Tails_ResetOnFloor_Part2();   /* if not, branch to the Tails version of this code */
		return;
	}

	if (btst(a0 + status, status_player_rolling)) {
		bclr(a0 + status, status_player_rolling);
		w8(a0 + y_radius, 38 / 2); /* this increases Sonic's collision height to standing */
		w8(a0 + x_radius, 18 / 2);
		w8(a0 + anim, AniIDSonAni_Walk);      /* use running/walking/standing animation */
		w16(a0 + y_pos, r16(a0 + y_pos) - 5); /* move Sonic up 5 pixels so the increased height doesn't push him into the ground */
	}
	Sonic_ResetOnFloor_Part3();
}

/* loc_1B0DA: */
static void Sonic_ResetOnFloor_Part3(void)
{
	bclr(a0 + status, status_player_in_air);
	bclr(a0 + status, status_player_pushing);
	bclr(a0 + status, status_player_rolljumping);
	w8(a0 + jumping, 0);
	w16(Chain_Bonus_counter, 0);
	w8(a0 + flip_angle, 0);
	w8(a0 + flip_turned, 0);
	w8(a0 + flips_remaining, 0);
	w16(Sonic_Look_delay_counter, 0);
	if (r8(a0 + anim) != AniIDSonAni_Hang2)
		return;
	w8(a0 + anim, AniIDSonAni_Walk);
	/* return_1B11E: */
}

/* ===========================================================================
 * ---------------------------------------------------------------------------
 * Sonic when he gets hurt
 * --------------------------------------------------------------------------- */
/* loc_1B120: Obj_01_Sub_4: */
static void Obj01_Hurt(void)
{
	if (r16(Debug_mode_flag) != 0 && btst(Ctrl_1_Press, button_B)) {
		w16(Debug_placement_mode, 1);
		w8(Control_Locked, 0);
		return;
	}
	/* loc_1B13A: Obj01_Hurt_Normal: */
	if ((s8)r8(a0 + routine_secondary) < 0) {
		Sonic_HurtInstantRecover();
		return;
	}
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x30);
	if (btst(a0 + status, status_player_underwater))
		w16(a0 + y_vel, r16(a0 + y_vel) - 0x20);
	if (r16(Camera_Min_Y_pos) == (u16)-0x100)
		w16(a0 + y_pos, r16(a0 + y_pos) & 0x7FF);
	Sonic_HurtStop();
	Sonic_LevelBound();
	Sonic_RecordPos();
	Sonic_Animate();
	LoadSonicDynPLC();
	DisplaySprite();
}

/* loc_1B184: */
static void Sonic_HurtStop(void)
{
	if (fix.killcharacter_dangling_a2) {
		/* a2 needs to be set here, otherwise KillCharacter
		 * will access a dangling pointer! */
		a2 = a0;
	}
	SETW(d0, r16(Camera_Max_Y_pos));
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
		KillCharacter(); /* JmpTo_KillCharacter */
		return;
	}
	Sonic_DoLevelCollision();
	if (btst(a0 + status, status_player_in_air))
		return;
	d0 = 0;
	w16(a0 + y_vel, W(d0));
	w16(a0 + x_vel, W(d0));
	w16(a0 + inertia, W(d0));
	w8(a0 + obj_control, B(d0));
	w8(a0 + anim, AniIDSonAni_Walk);
	w8(a0 + routine, r8(a0 + routine) - 2); /* => Obj01_Control */
	w16(a0 + invulnerable_time, 0x78);
	w8(a0 + spindash_flag, 0);
	/* return_1B1C8: */
}

/* makes Sonic recover control after being hurt before landing
 * seems to be unused */
/* loc_1B1CA: */
static void Sonic_HurtInstantRecover(void)
{
	w8(a0 + routine, r8(a0 + routine) - 2); /* => Obj01_Control */
	w8(a0 + routine_secondary, 0);
	Sonic_RecordPos();
	Sonic_Animate();
	LoadSonicDynPLC();
	DisplaySprite();
}

/* ---------------------------------------------------------------------------
 * Sonic when he dies
 * ...poor Sonic
 * --------------------------------------------------------------------------- */

/* loc_1B1E6: Obj_01_Sub_6: */
static void Obj01_Dead(void)
{
	if (r16(Debug_mode_flag) != 0 && btst(Ctrl_1_Press, button_B)) {
		w16(Debug_placement_mode, 1);
		w8(Control_Locked, 0);
		return;
	}
	CheckGameOver();
	ObjectMoveAndFall();
	Sonic_RecordPos();
	Sonic_Animate();
	LoadSonicDynPLC();
	DisplaySprite();
}

/* ||||||||||||||| S U B R O U T I N E ||||||||||||||||||||||||||||||||||||||| */

/* loc_1B21C: */
void CheckGameOver(void)
{
	w8(Scroll_lock, 1);
	w8(a0 + spindash_flag, 0);
	SETW(d0, r16(Camera_Max_Y_pos));
	SETW(d0, W(d0) + 0x100);
	if ((s16)W(d0) >= (s16)r16(a0 + y_pos))
		return;
	w8(a0 + routine, 8); /* => Obj01_Gone */
	w16(a0 + restart_countdown, 60);
	w8(Update_HUD_lives, r8(Update_HUD_lives) + 1); /* update lives counter */
	w8(Life_count, r8(Life_count) - 1);             /* subtract 1 from number of lives */
	if (r8(Life_count) != 0)
		goto Obj01_ResetLevel;                      /* if it's not a game over, branch */
	w16(a0 + restart_countdown, 0);
	w8(GameOver_GameText + id, ObjID_GameOver); /* load Obj39 (game over text) */
	w8(GameOver_OverText + id, ObjID_GameOver); /* load Obj39 (game over text) */
	w8(GameOver_OverText + mapping_frame, 1);
	w16(GameOver_GameText + parent, (u16)a0);
	w8(Time_Over_flag, 0);
/* loc_1B26E: */
Obj01_Finished:
	w8(Update_HUD_timer, 0);
	w8(Update_HUD_timer_2P, 0);
	w8(a0 + routine, 8); /* => Obj01_Gone */
	SETW(d0, MusID_GameOver);
	PlayMusic();
	d0 = PLCID_GameOver;
	LoadPLC();
	return;

/* ===========================================================================
 * ---------------------------------------------------------------------------
 * Sonic when the level is restarted
 * --------------------------------------------------------------------------- */
/* loc_1B28E: */
Obj01_ResetLevel:
	if (r8(Time_Over_flag) == 0)
		goto Obj01_ResetLevel_Part2;
	w16(a0 + restart_countdown, 0);
	w8(TimeOver_TimeText + id, ObjID_TimeOver); /* load Obj39 */
	w8(TimeOver_OverText + id, ObjID_TimeOver); /* load Obj39 */
	w8(TimeOver_TimeText + mapping_frame, 2);
	w8(TimeOver_OverText + mapping_frame, 3);
	w16(TimeOver_TimeText + parent, (u16)a0);
	goto Obj01_Finished;

Obj01_ResetLevel_Part2:
	if (r16(Two_player_mode) == 0)
		return;
	w8(Scroll_lock, 0);
	w8(a0 + routine, 0xA); /* => Obj01_Respawning */
	w16(a0 + x_pos, r16(Saved_x_pos));
	w16(a0 + y_pos, r16(Saved_y_pos));
	w16(a0 + art_tile, r16(Saved_art_tile));
	w16(a0 + top_solid_bit, r16(Saved_Solid_bits));
	w16(Ring_count, 0);
	w8(Extra_life_flags, 0);
	w8(a0 + obj_control, 0);
	w8(a0 + anim, 5);
	w16(a0 + x_vel, 0);
	w16(a0 + y_vel, 0);
	w16(a0 + inertia, 0);
	w8(a0 + status, 1 << status_player_in_air);
	w16(a0 + move_lock, 0);
	w16(a0 + restart_countdown, 0);
	/* return_1B31A: */
}

/* ---------------------------------------------------------------------------
 * Sonic when he's offscreen and waiting for the level to restart
 * --------------------------------------------------------------------------- */
/* loc_1B31C: Obj_01_Sub_8: */
static void Obj01_Gone(void)
{
	if (r16(a0 + restart_countdown) == 0)
		return;
	w16(a0 + restart_countdown, r16(a0 + restart_countdown) - 1);
	if (r16(a0 + restart_countdown) != 0)
		return;
	w16(Level_Inactive_flag, 1);
}

/* ---------------------------------------------------------------------------
 * Sonic when he's waiting for the camera to scroll back to where he respawned
 * --------------------------------------------------------------------------- */
/* loc_1B330: Obj_01_Sub_A: */
static void Obj01_Respawning(void)
{
	if (r16(Camera_X_pos_diff) == 0 && r16(Camera_Y_pos_diff) == 0)
		w8(a0 + routine, 2); /* => Obj01_Control */
	Sonic_Animate();
	LoadSonicDynPLC();
	DisplaySprite();
}

/* ---------------------------------------------------------------------------
 * Subroutine to animate Sonic's sprites
 * See also: AnimateSprite
 * --------------------------------------------------------------------------- */

/* loc_1B350: */
void Sonic_Animate(void)
{
	a1 = SonicAniData;
	if (r8(Super_Sonic_flag) != 0)
		a1 = SuperSonicAniData;
	d0 = 0;
	SETB(d0, r8(a0 + anim));
	if (B(d0) == r8(a0 + prev_anim)) /* has animation changed? */
		goto SAnim_Do;               /* if not, branch */
	w8(a0 + prev_anim, B(d0));       /* set previous animation */
	w8(a0 + anim_frame, 0);          /* reset animation frame */
	w8(a0 + anim_frame_duration, 0); /* reset frame duration */
	bclr(a0 + status, status_player_pushing);
/* loc_1B384: */
SAnim_Do:
	SETW(d0, W(d0) + W(d0));
	a1 += EXT16(r16(a1 + EXT16(W(d0)))); /* calculate address of appropriate animation script */
	SETB(d0, r8(a1));
	if ((s8)B(d0) < 0)
		goto SAnim_WalkRun;              /* if animation is walk/run/roll/jump, branch */
	SETB(d1, r8(a0 + status));
	SETB(d1, B(d1) & (1 << status_player_x_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d1));
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1); /* subtract 1 from frame duration */
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return;                          /* if time remains, branch (SAnim_Delay) */
	w8(a0 + anim_frame_duration, B(d0)); /* load frame duration */
/* loc_1B3AA: */
SAnim_Do2:
	d1 = 0;
	SETB(d1, r8(a0 + anim_frame));       /* load current frame number */
	SETB(d0, r8(a1 + 1 + EXT16(W(d1)))); /* read sprite number from script */
	if (B(d0) >= 0xF0)
		goto SAnim_End_FF;               /* if animation is complete, branch */
/* loc_1B3BA: */
SAnim_Next:
	w8(a0 + mapping_frame, B(d0));       /* load sprite number */
	w8(a0 + anim_frame, r8(a0 + anim_frame) + 1); /* go to next frame */
	/* return_1B3C2: SAnim_Delay: */
	return;

/* loc_1B3C4: */
SAnim_End_FF:
	SETB(d0, B(d0) + 1);       /* is the end flag = $FF? */
	if (B(d0) != 0)
		goto SAnim_End_FE;     /* if not, branch */
	w8(a0 + anim_frame, 0);    /* restart the animation */
	SETB(d0, r8(a1 + 1));      /* read sprite number */
	goto SAnim_Next;

/* loc_1B3D4: */
SAnim_End_FE:
	SETB(d0, B(d0) + 1);       /* is the end flag = $FE? */
	if (B(d0) != 0)
		goto SAnim_End_FD;     /* if not, branch */
	SETB(d0, r8(a1 + 2 + EXT16(W(d1))));                /* read the next byte in the script */
	w8(a0 + anim_frame, r8(a0 + anim_frame) - B(d0));   /* jump back d0 bytes in the script */
	SETB(d1, B(d1) - B(d0));
	SETB(d0, r8(a1 + 1 + EXT16(W(d1))));                /* read sprite number */
	goto SAnim_Next;

/* loc_1B3E8: */
SAnim_End_FD:
	SETB(d0, B(d0) + 1);       /* is the end flag = $FD? */
	if (B(d0) != 0)
		return;                /* if not, branch (SAnim_End) */
	w8(a0 + anim, r8(a1 + 2 + EXT16(W(d1)))); /* read next byte, run that animation */
	/* return_1B3F2: SAnim_End: */
	return;

/* loc_1B3F4: */
SAnim_WalkRun:
	SETB(d0, B(d0) + 1);       /* is the start flag = $FF? */
	if (B(d0) != 0)
		goto SAnim_Roll;       /* if not, branch */
	d0 = 0;                    /* is animation walking/running? */
	SETB(d0, r8(a0 + flip_angle)); /* if not, branch */
	if (B(d0) != 0)
		goto SAnim_Tumble;
	d1 = 0;
	SETB(d0, r8(a0 + angle));  /* get Sonic's angle */
	if ((s8)B(d0) > 0)
		SETB(d0, B(d0) - 1);
	SETB(d2, r8(a0 + status));
	SETB(d2, B(d2) & (1 << status_player_x_flip)); /* is Sonic mirrored horizontally? */
	if (B(d2) == 0)            /* if yes, branch */
		SETB(d0, ~B(d0));      /* reverse angle */
	SETB(d0, B(d0) + 0x10);    /* add $10 to angle */
	if ((s8)B(d0) < 0)         /* if angle is $0-$7F, branch */
		d1 = 1 << render_flags_x_flip | 1 << render_flags_y_flip;
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	SETB(d2, B(d2) ^ B(d1));
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d2));
	if (btst(a0 + status, status_player_pushing))
		goto SAnim_Push;
	SETB(d0, B(d0) >> 4);      /* divide angle by 16 */
	SETB(d0, B(d0) & 6);       /* angle must be 0, 2, 4 or 6 */
	SETW(d2, r16(a0 + inertia)); /* get Sonic's "speed" for animation purposes (mvabs.w) */
	if ((s16)W(d2) < 0)
		SETW(d2, -W(d2));
	if (btst(a0 + status_secondary, status_secondary_sliding))
		SETW(d2, W(d2) + W(d2));
	if (r8(Super_Sonic_flag) != 0)
		goto SAnim_Super;
	a1 = SonAni_Run;           /* use running animation */
	if (!(W(d2) >= 0x600)) {   /* is Sonic at running speed? */
		a1 = SonAni_Walk;      /* if yes, branch */
		SETB(d0, B(d0) + B(d0));
	}
	SETB(d0, B(d0) + B(d0));
	SETB(d3, B(d0));
	d1 = 0;
	SETB(d1, r8(a0 + anim_frame));
	SETB(d0, r8(a1 + 1 + EXT16(W(d1))));
	if (B(d0) == 0xFF) {
		w8(a0 + anim_frame, 0);
		SETB(d0, r8(a1 + 1));
	}
	w8(a0 + mapping_frame, B(d0));
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + B(d3));
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return;
	SETW(d2, -W(d2));
	SETW(d2, W(d2) + 0x800);
	if ((s16)W(d2) < 0)
		d2 = 0;
	SETW(d2, W(d2) >> 8);
	w8(a0 + anim_frame_duration, B(d2));          /* modify frame duration */
	w8(a0 + anim_frame, r8(a0 + anim_frame) + 1); /* modify frame number */

	/* return_1B4AC: */
	return;

/* loc_1B4AE: */
SAnim_Super:
	a1 = SupSonAni_Run;        /* use fast animation */
	if (W(d2) >= 0x800)        /* is Sonic moving fast? */
		goto SAnim_SuperRun;   /* if yes, branch */
	a1 = SupSonAni_Walk;       /* use slower animation */
	SETB(d0, B(d0) + B(d0));
	SETB(d0, B(d0) + B(d0));
	goto SAnim_SuperWalk;

/* loc_1B4C6: */
SAnim_SuperRun:
	SETB(d0, B(d0) >> 1);
/* loc_1B4C8: */
SAnim_SuperWalk:
	SETB(d3, B(d0));
	d1 = 0;
	SETB(d1, r8(a0 + anim_frame));
	SETB(d0, r8(a1 + 1 + EXT16(W(d1))));
	if (B(d0) == 0xFF) {
		w8(a0 + anim_frame, 0);
		SETB(d0, r8(a1 + 1));
	}
	w8(a0 + mapping_frame, B(d0));
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + B(d3));
	SETB(d1, r8(Level_frame_counter + 1));
	SETB(d1, B(d1) & 3);
	if (B(d1) == 0 && r8(a0 + mapping_frame) < 0xB5)
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 0x20);
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return;
	SETW(d2, -W(d2));
	SETW(d2, W(d2) + 0x800);
	if ((s16)W(d2) < 0)
		d2 = 0;
	SETW(d2, W(d2) >> 8);
	w8(a0 + anim_frame_duration, B(d2));
	w8(a0 + anim_frame, r8(a0 + anim_frame) + 1);

	/* return_1B51E: */
	return;

/* loc_1B520: */
SAnim_Tumble:
	SETB(d0, r8(a0 + flip_angle));
	d1 = 0;
	SETB(d2, r8(a0 + status));
	SETB(d2, B(d2) & (1 << status_player_x_flip));
	if (B(d2) != 0)
		goto SAnim_Tumble_Left;

	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	SETB(d0, B(d0) + 0xB);
	d0 = ((d0 % 0x16) << 16) | (u16)(d0 / 0x16); /* divu.w #$16,d0 */
	SETB(d0, B(d0) + 0x5F);
	w8(a0 + mapping_frame, B(d0));
	w8(a0 + anim_frame_duration, 0);
	return;

/* loc_1B54E: */
SAnim_Tumble_Left:
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	if (r8(a0 + flip_turned) == 0)
		goto loc_1B566;
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
	SETB(d0, B(d0) + 0xB);
	goto loc_1B572;

loc_1B566:
	w8(a0 + render_flags, r8(a0 + render_flags) | (1 << render_flags_x_flip | 1 << render_flags_y_flip));
	SETB(d0, -B(d0));
	SETB(d0, B(d0) + 0x8F);

loc_1B572:
	d0 = ((d0 % 0x16) << 16) | (u16)(d0 / 0x16); /* divu.w #$16,d0 */
	SETB(d0, B(d0) + 0x5F);
	w8(a0 + mapping_frame, B(d0));
	w8(a0 + anim_frame_duration, 0);
	return;

/* loc_1B586: */
SAnim_Roll:
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1); /* subtract 1 from frame duration */
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return;                /* if time remains, branch (SAnim_Delay) */
	SETB(d0, B(d0) + 1);       /* is the start flag = $FE? */
	if (B(d0) != 0)
		goto SAnim_Push;       /* if not, branch */
	SETW(d2, r16(a0 + inertia)); /* mvabs.w inertia(a0),d2 */
	if ((s16)W(d2) < 0)
		SETW(d2, -W(d2));
	a1 = SonAni_Roll2;
	if (!(W(d2) >= 0x600))
		a1 = SonAni_Roll;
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
	goto SAnim_Do2;

SAnim_Push:
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1); /* subtract 1 from frame duration */
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return;                /* if time remains, branch (SAnim_Delay) */
	SETW(d2, r16(a0 + inertia));
	if ((s16)W(d2) >= 0)
		SETW(d2, -W(d2));
	SETW(d2, W(d2) + 0x800);
	if ((s16)W(d2) < 0)
		d2 = 0;
	SETW(d2, W(d2) >> 6);
	w8(a0 + anim_frame_duration, B(d2));
	a1 = SonAni_Push;
	if (r8(Super_Sonic_flag) != 0)
		a1 = SupSonAni_Push;
	SETB(d1, r8(a0 + status));
	SETB(d1, B(d1) & (1 << status_player_x_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d1));
	goto SAnim_Do2;
}

/* ---------------------------------------------------------------------------
 * Animation script - Sonic        (off_1B618: SonicAniData)
 * Animation script - Super Sonic  (SuperSonicAniData)
 * These are data, and are read from the ROM image.
 * --------------------------------------------------------------------------- */

/* ---------------------------------------------------------------------------
 * Sonic pattern loading subroutine
 * --------------------------------------------------------------------------- */

/* loc_1B848: */
void LoadSonicDynPLC_Part2(void);

void LoadSonicDynPLC(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + mapping_frame)); /* load frame number */
	LoadSonicDynPLC_Part2();
}

/* loc_1B84E: */
void LoadSonicDynPLC_Part2(void)
{
	if (B(d0) == r8(Sonic_LastLoadedDPLC))
		return;
	w8(Sonic_LastLoadedDPLC, B(d0));
	a2 = MapRUnc_Sonic;
	SETW(d0, W(d0) + W(d0));
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d5, W(d5) - 1);
	if ((s16)W(d5) < 0)
		return;
	SETW(d4, tiles_to_bytes(ArtTile_ArtUnc_Sonic));
	/* loc_1B86E: SPLC_ReadEntry: */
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
		d1 += ArtUnc_Sonic;
		SETW(d2, W(d4));
		SETW(d4, W(d4) + W(d3));
		SETW(d4, W(d4) + W(d3));
		QueueDMATransfer();
	} while (dbf(&d5)); /* repeat for number of entries */

	/* return_1B89A: */
}

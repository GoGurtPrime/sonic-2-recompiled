/*
 * The camera: following the player, the per-zone background scrolling
 * ("software scroll managers") and the level events that move the camera's
 * limits. s2.asm: DeformBgLayer, SwScrl_Index, SwScrl_EHZ, SetHorizScrollFlags,
 * ScrollHoriz, ScrollVerti, SetVertiScrollFlags, RunDynamicLevelEvents,
 * LevEvents_EHZ. The other zones' scroll managers are in swscrl_a.c and
 * swscrl_b.c, the other level events in levevents.c.
 */
#include "s2.h"

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* ---------------------------------------------------------------------------
 * Subroutine to scroll the level and its background
 * --------------------------------------------------------------------------- */
void DeformBgLayer(void)
{
	if (r8(Deform_lock) != 0)
		return;

	w16(Scroll_flags, 0);
	w16(Scroll_flags_BG, 0);
	w16(Scroll_flags_BG2, 0);
	w16(Scroll_flags_BG3, 0);
	w16(Scroll_flags_P2, 0);
	w16(Scroll_flags_BG_P2, 0);
	w16(Scroll_flags_BG2_P2, 0);
	w16(Scroll_flags_BG3_P2, 0);
	w16(Camera_X_pos_diff, 0);
	w16(Camera_Y_pos_diff, 0);
	w16(Camera_X_pos_diff_P2, 0);
	w16(Camera_Y_pos_diff_P2, 0);

	/* Sky Chase Zone handles scrolling manually, in 'SwScrl_SCZ'. */
	if (r8(Current_Zone) == sky_chase_zone && r16(Debug_placement_mode) == 0)
		goto loc_C4D0;

	if (r8(Scroll_lock) != 0)
		goto DeformBgLayerAfterScrollVert;
	a0 = MainCharacter; /* a0=character */
	a1 = Camera_X_pos;
	a2 = Camera_Boundaries;
	a3 = Scroll_flags;
	a4 = Camera_X_pos_diff;
	a5 = Camera_Delay;
	a6 = Sonic_Pos_Record_Buf;
	if (r16(Player_mode) == 2) {
		a5 = Camera_Delay_P2;
		a6 = Tails_Pos_Record_Buf;
	}
	ScrollHoriz();
	a2 = Horiz_block_crossed_flag;
	SetHorizScrollFlags();
	a1 = Camera_Y_pos;
	a2 = Camera_Boundaries;
	a4 = Camera_Y_pos_diff;
	SETW(d3, r16(Camera_Y_pos_bias));
	if (r16(Player_mode) == 2)
		SETW(d3, r16(Camera_Y_pos_bias_P2));
	ScrollVerti();
	a2 = Verti_block_crossed_flag;
	SetVertiScrollFlags();

DeformBgLayerAfterScrollVert:
	if (r16(Two_player_mode) == 0)
		goto loc_C4D0;
	if (r8(Scroll_lock_P2) != 0)
		goto loc_C4D0;
	a0 = Sidekick; /* a0=character */
	a1 = Camera_X_pos_P2;
	a2 = Camera_Boundaries_P2;
	a3 = Scroll_flags_P2;
	a4 = Camera_X_pos_diff_P2;
	a5 = Camera_Delay_P2;
	a6 = Tails_Pos_Record_Buf;
	ScrollHoriz();
	a2 = Horiz_block_crossed_flag_P2;
	SetHorizScrollFlags();
	a1 = Camera_Y_pos_P2;
	a2 = Camera_Boundaries_P2;
	a4 = Camera_Y_pos_diff_P2;
	SETW(d3, r16(Camera_Y_pos_bias_P2));
	ScrollVerti();
	a2 = Verti_block_crossed_flag_P2;
	SetVertiScrollFlags();

loc_C4D0:
	RunDynamicLevelEvents();
	w16(Vscroll_Factor_FG, r16(Camera_Y_pos));
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));
	w32(Camera_X_pos_copy, r32(Camera_X_pos));
	w32(Camera_Y_pos_copy, r32(Camera_Y_pos));
	d0 = 0;
	SETB(d0, r8(Current_Zone));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, r16(SwScrl_Index + EXT16(W(d0))));

	/* ---------------------------------------------------------------------------
	 * JUMP TABLE FOR SOFTWARE SCROLL MANAGERS
	 *
	 * "Software scrolling" is my term for what Nemesis (and by extension, the rest
	 * of the world) calls "rasterized layer deformation".* Software scroll managers
	 * are needed to achieve certain special camera effects - namely, locking the
	 * screen for a boss fight and defining the limits of said screen lock, or in
	 * the case of Sky Chase Zone ($10), moving the camera at a fixed rate through
	 * a predefined course.
	 * They are also used for things like controlling the parallax scrolling and
	 * water ripple effects in EHZ, and moving the clouds in HTZ and the stars in DEZ.
	 * --------------------------------------------------------------------------- */
	switch (r8(Current_Zone)) {
	case 0x00: SwScrl_EHZ(); break;     /* EHZ */
	case 0x01: SwScrl_Minimal(); break; /* Zone 1 */
	case 0x02: SwScrl_WZ(); break;      /* WZ */
	case 0x03: SwScrl_Minimal(); break; /* Zone 3 */
	case 0x04: SwScrl_MTZ(); break;     /* MTZ1,2 */
	case 0x05: SwScrl_MTZ(); break;     /* MTZ3 */
	case 0x06: SwScrl_WFZ(); break;     /* WFZ */
	case 0x07: SwScrl_HTZ(); break;     /* HTZ */
	case 0x08: SwScrl_HPZ(); break;     /* HPZ */
	case 0x09: SwScrl_Minimal(); break; /* Zone 9 */
	case 0x0A: SwScrl_OOZ(); break;     /* OOZ */
	case 0x0B: SwScrl_MCZ(); break;     /* MCZ */
	case 0x0C: SwScrl_CNZ(); break;     /* CNZ */
	case 0x0D: SwScrl_CPZ(); break;     /* CPZ */
	case 0x0E: SwScrl_DEZ(); break;     /* DEZ */
	case 0x0F: SwScrl_ARZ(); break;     /* ARZ */
	case 0x10: SwScrl_SCZ(); break;     /* SCZ */
	default:   not_yet_fatal("DeformBgLayer: zone outside SwScrl_Index");
	}
}

/* loc_C57E: */
void SwScrl_EHZ(void)
{
	/* Use different background scrolling code for two player mode. */
	if (r16(Two_player_mode) != 0) {
		SwScrl_EHZ_2P();
		return;
	}

	/* Update the background's vertical scrolling. */
	w16(Vscroll_Factor_BG, r16(Camera_BG_Y_pos));

	/* Update the background's (and foreground's) horizontal scrolling.
	 * This creates an elaborate parallax effect. */
	a1 = Horiz_Scroll_Buf;
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, -W(d0));
	SETW(d2, W(d0));
	SWAP(d0);
	SETW(d0, 0);

	/* Do 22 lines. */
	SETW(d1, 22 - 1);
	do {
		w32(a1, d0);
		a1 += 4;
	} while (dbf(&d1));

	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 6);

	/* Do 58 lines. */
	SETW(d1, 58 - 1);
	do {
		w32(a1, d0);
		a1 += 4;
	} while (dbf(&d1));

	SETW(d3, W(d0));

	/* Make the 'ripple' animate every 8 frames. */
	SETB(d1, r8(Vint_runcount + 3));
	SETW(d1, W(d1) & 7);
	if (W(d1) == 0)
		w16(TempArray_LayerDef, r16(TempArray_LayerDef) - 1);
	SETW(d1, r16(TempArray_LayerDef));
	SETW(d1, W(d1) & 0x1F);
	a2 = SwScrl_RippleData;
	a2 = a2 + EXT16(W(d1));

	/* Do 21 lines. */
	SETW(d1, 21 - 1);
	do {
		SETB(d0, r8(a2));
		a2 += 1;
		SETW(d0, EXT8(B(d0)));
		SETW(d0, W(d0) + W(d3));
		w32(a1, d0);
		a1 += 4;
	} while (dbf(&d1));

	SETW(d0, 0);

	/* Do 11 lines. */
	SETW(d1, 11 - 1);
	do {
		w32(a1, d0);
		a1 += 4;
	} while (dbf(&d1));

	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 4);

	/* Do 16 lines. */
	SETW(d1, 16 - 1);
	do {
		w32(a1, d0);
		a1 += 4;
	} while (dbf(&d1));

	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 4);
	SETW(d1, W(d0));
	SETW(d1, (s16)W(d1) >> 1);
	SETW(d0, W(d0) + W(d1));

	/* Do 16 lines. */
	SETW(d1, 16 - 1);
	do {
		w32(a1, d0);
		a1 += 4;
	} while (dbf(&d1));

	d4 = d0;
	SWAP(d4);
	SETW(d0, W(d2));
	SETW(d0, (s16)W(d0) >> 1);
	SETW(d1, W(d2));
	SETW(d1, (s16)W(d1) >> 3);
	SETW(d0, W(d0) - W(d1));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 8;
	{
		/* divs.w #$30,d0 */
		s32 quotient = (s32)d0 / 0x30, remainder = (s32)d0 % 0x30;
		if (quotient >= -0x8000 && quotient <= 0x7FFF)
			d0 = (u32)(u16)remainder << 16 | (u16)quotient;
	}
	d0 = (u32)EXT16(W(d0));
	d0 <<= 8;
	d3 = 0;
	SETW(d3, W(d2));
	SETW(d3, (s16)W(d3) >> 3);

	/* Do 15 lines. */
	SETW(d1, 15 - 1);
	do {
		w16(a1, W(d4));
		w16(a1 + 2, W(d3));
		a1 += 4;
		SWAP(d3);
		d3 += d0;
		SWAP(d3);
	} while (dbf(&d1));

	/* Do 18 lines. */
	SETW(d1, 18 / 2 - 1);
	do {
		w16(a1, W(d4));
		w16(a1 + 2, W(d3));
		w16(a1 + 4, W(d4));
		w16(a1 + 6, W(d3));
		a1 += 8;
		SWAP(d3);
		d3 += d0;
		d3 += d0;
		SWAP(d3);
	} while (dbf(&d1));

	/* Do 45 lines. */
	SETW(d1, 45 / 3 - 1);
	do {
		w16(a1, W(d4));
		w16(a1 + 2, W(d3));
		w16(a1 + 4, W(d4));
		w16(a1 + 6, W(d3));
		w16(a1 + 8, W(d4));
		w16(a1 + 10, W(d3));
		a1 += 12;
		SWAP(d3);
		d3 += d0;
		d3 += d0;
		d3 += d0;
		SWAP(d3);
	} while (dbf(&d1));

	/* 22+58+21+11+16+16+15+18+45=222.
	 * Only 222 out of 224 lines have been processed. */

	if (fix.ehz_bottom_scroll_lines) {
		/* The bottom two lines haven't had their H-scroll values set.
		 * Knuckles in Sonic 2 fixes this with the following code: */
		w16(a1, W(d4));
		w16(a1 + 2, W(d3));
		w16(a1 + 4, W(d4));
		w16(a1 + 6, W(d3));
		a1 += 8;
	}
}

/* ---------------------------------------------------------------------------
 * Subroutine to set horizontal scroll flags
 * ---------------------------------------------------------------------------
 * sub_D6E2: */
void SetHorizScrollFlags(void)
{
	SETW(d0, r16(a1)); /* get camera X pos */
	SETW(d0, W(d0) & 0x10);
	SETB(d1, r8(a2));
	SETB(d0, B(d0) ^ B(d1)); /* has the camera crossed a 16-pixel boundary? */
	if (B(d0) != 0)
		return;              /* if not, branch */
	w8(a2, r8(a2) ^ 0x10);
	SETW(d0, r16(a1));       /* get camera X pos */
	SETW(d0, W(d0) - W(d4)); /* subtract previous camera X pos */
	if ((s16)W(d0) < 0)      /* branch if the camera has moved forward */
		w8(a3, r8(a3) | 1 << scroll_flag_fg_left);  /* set moving back in level bit */
	else
		w8(a3, r8(a3) | 1 << scroll_flag_fg_right); /* set moving forward in level bit */
}

/* ---------------------------------------------------------------------------
 * Subroutine to scroll the camera horizontally
 * ---------------------------------------------------------------------------
 * sub_D704: */
void ScrollHoriz(void)
{
	SETW(d4, r16(a1)); /* get camera X pos */
	if (r8(Teleport_flag) != 0)
		return;        /* if a teleport is in progress, return */
	if (fix.spindash_camera_jerk) {
		/* To prevent the bug that is described below, this caps the position
		 * array index offset so that it does not access position data from
		 * before the spin dash was performed. Note that this required
		 * modifications to 'Sonic_UpdateSpindash' and 'Tails_UpdateSpindash'. */
		SETB(d1, r8(a5 + Horiz_scroll_delay_val - Camera_Delay)); /* should scrolling be delayed? */
		if (B(d1) == 0)
			goto scrollNotDelayed;                                /* if not, branch */
		SETB(d1, B(d1) << 2); /* multiply by 4, the size of a position buffer entry */
		w8(a5 + Horiz_scroll_delay_val - Camera_Delay, r8(a5 + Horiz_scroll_delay_val - Camera_Delay) - 1); /* reduce delay value */
		SETB(d0, r8(a5 + Sonic_Pos_Record_Index + 1 - Camera_Delay));
		SETB(d0, B(d0) - r8(a5 + Horiz_scroll_delay_val + 1 - Camera_Delay));
		if (B(d1) >= B(d0))
			SETB(d1, B(d0));
		/* .doNotCap: */
	} else {
		/* The intent of this code is to make the camera briefly lag behind the
		 * player right after releasing a spin dash, however it does this by
		 * simply making the camera use position data from previous frames. This
		 * means that if the camera had been moving recently enough, then
		 * releasing a spin dash will cause the camera to jerk around instead of
		 * remain still. This can be encountered by running into a wall, and
		 * quickly turning around and spin dashing away. Sonic 3 would have had
		 * this same issue with the Fire Shield's dash abiliity, but it shoddily
		 * works around the issue by resetting the old position values to the
		 * current position (see 'Reset_Player_Position_Array'). */
		SETW(d1, r16(a5 + Horiz_scroll_delay_val - Camera_Delay)); /* should scrolling be delayed? */
		if (W(d1) == 0)
			goto scrollNotDelayed;                                 /* if not, branch */
		SETW(d1, W(d1) - 0x100);                                   /* reduce delay value */
		w16(a5 + Horiz_scroll_delay_val - Camera_Delay, W(d1));
		d1 = 0;
		SETB(d1, r8(a5 + Horiz_scroll_delay_val - Camera_Delay));  /* get delay value */
		SETB(d1, B(d1) << 2); /* multiply by 4, the size of a position buffer entry */
		SETB(d1, B(d1) + 4);
	}
	SETW(d0, r16(a5 + Sonic_Pos_Record_Index - Camera_Delay)); /* get current position buffer index */
	SETB(d0, B(d0) - B(d1));
	SETW(d0, r16(a6 + EXT16(W(d0)))); /* get Sonic's position a certain number of frames ago */
	SETW(d0, W(d0) & 0x3FFF);
	goto checkIfShouldScroll;         /* use that value for scrolling */

/* loc_D72E: */
scrollNotDelayed:
	SETW(d0, r16(a0 + x_pos));

/* loc_D732: */
checkIfShouldScroll:
	SETW(d0, W(d0) - r16(a1));
	{
		/* is the player less than 144 pixels from the screen edge? */
		s32 difference = (s16)W(d0) - ((screen_width / 2) - 16);
		SETW(d0, W(d0) - ((screen_width / 2) - 16));
		if (difference < 0)
			goto scrollLeft;   /* if he is, scroll left */
		difference = (s16)W(d0) - 16; /* is the player more than 159 pixels from the screen edge? */
		SETW(d0, W(d0) - 16);
		if (difference >= 0)
			goto scrollRight;  /* if he is, scroll right */
	}
	w16(a4, 0);                /* otherwise, don't scroll */
/* return_D742: */
	return;

/* loc_D744: */
scrollLeft:
	if ((s16)W(d0) <= -16)
		SETW(d0, (u16)-16); /* limit scrolling to 16 pixels per frame */
/* loc_D74E: .maxNotReached: */
	SETW(d0, W(d0) + r16(a1)); /* get new camera position */
	if ((s16)W(d0) > (s16)r16(a2 + Camera_Min_X_pos - Camera_Boundaries)) /* is it greater than the minimum position? */
		goto doScroll;                                                    /* if it is, branch */
	SETW(d0, r16(a2 + Camera_Min_X_pos - Camera_Boundaries)); /* prevent camera from going any further back */
	goto doScroll;

/* loc_D758: */
scrollRight:
	if (W(d0) >= 16)
		SETW(d0, 16);
/* loc_D762: .maxNotReached2: */
	SETW(d0, W(d0) + r16(a1)); /* get new camera position */
	if ((s16)W(d0) < (s16)r16(a2 + Camera_Max_X_pos - Camera_Boundaries)) /* is it less than the max position? */
		goto doScroll;                                                    /* if it is, branch */
	SETW(d0, r16(a2 + Camera_Max_X_pos - Camera_Boundaries)); /* prevent camera from going any further forward */

/* loc_D76E: */
doScroll:
	SETW(d1, W(d0));
	SETW(d1, W(d1) - r16(a1)); /* subtract old camera position */
	SETW(d1, W(d1) << 8);      /* shift up by a byte */
	w16(a1, W(d0));            /* set new camera position */
	w16(a4, W(d1));            /* set difference between old and new positions */
}

/* ---------------------------------------------------------------------------
 * Subroutine to scroll the camera vertically
 * ---------------------------------------------------------------------------
 * The upper 16 bits of Camera_Y_pos is the actual Y-pos, the lower ones seem
 * unused, yet this code goes to a strange extent to manage them.
 * sub_D77A: */
void ScrollVerti(void)
{
	bool carry;

	d1 = 0;
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - r16(a1));                  /* subtract camera Y pos */
	if (r16(Camera_Min_Y_pos) == (u16)-0x100)   /* does the level wrap vertically? */
		SETW(d0, W(d0) & 0x7FF);
/* loc_D78E: .noWrap: */
	if (r8(a0 + status) & (1 << status_player_rolling)) { /* is the player rolling? */
		SETW(d0, W(d0) - 5); /* subtract difference between standing and rolling heights */
		if (fix.tails_roll_camera_jolt) {
			/* Tails is shorter than Sonic, so the above subtraction actually
			 * causes the camera to jolt slightly when he goes from standing to
			 * rolling, and vice versa. Not even Sonic 3 & Knuckles fixed this.
			 * To fix this, just adjust the subtraction to suit Tails (who is four
			 * pixels shorter). */
			if (r8(a0 + id) == ObjID_Tails)
				SETW(d0, W(d0) + 4);
		}
	}
/* loc_D798: .notRolling: */
	if (!(r8(a0 + status) & (1 << status_player_in_air))) /* is the player in the air? */
		goto checkBoundaryCrossed_onGround;               /* if not, branch */
/* .checkBoundaryCrossed_inAir: */
	/* If Sonic's in the air, he has $20 pixels above and below him to move without disturbing the camera.
	 * The camera movement is also only capped at $10 pixels. */
	SETW(d0, W(d0) + 0x20);
	carry = W(d0) < W(d3);
	SETW(d0, W(d0) - W(d3));
	if (carry)
		goto doScroll_fast; /* If Sonic is above the boundary, scroll to catch up to him */
	carry = W(d0) < 0x40;
	SETW(d0, W(d0) - 0x40);
	if (!carry)
		goto doScroll_fast; /* If Sonic is below the boundary, scroll to catch up to him */
	if (r8(Camera_Max_Y_Pos_Changing) != 0)   /* is the max Y pos changing? */
		goto scrollUpOrDown_maxYPosChanging;  /* if it is, branch */
	goto doNotScroll;

/* loc_D7B6: */
checkBoundaryCrossed_onGround:
	/* On the ground, the camera follows Sonic very strictly. */
	SETW(d0, W(d0) - W(d3));                  /* subtract camera bias */
	if (W(d0) != 0)
		goto decideScrollType;                /* If Sonic has moved, scroll to catch up to him */
	if (r8(Camera_Max_Y_Pos_Changing) != 0)   /* is the max Y pos changing? */
		goto scrollUpOrDown_maxYPosChanging;  /* if it is, branch */

/* loc_D7C0: */
doNotScroll:
	w16(a4, 0); /* clear Y position difference (Camera_Y_pos_diff) */
	return;

/* loc_D7C4: */
decideScrollType:
	if (W(d3) != (screen_height / 2) - 16) /* is the camera bias normal? */
		goto doScroll_slow;                /* if not, branch */
	SETW(d1, r16(a0 + inertia));           /* get player ground velocity, force it to be positive */
	if ((s16)W(d1) < 0)
		SETW(d1, -W(d1));
	if (W(d1) >= 0x800)                    /* is the player travelling very fast? */
		goto doScroll_fast;                /* if he is, branch */
/* .doScroll_medium: */
	SETW(d1, 6 << 8);      /* If player is going too fast, cap camera movement to 6 pixels per frame */
	if ((s16)W(d0) > 6)    /* is player going down too fast? */
		goto scrollDown_max; /* if so, move camera at capped speed */
	if ((s16)W(d0) < -6)   /* is player going up too fast? */
		goto scrollUp_max; /* if so, move camera at capped speed */
	goto scrollUpOrDown;   /* otherwise, move camera at player's speed */

/* loc_D7EA: */
doScroll_slow:
	SETW(d1, 2 << 8);      /* If player is going too fast, cap camera movement to 2 pixels per frame */
	if ((s16)W(d0) > 2)    /* is player going down too fast? */
		goto scrollDown_max; /* if so, move camera at capped speed */
	if ((s16)W(d0) < -2)   /* is player going up too fast? */
		goto scrollUp_max; /* if so, move camera at capped speed */
	goto scrollUpOrDown;   /* otherwise, move camera at player's speed */

/* loc_D7FC: */
doScroll_fast:
	/* related code appears in ScrollBG
	 * S3K uses 24 instead of 16 */
	SETW(d1, 16 << 8);     /* If player is going too fast, cap camera movement to $10 pixels per frame */
	if ((s16)W(d0) > 16)   /* is player going down too fast? */
		goto scrollDown_max; /* if so, move camera at capped speed */
	if ((s16)W(d0) < -16)  /* is player going up too fast? */
		goto scrollUp_max; /* if so, move camera at capped speed */
	goto scrollUpOrDown;   /* otherwise, move camera at player's speed */

/* loc_D80E: */
scrollUpOrDown_maxYPosChanging:
	d0 = 0;                                 /* Distance for camera to move = 0 */
	w8(Camera_Max_Y_Pos_Changing, B(d0));   /* clear camera max Y pos changing flag */

/* loc_D814: */
scrollUpOrDown:
	d1 = 0;
	SETW(d1, W(d0));           /* get position difference */
	SETW(d1, W(d1) + r16(a1)); /* add old camera Y position */
	if ((s16)W(d0) >= 0)       /* is the camera to scroll down? */
		goto scrollDown;       /* if it is, branch */
	goto scrollUp;

/* loc_D824: */
scrollUp_max:
	SETW(d1, -W(d1));          /* make the value negative (since we're going backwards) */
	d1 = (u32)EXT16(W(d1));
	d1 <<= 8;                  /* move this into the upper word, so it lines up with the actual y_pos value in Camera_Y_pos */
	d1 += r32(a1);             /* add the two, getting the new Camera_Y_pos value */
	SWAP(d1);                  /* actual Y-coordinate is now the low word */

/* loc_D82E: */
scrollUp:
	if ((s16)W(d1) > (s16)r16(a2 + Camera_Min_Y_pos - Camera_Boundaries)) /* is the new position less than the minimum Y pos? */
		goto doScroll;                                                    /* if not, branch */
	if ((s16)W(d1) > -0x100)
		goto minYPosReached;
	SETW(d1, W(d1) & 0x7FF);
	w16(a1, r16(a1) & 0x7FF);
	goto doScroll;

/* loc_D844: */
minYPosReached:
	SETW(d1, r16(a2 + Camera_Min_Y_pos - Camera_Boundaries)); /* prevent camera from going any further up */
	goto doScroll;

/* loc_D84A: */
scrollDown_max:
	d1 = (u32)EXT16(W(d1));
	d1 <<= 8;                  /* move this into the upper word, so it lines up with the actual y_pos value in Camera_Y_pos */
	d1 += r32(a1);             /* add the two, getting the new Camera_Y_pos value */
	SWAP(d1);                  /* actual Y-coordinate is now the low word */

/* loc_D852: */
scrollDown:
	if ((s16)W(d1) < (s16)r16(a2 + Camera_Max_Y_pos - Camera_Boundaries)) /* is the new position greater than the maximum Y pos? */
		goto doScroll;                                                    /* if not, branch */
	carry = W(d1) < 0x800;
	SETW(d1, W(d1) - 0x800);
	if (carry)
		goto maxYPosReached;
	w16(a1, r16(a1) - 0x800);
	goto doScroll;

/* loc_D864: */
maxYPosReached:
	SETW(d1, r16(a2 + Camera_Max_Y_pos - Camera_Boundaries)); /* prevent camera from going any further down */

/* loc_D868: */
doScroll:
	SETW(d4, r16(a1));         /* get old pos (used by SetVertiScrollFlags) */
	SWAP(d1);                  /* actual Y-coordinate is now the high word, as Camera_Y_pos expects it */
	d3 = d1;
	d3 -= r32(a1);
	d3 = d3 >> 8 | d3 << 24;   /* ror.l #8,d3 */
	w16(a4, W(d3));            /* set difference between old and new positions */
	w32(a1, d1);               /* set new camera Y pos */
}

/* ---------------------------------------------------------------------------
 * Subroutine to set vertical scroll flags
 * --------------------------------------------------------------------------- */
void SetVertiScrollFlags(void)
{
	SETW(d0, r16(a1)); /* get camera Y pos */
	SETW(d0, W(d0) & 0x10);
	SETB(d1, r8(a2));
	SETB(d0, B(d0) ^ B(d1)); /* has the camera crossed a 16-pixel boundary? */
	if (B(d0) != 0)
		return;              /* if not, branch */
	w8(a2, r8(a2) ^ 0x10);
	SETW(d0, r16(a1));       /* get camera Y pos */
	SETW(d0, W(d0) - W(d4)); /* subtract old camera Y pos */
	if ((s16)W(d0) < 0)      /* branch if the camera has scrolled down */
		w8(a3, r8(a3) | 1 << scroll_flag_fg_up);   /* set moving up in level bit */
	else
		w8(a3, r8(a3) | 1 << scroll_flag_fg_down); /* set moving down in level bit */
}

/* ---------------------------------------------------------------------------
 * Dynamic level events: per-zone code that moves the camera's limits, plus
 * the easing of the bottom limit towards its target.
 * --------------------------------------------------------------------------- */
void RunDynamicLevelEvents(void)
{
	bool carry;

	d0 = 0;
	SETB(d0, r8(Current_Zone));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, r16(DynamicLevelEventIndex + EXT16(W(d0))));
	/* off_E636: DynamicLevelEventIndex */
	switch (r8(Current_Zone)) {
	case 0x00: LevEvents_EHZ(); break;  /* EHZ */
	case 0x01: LevEvents_001(); break;  /* Zone 1 */
	case 0x02: LevEvents_WZ(); break;   /* WZ */
	case 0x03: LevEvents_003(); break;  /* Zone 3 */
	case 0x04: LevEvents_MTZ(); break;  /* MTZ1,2 */
	case 0x05: LevEvents_MTZ3(); break; /* MTZ3 */
	case 0x06: LevEvents_WFZ(); break;  /* WFZ */
	case 0x07: LevEvents_HTZ(); break;  /* HTZ */
	case 0x08: LevEvents_HPZ(); break;  /* HPZ */
	case 0x09: LevEvents_009(); break;  /* Zone 9 */
	case 0x0A: LevEvents_OOZ(); break;  /* OOZ */
	case 0x0B: LevEvents_MCZ(); break;  /* MCZ */
	case 0x0C: LevEvents_CNZ(); break;  /* CNZ */
	case 0x0D: LevEvents_CPZ(); break;  /* CPZ */
	case 0x0E: LevEvents_DEZ(); break;  /* DEZ */
	case 0x0F: LevEvents_ARZ(); break;  /* ARZ */
	case 0x10: LevEvents_SCZ(); break;  /* SCZ */
	default:   not_yet_fatal("RunDynamicLevelEvents: zone outside DynamicLevelEventIndex");
	}

	d1 = 2;
	SETW(d0, r16(Camera_Max_Y_pos_target));
	carry = W(d0) < r16(Camera_Max_Y_pos);
	SETW(d0, W(d0) - r16(Camera_Max_Y_pos));
	if (W(d0) == 0)
		return;
	if (!carry)
		goto moveDown;
	SETW(d1, -W(d1));
	SETW(d0, r16(Camera_Y_pos));
	if (W(d0) > r16(Camera_Max_Y_pos_target)) {
		w16(Camera_Max_Y_pos, W(d0));
		w16(Camera_Max_Y_pos, r16(Camera_Max_Y_pos) & 0xFFFE);
	}
	w16(Camera_Max_Y_pos, r16(Camera_Max_Y_pos) + W(d1));
	w8(Camera_Max_Y_Pos_Changing, 1);
	return;

moveDown:
	SETW(d0, r16(Camera_Y_pos));
	SETW(d0, W(d0) + 8);
	if (W(d0) >= r16(Camera_Max_Y_pos)
	    && (r8(MainCharacter + status) & (1 << status_player_in_air))) {
		SETW(d1, W(d1) + W(d1));
		SETW(d1, W(d1) + W(d1));
	}
	w16(Camera_Max_Y_pos, r16(Camera_Max_Y_pos) + W(d1));
	w8(Camera_Max_Y_Pos_Changing, 1);
}

/* loc_E658: */
void LevEvents_EHZ(void)
{
	if (r8(Current_Act) != 0)
		LevEvents_EHZ2();
}

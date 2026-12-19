/*
 * Object 0A - Small bubbles from Sonic's face while underwater, and the
 * drowning countdown.
 * s2.asm: Obj0A (Sprite_1D320) .. Obj0A_DoneCreatingBubble.
 * (ResumeMusic, which follows, is translated elsewhere.)
 *
 * obj0a_time_until_freeze             = objoff_2C
 * obj0a_current_dplc                  = objoff_2E
 * obj0a_original_x_pos                = objoff_30
 * obj0a_seconds_between_numbers_timer = objoff_32
 * obj0a_seconds_between_numbers       = objoff_33
 * obj0a_total_bubbles_to_spawn        = objoff_34
 * obj0a_flags                         = objoff_36
 * obj0a_timer                         = objoff_38
 * obj0a_next_bubble_timer             = objoff_3A
 * obj0a_character                     = objoff_3C
 */
#include "s2.h"

/* FIX: countdown_art_shallow_water - Drowning countdown numbers can show the wrong graphics in very shallow water */
/* FIX: drown_keeps_state_and_timer - Drowning does not force the player into the normal state or stop the timer */

/* Sprite_1D320: */
void Obj0A(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj0A_Index + EXT16(W(d0))));
	/* off_1D32E: Obj0A_States: Obj0A_Index */
	switch (index) {
	case 0x00: Obj0A_Init(); break;
	case 0x02: Obj0A_Animate(); break;
	case 0x04: Obj0A_ChkWater(); break;
	case 0x06: Obj0A_Display(); break;
	case 0x08: DeleteObject(); break; /* JmpTo5_DeleteObject */
	case 0x0A: Obj0A_Countdown(); break;
	case 0x0C: Obj0A_AirLeft(); break;
	case 0x0E: Obj0A_DisplayNumber(); break;
	case 0x10: DeleteObject(); break; /* JmpTo5_DeleteObject */
	default:   not_yet_fatal("Obj0A: routine outside Obj0A_Index");
	}
}

/* loc_1D340: Obj0A_Main: */
void Obj0A_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* Obj0A_Animate */
	/* Use different mappings depending on which player the bubbles
	 * are coming from. */
	w32(a0 + mappings, Obj24_MapUnc_1FBF6);
	if (r8(a0 + obj0a_character + 3) != 0)
		w32(a0 + mappings, Obj24_MapUnc_1FC18);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_BigBubbles, 0, 1));
	w8(a0 + render_flags, 1 << render_flags_on_screen | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 1);
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) >= 0) {
		loc_1D388();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 8); /* Obj0A_Countdown */
	SETW(d0, W(d0) & 0x7F);
	/* Yes, this is actually configurable, but it is normally only ever
	 * set to 2 seconds. The countdown starts at 12 seconds remaining, and
	 * the numbers count from 5 to 0, so 2 seconds is ideal. */
	w8(a0 + obj0a_seconds_between_numbers, B(d0));
	Obj0A_Countdown();
}

void loc_1D388(void)
{
	w8(a0 + anim, B(d0));
	w16(a0 + obj0a_original_x_pos, r16(a0 + x_pos));
	w16(a0 + y_vel, (u16)-0x88);
	Obj0A_Animate();
}

/* loc_1D398: */
void Obj0A_Animate(void)
{
	a1 = Ani_obj0A;
	AnimateSprite();
	Obj0A_ChkWater();
}

/* loc_1D3A4: */
void Obj0A_ChkWater(void)
{
	SETW(d0, r16(Water_Level_1));
	if (W(d0) < r16(a0 + y_pos)) { /* has bubble reached the water surface? */
		Obj0A_Wobble(); /* if not, branch */
		return;
	}
	/* pop the bubble: */
	w8(a0 + routine, 6); /* Obj0A_Display */
	w8(a0 + anim, r8(a0 + anim) + 7);
	if (r8(a0 + anim) <= 0xD) {
		Obj0A_Display();
		return;
	}
	w8(a0 + anim, 0xD);
	Obj0A_Display();
}

/* loc_1D3CA: */
void Obj0A_Wobble(void)
{
	/* If in a wind-tunnel, then make the bubbles move to the right. */
	if (r8(WindTunnel_flag) != 0)
		w16(a0 + obj0a_original_x_pos, r16(a0 + obj0a_original_x_pos) + 4);
	/* Wiggle the bubble left and right. */
	SETB(d0, r8(a0 + angle));
	w8(a0 + angle, r8(a0 + angle) + 1);
	SETW(d0, W(d0) & 0x7F);
	a1 = Obj0A_WobbleData;
	SETB(d0, r8(a1 + EXT16(W(d0))));
	SETW(d0, EXT8(B(d0)));
	SETW(d0, W(d0) + r16(a0 + obj0a_original_x_pos));
	w16(a0 + x_pos, W(d0));

	Obj0A_BecomeNumberMaybe();
	ObjectMove();
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject(); /* JmpTo4_DeleteObject */
		return;
	}
	DisplaySprite();
}

/* loc_1D40E: */
void Obj0A_DisplayNumber(void)
{
	a2 = r32(a0 + obj0a_character); /* a2=character */
	if (r8(a2 + air_left) > 12) {
		DeleteObject(); /* JmpTo5_DeleteObject */
		return;
	}
	Obj0A_Display();
}

/* loc_1D41A: */
void Obj0A_Display(void)
{
	Obj0A_BecomeNumberMaybe();
	a1 = Ani_obj0A;
	AnimateSprite();
	if (fix.countdown_art_shallow_water) {
		/* If you stand in very shallow water and begin drowning, the
		 * countdown graphics will appear incorrectly. The cause is a missing
		 * call to 'Obj0A_LoadCountdownArt'. */
		Obj0A_LoadCountdownArt();
	}
	DisplaySprite();
}

/* loc_1D434: */
void Obj0A_AirLeft(void)
{
	a2 = r32(a0 + obj0a_character); /* a2=character */
	if (r8(a2 + air_left) > 12) { /* check air remaining */
		DeleteObject(); /* if higher than $C, branch: JmpTo6_DeleteObject */
		return;
	}
	w16(a0 + obj0a_timer, r16(a0 + obj0a_timer) - 1);
	if (r16(a0 + obj0a_timer) != 0) {
		Obj0A_Display2();
		return;
	}
	w8(a0 + routine, 0xE); /* Obj0A_DisplayNumber */
	w8(a0 + anim, r8(a0 + anim) + 7);
	Obj0A_Display();
}

/* loc_1D452: */
void Obj0A_Display2(void)
{
	a1 = Ani_obj0A;
	AnimateSprite();
	Obj0A_LoadCountdownArt();
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject(); /* JmpTo6_DeleteObject */
		return;
	}
	DisplaySprite();
}

/* loc_1D474: Obj0A_ShowNumber: */
void Obj0A_BecomeNumberMaybe(void)
{
	if (r16(a0 + obj0a_timer) == 0)
		return;
	w16(a0 + obj0a_timer, r16(a0 + obj0a_timer) - 1);
	if (r16(a0 + obj0a_timer) != 0)
		return;
	if (r8(a0 + anim) >= 7)
		return;

	/* Turn this bubble into a number. */
	w16(a0 + obj0a_timer, 15);
	w16(a0 + y_vel, 0);
	w8(a0 + render_flags, 1 << render_flags_on_screen);

	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) - r16(Camera_X_pos));
	SETW(d0, W(d0) + spriteScreenPositionX(0));
	w16(a0 + x_pixel, W(d0));

	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - r16(Camera_Y_pos));
	SETW(d0, W(d0) + spriteScreenPositionY(0));
	w16(a0 + y_pixel, W(d0));

	w8(a0 + routine, 0xC); /* Obj0A_AirLeft */
	/* return_1D4BE: */
}

/* the countdown numbers go over the dust and splash effect tiles in VRAM
 * loc_1D5C0: */
void Obj0A_LoadCountdownArt(void)
{
	d1 = 0;
	SETB(d1, r8(a0 + mapping_frame));
	if (B(d1) < 8)
		return;
	if (B(d1) >= 0xE)
		return;
	if (B(d1) == r8(a0 + obj0a_current_dplc))
		return;
	w8(a0 + obj0a_current_dplc, B(d1));
	SETW(d1, W(d1) - 8);
	SETW(d0, W(d1));
	SETW(d1, W(d1) + W(d1));
	SETW(d1, W(d1) + W(d0));
	SETW(d1, W(d1) << 6);
	d1 += ArtUnc_Countdown;
	SETW(d2, tiles_to_bytes(ArtTile_ArtNem_SonicDust));
	if (r8(a0 + obj0a_character + 3) != 0)
		SETW(d2, tiles_to_bytes(ArtTile_ArtNem_TailsDust));
	SETW(d3, tiles_to_bytes(6) / 2); /* DMA transfer length (in words) */
	QueueDMATransfer();
	/* return_1D604: */
}

/* loc_1D606: */
void Obj0A_Countdown(void)
{
	a2 = r32(a0 + obj0a_character); /* a2=character */

	/* If the player has drowned, and the object is waiting until the
	 * world should pause, then go deal with that. */
	if (r16(a0 + obj0a_time_until_freeze) != 0) {
		Obj0A_PlayerHasDrowned();
		return;
	}

	if (r8(a2 + routine) >= 6) /* If player is dead, return. */
		return;
	if (!(r8(a2 + status) & (1 << status_player_underwater)))
		return;

	/* Wait a second. */
	w16(a0 + obj0a_timer, r16(a0 + obj0a_timer) - 1);
	if ((s16)r16(a0 + obj0a_timer) >= 0) {
		Obj0A_MakeBubbleMaybe();
		return;
	}
	w16(a0 + obj0a_timer, 60 - 1);

	w16(a0 + obj0a_flags, 1);

	/* Randomly spawn either one or two bubbles. */
	RandomNumber();
	SETW(d0, W(d0) & 1);
	w8(a0 + obj0a_total_bubbles_to_spawn, B(d0));

	d0 = 0;
	SETB(d0, r8(a2 + air_left)); /* check air remaining */
	if (W(d0) == 25) { /* play ding sound when there are 25 seconds left */
		Obj0A_WarnSound();
		return;
	}
	if (W(d0) == 20) { /* play ding sound when there are 20 seconds left */
		Obj0A_WarnSound();
		return;
	}
	if (W(d0) == 15) { /* play ding sound when there are 15 seconds left */
		Obj0A_WarnSound();
		return;
	}
	if (W(d0) > 12) { /* play drowning theme when there are 12 seconds left */
		Obj0A_ReduceAir();
		return;
	}
	if (W(d0) == 12) {
		/* Play countdown music if this is player 1. */
		if (r8(a0 + obj0a_character + 3) == 0) {
			SETW(d0, MusID_Countdown);
			PlayMusic();
		}
	}
	/* + */
	w8(a0 + obj0a_seconds_between_numbers_timer, r8(a0 + obj0a_seconds_between_numbers_timer) - 1);
	if ((s8)r8(a0 + obj0a_seconds_between_numbers_timer) >= 0) {
		Obj0A_ReduceAir();
		return;
	}
	w8(a0 + obj0a_seconds_between_numbers_timer, r8(a0 + obj0a_seconds_between_numbers));
	/* Set the flag to create a number. */
	w8(a0 + obj0a_flags, r8(a0 + obj0a_flags) | 1 << 7);
	Obj0A_ReduceAir();
}

/* loc_1D68C: */
void Obj0A_WarnSound(void)
{
	/* If this is player 1, then play the "ding-ding" warning sound. */
	if (r8(a0 + obj0a_character + 3) == 0) {
		SETW(d0, SndID_WaterWarning);
		PlaySound();
	}
	Obj0A_ReduceAir();
}

/* loc_1D69C: */
void Obj0A_ReduceAir(void)
{
	u32 saved_a0;
	bool borrow = r8(a2 + air_left) < 1;

	w8(a2 + air_left, r8(a2 + air_left) - 1); /* subtract 1 from air remaining */
	if (!borrow) {
		/* if air is above 0, branch: BranchTo_Obj0A_MakeBubbleNow */
		Obj0A_MakeBubbleNow();
		return;
	}
	/* Drown the player. */
	w8(a2 + obj_control, 0x81); /* lock controls */
	SETW(d0, SndID_Drown);
	PlaySound(); /* play drowning sound */
	w8(a0 + obj0a_total_bubbles_to_spawn, 10); /* spawn ten bubbles */
	w16(a0 + obj0a_flags, 1);
	w16(a0 + obj0a_time_until_freeze, 60 * 2); /* two seconds until the world pauses */
	a1 = a2;
	ResumeMusic();
	saved_a0 = a0;
	a0 = a2;
	Sonic_ResetOnFloor_Part2();
	w8(a0 + anim, AniIDSonAni_Drown); /* use Sonic's drowning animation */
	w8(a0 + status, r8(a0 + status) | 1 << status_player_in_air);
	w8(a0 + art_tile, r8(a0 + art_tile) | 1 << high_priority_bit);
	w16(a0 + y_vel, 0);
	w16(a0 + x_vel, 0);
	w16(a0 + inertia, 0);
	a0 = saved_a0; /* load 0bj address ; restore a0 = obj0A */
	if (a2 == EXT16((u16)MainCharacter)) { /* if it isn't player 1, branch */
		w8(Deform_lock, 1);
		if (fix.drown_keeps_state_and_timer) {
			w8(a2 + routine, 2); /* force Sonic into their normal state */
			w8(Update_HUD_timer, 0); /* stop the timer */
		}
	}
}

/* loc_1D708: */
void Obj0A_PlayerHasDrowned(void)
{
	u32 saved_a0;

	w16(a0 + obj0a_time_until_freeze, r16(a0 + obj0a_time_until_freeze) - 1);
	if (r16(a0 + obj0a_time_until_freeze) == 0) {
		/* Signal that the player is dead. */
		w8(a2 + routine, 6);
		return;
	}
	/* Move the player downwards as they drown. */
	saved_a0 = a0;
	a0 = a2;
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x10);
	a0 = saved_a0; /* load 0bj address */
	Obj0A_MakeBubbleMaybe();
}

/* loc_1D72C: */
void Obj0A_MakeBubbleMaybe(void)
{
	if (r16(a0 + obj0a_flags) == 0)
		return;
	w16(a0 + obj0a_next_bubble_timer, r16(a0 + obj0a_next_bubble_timer) - 1);
	if ((s16)r16(a0 + obj0a_next_bubble_timer) >= 0)
		return;
	Obj0A_MakeBubbleNow();
}

/* loc_1D73C: Obj0A_MakeItem: */
void Obj0A_MakeBubbleNow(void)
{
	RandomNumber();
	SETW(d0, W(d0) & 0xF);
	SETW(d0, W(d0) + 8);
	w16(a0 + obj0a_next_bubble_timer, W(d0));

	if (!AllocateObject())
		return;
	w8(a1 + id, r8(a0 + id)); /* load obj0A */
	w16(a1 + x_pos, r16(a2 + x_pos)); /* match its X position to Sonic */
	d0 = 6;
	if (r8(a2 + status) & (1 << status_player_x_flip)) {
		SETW(d0, -W(d0));
		w8(a1 + angle, 0x40);
	}
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0));
	w16(a1 + y_pos, r16(a2 + y_pos));
	w32(a1 + obj0a_character, r32(a0 + obj0a_character));
	w8(a1 + subtype, 6); /* Small bubble? */

	if (r16(a0 + obj0a_time_until_freeze) == 0) {
		Obj0A_MakeNumberBubbleMaybe();
		return;
	}

	/* The player has drowned. */

	/* Shorten bubble timer, to make bubbles spawn faster. */
	w16(a0 + obj0a_next_bubble_timer, r16(a0 + obj0a_next_bubble_timer) & 7);
	w16(a0 + obj0a_next_bubble_timer, r16(a0 + obj0a_next_bubble_timer) + 0); /* Pointless */

	SETW(d0, r16(a2 + y_pos));
	SETW(d0, W(d0) - 12);
	w16(a1 + y_pos, W(d0));

	RandomNumber();
	w8(a1 + angle, B(d0));

	SETW(d0, r16(Level_frame_counter));
	SETB(d0, B(d0) & 3);
	if (B(d0) != 0) {
		Obj0A_DoneCreatingBubble();
		return;
	}

	w8(a1 + subtype, 0xE); /* Big bubble? */
	Obj0A_DoneCreatingBubble();
}

/* loc_1D7C6: */
void Obj0A_MakeNumberBubbleMaybe(void)
{
	/* The player has not drowned. */

	/* If it's not time to create a number bubble, then skip this. */
	if (!(r8(a0 + obj0a_flags) & (1 << 7))) {
		Obj0A_DoneCreatingBubble();
		return;
	}

	d2 = 0;
	SETB(d2, r8(a2 + air_left));
	if (B(d2) >= 12) {
		Obj0A_DoneCreatingBubble();
		return;
	}

	/* This player is about to drown. */
	SETW(d2, W(d2) >> 1);
	RandomNumber();
	SETW(d0, W(d0) & 3);
	if (W(d0) == 0) {
		/* This flag prevents more than one number bubble from spawning at once. */
		u8 old = r8(a0 + obj0a_flags);
		w8(a0 + obj0a_flags, old | 1 << 6);
		if (old & (1 << 6)) {
			Obj0A_DoneCreatingBubble();
			return;
		}
		w8(a1 + subtype, B(d2));
		w16(a1 + obj0a_timer, 28); /* Make this bubble turn into a number later. */
	}
	/* + */
	if (r8(a0 + obj0a_total_bubbles_to_spawn) != 0) {
		Obj0A_DoneCreatingBubble();
		return;
	}
	{
		/* This flag prevents more than one number bubble from spawning at once. */
		u8 old = r8(a0 + obj0a_flags);
		w8(a0 + obj0a_flags, old | 1 << 6);
		if (old & (1 << 6)) {
			Obj0A_DoneCreatingBubble();
			return;
		}
	}
	w8(a1 + subtype, B(d2));
	w16(a1 + obj0a_timer, 28); /* Make this bubble turn into a number later. */
	Obj0A_DoneCreatingBubble();
}

/* loc_1D812: */
void Obj0A_DoneCreatingBubble(void)
{
	w8(a0 + obj0a_total_bubbles_to_spawn, r8(a0 + obj0a_total_bubbles_to_spawn) - 1);
	if ((s8)r8(a0 + obj0a_total_bubbles_to_spawn) >= 0)
		return;
	/* Don't spawn any more bubbles. */
	w16(a0 + obj0a_flags, 0);
	/* return_1D81C: */
}

/*
 * Object 2E - Monitor contents (code for power-up behavior and rising image).
 * s2.asm: Obj2E .. Obj2E_Wait: Obj2E_Init, Obj2E_Raise, robotnik_monitor,
 * sonic_1up, tails_1up, super_ring, ChkPlayer_1up, super_shoes,
 * shield_monitor, invincible_monitor, teleport_monitor, swap_players,
 * qmark_monitor, Obj2E_Wait.
 */
#include "s2.h"

static void Obj2E_Raise_Sub(void);

void Obj2E(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj2E_Index + EXT16(W(d0))));
	/* off_12862: Obj2E_Index */
	switch (index) {
	case 0: Obj2E_Init(); break;
	case 2: Obj2E_Raise(); break;
	case 4: Obj2E_Wait(); break;
	default: not_yet_fatal("Obj2E: routine outside Obj2E_Index");
	}
}

/* loc_12868: Object initialization. Called if routine counter == 0. */
void Obj2E_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Powerups, 0, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_static_mappings | 1 << render_flags_level_fg);
	w8(a0 + priority, 3);
	w8(a0 + width_pixels, 16 / 2);
	w16(a0 + y_vel, (u16)-0x300);
	d0 = 0;
	SETB(d0, r8(a0 + anim));

	if (r16(Two_player_mode) != 0) { /* is it two player mode? */
		/* give 'random' item in two player mode */
		SETW(d0, r16(Level_frame_counter)); /* use the timer to determine which item */
		SETW(d0, W(d0) & 7);                /* and 7 means there are 8 different items */
		SETW(d0, W(d0) + 1);                /* add 1 to prevent getting the static monitor */
		if (r16(Two_player_items) != 0)     /* are monitors set to 'teleport only'? */
			d0 = 8;                         /* force contents to be teleport */
		/* keep teleport monitor from causing unwanted effects */
		if (W(d0) == 8) { /* teleport? */
			SETB(d1, r8(Update_HUD_timer));
			SETB(d1, B(d1) + r8(Update_HUD_timer_2P));
			if (B(d1) != 2) /* is either player done with the act? */
				d0 = 7;     /* give invincibility, instead */
		}
		w8(a0 + anim, B(d0));
	}

	/* loc_128C6: Determine correct mappings offset. */
	SETB(d0, B(d0) + 1);
	w8(a0 + mapping_frame, B(d0));
	a1 = Obj26_MapUnc_12D36;
	SETB(d0, B(d0) + B(d0));
	a1 += EXT16(r16(a1 + EXT16(W(d0))));
	a1 += 2;
	w32(a0 + mappings, a1);
	Obj2E_Raise();
}

/* loc_128DE: */
void Obj2E_Raise(void)
{
	Obj2E_Raise_Sub();
	DisplaySprite();
}

/* the anonymous subroutine after Obj2E_Raise */
static void Obj2E_Raise_Sub(void)
{
	u16 index;

	if ((s16)r16(a0 + y_vel) < 0) {               /* is icon still floating up? */
		ObjectMove();                             /* update position */
		w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);  /* reduce upward speed */
		return;
	}

	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + anim_frame_duration, 0x1D);
	a1 = EXT16(r16(a0 + parent)); /* a1=character */
	a2 = Monitors_Broken;
	if (a1 != EXT16((u16)MainCharacter)) /* did Sonic break the monitor? */
		a2 = Monitors_Broken_2P;

	d0 = 0;
	SETB(d0, r8(a0 + anim));
	SETW(d0, W(d0) + W(d0));
	index = W(d0);
	SETW(d0, r16(Obj2E_Types + EXT16(W(d0))));
	/* Obj2E_Types */
	switch (index) {
	case 0x00: robotnik_monitor(); break;   /* 0 - Static */
	case 0x02: sonic_1up(); break;          /* 1 - Sonic 1-up */
	case 0x04: tails_1up(); break;          /* 2 - Tails 1-up */
	case 0x06: robotnik_monitor(); break;   /* 3 - Robotnik */
	case 0x08: super_ring(); break;         /* 4 - Super Ring */
	case 0x0A: super_shoes(); break;        /* 5 - Speed Shoes */
	case 0x0C: shield_monitor(); break;     /* 6 - Shield */
	case 0x0E: invincible_monitor(); break; /* 7 - Invincibility */
	case 0x10: teleport_monitor(); break;   /* 8 - Teleport */
	case 0x12: qmark_monitor(); break;      /* 9 - Question mark */
	default: not_yet_fatal("Obj2E: anim outside Obj2E_Types");
	}
}

/* Robotnik Monitor: hurts the player. badnik_monitor: */
void robotnik_monitor(void)
{
	w16(a2, r16(a2) + 1);
	Touch_ChkHurt2();
}

/* Sonic 1up Monitor: gives Sonic an extra life, or Tails in a 'Tails alone' game */
void sonic_1up(void)
{
	w16(Monitors_Broken, r16(Monitors_Broken) + 1);
	w8(Life_count, r8(Life_count) + 1);
	w8(Update_HUD_lives, r8(Update_HUD_lives) + 1);
	SETW(d0, MusID_ExtraLife);
	PlayMusic(); /* Play extra life music */
}

/* Tails 1up Monitor: gives Tails an extra life in two player mode */
void tails_1up(void)
{
	w16(Monitors_Broken_2P, r16(Monitors_Broken_2P) + 1);
	w8(Life_count_2P, r8(Life_count_2P) + 1);
	w8(Update_HUD_lives_2P, r8(Update_HUD_lives_2P) + 1);
	SETW(d0, MusID_ExtraLife);
	PlayMusic(); /* Play extra life music */
}

/* Super Ring Monitor: gives the player 10 rings */
void super_ring(void)
{
	bool was_set;

	w16(a2, r16(a2) + 1);

	/* (gameRevision 1) */
	a2 = Ring_count;
	a3 = Update_HUD_rings;
	a4 = Extra_life_flags;
	a5 = Rings_Collected;
	if (a1 != EXT16((u16)MainCharacter)) {
		a2 = Ring_count_2P;
		a3 = Update_HUD_rings_2P;
		a4 = Extra_life_flags_2P;
		a5 = Rings_Collected_2P;
	}
	w16(a5, r16(a5) + 10);
	if (r16(a5) >= 999)
		w16(a5, 999);

	/* give player 10 rings and max out at 999 */
	w16(a2, r16(a2) + 10);
	if (r16(a2) >= 999)
		w16(a2, 999);

	w8(a3, r8(a3) | 1);
	if (r16(a2) >= 100) {                 /* branch, if player has less than 100 rings */
		was_set = (r8(a4) & (1 << 1)) != 0; /* set flag for first 1up */
		w8(a4, r8(a4) | 1 << 1);
		if (!was_set) {                   /* branch, if not yet set */
			ChkPlayer_1up();
			return;
		}
		if (r16(a2) >= 200) {             /* branch, if player has less than 200 rings */
			was_set = (r8(a4) & (1 << 2)) != 0; /* set flag for second 1up */
			w8(a4, r8(a4) | 1 << 2);
			if (!was_set) {               /* branch, if not yet set */
				ChkPlayer_1up();
				return;
			}
		}
	}
	SETW(d0, SndID_Ring);
	PlayMusic();
}

/* loc_129D4: */
void ChkPlayer_1up(void)
{
	/* give 1up to correct player */
	if (a1 == EXT16((u16)MainCharacter)) {
		sonic_1up();
		return;
	}
	tails_1up();
}

/* Super Sneakers Monitor: speeds the player up temporarily */
void super_shoes(void)
{
	w16(a2, r16(a2) + 1);
	w8(a1 + status_secondary, r8(a1 + status_secondary) | 1 << status_secondary_speed_shoes); /* give super sneakers status */
	w16(a1 + speedshoes_time, 20 * 60);
	if (a1 == EXT16((u16)MainCharacter) /* did the main character break the monitor? */
	    && r16(Player_mode) != 2) {     /* is player using Tails? */
		w16(Sonic_top_speed, son_maxspeed * 2); /* set stats */
		w16(Sonic_acceleration, son_acceleration * 2);
		w16(Sonic_deceleration, son_deceleration);
	} else {
		/* loc_12A10: super_shoes_Tails: */
		w16(Tails_top_speed, 0xC00);
		w16(Tails_acceleration, 0x18);
		w16(Tails_deceleration, 0x80);
	}
	SETW(d0, MusID_SpeedUp);
	PlayMusic(); /* Speed up tempo */
}

/* Shield Monitor: gives the player a shield that absorbs one hit */
void shield_monitor(void)
{
	w16(a2, r16(a2) + 1);
	w8(a1 + status_secondary, r8(a1 + status_secondary) | 1 << status_secondary_shield); /* give shield status */
	SETW(d0, SndID_Shield);
	PlayMusic();
	if (r8(a0 + parent + 1) == 0) {
		w8(Sonic_Shield + id, ObjID_Shield); /* load Obj38 (shield) at $FFFFD180 */
		w16(Sonic_Shield + parent, (u16)a1);
		return;
	}
	/* give shield to sidekick */
	w8(Tails_Shield + id, ObjID_Shield); /* load Obj38 (shield) at $FFFFD1C0 */
	w16(Tails_Shield + parent, (u16)a1);
}

/* Invincibility Monitor: makes the player temporarily invincible */
void invincible_monitor(void)
{
	w16(a2, r16(a2) + 1);
	if (r8(Super_Sonic_flag) != 0) /* is Sonic super? */
		return;
	w8(a1 + status_secondary, r8(a1 + status_secondary) | 1 << status_secondary_invincible); /* give invincibility status */
	w16(a1 + invincibility_time, 20 * 60); /* 20 seconds */
	if (r8(Current_Boss_ID) == 0       /* don't change music during boss battles */
	    && r8(a1 + air_left) > 12) {   /* or when drowning */
		SETW(d0, MusID_Invincible);
		PlayMusic();
	}
	if (r8(a0 + parent + 1) == 0) {
		w8(Sonic_InvincibilityStars + id, ObjID_InvStars); /* load Obj35 (invincibility stars) at $FFFFD200 */
		w16(Sonic_InvincibilityStars + parent, (u16)a1);
		return;
	}
	/* give invincibility to sidekick */
	w8(Tails_InvincibilityStars + id, ObjID_InvStars); /* load Obj35 (invincibility stars) at $FFFFD300 */
	w16(Tails_InvincibilityStars + parent, (u16)a1);
}

/* loc_12AA6: Teleport Monitor: swaps both players around */
void teleport_monitor(void)
{
	w16(a2, r16(a2) + 1);
	if (r8(MainCharacter + routine) >= 6) /* is player 1 dead or respawning? */
		return;
	if (r8(Sidekick + routine) < 6) {     /* is player 2 dead or respawning? */
		swap_players();
		return;
	}
	/* can't teleport if either player is dead */
}

/* Routine to make both players swap positions and handle anything else that
 * needs to be done */
void swap_players(void)
{
	a3 = teleport_swap_table;
	d2 = (teleport_swap_table_end - teleport_swap_table) / 6 - 1; /* amount of entries in table - 1 */

	do { /* process_swap_table: */
		a1 = EXT16(r16(a3)); /* address for main character */
		a3 += 2;
		a2 = EXT16(r16(a3)); /* address for sidekick */
		a3 += 2;
		SETW(d1, r16(a3));   /* amount of word length data to be swapped */
		a3 += 2;

		do { /* swap data between the main character and the sidekick d1 times */
			SETW(d0, r16(a1));
			w16(a1, r16(a2));
			a1 += 2;
			w16(a2, W(d0));
			a2 += 2;
		} while (dbf(&d1));
	} while (dbf(&d2)); /* process remaining entries in the list */

	w8(MainCharacter + prev_anim, AniIDSonAni_Run); /* force Sonic's animation to restart */
	w8(Sidekick + prev_anim, AniIDSonAni_Run);      /* force Tails' animation to restart */
	w8(MainCharacter + mapping_frame, 0);
	w8(Sidekick + mapping_frame, 0);
	w8(Sonic_LastLoadedDPLC, 0xFF);
	w8(Tails_LastLoadedDPLC, 0xFF);
	w8(TailsTails_LastLoadedDPLC, 0xFF);
	a1 = Player_1_loaded_object_blocks;
	a2 = Player_2_loaded_object_blocks;

	d1 = 2;
	do {
		SETB(d0, r8(a1));
		w8(a1, r8(a2));
		a1 += 1;
		w8(a2, B(d0));
		a2 += 1;
	} while (dbf(&d1));

	w16(Camera_Y_pos, r16(Camera_Y_pos) - 0x180);
	w16(Camera_Y_pos_P2, r16(Camera_Y_pos_P2) - 0x180);
	SETW(d0, r16(MainCharacter + art_tile));
	w16(MainCharacter + art_tile, r16(MainCharacter + art_tile) & drawing_mask);
	if ((s16)r16(Sidekick + art_tile) < 0)
		w16(MainCharacter + art_tile, r16(MainCharacter + art_tile) | high_priority);
	w16(Sidekick + art_tile, r16(Sidekick + art_tile) & drawing_mask);
	if ((s16)W(d0) < 0)
		w16(Sidekick + art_tile, r16(Sidekick + art_tile) | high_priority);
	w8(Camera_Max_Y_Pos_Changing, 1);
	a1 = Dynamic_Object_RAM;
	d1 = (Dynamic_Object_RAM_End - Dynamic_Object_RAM) / object_size - 1;

	/* process objects: */
	do { /* swap_loop_objects: */
		if (r8(a1 + id) == ObjID_PinballMode        /* is it obj84 (pinball mode switcher)? */
		    || r8(a1 + id) == ObjID_PlaneSwitcher) { /* is it obj03 (collision plane switcher)? */
			SETB(d0, r8(a1 + objoff_34));
			w8(a1 + objoff_34, r8(a1 + objoff_35));
			w8(a1 + objoff_35, B(d0));
		}
		if (r8(a1 + id) == ObjID_PointPokey) { /* is it objD6 (CNZ point giver)? */
			d0 = r32(a1 + objoff_30);
			w32(a1 + objoff_30, r32(a1 + objoff_34));
			w32(a1 + objoff_34, d0);
		}
		if (r8(a1 + id) == ObjID_LauncherSpring) { /* is it obj85 (CNZ pressure spring)? */
			SETB(d0, r8(a1 + objoff_36));
			w8(a1 + objoff_36, r8(a1 + objoff_37));
			w8(a1 + objoff_37, B(d0));
		}
		a1 += next_object; /* look at next object ; a1=object */
	} while (dbf(&d1)); /* loop */

	a1 = MainCharacter; /* a1=character */
	w8(Sonic_Shield + id, ObjID_Shield); /* load Obj38 (shield) at $FFFFD180 */
	w16(Sonic_Shield + parent, (u16)a1);
	w8(Sonic_InvincibilityStars + id, ObjID_InvStars); /* load Obj35 (invincibility stars) at $FFFFD200 */
	w16(Sonic_InvincibilityStars + parent, (u16)a1);
	if (!(r8(a1 + status) & (1 << status_player_rolling))) { /* is Sonic spinning? */
		w8(a1 + y_radius, 38 / 2); /* set to standing height */
		w8(a1 + x_radius, 18 / 2);
	}
	if (r8(a1 + status) & (1 << status_player_on_object)) { /* is Sonic on an object? */
		d0 = 0;
		SETB(d0, r8(a1 + interact));
		SETW(d0, W(d0) << object_size_bits);
		d0 += Object_RAM;
		a2 = d0; /* a2=object */
		w8(a2 + status, r8(a2 + status) & ~(1 << status_npc_p2_standing));
		w8(a2 + status, r8(a2 + status) | 1 << status_npc_p1_standing);
	}

	a1 = Sidekick; /* a1=character */
	w8(Tails_Shield + id, ObjID_Shield); /* load Obj38 (shield) at $FFFFD1C0 */
	w16(Tails_Shield + parent, (u16)a1);
	w8(Tails_InvincibilityStars + id, ObjID_InvStars); /* load Obj35 (invincibility) at $FFFFD300 */
	w16(Tails_InvincibilityStars + parent, (u16)a1);
	if (!(r8(a1 + status) & (1 << status_player_rolling))) { /* is Tails spinning? */
		w8(a1 + y_radius, 30 / 2); /* set to standing height */
		w8(a1 + x_radius, 18 / 2);
	}
	if (r8(a1 + status) & (1 << status_player_on_object)) { /* is Tails on an object? */
		d0 = 0;
		SETB(d0, r8(a1 + interact));
		SETW(d0, W(d0) << object_size_bits);
		d0 += Object_RAM;
		a2 = d0; /* a2=object */
		w8(a2 + status, r8(a2 + status) & ~(1 << status_npc_p1_standing));
		w8(a2 + status, r8(a2 + status) | 1 << status_npc_p2_standing);
	}

	w8(Teleport_timer, 0x40);
	w8(Teleport_flag, 1);
	SETW(d0, SndID_Teleport);
	PlayMusic();
}

/* '?' Monitor: doesn't actually do anything other than increase the player's
 * monitor score, since randomization is handled upon creating the object. */
void qmark_monitor(void)
{
	w16(a2, r16(a2) + 1);
}

/* loc_12CC2: Holds icon in place for a while, then destroys it */
void Obj2E_Wait(void)
{
	w16(a0 + anim_frame_duration, r16(a0 + anim_frame_duration) - 1);
	if ((s16)r16(a0 + anim_frame_duration) < 0) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

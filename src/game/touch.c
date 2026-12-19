/*
 * Collision between the players and objects, and hurting and killing the
 * players. s2.asm: TouchResponse (loc_3F554) .. Touch_Special.
 */
#include "s2.h"

void Touch_ChkValue(void);
static void Touch_Monitor(void);
static void Touch_Enemy(void);
static void Touch_Caterkiller(void);
void Touch_ChkHurt(void);
static void Touch_Special(void);

/* ---------------------------------------------------------------------------
 * Object touch response subroutine - $20(a0) in the object RAM
 * collides Sonic with most objects (enemies, rings, monitors...) in the level
 * ---------------------------------------------------------------------------
 * loc_3F554: */
void TouchResponse(void)
{
	bool carry;
	u32 sum;

	Touch_Rings();                           /* Rings use their own collision routine */
	if (r8(Current_Zone) == casino_night_zone) /* is this CNZ? */
		Check_CNZ_bumpers();                 /* CNZ bumpers use their own collision routine */
/* .notCNZ: */
	if (r8(Current_Boss_ID) != 0) {          /* is this a boss? */
		/* Touch_Boss: bosses use their own collision routine */
		Touch_Boss();
		return;
	}
	SETW(d2, r16(a0 + x_pos));               /* load Sonic's x-axis position */
	SETW(d3, r16(a0 + y_pos));               /* load Sonic's y-axis position */
	SETW(d2, W(d2) - 8);                     /* d2 = X-position of Sonic's left edge */
	d5 = 0;                                  /* clear d5 */
	SETB(d5, r8(a0 + y_radius));             /* load Sonic's height */
	SETB(d5, B(d5) - 3);                     /* shrink by 3 px */
	SETW(d3, W(d3) - W(d5));                 /* d3 = Y-position of Sonic's top edge */
	{
		bool ducking;
		if (fix.touch_duck_check) {
			ducking = r8(a0 + anim) == AniIDSonAni_Duck; /* is Sonic in his ducking animation? */
		} else {
			/* Rather than checking for the ducking animation, this specifically checks for the
			 * ducking frame... for Sonic, and even then it means it only takes effect on the
			 * second frame. This is a leftover from Sonic 1, where Sonic's ducking animation
			 * was one frame. */
			ducking = r8(a0 + mapping_frame) == 0x4D;    /* is Sonic ducking? */
		}
		if (ducking) {
			SETW(d3, W(d3) + 0xC);           /* adjust Y-position of Sonic's top edge when ducking */
			d5 = 0xA;                        /* use alternate hitbox extent */
		}
	}
/* loc_3F592: Touch_NoDuck: */
	SETW(d4, 0x10);                          /* d4 = Sonic's hitbox width */
	SETW(d5, W(d5) + W(d5));                 /* d5 = Sonic's hitbox height */
	a1 = Dynamic_Object_RAM;                 /* set object RAM start address */
	SETW(d6, (Dynamic_Object_RAM_End - Dynamic_Object_RAM) / object_size - 1); /* iterate through the entire level object RAM space */

	/* loc_3F5A0: Touch_Loop: */
	do {
		/* In Sonic 1, objects had to set their 'rendered on previous frame' flag for the
		 * engine to register collision. This was removed in Sonic 2.
		 * Also note that this uses a branch instead of a 'bsr'. This is because only one
		 * object can be collided with in a single frame. If 'Touch_CheckCollision' determines
		 * that the character isn't colliding with the object, then it manually branches back
		 * to 'Touch_NextObj' to try the next one. */
		SETB(d0, r8(a1 + collision_flags));  /* load collision type */
		if (B(d0) == 0)                      /* if non-zero, check for collision */
			goto Touch_NextObj;

		/* Object has a valid collision_type set, check if Sonic is intersecting
		 * with its hitbox and handle collision if so.
		 *
		 * input:
		 *	d2 = X-position of Sonic's left edge
		 *	d3 = Y-position of Sonic's top edge
		 *	d4 = Sonic's hitbox width
		 *	d5 = Sonic's hitbox height
		 *	a0 = OST of Sonic
		 *	a1 = OST of object to check
		 * loc_3F5B4: Touch_CheckCollision: */
		SETW(d0, W(d0) & (0xFF - (col_item | col_hurt | col_special))); /* mask out subgroup bits / limit to $3F entries in React_Sizes */
		SETW(d0, W(d0) + W(d0));             /* double for word-based indexing */
		a2 = Touch_Sizes + EXT16(W(d0));     /* load Touch_Sizes array */

		/* Touch_CheckWidth: */
		d1 = 0;                              /* clear d1 (hitbox sizes are stored as bytes) */
		SETB(d1, r8(a2));                    /* get object's horizontal hitbox radius */
		a2 += 1;
		SETW(d0, r16(a1 + x_pos));           /* get object's current X-position */
		SETW(d0, W(d0) - W(d1));             /* get object's left edge */
		carry = W(d0) < W(d2);
		SETW(d0, W(d0) - W(d2));             /* compare against Sonic's left edge */
		if (!carry) {                        /* branch if Sonic is to the left */
			/* loc_3F5D6: Touch_CheckLeft: */
			if (W(d0) > W(d4))               /* is horizontal separation greater than Sonic's width? */
				goto Touch_NextObj;          /* if yes, object is not in range */
		} else {
			SETW(d1, W(d1) + W(d1));         /* convert radius to full width */
			sum = (u32)W(d0) + W(d1);
			SETW(d0, sum);                   /* add width to get distance between right and left edges */
			if (sum <= 0xFFFF)               /* branch if hitboxes overlap horizontally */
				goto Touch_NextObj;          /* otherwise, object is not in collision range */
		}

		/* loc_3F5DC: Touch_CheckHeight: */
		d1 = 0;                              /* clear d1 (hitbox sizes are stored as bytes) */
		SETB(d1, r8(a2));                    /* get object's vertical hitbox radius */
		a2 += 1;
		SETW(d0, r16(a1 + y_pos));           /* get object's current Y-position */
		SETW(d0, W(d0) - W(d1));             /* get object's top edge */
		carry = W(d0) < W(d3);
		SETW(d0, W(d0) - W(d3));             /* compare against Sonic's top edge */
		if (!carry) {                        /* branch if Sonic is above the object */
			/* loc_3F5F6: Touch_CheckAbove: */
			if (W(d0) > W(d5))               /* is vertical separation greater than Sonic's height? */
				goto Touch_NextObj;          /* if yes, object is not in collision range */
		} else {
			SETW(d1, W(d1) + W(d1));         /* convert radius to full height */
			sum = (u32)W(d0) + W(d1);
			SETW(d0, sum);                   /* add height to get distance between bottom and top edges */
			if (sum <= 0xFFFF)               /* branch if hitboxes overlap vertically */
				goto Touch_NextObj;          /* otherwise, object is not in collision range */
		}
		Touch_ChkValue();                    /* continue to Touch_ChkValue */
		return;

	/* loc_3F5A8: */
	Touch_NextObj:
		a1 += next_object;                   /* next object RAM */
	} while (dbf(&d6));                      /* repeat $6F more times */
	d0 = 0;                                  /* no collision was processed */
}

/* ---------------------------------------------------------------------------
 * Sonic is touching this object, check what it should do now
 * ---------------------------------------------------------------------------
 * loc_3F6F2: */
void Touch_ChkValue(void)
{
	SETB(d1, r8(a1 + collision_flags));      /* load object collision type */
	SETB(d1, B(d1) & (col_item | col_hurt | col_special)); /* is collision_flags $3F or lower? */
	if (B(d1) == 0) {
		Touch_Enemy();                       /* if yes, this is a badnik (col_badnik) */
		return;
	}
	if (B(d1) == col_special) {              /* is collision_flags $C0 or higher? */
		Touch_Special();                     /* if yes, this is a special object (col_special) */
		return;
	}
	if ((s8)B(d1) < 0) {                     /* is collision_flags $80-$BF? */
		Touch_ChkHurt();                     /* if yes, this is a damaging object (col_hurt) */
		return;
	}
	/* Otherwise, obColType is $40-$7F (col_item) */
	SETB(d0, r8(a1 + collision_flags));      /* reload collision type */
	SETB(d0, B(d0) & (0xFF - (col_item | col_hurt | col_special))); /* mask out special subgroup bits */
	if (B(d0) == col_32x32) {                /* has a monitor been touched? ($46) */
		Touch_Monitor();                     /* if yes, branch */
		return;
	}
	SETW(d0, r16(MainCharacter + invulnerable_time)); /* load Sonic's invulnerability timer into d0 */
	if (r16(Two_player_mode) != 0)           /* is this a two-player game? */
		SETW(d0, r16(a0 + invulnerable_time)); /* otherwise, also use Tails' invulnerability timer */
	/* Assume object is a ring (standard, lost, or giant) */
	if (W(d0) >= 90)                         /* has Sonic recently been hurt and has more than 90 frames of flashing time left? */
		return;                              /* if yes, prevent collecting ring */
	w8(a1 + routine, 4);                     /* set the ring's routine counter (Obj37_Collect) */
	w16(a1 + parent, W(a0));                 /* mark which character collected the ring */
}

/* ---------------------------------------------------------------------------
 * Handle touching monitors
 * ---------------------------------------------------------------------------
 * loc_3F73C: */
static void Touch_Monitor(void)
{
	if ((s16)r16(a0 + y_vel) >= 0)           /* is Sonic moving upwards? */
		goto breakMonitor;                   /* if not, branch */
	/* If the center of Sonic is not under the bottom of the monitor, then
	 * return. This is a way of checking if Sonic is jumping into the
	 * bottom of the monitor, or just the side of it. */
	SETW(d0, r16(a0 + y_pos));               /* get Sonic's Y-position */
	SETW(d0, W(d0) - 0x10);                  /* check 16px higher */
	/* Return. This means that if Sonic jumps upwards into the side of a
	 * monitor, then he'll just phase through it. */
	if (W(d0) < r16(a1 + y_pos))             /* has Sonic touched the monitor from below? */
		return;                              /* if not, branch */
	/* If we've gotten this far, then Sonic has just jumped into the
	 * bottom of this monitor: knock it down. */
	w16(a0 + y_vel, -r16(a0 + y_vel));       /* reverse Sonic's vertical speed */
	w16(a1 + y_vel, (u16)-0x180);            /* bump monitor upwards a little */
	if (r8(a1 + routine_secondary) != 0)     /* is monitor being stood on or already set to fall? */
		return;                              /* if yes, do nothing */
	w8(a1 + routine_secondary, 4);           /* advance the monitor's secondary routine counter to "fall" state */
	return;

/* loc_3F768: */
breakMonitor:
	if (a0 != MainCharacter                  /* is this the main character? */
	    && r16(Two_player_mode) == 0)        /* is this a two-player game? */
		return;                              /* if not, branch */
	if (r8(a0 + anim) != AniIDSonAni_Roll)   /* is Sonic rolling/jumping? */
		return;                              /* if not, don't break monitor */
	w16(a0 + y_vel, -r16(a0 + y_vel));       /* reverse Sonic's y-motion */
	w8(a1 + routine, 4);                     /* set the ring's routine counter (Obj26_Break) */
	w16(a1 + parent, W(a0));                 /* mark which character broke the monitor */
/* return_3F78A: */
}

/* ---------------------------------------------------------------------------
 * Handle touching badniks
 * ---------------------------------------------------------------------------
 * loc_3F78C: */
static void Touch_Enemy(void)
{
	if (!(r8(a0 + status_secondary) & (1 << status_secondary_invincible)) /* is Sonic invincible? */
	    && r8(a0 + anim) != AniIDSonAni_Spindash  /* is Sonic spindashing? */
	    && r8(a0 + anim) != AniIDSonAni_Roll) {   /* is Sonic rolling/jumping? */
		Touch_ChkHurt();                     /* if not, damage Sonic */
		return;
	}
	if (!(r8(a1 + render_flags) & (1 << render_flags_multi_sprite))) /* is this a 'multi-sprite' object? */
		goto Touch_Enemy_Part2;              /* if yes, branch */
	if (r8(a1 + boss_hitcount2) == 0)        /* is target a boss? (has boss HP set) */
		return;                              /* if not, it's a badnik */
	w16(a0 + x_vel, -r16(a0 + x_vel));       /* repel Sonic horizontally */
	w16(a0 + y_vel, -r16(a0 + y_vel));       /* repel Sonic verticallly */
	w8(a1 + collision_flags, col_none);      /* set boss to no collision while it's damaged */
	w8(a1 + boss_hitcount2, r8(a1 + boss_hitcount2) - 1); /* decrement 1 boss HP */
/* return_3F7C6: */
	return;

/* loc_3F7C8: */
Touch_Enemy_Part2:
	if (r8(a1 + collision_property) == 0)    /* is collision_property = 0? */
		goto Touch_KillEnemy;                /* if yes, branch */
	w16(a0 + x_vel, -r16(a0 + x_vel));       /* repel Sonic horizontally */
	w16(a0 + y_vel, -r16(a0 + y_vel));       /* repel Sonic verticallly */
	w8(a1 + collision_flags, col_none);      /* set enemy to no collision */
	w8(a1 + collision_property, r8(a1 + collision_property) - 1); /* decrement collision_property */
	if (r8(a1 + collision_property) != 0)    /* if collision_property is 0, branch */
		return;
	w8(a1 + status, r8(a1 + status) | 1 << status_npc_no_balancing); /* set flag that badnik has been broken (pretty much unused, badnik gets replaced by explosion) */
/* return_3F7E8: */
	return;

/* loc_3F7EA: */
Touch_KillEnemy:
	w8(a1 + status, r8(a1 + status) | 1 << status_npc_no_balancing); /* set flag that badnik has been broken (pretty much unused, badnik gets replaced by explosion) */
	/* Points and points object */
	d0 = 0;                                  /* clear d0 */
	SETW(d0, r16(Chain_Bonus_counter));      /* get current combo-score chain before landing on floor again */
	w16(Chain_Bonus_counter, r16(Chain_Bonus_counter) + 2); /* increment bonus counter (2 because Enemy_Points is word-based) */
	if (W(d0) >= 3 * 2)                      /* have fewer than 3 badniks broken in this chain? */
		d0 = 3 * 2;                          /* set cap for points to 1000 */
/* loc_3F802: .getPoints: */
	w16(a1 + objoff_3E, W(d0));              /* set current carry-over frame ID for points object */
	SETW(d0, r16(Enemy_Points + EXT16(W(d0)))); /* load bonus points for current combo-score chain */
	if (r16(Chain_Bonus_counter) >= 16 * 2) { /* have 16 badniks been destroyed? */
		SETW(d0, 1000);                      /* give 10000 points from that point onward */
		w16(a1 + objoff_3E, 5 * 2);          /* use frame 5 for points object (10000) */
	}
/* loc_3F81C: .addPoints: */
	a3 = (u32)EXT16(W(a0));                  /* move a0 into a3 */
	AddPoints2();                            /* add d0 to current score */
	/* Change badniks into gray explosion */
	w8(a1 + id, ObjID_Explosion);            /* change badnik into an to explosion/animal object */
	w8(a1 + routine, 0);                     /* set to "Obj27_InitWithAnimal" routine to also spawn animal/points objects */
	/* Bounce Sonic vertically */
	if ((s16)r16(a0 + y_vel) < 0)            /* is Sonic moving upwards? */
		goto slowFromBelow;                  /* if yes, branch */
	SETW(d0, r16(a0 + y_pos));               /* get Sonic's Y-position */
	if (W(d0) >= r16(a1 + y_pos))            /* was Sonic below badnik on impact? */
		goto boostFromAbove;                 /* if yes, branch */
	/* If Sonic is jumping downwards onto an enemy, and lands directly on
	 * top of it, then completely negate his Y velocity, giving him a big
	 * bounce. */
	w16(a0 + y_vel, -r16(a0 + y_vel));       /* negate Sonic's Y-speed to make him bounce upwards */
	return;

/* loc_3F844: */
slowFromBelow:
	/* If Sonic is jumping upwards into an enemy, then bounce him back
	 * down very slightly. */
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x100); /* slow down Sonic going up if badnik touched from below */
	return;

/* loc_3F84C: */
boostFromAbove:
	/* If Sonic is jumping downwards onto an enemy, but is somehow not
	 * above the enemy (such as when jumping into the *side* of an enemy),
	 * then only give him a tiny bounce upwards. */
	w16(a0 + y_vel, r16(a0 + y_vel) - 0x100); /* add a bit of boost speed when touching from below */
}

/* Leftover routine to handle Caterkiller body collision.
 * loc_3F85C: */
static void Touch_Caterkiller(void)
{
	w8(a1 + status, r8(a1 + status) | 1 << status_npc_no_balancing); /* set flag that spiked body segment has been touched (for fragmentation) */
	Touch_ChkHurt();
}

/* ---------------------------------------------------------------------------
 * Subroutine for checking if Sonic/Tails should be hurt and hurting them if so
 * note: Sonic or Tails must be at a0
 * ---------------------------------------------------------------------------
 * loc_3F862: */
void Touch_ChkHurt(void)
{
	if (r8(a0 + status_secondary) & (1 << status_secondary_invincible)) /* is Sonic invincible? */
		goto Touch_NoHurt;                   /* if not, branch */
/* loc_3F86E: Touch_Hurt: */
	if (r16(a0 + invulnerable_time) != 0)    /* is Sonic flashing? */
		goto Touch_NoHurt;                   /* if yes, don't take damage */
	a2 = a1;                                 /* damaging object needs to be in a2 for HurtCharacter/KillCharacter */
	HurtCharacter();                         /* continue straight to HurtCharacter... */
	return;

/* loc_3F86A: */
Touch_NoHurt:
	d0 = 0xFFFFFFFF;                         /* collision detected */
	                                         /* exit TouchResponse */
}

/* ---------------------------------------------------------------------------
 * Hurting Sonic subroutine
 *
 * input:
 *	a0 = address of OST of Sonic
 *	a2 = address of OST of object hurting Sonic
 *
 * output:
 *	d0.l = (unused) -1
 *	a1 = address of OST of ring loss object (if Sonic had rings)
 * ---------------------------------------------------------------------------
 * loc_3F878: HurtSonic: */
void HurtCharacter(void)
{
	SETW(d0, r16(Ring_count));               /* load Player 2 ring counter into d0 */
	if (a0 != MainCharacter) {               /* is this Player 1? */
		if (r16(Two_player_mode) == 0)       /* is this a two-player game? */
			goto Hurt_Sidekick;              /* if not, branch */
		SETW(d0, r16(Ring_count_2P));        /* load Player 2 ring counter into d0 */
	}
/* loc_3F88C: .checkShieldRings: */
	if (r8(a0 + status_secondary) & (1 << status_secondary_shield)) /* does Sonic have a shield? */
		goto Hurt_Shield;                    /* if yes, branch */
	if (W(d0) == 0) {                        /* does Sonic have any rings? */
		KillCharacter();                     /* if not, branch to kill Sonic */
		return;
	}
	if (!AllocateObject())                   /* find a free object slot */
		goto Hurt_Shield;                    /* if object RAM is full, branch */
	w8(a1 + id, ObjID_LostRings);            /* load bouncing multi rings object */
	w16(a1 + x_pos, r16(a0 + x_pos));        /* spawn at Sonic's X-position */
	w16(a1 + y_pos, r16(a0 + y_pos));        /* spawn at Sonic's Y-position */
	w16(a1 + parent, W(a0));                 /* mark which character lost rings */

/* loc_3F8B8: */
Hurt_Shield:
	w8(a0 + status_secondary, r8(a0 + status_secondary) & ~(1 << status_secondary_shield)); /* remove shield */

/* loc_3F8BE: */
Hurt_Sidekick:
	w8(a0 + routine, 4);                     /* set Sonic to "Obj01_Hurt" routine */
	Sonic_ResetOnFloor_Part2();              /* reset airborne state */
	w8(a0 + status, r8(a0 + status) | 1 << status_player_in_air); /* force airborne flag again */
	w16(a0 + y_vel, (u16)-0x400);            /* bounce Sonic vertically */
	w16(a0 + x_vel, (u16)-0x200);            /* bounce Sonic horizontally */
	if (r8(a0 + status) & (1 << status_player_underwater)) { /* is Sonic underwater? */
		w16(a0 + y_vel, (u16)-0x200);        /* use slower vertical bounce */
		w16(a0 + x_vel, (u16)-0x100);        /* use slower horizontal bounce */
	}
/* loc_3F8EE: Hurt_Reverse: */
	SETW(d0, r16(a0 + x_pos));               /* get Sonic's X-position */
	if (W(d0) >= r16(a2 + x_pos))            /* compare with X-position of collided object */
		w16(a0 + x_vel, -r16(a0 + x_vel));   /* if Sonic is right of the object, reverse */
/* loc_3F8FC: Hurt_ChkSpikes: */
	w16(a0 + inertia, 0);                    /* cancel ground speed */
	w8(a0 + anim, AniIDSonAni_Hurt2);        /* set Sonic to hurt animation */
	w16(a0 + invulnerable_time, 2 * 60);     /* set temporary invulnerability time to 2 seconds */
	SETW(d0, SndID_Hurt);                    /* use generic damage sound */
	if (r8(a2 + id) == ObjID_Spikes)         /* was damage caused by spikes? */
		SETW(d0, SndID_HurtBySpikes);        /* use spike damage sound */
/* loc_3F91C: Hurt_Sound: */
	PlaySound();                             /* play selected sound */
	d0 = 0xFFFFFFFF;                         /* collision detected */
}

/* ---------------------------------------------------------------------------
 * Subroutine to kill Sonic
 *
 * input:
 *	a0 = address of OST of Sonic
 *	a2 = address of OST of object killing Sonic
 *
 * output:
 *	d0.l = (unused) -1
 * ---------------------------------------------------------------------------
 * loc_3F926: KillSonic: */
void KillCharacter(void)
{
	if (r16(Debug_placement_mode) == 0) {    /* is debug mode active? */
		w8(a0 + status_secondary, 0);        /* remove invincibility */
		w8(a0 + routine, 6);                 /* set Sonic to "Obj01_Dead" routine */
		Sonic_ResetOnFloor_Part2();          /* reset airborne state */
		w8(a0 + status, r8(a0 + status) | 1 << status_player_in_air); /* force airborne flag again */
		w16(a0 + y_vel, (u16)-0x700);        /* launch Sonic upwards while dying */
		w16(a0 + x_vel, 0);                  /* stop horizontal movement */
		w16(a0 + inertia, 0);                /* stop ground movement */
		w8(a0 + anim, AniIDSonAni_Death);    /* set Sonic to use death animation */
		w8(a0 + art_tile, r8(a0 + art_tile) | 1 << high_priority_bit); /* set Sonic to high sprite priority state */
		SETW(d0, SndID_Hurt);                /* use generic damage sound */
		if (r8(a2 + id) == ObjID_Spikes)     /* was damage caused by spikes? */
			SETW(d0, SndID_HurtBySpikes);    /* use spike damage sound */
/* .sound: */
		PlaySound();                         /* play selected sound */
	}
/* .return: */
	d0 = 0xFFFFFFFF;                         /* collision detected */
}

/* ---------------------------------------------------------------------------
 * Handle special collision with objects whose obColType is $C0 or above
 * ---------------------------------------------------------------------------
 * loc_3F976: */
static void Touch_Special(void)
{
	bool carry;
	u32 sum;

	SETB(d1, r8(a1 + collision_flags));      /* get collision_flags of collided object */
	SETB(d1, B(d1) & (0xFF - (col_item | col_hurt | col_special))); /* mask out special subgroup bits */
	if (B(d1) == col_32x32)                  /* touched... nothing uses this ($C6) */
		goto loc_3FA00;
	if (B(d1) == col_12x12)                  /* touched Eggman's Rocket ($C7) */
		goto loc_3FA18;
	if (B(d1) == col_16x16)                  /* touched a Caterkiller body segment? ($CB) (leftover from Sonic 1) */
		goto Touch_CaterkillerBody;
	if (B(d1) == col_32x16)                  /* touched a hexagon CNZ bumper? ($CA) */
		goto loc_3FA00;
	if (B(d1) == col_40x32)                  /* touched a Yadrin? ($CC) (leftover from Sonic 1) */
		goto Touch_Yadrin;
	if (B(d1) == col_128x64)                 /* touched an ARZ leaf generator? ($D4) */
		goto loc_3FA00;
	if (B(d1) == col_256x64)                 /* touched an ARZ leaf generator? ($D5) */
		goto loc_3FA00;
	if (B(d1) == col_64x64)                  /* touched an ARZ leaf generator? ($D6) */
		goto loc_3FA00;
	if (B(d1) == col_16x16_alt)              /* touched a CNZ round bumper? ($D7) */
		goto loc_3FA00;
	if (B(d1) == col_8x8)                    /* touched the Special Stage entry stars? ($D8) */
		goto loc_3FA00;
	if (B(d1) == col_24x24)                  /* touched those MTZ boss balloons? ($DA) */
		goto loc_3FA22;
	if (B(d1) == col_8x32_alt)               /* touched the WFZ plating? ($E1) */
		goto loc_3FA12;
	return;                                  /* otherwise, invalid special collision */

/* loc_3F9CA: */
Touch_CaterkillerBody:
	Touch_Caterkiller();                     /* get hurt from Caterkiller body and fragmentate it */
	return;

/* loc_3F9CE: */
Touch_Yadrin:
	/* The Yadrin's spiked section collision works by having an imaginary,
	 * 24x8 pixels wide hitbox at its top, offset by 4px to expose the face. */
	SETW(d5, W(d5) - W(d0));                 /* d5 = pixels Sonic's bottom edge is clipping into Yadrin's top edge */
	if (W(d5) >= 8)                          /* is Sonic at least 8px into the Yadrin from above? */
		goto normalBadnik;                   /* if yes, treat as normal badnik */
	SETW(d0, r16(a1 + x_pos));               /* get Yadrin's current X-position */
	SETW(d0, W(d0) - 4);                     /* get left edge of special collision region */
	if (r8(a1 + status) & (1 << status_npc_x_flip)) /* is Yadrin facing left? */
		SETW(d0, W(d0) - 0x10);              /* mirror collision region horizontally */
/* loc_3F9E8: .checkSpikedSection: */
	carry = W(d0) < W(d2);
	SETW(d0, W(d0) - W(d2));                 /* compare spiked section against Sonic's left edge */
	if (!carry)
		goto sonicLeft;                      /* branch if Sonic is left of spiked section */
	sum = (u32)W(d0) + 0x18;
	SETW(d0, sum);                           /* spiked section is 24px wide */
	if (sum > 0xFFFF)
		goto damaging;                       /* branch if Sonic overlaps it */
	goto normalBadnik;                       /* otherwise, handle as normal enemy collision */

/* loc_3F9F4: */
sonicLeft:
	if (W(d0) > W(d4))                       /* is Sonic too far left to overlap spiked section? */
		goto normalBadnik;                   /* if yes, handle as normal enemy collision */

/* BranchTo_Touch_ChkHurt: */
damaging:
	Touch_ChkHurt();                         /* take damage when touching Yadrin's spiked section */
	return;

/* BranchTo_Touch_Enemy: */
normalBadnik:
	Touch_Enemy();                           /* treat as normal badnik when touching Yadrin in other ways */
	return;

loc_3FA00:
	SETW(d1, W(a0));
	SETW(d1, W(d1) - (u16)MainCharacter);
	if (W(d1) != 0)
		w8(a1 + collision_property, r8(a1 + collision_property) + 1);
	w8(a1 + collision_property, r8(a1 + collision_property) + 1);
	return;

loc_3FA12:
	w8(a1 + collision_property, r8(a1 + collision_property) + 1);
	return;

loc_3FA18:
	w8(a1 + collision_property, 2);
	Touch_Enemy();
	return;

loc_3FA22:
	w8(a1 + collision_property, 0xFF);
	Touch_Enemy();
}

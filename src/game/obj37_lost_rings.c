/*
 * Object 37 - Scattering rings (generated when Sonic is hurt and has rings).
 * s2.asm: Obj37 (Sprite_12078) .. Obj37_Delete.
 */
#include "s2.h"

/* FIX: lost_ring_timer - lost rings share one global deletion timer, so getting hit twice quickly resets it for all of them */

/* if fixBugs: lostrings_timer = objoff_1F (time until ring is deleted) */
#define lostrings_timer objoff_1F

/* Sprite_12078: */
void Obj37(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj37_Index + EXT16(W(d0))));
	/* off_12086: Obj37_Index */
	switch (index) {
	case 0: Obj37_Init(); break;
	case 2: Obj37_Main(); break;
	case 4: Obj37_Collect(); break;
	case 6: Obj37_Sparkle(); break;
	case 8: Obj37_Delete(); break;
	default: not_yet_fatal("Obj37: routine outside Obj37_Index");
	}
}

/* loc_12090: Obj_37_sub_0: */
void Obj37_Init(void)
{
	bool carry;

	a1 = a0;
	d5 = 0;
	SETW(d5, r16(Ring_count));      /* use Sonic's rings counter */
	if (r8(a0 + parent + 1) != 0)   /* did Tails lose his rings? */
		SETW(d5, r16(Ring_count_2P)); /* use Tails' ring counter instead */
	d0 = 32;
	if (W(d5) >= W(d0))             /* has player over 33 rings? */
		SETW(d5, W(d0));            /* if yes, limit to 32 rings */
	SETW(d5, W(d5) - 1);
	SETW(d4, 0x288);                /* set initial angle */
	goto first;

	do {
		if (!AllocateObject())
			goto done;
first:
		w8(a1 + id, ObjID_LostRings); /* load obj37 */
		w8(a1 + routine, r8(a1 + routine) + 2);
		w8(a1 + y_radius, 16 / 2);
		w8(a1 + x_radius, 16 / 2);
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w32(a1 + mappings, Obj25_MapUnc_12382);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Ring, 1, 0));
		Adjust2PArtPointer2();
		w8(a1 + render_flags, 1 << render_flags_on_screen | 1 << render_flags_level_fg);
		w8(a1 + priority, 3);
		w8(a1 + collision_flags, col_12x12 | col_item);
		w8(a1 + width_pixels, 16 / 2);
		if (!fix.lost_ring_timer) {
			/* The ring deletion timer shouldn't be stored as a global variable, since
			 * it makes it possible to reset it for all lost rings by getting hit twice
			 * in quick succession (this is more noticeable in two player mode). Instead,
			 * we'll handle it as an SST. */
			w8(Ring_spill_anim_counter, 0xFF); /* reset deletion/animation timer */
		}
		if ((s16)W(d4) >= 0) {
			SETW(d0, W(d4));
			CalcSine();
			SETW(d2, W(d4));
			SETW(d2, W(d2) >> 8);
			SETW(d0, lsl_w(W(d0), d2));
			SETW(d1, lsl_w(W(d1), d2));
			SETW(d2, W(d0));
			SETW(d3, W(d1));
			carry = B(d4) + 0x10 > 0xFF;
			SETB(d4, B(d4) + 0x10);
			if (carry) {
				carry = W(d4) < 0x80;
				SETW(d4, W(d4) - 0x80);
				if (carry)
					SETW(d4, 0x288);
			}
		}
		w16(a1 + x_vel, W(d2));
		w16(a1 + y_vel, W(d3));
		SETW(d2, -W(d2));
		SETW(d4, -W(d4));
	} while (dbf(&d5));
done:
	if (fix.lost_ring_timer) {
		d0 = 0xFFFFFFFF;
		w8(a0 + lostrings_timer, B(d0));         /* reset deletion/animation timer */
		w8(Ring_spill_anim_counter, B(d0));      /* we still need this for the animation */
	}
	SETW(d0, SndID_RingSpill);
	PlaySound2();
	if (r8(a0 + parent + 1) == 0) { /* did Tails grab the ring? */
		/* reset Sonic's ring counter */
		w16(Ring_count, 0);
		w8(Update_HUD_rings, 0x80);
		w8(Extra_life_flags, 0);
		Obj37_Main();
		return;
	}
	/* reset Tails' ring counter */
	w16(Ring_count_2P, 0);
	w8(Update_HUD_rings_2P, 0x80);
	w8(Extra_life_flags_2P, 0);
	Obj37_Main();
}

/* loc_12178: Obj_37_sub_2: */
void Obj37_Main(void)
{
	w8(a0 + mapping_frame, r8(Ring_spill_anim_frame));
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x18); /* apply gravity */
	if ((s16)r16(a0 + y_vel) < 0)
		goto Obj37_CheckBoundary;

	/* only checks floor collision every 8 frames */
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) + B(d7));
	SETB(d0, B(d0) & 7);
	if (B(d0) != 0)
		goto Obj37_CheckBoundary;

	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen)))
		goto loc_121D0;
	RingCheckFloorDist();
	if ((s16)W(d1) >= 0)            /* has the ring hit the floor? */
		goto Obj37_CheckBoundary;   /* if not, branch */
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1)); /* align to floor */
	/* reduce y-speed by 25% and bounce */
	SETW(d0, r16(a0 + y_vel));
	SETW(d0, (u16)((s16)W(d0) >> 2));
	w16(a0 + y_vel, r16(a0 + y_vel) - W(d0));
	w16(a0 + y_vel, (u16)-r16(a0 + y_vel));

Obj37_CheckBoundary: /* loc_121B8: */
	if (fix.lost_ring_timer) {
		w8(a0 + lostrings_timer, r8(a0 + lostrings_timer) - 1); /* has the timer finished? */
		if (r8(a0 + lostrings_timer) == 0) {
			Obj37_Delete(); /* if yes, branch */
			return;
		}
	} else {
		if (r8(Ring_spill_anim_counter) == 0) { /* has the animation finished? */
			Obj37_Delete();                     /* if yes, branch */
			return;
		}
	}
	/* The code below is programmed to automatically delete rings if they hit
	 * the bottom of the screen, however it does not take into account vertical
	 * wrapping, leading to a situation where the player will unfairly lose all
	 * their rings immediately if they happen to take damage near the boundary. */
	SETW(d0, r16(Camera_Max_Y_pos));
	SETW(d0, W(d0) + screen_height);
	if (W(d0) < r16(a0 + y_pos)) { /* has object moved below the level boundary? */
		Obj37_Delete();            /* if yes, branch */
		return;
	}
	DisplaySprite();
	return;

loc_121D0:
	if (r16(Two_player_mode) != 0) {
		Obj37_Delete();
		return;
	}
	goto Obj37_CheckBoundary;
}

/* loc_121DA: Obj_37_sub_4: */
void Obj37_Collect(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + collision_flags, col_none);
	w8(a0 + priority, 1);
	CollectRing();
	Obj37_Sparkle();
}

/* loc_121EE: Obj_37_sub_6: */
void Obj37_Sparkle(void)
{
	a1 = Ani_Ring;
	AnimateSprite();
	DisplaySprite();
}

/* loc_121FC: BranchTo5_DeleteObject */
void Obj37_Delete(void)
{
	DeleteObject();
}

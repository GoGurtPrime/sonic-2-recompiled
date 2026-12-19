/*
 * Solid object subroutines (includes spikes, blocks, rocks etc).
 * These check collision of Sonic/Tails with objects on the screen.
 * s2.asm: SolidObject .. DropOnFloor (SolidObject, SolidObject_Always,
 * SlopedSolid, SolidObject45, the shared SolidObject_cont/ChkBounds body,
 * MvSonicOnPtfm, MvSonicOnSlope, PlatformObject, SlopedPlatform,
 * PlatformObject2, PlatformObjectD5, RideObject_SetRide, DropOnFloor).
 *
 * input variables:
 *  d1 = object width / 2
 *  d2 = object height / 2 (when jumping)
 *  d3 = object height / 2 (when walking)
 *  d4 = object x-axis position
 *
 * address registers:
 *  a0 = the object to check collision with
 *  a1 = Sonic or Tails (set inside these subroutines)
 *
 * The collision result comes back in d4 (0 none, 1 side, -1 top, -2 bottom)
 * and in the high word of d6, as in the original.
 */
#include "s2.h"

/* FIX: solid_push_anim_override - Standing next to a solid object while charging a Spin Dash, dying or drowning starts the running animation */
/* FIX: solid_squash_uneven_ground - Solid objects only squash a player who is standing still, so on uneven ground he is pushed through the floor instead */
/* FIX: solid_push_out_from_below - A player inside a solid object from below is only pushed out while moving upwards */
/* FIX: solid_landing_velocity_check - Rising floors can pass through a player on a shallow slope, because landing on objects is skipped while he moves upwards */

/* btst/bset/bclr on a byte in memory (the bit number is taken modulo 8) */
#define BTST_M(address, bit) ((r8(address) >> ((bit) & 7)) & 1)
#define BSET_M(address, bit) w8((address), r8(address) | (1 << ((bit) & 7)))
#define BCLR_M(address, bit) w8((address), r8(address) & ~(1 << ((bit) & 7)))

/* The common body after the bounding box tests. Its labels jump between each
 * other freely (the squash code goes back to the left/right code), so it is
 * one C function with the entry points the original has. */
enum { ENTER_ChkBounds, ENTER_TestClearPush, ENTER_NotPushing };
static void SolidObject_Body(int entry);

/* ---------------------------------------------------------------------------
 * loc_19718:
 * --------------------------------------------------------------------------- */
static void SolidObject_SingleCharacter(void) /* the "+" in SolidObject */
{
	if (!BTST_M(a0 + status, d6)) {
		SolidObject_OnScreenTest();
		return;
	}
	SETW(d2, W(d1));
	SETW(d2, W(d2) + W(d2));
	if (BTST_M(a1 + status, status_player_in_air))
		goto loc_1975A;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0)
		goto loc_1975A;
	if (W(d0) < W(d2))
		goto loc_1976E;

loc_1975A:
	BCLR_M(a1 + status, status_player_on_object);
	BSET_M(a1 + status, status_player_in_air);
	BCLR_M(a0 + status, d6);
	d4 = 0;
	return;

loc_1976E:
	SETW(d2, W(d4));
	MvSonicOnPtfm();
	d4 = 0;
}

void SolidObject(void)
{
	/* Collide player 1. */
	a1 = MainCharacter;
	d6 = p1_standing_bit;
	u32 saved_d1 = d1, saved_d2 = d2, saved_d3 = d3, saved_d4 = d4; /* Backup input registers. */
	SolidObject_SingleCharacter();
	d1 = saved_d1; d2 = saved_d2; d3 = saved_d3; d4 = saved_d4; /* Restore input registers. */

	/* Collide player 2. */
	a1 = Sidekick;
	if (!BTST_M(a1 + render_flags, render_flags_on_screen))
		return; /* Don't bother if Tails is not on-screen. */
	SETB(d6, B(d6) + (p2_standing_bit - p1_standing_bit));
	SolidObject_SingleCharacter();
}

/* ===========================================================================
 * there are a few slightly different SolidObject functions
 * specialized for certain objects, in this case, obj74 and obj30
 * These check for solidity even if the object is off-screen
 * loc_19778: SolidObject74_30:
 * =========================================================================== */
void SolidObject_Always(void)
{
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	u32 saved_d1 = d1, saved_d2 = d2, saved_d3 = d3, saved_d4 = d4;
	SolidObject_Always_SingleCharacter();
	d1 = saved_d1; d2 = saved_d2; d3 = saved_d3; d4 = saved_d4;
	a1 = Sidekick; /* a1=character */
	SETB(d6, B(d6) + 1);
	SolidObject_Always_SingleCharacter();
}

/* loc_1978E: */
void SolidObject_Always_SingleCharacter(void)
{
	if (!BTST_M(a0 + status, d6)) {
		SolidObject_cont();
		return;
	}
	SETW(d2, W(d1));
	SETW(d2, W(d2) + W(d2));
	if (BTST_M(a1 + status, status_player_in_air))
		goto loc_197B2;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0)
		goto loc_197B2;
	if (W(d0) < W(d2))
		goto loc_197C6;

loc_197B2:
	BCLR_M(a1 + status, status_player_on_object);
	BSET_M(a1 + status, status_player_in_air);
	BCLR_M(a0 + status, d6);
	d4 = 0;
	return;

loc_197C6:
	SETW(d2, W(d4));
	MvSonicOnPtfm();
	d4 = 0;
}

/* ===========================================================================
 * Subroutine to collide Sonic/Tails with the top of a sloped solid like
 * diagonal springs
 *
 * input variables:
 *  d1 = object width
 *  d2 = object height / 2 (when jumping)
 *  d3 = object height / 2 (when walking)
 *  d4 = object x-axis position
 *
 * address registers:
 *  a0 = the object to check collision with
 *  a1 = Sonic or Tails (set inside these subroutines)
 *  a2 = height data for slope
 * loc_197D0: SolidObject86_30:
 * =========================================================================== */
void SlopedSolid(void)
{
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	u32 saved_d1 = d1, saved_d2 = d2, saved_d3 = d3, saved_d4 = d4;
	SlopedSolid_SingleCharacter();
	d1 = saved_d1; d2 = saved_d2; d3 = saved_d3; d4 = saved_d4;
	a1 = Sidekick; /* a1=character */
	SETB(d6, B(d6) + 1);
	SlopedSolid_SingleCharacter();
}

/* this gets called from a few more places...
 * loc_197E6: SolidObject_Simple: */
void SlopedSolid_SingleCharacter(void)
{
	if (!BTST_M(a0 + status, d6)) {
		SlopedSolid_cont();
		return;
	}
	SETW(d2, W(d1));
	SETW(d2, W(d2) + W(d2));
	if (BTST_M(a1 + status, status_player_in_air))
		goto loc_1980A;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0)
		goto loc_1980A;
	if (W(d0) < W(d2))
		goto loc_1981E;

loc_1980A:
	BCLR_M(a1 + status, status_player_on_object);
	BSET_M(a1 + status, status_player_in_air);
	BCLR_M(a0 + status, d6);
	d4 = 0;
	return;

loc_1981E:
	SETW(d2, W(d4));
	MvSonicOnSlope();
	d4 = 0;
}

/* The unused DoubleSlopedSolid (loc_19828, a solid that is sloped at the top
 * and at the bottom) has no label in the disassembly and nothing calls it;
 * only its DoubleSlopedSolid_cont and MvSonicOnDoubleSlope parts are kept
 * below. */

/* ===========================================================================
 * loc_19880:
 * =========================================================================== */
static void loc_19896(void)
{
	if (!BTST_M(a0 + status, d6)) {
		SolidObject45_cont();
		return;
	}
	if (BTST_M(a1 + status, status_player_in_air))
		goto loc_198B8;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0)
		goto loc_198B8;
	SETW(d1, W(d1) + W(d1));
	if (W(d0) < W(d1))
		goto loc_198CC;

loc_198B8:
	BCLR_M(a1 + status, status_player_on_object);
	BSET_M(a1 + status, status_player_in_air);
	BCLR_M(a0 + status, d6);
	d4 = 0;
	return;

loc_198CC:
	/* Inlined call to MvSonicOnPtfm */
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - W(d2));
	SETW(d0, W(d0) + W(d3));
	d1 = 0;
	SETB(d1, r8(a1 + y_radius));
	SETW(d0, W(d0) - W(d1));
	w16(a1 + y_pos, W(d0));
	SETW(d4, W(d4) - r16(a0 + x_pos));
	w16(a1 + x_pos, r16(a1 + x_pos) - W(d4));
	d4 = 0;
}

void SolidObject45(void)
{
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	u32 saved_d1 = d1, saved_d2 = d2, saved_d3 = d3, saved_d4 = d4;
	loc_19896();
	d1 = saved_d1; d2 = saved_d2; d3 = saved_d3; d4 = saved_d4;
	a1 = Sidekick; /* a1=character */
	SETB(d6, B(d6) + 1);
	loc_19896();
}

/* ===========================================================================
 * loc_198EC: SolidObject45_alt:
 * =========================================================================== */
void SolidObject45_cont(void)
{
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0) { SolidObject_TestClearPush(); return; }
	SETW(d4, W(d1));
	SETW(d4, W(d4) + W(d4));
	if (W(d0) > W(d4)) { SolidObject_TestClearPush(); return; }
	SETW(d5, r16(a0 + y_pos));
	SETW(d5, W(d5) + W(d3));
	SETB(d3, r8(a1 + y_radius));
	SETW(d3, EXT8(B(d3)));
	SETW(d2, W(d2) + W(d3));
	SETW(d3, r16(a1 + y_pos));
	SETW(d3, W(d3) - W(d5));
	SETW(d3, W(d3) + 4);
	SETW(d3, W(d3) + W(d2));
	if ((s16)W(d3) < 0) { SolidObject_TestClearPush(); return; }
	SETW(d4, W(d2));
	SETW(d4, W(d4) + W(d4));
	if (W(d3) >= W(d4)) { SolidObject_TestClearPush(); return; }
	SolidObject_ChkBounds();
}

/* ===========================================================================
 * loc_1992E: SolidObject86_30_alt:
 * =========================================================================== */
void SlopedSolid_cont(void)
{
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0) { SolidObject_TestClearPush(); return; }
	SETW(d3, W(d1));
	SETW(d3, W(d3) + W(d3));
	if (W(d0) > W(d3)) { SolidObject_TestClearPush(); return; }
	SETW(d5, W(d0));
	if (BTST_M(a0 + render_flags, render_flags_x_flip)) {
		SETW(d5, ~W(d5));
		SETW(d5, W(d5) + W(d3));
	}
	SETW(d5, W(d5) >> 1);
	SETB(d3, r8(a2 + EXT16(W(d5))));
	SETB(d3, B(d3) - r8(a2));
	SETW(d3, EXT8(B(d3)));
	SETW(d5, r16(a0 + y_pos));
	SETW(d5, W(d5) - W(d3));
	SETB(d3, r8(a1 + y_radius));
	SETW(d3, EXT8(B(d3)));
	SETW(d2, W(d2) + W(d3));
	SETW(d3, r16(a1 + y_pos));
	SETW(d3, W(d3) - W(d5));
	SETW(d3, W(d3) + 4);
	SETW(d3, W(d3) + W(d2));
	if ((s16)W(d3) < 0) { SolidObject_TestClearPush(); return; }
	SETW(d4, W(d2));
	SETW(d4, W(d4) + W(d4));
	if (W(d3) >= W(d4)) { SolidObject_TestClearPush(); return; }
	SolidObject_ChkBounds();
}

/* ===========================================================================
 * unused/dead code
 * loc_19988: SolidObject_Unk_cont:
 * =========================================================================== */
void DoubleSlopedSolid_cont(void)
{
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0) { SolidObject_TestClearPush(); return; }
	SETW(d3, W(d1));
	SETW(d3, W(d3) + W(d3));
	if (W(d0) > W(d3)) { SolidObject_TestClearPush(); return; }
	SETW(d5, W(d0));
	if (BTST_M(a0 + render_flags, render_flags_x_flip)) {
		SETW(d5, ~W(d5));
		SETW(d5, W(d5) + W(d3));
	}
	SETW(d5, W(d5) & 0xFFFE);
	SETB(d3, r8(a2 + EXT16(W(d5))));
	SETB(d2, r8(a2 + 1 + EXT16(W(d5))));
	SETW(d2, EXT8(B(d2)));
	SETW(d3, EXT8(B(d3)));
	SETW(d5, r16(a0 + y_pos));
	SETW(d5, W(d5) - W(d3));
	SETW(d3, r16(a1 + y_pos));
	SETW(d3, W(d3) - W(d5));
	SETB(d5, r8(a1 + y_radius));
	SETW(d5, EXT8(B(d5)));
	SETW(d3, W(d3) + W(d5));
	SETW(d3, W(d3) + 4);
	if ((s16)W(d3) < 0) { SolidObject_TestClearPush(); return; }
	SETW(d2, W(d2) + W(d5));
	SETW(d4, W(d2));
	SETW(d4, W(d4) + W(d5));
	if (W(d3) >= W(d4)) { SolidObject_TestClearPush(); return; }
	SolidObject_ChkBounds();
}

/* ===========================================================================
 * loc_199E8: SolidObject_cont:
 * =========================================================================== */
void SolidObject_OnScreenTest(void)
{
	/* If the object is not on-screen, then don't try to collide with it.
	 * This is presumably an optimisation, but this means that if Sonic
	 * outruns the screen then he can phase through solid objects. */
	if (!BTST_M(a0 + render_flags, render_flags_on_screen)) {
		SolidObject_TestClearPush();
		return;
	}
	SolidObject_cont();
}

/* loc_199F0: */
void SolidObject_cont(void)
{
	/* We now perform the X portion of a bounding box check. To do this, we assume a
	 * coordinate system where the X origin is at the object's left edge. */
	SETW(d0, r16(a1 + x_pos));         /* load Sonic's X position... */
	SETW(d0, W(d0) - r16(a0 + x_pos)); /* ...and calculate his x position relative to the object. */
	SETW(d0, W(d0) + W(d1));           /* Put object's left edge at (0,0).  This is also Sonic's distance to the object's left edge. */
	if ((s16)W(d0) < 0) { SolidObject_TestClearPush(); return; } /* Branch if Sonic is outside the object's left edge. */
	SETW(d3, W(d1));
	SETW(d3, W(d3) + W(d3));           /* Calculate object's width. */
	if (W(d0) > W(d3)) { SolidObject_TestClearPush(); return; } /* Branch if Sonic is outside the object's right edge. */
	/* We now perform the y portion of a bounding box check. To do this, we assume a
	 * coordinate system where the y origin is at the highest y position relative to the object
	 * at which Sonic would still collide with it.  This point is
	 *   y_pos(object) - width(object)/2 - y_radius(Sonic) - 4,
	 * where object is stored in (a0), Sonic in (a1), and height(object)/2 in d2.  This way
	 * of doing it causes the object's hitbox to be vertically off-center by -4 pixels. */
	SETB(d3, r8(a1 + y_radius));       /* load Sonic's Y radius. */
	SETW(d3, EXT8(B(d3)));
	SETW(d2, W(d2) + W(d3));           /* Calculate maximum distance for a top collision. */
	SETW(d3, r16(a1 + y_pos));         /* load Sonic's y position... */
	SETW(d3, W(d3) - r16(a0 + y_pos)); /* ...and calculate his y position relative to the object. */
	SETW(d3, W(d3) + 4);               /* Assume a slightly lower position for Sonic. */
	SETW(d3, W(d3) + W(d2));           /* Make the highest position where Sonic would still be colliding with the object (0,0). */
	if ((s16)W(d3) < 0) { SolidObject_TestClearPush(); return; } /* Branch if Sonic is above this point. */
	SETW(d3, W(d3) & 0x7FF);
	SETW(d4, W(d2));
	SETW(d4, W(d4) + W(d4));           /* Calculate minimum distance for a bottom collision. */
	if (W(d3) >= W(d4)) { SolidObject_TestClearPush(); return; } /* Branch if Sonic is below this point. */
	SolidObject_ChkBounds();
}

/* loc_19A2E: */
void SolidObject_ChkBounds(void)
{
	SolidObject_Body(ENTER_ChkBounds);
}

/* loc_19AC4: */
void SolidObject_TestClearPush(void)
{
	SolidObject_Body(ENTER_TestClearPush);
}

/* loc_19ADC: */
void Solid_NotPushing(void)
{
	SolidObject_Body(ENTER_NotPushing);
}

static void SolidObject_Body(int entry)
{
	if (entry == ENTER_TestClearPush)
		goto SolidObject_TestClearPush;
	if (entry == ENTER_NotPushing)
		goto Solid_NotPushing;

/* SolidObject_ChkBounds: */
	if ((s8)r8(a1 + obj_control) < 0)
		goto SolidObject_TestClearPush; /* Branch if object collisions are disabled for Sonic. */
	if (r8(a1 + routine) >= 6)          /* Is Sonic dead? */
		goto SolidObject_NoCollision;   /* If yes, branch. */
	if (r16(Debug_placement_mode) != 0)
		goto SolidObject_NoCollision;   /* Branch if in Debug Mode. */

	SETW(d5, W(d0));
	if (W(d1) < W(d0)) { /* Branch if Sonic is to the object's left. */
		/* .isToTheRight: */
		SETW(d1, W(d1) + W(d1));
		SETW(d0, W(d0) - W(d1));
		SETW(d5, W(d0));   /* Calculate Sonic's distance to the object's right edge... */
		SETW(d5, -W(d5));  /* ...and calculate the absolute value. */
	}
	/* .isToTheLeft: */
	SETW(d1, W(d3));
	if (W(d2) < W(d3)) {
		/* .isBelow: */
		SETW(d3, W(d3) - 4);
		SETW(d3, W(d3) - W(d4));
		SETW(d1, W(d3));
		SETW(d1, -W(d1));
	}
	/* .isAbove:
	 * Now...
	 * 'd0' contains Sonic's distance to the nearest object horizontal edge.
	 * 'd5' contains the absolute version of 'd0'.
	 * 'd3' contains Sonic's distance to the nearest object vertical edge.
	 * 'd1' contains the absolute version of 'd3'. */
	if (W(d5) > W(d1))
		goto SolidObject_TopBottom; /* Branch, if horizontal distance is greater than vertical distance. */

/* loc_19A6A: */
SolidObject_LeftRight:
	/* If Sonic is extremely close to the top or bottom, then branch.
	 * I guess the point of this is to let Sonic walk over objects that
	 * are barely poking out of the ground? */
	if (W(d1) <= 4)
		goto SolidObject_SideAir;

	if (W(d0) == 0)                 /* Where is Sonic? */
		goto SolidObject_AtEdge;    /* If at the object's edge, branch */
	if ((s16)W(d0) < 0)
		goto SolidObject_InsideRight; /* If in the right side of the object, branch */

	/* SolidObject_InsideLeft: */
	if ((s16)r16(a1 + x_vel) < 0)   /* Is Sonic moving left? */
		goto SolidObject_AtEdge;    /* If yes, branch */
	goto SolidObject_StopCharacter;

/* loc_19A7E: */
SolidObject_InsideRight:
	if ((s16)r16(a1 + x_vel) >= 0)  /* is Sonic moving right? */
		goto SolidObject_AtEdge;    /* if yes, branch */
/* loc_19A84: */
SolidObject_StopCharacter:
	w16(a1 + inertia, 0);
	w16(a1 + x_vel, 0);             /* stop Sonic moving */
/* loc_19A90: */
SolidObject_AtEdge:
	w16(a1 + x_pos, r16(a1 + x_pos) - W(d0)); /* correct Sonic's position */
	if (BTST_M(a1 + status, status_player_in_air)) /* is Sonic in the air? */
		goto SolidObject_SideAir;   /* if yes, branch */
	d4 = d6;
	SETB(d4, B(d4) + pushing_bit_delta); /* Character is pushing, not standing */
	BSET_M(a0 + status, d4);        /* make object be pushed */
	BSET_M(a1 + status, status_player_pushing); /* make Sonic push object */
	SETW(d4, W(d6));
	SETB(d4, B(d4) + (0x10 - p1_standing_bit + p1_touch_side_bit));
	d6 |= 1u << (d4 & 31); /* This sets bits 0 (Sonic) or 1 (Tails) of high word of d6 */
	d4 = 1; /* return side collision */
	return;

/* loc_19AB6: */
SolidObject_SideAir:
	/* bsr.s Solid_NotPushing */
	d4 = d6;
	SETB(d4, B(d4) + pushing_bit_delta);
	BCLR_M(a0 + status, d4);
	BCLR_M(a1 + status, status_player_pushing);
	d4 = 0;

	SETW(d4, W(d6));
	SETB(d4, B(d4) + (0x10 - p1_standing_bit + p1_touch_side_bit));
	d6 |= 1u << (d4 & 31); /* This sets bits 0 (Sonic) or 1 (Tails) of high word of d6 */
	d4 = 1; /* return side collision */
	return;

/* loc_19AC4: */
SolidObject_TestClearPush:
	d4 = d6;
	SETB(d4, B(d4) + pushing_bit_delta);
	if (!BTST_M(a0 + status, d4))   /* is Sonic pushing? */
		goto SolidObject_NoCollision; /* if not, branch */
	if (r8(a1 + anim) == AniIDSonAni_Roll)
		goto Solid_NotPushing;
	if (fix.solid_push_anim_override) {
		/* Prevent Sonic or Tails from entering their running animation when
		 * stood next to solid objects while charging a Spin Dash, dying, or
		 * drowning. One way to see this bug is by charging a Spin Dash while
		 * next to one of Mystic Cave Zone's crushing pillars. */
		if (r8(a1 + anim) == AniIDSonAni_Spindash)
			goto Solid_NotPushing;
		if (r8(a1 + anim) == AniIDSonAni_Death)
			goto Solid_NotPushing;
		if (r8(a1 + anim) == AniIDSonAni_Drown)
			goto Solid_NotPushing;
	}
	w16(a1 + anim, (AniIDSonAni_Walk << 8) | (AniIDSonAni_Run << 0)); /* use walking animation (and force it to restart) */
/* loc_19ADC: */
Solid_NotPushing:
	d4 = d6;
	SETB(d4, B(d4) + pushing_bit_delta);
	BCLR_M(a0 + status, d4);        /* clear pushing flag */
	BCLR_M(a1 + status, status_player_pushing); /* clear Sonic's pushing flag */
/* loc_19AEA: */
SolidObject_NoCollision:
	d4 = 0; /* return no collision */
	return;

/* loc_19AEE: */
SolidObject_TopBottom:
	if ((s16)W(d3) < 0)             /* is Sonic below the object? */
		goto SolidObject_InsideBottom; /* if yes, branch */

	/* SolidObject_InsideTop: */
	if (W(d3) < 0x10)               /* has Sonic landed on the object? */
		goto SolidObject_Landed;    /* if yes, branch */
	if (r8(a0 + id) != ObjID_LauncherSpring)
		goto SolidObject_TestClearPush;
	if (W(d3) < 0x14)               /* has Sonic landed on the object? */
		goto SolidObject_Landed;    /* if yes, branch */
	goto SolidObject_TestClearPush;

/* loc_19B06: */
SolidObject_InsideBottom:
	if (fix.solid_squash_uneven_ground) {
		/* Squash the player while on the ground and at angles within
		 * [$18, -$18]. We need the angle check or else touching the bottom of
		 * a solid object while going up a steep slope or wall would also
		 * squash the player. */
		if (!BTST_M(a1 + status, status_player_in_air)) {
			SETB(d4, r8(a1 + angle));
			SETB(d4, B(d4) + 0x18);
			if (B(d4) <= 0x30)
				goto SolidObject_Squash;
		}
		/* .inair: */
	}
	if (!fix.solid_squash_uneven_ground) {
		/* The player will only be squashed while standing still or on flat
		 * ground. In ARZ, the uneven terrain will make the falling pillar tips
		 * unable to squash the player, who can get pushed through the ground.
		 * We fix this by handling the player's ground state above. */
		if (r16(a1 + y_vel) == 0)   /* is Sonic moving vertically? */
			goto SolidObject_Squash; /* if not, branch */
	}
	if ((s16)r16(a1 + y_vel) >= 0)
		goto loc_19B1C;             /* if moving downwards, branch */
	if ((s16)W(d3) >= 0)            /* is Sonic above the object? */
		goto loc_19B1C;             /* if yes, branch (this will never be true) */
	if (!fix.solid_push_out_from_below) {
		/* This is in the wrong place: Sonic will not be pushed out of objects
		 * from above if he's not moving upwards against it!
		 * This is much more noticable when playing as Knuckles, as he'll be
		 * able to phase through objects when climbing up walls.
		 * 'Knuckles in Sonic 2' and 'Sonic 3 & Knuckles' tried to fix this,
		 * but didn't do it very well. */
		w16(a1 + y_pos, r16(a1 + y_pos) - W(d3)); /* Push Sonic out of the object. */
	}
	w16(a1 + y_vel, 0);             /* Stop Sonic from moving. */

loc_19B1C:
	if (fix.solid_push_out_from_below) {
		/* See above. */
		w16(a1 + y_pos, r16(a1 + y_pos) - W(d3)); /* Push Sonic out of the object. */
	}
	SETW(d4, W(d6));
	SETB(d4, B(d4) + (0x10 - p1_standing_bit + p1_touch_bottom_bit));
	d6 |= 1u << (d4 & 31); /* This sets bits 2 (Sonic) or 3 (Tails) of high word of d6 */
	d4 = (u32)-2; /* Return bottom collision. */
	return;

/* loc_19B28: */
SolidObject_Squash:
	if (!fix.solid_squash_uneven_ground) {
		/* This becomes redundant with the above squash-check fix. */
		if (BTST_M(a1 + status, status_player_in_air)) /* is Sonic in the air? */
			goto loc_19B1C;         /* if yes, branch */
	}
	/* mvabs.w d0,d4 */
	SETW(d4, W(d0));
	if ((s16)W(d4) < 0)
		SETW(d4, -W(d4));

	/* Hey, look: it's the two lines of code that the Taxman/Stealth
	 * remasters forgot to copy.
	 * If Sonic is near the left or right edge of the object, then don't
	 * kill him, instead just push him away horizontally. */
	if (W(d4) < 0x10)
		goto SolidObject_LeftRight;

	{
		u32 saved_a0 = a0;
		if (fix.killcharacter_dangling_a2) {
			/* a2 needs to be set here, otherwise KillCharacter
			 * will access a dangling pointer! */
			a2 = a0;
		}
		a0 = a1;
		KillCharacter();
		a0 = saved_a0; /* load 0bj address */
	}
	SETW(d4, W(d6));
	SETB(d4, B(d4) + (0x10 - p1_standing_bit + p1_touch_bottom_bit));
	d6 |= 1u << (d4 & 31); /* This sets bits 2 (Sonic) or 3 (Tails) of high word of d6 */
	d4 = (u32)-2; /* Return bottom collision. */
	return;

/* loc_19B56: */
SolidObject_Landed:
	SETW(d3, W(d3) - 4);
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d2, W(d1));
	SETW(d2, W(d2) + W(d2));
	SETW(d1, W(d1) + r16(a1 + x_pos));
	SETW(d1, W(d1) - r16(a0 + x_pos));
	if ((s16)W(d1) < 0)
		goto SolidObject_Miss;      /* if Sonic is right of object, branch */
	if (W(d1) >= W(d2))             /* is Sonic left of object? */
		goto SolidObject_Miss;      /* if yes, branch */
	if (fix.solid_landing_velocity_check) {
		/* The original code checks the player's velocity to prevent them from
		 * sticking to the top of the object when moving upward. This is fine,
		 * except that it makes it possible for HTZ's rising floor to go right
		 * through the player in a few places where a shallow slope meets a
		 * wall. To fix this, we skip the velocity check if the player's angle
		 * is within [$10, -$10]. */
		if (!BTST_M(a1 + status, status_player_in_air)) {
			SETB(d0, r8(a1 + angle));
			SETB(d0, B(d0) + 0x10);
			if (B(d0) <= 0x20)
				goto skip;
		}
		/* .inair: */
	}
	if ((s16)r16(a1 + y_vel) < 0)   /* is Sonic moving upwards? */
		goto SolidObject_Miss;      /* if yes, branch */
skip:
	w16(a1 + y_pos, r16(a1 + y_pos) - W(d3)); /* correct Sonic's position */
	w16(a1 + y_pos, r16(a1 + y_pos) - 1);
	RideObject_SetRide();
	SETW(d4, W(d6));
	SETB(d4, B(d4) + (0x10 - p1_standing_bit + p1_touch_top_bit));
	d6 |= 1u << (d4 & 31); /* This sets bits 4 (Sonic) or 5 (Tails) of high word of d6 */
	d4 = (u32)-1; /* return top collision */
	return;

/* loc_19B8E: */
SolidObject_Miss:
	d4 = 0; /* return no collision */
}

/* ===========================================================================
 * Subroutine to change Sonic's position with a platform
 * loc_19B92:
 * =========================================================================== */
static void loc_19BA2(void)
{
	if ((s8)r8(a1 + obj_control) < 0)
		return;
	if (r8(a1 + routine) >= 6)
		return;
	if (r16(Debug_placement_mode) != 0)
		return;
	d1 = 0;
	SETB(d1, r8(a1 + y_radius));
	SETW(d0, W(d0) - W(d1));
	w16(a1 + y_pos, W(d0));
	SETW(d2, W(d2) - r16(a0 + x_pos));
	w16(a1 + x_pos, r16(a1 + x_pos) - W(d2));
}

void MvSonicOnPtfm(void)
{
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - W(d3));
	loc_19BA2();
	/* (a couple lines of unused/leftover/dead code from Sonic 1 follow in
	 * the original, which use y_pos - 9 instead) */
}

static void loc_19BEC(void)
{
	SETB(d1, r8(a2 + EXT16(W(d0))));
	SETW(d1, EXT8(B(d1)));
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - W(d1));
	d1 = 0;
	SETB(d1, r8(a1 + y_radius));
	SETW(d0, W(d0) - W(d1));
	w16(a1 + y_pos, W(d0));
	SETW(d2, W(d2) - r16(a0 + x_pos));
	w16(a1 + x_pos, r16(a1 + x_pos) - W(d2));
}

/* loc_19BCC: */
void MvSonicOnSlope(void)
{
	if (!BTST_M(a1 + status, status_player_on_object))
		return;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	SETW(d0, W(d0) >> 1);
	if (BTST_M(a0 + render_flags, render_flags_x_flip)) {
		SETW(d0, ~W(d0));
		SETW(d0, W(d0) + W(d1));
	}
	loc_19BEC();
}

/* unused/dead code.
 * loc_19C0E: */
void MvSonicOnDoubleSlope(void)
{
	if (!BTST_M(a1 + status, status_player_on_object))
		return;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if (BTST_M(a0 + render_flags, render_flags_x_flip)) {
		SETW(d0, ~W(d0));
		SETW(d0, W(d0) + W(d1));
	}
	/* loc_19C2C: */
	SETW(d0, W(d0) & 0xFFFE);
	loc_19BEC();
}

/* ===========================================================================
 * Subroutine to collide Sonic/Tails with the top of a platform
 *
 * input variables:
 *  d1 = object width
 *  d3 = object height / 2
 *  d4 = object x-axis position
 *
 * address registers:
 *  a0 = the object to check collision with
 *  a1 = Sonic or Tails (set inside these subroutines)
 * loc_19C32:
 * =========================================================================== */
void PlatformObject(void)
{
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	u32 saved_d1 = d1, saved_d2 = d2, saved_d3 = d3, saved_d4 = d4;
	PlatformObject_SingleCharacter();
	d1 = saved_d1; d2 = saved_d2; d3 = saved_d3; d4 = saved_d4;
	a1 = Sidekick; /* a1=character */
	SETB(d6, B(d6) + 1);
	PlatformObject_SingleCharacter();
}

/* loc_19C48: */
void PlatformObject_SingleCharacter(void)
{
	if (!BTST_M(a0 + status, d6)) {
		PlatformObject_cont();
		return;
	}
	SETW(d2, W(d1));
	SETW(d2, W(d2) + W(d2));
	if (!BTST_M(a1 + status, status_player_in_air)) {
		SETW(d0, r16(a1 + x_pos));
		SETW(d0, W(d0) - r16(a0 + x_pos));
		SETW(d0, W(d0) + W(d1));
		if ((s16)W(d0) >= 0 && W(d0) < W(d2))
			goto loc_19C80;
	}

	BCLR_M(a1 + status, status_player_on_object);
	BSET_M(a1 + status, status_player_in_air);
	BCLR_M(a0 + status, d6);
	d4 = 0;
	return;

loc_19C80:
	SETW(d2, W(d4));
	MvSonicOnPtfm();
	d4 = 0;
}

/* ===========================================================================
 * Subroutine to collide Sonic/Tails with the top of a sloped platform like a
 * seesaw
 *
 * input variables:
 *  d1 = object width
 *  d3 = object height
 *  d4 = object x-axis position
 *
 * address registers:
 *  a0 = the object to check collision with
 *  a1 = Sonic or Tails (set inside these subroutines)
 *  a2 = height data for slope
 * loc_19C8A: SlopeObject:
 * =========================================================================== */
void SlopedPlatform(void)
{
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	u32 saved_d1 = d1, saved_d2 = d2, saved_d3 = d3, saved_d4 = d4;
	SlopedPlatform_SingleCharacter();
	d1 = saved_d1; d2 = saved_d2; d3 = saved_d3; d4 = saved_d4;
	a1 = Sidekick; /* a1=character */
	SETB(d6, B(d6) + 1);
	SlopedPlatform_SingleCharacter();
}

/* loc_19CA0: */
void SlopedPlatform_SingleCharacter(void)
{
	if (!BTST_M(a0 + status, d6)) {
		SlopedPlatform_cont();
		return;
	}
	SETW(d2, W(d1));
	SETW(d2, W(d2) + W(d2));
	if (BTST_M(a1 + status, status_player_in_air))
		goto loc_19CC4;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0)
		goto loc_19CC4;
	if (W(d0) < W(d2))
		goto loc_19CD8;

loc_19CC4:
	BCLR_M(a1 + status, status_player_on_object);
	BSET_M(a1 + status, status_player_in_air);
	BCLR_M(a0 + status, d6);
	d4 = 0;
	return;

loc_19CD8:
	SETW(d2, W(d4));
	MvSonicOnSlope();
	d4 = 0;
}

/* ===========================================================================
 * Identical to PlatformObject.
 * loc_19CE2:
 * =========================================================================== */
static void loc_19CF8(void)
{
	if (!BTST_M(a0 + status, d6)) {
		PlatformObject2_cont();
		return;
	}
	SETW(d2, W(d1));
	SETW(d2, W(d2) + W(d2));
	if (BTST_M(a1 + status, status_player_in_air))
		goto loc_19D1C;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0)
		goto loc_19D1C;
	if (W(d0) < W(d2))
		goto loc_19D30;

loc_19D1C:
	BCLR_M(a1 + status, status_player_on_object);
	BSET_M(a1 + status, status_player_in_air);
	BCLR_M(a0 + status, d6);
	d4 = 0;
	return;

loc_19D30:
	SETW(d2, W(d4));
	MvSonicOnPtfm();
	d4 = 0;
}

void PlatformObject2(void)
{
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	u32 saved_d1 = d1, saved_d2 = d2, saved_d3 = d3, saved_d4 = d4;
	loc_19CF8();
	d1 = saved_d1; d2 = saved_d2; d3 = saved_d3; d4 = saved_d4;
	a1 = Sidekick; /* a1=character */
	SETB(d6, B(d6) + 1);
	loc_19CF8();
}

/* ===========================================================================
 * Almost identical to PlatformObject, except that this function does nothing
 * if the character is already standing on a platform. Used only by the
 * elevators in CNZ.
 * loc_19D3A:
 * =========================================================================== */
static void loc_19D50(void)
{
	if (BTST_M(a0 + status, d6))
		goto loc_19D62;
	if (BTST_M(a1 + status, status_player_on_object))
		goto loc_19D8E;
	PlatformObject_cont();
	return;

loc_19D62:
	SETW(d2, W(d1));
	SETW(d2, W(d2) + W(d2));
	if (BTST_M(a1 + status, status_player_in_air))
		goto loc_19D7E;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0)
		goto loc_19D7E;
	if (W(d0) < W(d2))
		goto loc_19D92;

loc_19D7E:
	BCLR_M(a1 + status, status_player_on_object);
	BSET_M(a1 + status, status_player_in_air);
	BCLR_M(a0 + status, d6);

loc_19D8E:
	d4 = 0;
	return;

loc_19D92:
	SETW(d2, W(d4));
	MvSonicOnPtfm();
	d4 = 0;
}

void PlatformObjectD5(void)
{
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	u32 saved_d1 = d1, saved_d2 = d2, saved_d3 = d3, saved_d4 = d4;
	loc_19D50();
	d1 = saved_d1; d2 = saved_d2; d3 = saved_d3; d4 = saved_d4;
	a1 = Sidekick; /* a1=character */
	SETB(d6, B(d6) + 1);
	loc_19D50();
}

/* The velocity test that starts every "_cont" routine below: true when the
 * character is moving upwards and so cannot land. With the fix, a character
 * on the ground at an angle within [$10, -$10] is never refused.
 * (See fixes under SolidObject_Landed and PlatformObject_cont.) */
static bool Platform_MovingUp(void)
{
	if (fix.solid_landing_velocity_check) {
		if (!BTST_M(a1 + status, status_player_in_air)) {
			SETB(d0, r8(a1 + angle));
			SETB(d0, B(d0) + 0x10);
			if (B(d0) <= 0x20)
				return false; /* .skip */
		}
		/* .inair: */
	}
	return (s16)r16(a1 + y_vel) < 0;
}

static void loc_19DD8(void)
{
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - W(d3));
	PlatformObject_ChkYRange();
}

/* ===========================================================================
 * Used only by EHZ/HPZ log bridges. Very similar to PlatformObject_cont, but
 * d2 already has the full width of the log.
 * loc_19D9C:
 * =========================================================================== */
void PlatformObject11_cont(void)
{
	if (Platform_MovingUp())
		return;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0)
		return;
	if (W(d0) >= W(d2))
		return;
	loc_19DD8();
}

/* loc_19DBA: */
void PlatformObject_cont(void)
{
	/* See fix under SolidObject_Landed.
	 * Strictly speaking, this fix isn't needed for any platform objects,
	 * but it's still applied for the sake of consistency. The angle check
	 * is necessary to account for platforms that might be placed at the
	 * top of a quarter pipe. Without it, platforms would "catch" players
	 * going up the slope/wall and passing through from below. */
	if (Platform_MovingUp())
		return;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0)
		return;
	SETW(d1, W(d1) + W(d1));
	if (W(d0) >= W(d1))
		return;
	loc_19DD8();
}

/* loc_19DDE: */
void PlatformObject_ChkYRange(void)
{
	SETW(d2, r16(a1 + y_pos));
	SETB(d1, r8(a1 + y_radius));
	SETW(d1, EXT8(B(d1)));
	SETW(d1, W(d1) + W(d2));
	SETW(d1, W(d1) + 4);
	{
		bool higher = W(d0) > W(d1); /* bhi after the subtraction: no borrow and not zero */
		SETW(d0, W(d0) - W(d1));
		if (higher)
			return;
	}
	if (W(d0) < (u16)-0x10)
		return;
	if ((s8)r8(a1 + obj_control) < 0)
		return;
	if (r8(a1 + routine) >= 6)
		return;
	SETW(d2, W(d2) + W(d0));
	SETW(d2, W(d2) + 3);
	w16(a1 + y_pos, W(d2));
	RideObject_SetRide();
}

/* loc_19E14: */
void RideObject_SetRide(void)
{
	if (BTST_M(a1 + status, status_player_on_object)) {
		d0 = 0;
		SETB(d0, r8(a1 + interact));
		SETW(d0, W(d0) << object_size_bits);
		d0 += Object_RAM;
		a3 = d0; /* a3=object */
		BCLR_M(a3 + status, d6);
	}

	/* loc_19E30: */
	SETW(d0, a0);
	SETW(d0, W(d0) - (u16)Object_RAM);
	SETW(d0, W(d0) >> object_size_bits);
	SETW(d0, W(d0) & 0x7F);
	w8(a1 + interact, B(d0));
	w8(a1 + angle, 0);
	w16(a1 + y_vel, 0);
	w16(a1 + inertia, r16(a1 + x_vel));
	if (BTST_M(a1 + status, status_player_in_air)) {
		u32 saved_a0 = a0;
		a0 = a1;
		SETW(d1, a0);
		SETW(d1, W(d1) - (u16)Object_RAM);
		if (W(d1) == 0 && r16(Player_mode) != 2)
			Sonic_ResetOnFloor_Part2();
		else
			Tails_ResetOnFloor_Part2(); /* loc_19E76 */
		a0 = saved_a0; /* a0=character */
	}

	/* loc_19E7E: */
	BSET_M(a1 + status, status_player_on_object);
	BCLR_M(a1 + status, status_player_in_air);
	BSET_M(a0 + status, d6);
}

/* loc_19E90: */
void SlopedPlatform_cont(void)
{
	if (Platform_MovingUp())
		return;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0)
		return;
	SETW(d1, W(d1) + W(d1));
	if (W(d0) >= W(d1))
		return;
	if (BTST_M(a0 + render_flags, render_flags_x_flip)) {
		SETW(d0, ~W(d0));
		SETW(d0, W(d0) + W(d1));
	}
	/* loc_19EB6: */
	SETW(d0, W(d0) >> 1);
	SETB(d3, r8(a2 + EXT16(W(d0))));
	SETW(d3, EXT8(B(d3)));
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - W(d3));
	PlatformObject_ChkYRange();
}

/* Basically identical to PlatformObject_cont
 * loc_19EC8: */
void PlatformObject2_cont(void)
{
	if (Platform_MovingUp())
		return;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0)
		return;
	SETW(d1, W(d1) + W(d1));
	if (W(d0) >= W(d1))
		return;
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - W(d3));
	PlatformObject_ChkYRange();
}

/* ===========================================================================
 * If a character is being dragged through terrain by this object, drop the
 * character on terrain instead.
 * loc_19EF0:
 * =========================================================================== */
void DropOnFloor(void)
{
	a1 = MainCharacter; /* a1=character */
	if (BTST_M(a0 + status, p1_standing_bit)) {
		ChkFloorEdge2();
		if ((s16)W(d1) <= 0) {
			/* loc_19F08: */
			a1 = MainCharacter; /* a1=character */
			BCLR_M(a1 + status, status_player_on_object);
			BSET_M(a1 + status, status_player_in_air);
			BCLR_M(a0 + status, p1_standing_bit);
		}
	}

	/* loc_19F1E: */
	a1 = Sidekick; /* a1=character */
	if (BTST_M(a0 + status, p2_standing_bit)) {
		ChkFloorEdge2();
		if ((s16)W(d1) <= 0) {
			/* loc_19F36: */
			a1 = Sidekick; /* a1=character */
			BCLR_M(a1 + status, status_player_on_object);
			BSET_M(a1 + status, status_player_in_air);
			BCLR_M(a0 + status, p2_standing_bit);
		}
	}

	/* loc_19F4C: */
	d4 = 0;
}

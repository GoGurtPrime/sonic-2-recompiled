/*
 * Collision with the level: finding the floor, walls and ceiling around a
 * position, and keeping a player stuck to the ground he walks on.
 * s2.asm: AnglePos (loc_1E234) .. ObjCheckLeftWallDist.
 * (ConvertCollisionArray, which sits in the middle of this block in the
 * original, is in level_load.c.)
 */
#include "s2.h"

static void Sonic_Angle(void);
static void Sonic_WalkVertR(void);
static void Sonic_WalkCeiling(void);
static void Sonic_WalkVertL(void);
static void Find_Tile(void);
static void loc_1ECC6(void);
static void loc_1ECFE(void);

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* btst dN,d4 with the bit number in a register */
#define BTST_D5_D4() ((d4 >> (d5 & 31)) & 1)

/* move.l #Primary_Collision,(Collision_addr).w, or the secondary one,
 * depending on the object's top solid bit */
static void SelectCollision(u32 object)
{
	w32(Collision_addr, Primary_Collision);
	if (r8(object + top_solid_bit) != 0xC)
		w32(Collision_addr, Secondary_Collision);
}

/* ---------------------------------------------------------------------------
 * Subroutine to change Sonic's angle & position as he walks along the floor
 * ---------------------------------------------------------------------------
 * loc_1E234: Sonic_AnglePos: */
void AnglePos(void)
{
	u16 saved_d1;

	SelectCollision(a0);
	SETB(d5, r8(a0 + top_solid_bit));
	if (r8(a0 + status) & (1 << status_player_on_object)) { /* branch if Sonic isn't on a platform */
		d0 = 0;
		w8(Primary_Angle, B(d0)); /* clear angle hotspots */
		w8(Secondary_Angle, B(d0));
		return;
	}
	d0 = 3;
	w8(Primary_Angle, B(d0));
	w8(Secondary_Angle, B(d0));
	SETB(d0, r8(a0 + angle)); /* get last angle */
	SETB(d0, B(d0) + 0x20);
	if ((s8)B(d0) >= 0)
		goto loc_1E286;       /* branch if angle is (generally) flat or left vertical */
	SETB(d0, r8(a0 + angle));
	if ((s8)B(d0) < 0)        /* branch if angle is between $60 and $7F */
		SETB(d0, B(d0) - 1);  /* subtract 1 if $80-$DF */
	SETB(d0, B(d0) + 0x20);   /* d0 = angle + ($1F or $20) */
	goto loc_1E292;

loc_1E286:
	SETB(d0, r8(a0 + angle));
	if ((s8)B(d0) < 0)        /* branch if angle is between 0 and $60 */
		SETB(d0, B(d0) + 1);  /* add 1 if $E0-$FF */
/* loc_1E28E: */
	SETB(d0, B(d0) + 0x1F);   /* d0 = angle + ($1F or $20) */

loc_1E292:
	SETB(d0, B(d0) & 0xC0);   /* read only bits 6-7 of angle */
	if (B(d0) == 0x40) {
		Sonic_WalkVertL();    /* branch if on left vertical */
		return;
	}
	if (B(d0) == 0x80) {
		Sonic_WalkCeiling();  /* branch if on ceiling */
		return;
	}
	if (B(d0) == 0xC0) {
		Sonic_WalkVertR();    /* branch if on right vertical */
		return;
	}
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) + W(d0)); /* d2 = y pos of bottom edge of Sonic */
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) + W(d0)); /* d3 = x pos of right edge of Sonic */
	a4 = Primary_Angle;      /* write angle here */
	a3 = 0x10;               /* tile height */
	SETW(d6, 0);
	FindFloor();
	saved_d1 = W(d1);        /* save d1 (distance to floor) to stack */
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) + W(d0)); /* d2 = y pos of bottom edge of Sonic */
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d0, -W(d0));
	SETW(d3, W(d3) + W(d0)); /* d3 = x pos of left edge of Sonic */
	a4 = Secondary_Angle;    /* write angle here */
	a3 = 0x10;               /* tile height */
	SETW(d6, 0);
	FindFloor();             /* d1 = distance to floor left side */
	SETW(d0, saved_d1);      /* d0 = distance to floor right side */
	Sonic_Angle();           /* update angle */
	if (W(d1) == 0)
		return;              /* branch if Sonic is 0px from floor */
	if ((s16)W(d1) >= 0)
		goto loc_1E31E;      /* branch if Sonic is above floor */
	if ((s16)W(d1) < -0xE)
		return;              /* branch if Sonic is > 14px below floor */
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1)); /* align to floor */
/* return_1E31C: */
	return;

loc_1E31E:
	SETB(d0, r8(a0 + x_vel)); /* mvabs.b x_vel(a0),d0 */
	if ((s8)B(d0) < 0)
		SETB(d0, -B(d0));
	SETB(d0, B(d0) + 4);
	if (B(d0) >= 0xE)
		SETB(d0, 0xE);
	if ((s8)B(d1) > (s8)B(d0))
		goto loc_1E33C;
loc_1E336:
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1)); /* align to floor */
	return;

loc_1E33C:
	if (r8(a0 + stick_to_convex) != 0)
		goto loc_1E336; /* branch if Sonic is on a spinning disk (unused) */
	w8(a0 + status, r8(a0 + status) | 1 << status_player_in_air);
	w8(a0 + status, r8(a0 + status) & ~(1 << status_player_pushing));
	w8(a0 + prev_anim, AniIDSonAni_Run); /* Force character's animation to restart */
}

/* ---------------------------------------------------------------------------
 * Subroutine to change Sonic's angle as he walks along the floor
 * ---------------------------------------------------------------------------
 * loc_1E356: */
static void Sonic_Angle(void)
{
	SETB(d2, r8(Secondary_Angle)); /* use left side angle */
	if ((s16)W(d1) > (s16)W(d0)) { /* branch if floor is nearer on left side */
		SETB(d2, r8(Primary_Angle)); /* use right side angle */
		SETW(d1, W(d0));             /* use distance of right side */
	}
	if (d2 & 1)
		goto loc_1E380; /* branch if bit 0 of angle is set */
	SETB(d0, B(d2));
	SETB(d0, B(d0) - r8(a0 + angle));
	if ((s8)B(d0) < 0)
		SETB(d0, -B(d0));
	if (B(d0) >= 0x20)
		goto loc_1E380;
	w8(a0 + angle, B(d2)); /* update angle */
	return;

loc_1E380:
	SETB(d2, r8(a0 + angle));
	SETB(d2, B(d2) + 0x20);
	SETB(d2, B(d2) & 0xC0); /* snap to nearest 90 degree angle */
	w8(a0 + angle, B(d2));  /* update angle */
}

/* ---------------------------------------------------------------------------
 * Subroutine allowing Sonic to walk up a vertical slope/wall to his right
 * ---------------------------------------------------------------------------
 * loc_1E392: */
static void Sonic_WalkVertR(void)
{
	u16 saved_d1;

	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d0, -W(d0));
	SETW(d2, W(d2) + W(d0)); /* d2 = y pos of upper edge of Sonic (i.e. his front or back) */
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) + W(d0)); /* d3 = x pos of bottom edge of Sonic (i.e. his feet) */
	a4 = Primary_Angle;      /* write angle here */
	a3 = 0x10;               /* tile width */
	SETW(d6, 0);
	FindWall();
	saved_d1 = W(d1);        /* save d1 (distance to wall) to stack */
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) + W(d0)); /* d2 = y pos of lower edge of Sonic (i.e. his front or back) */
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) + W(d0));
	a4 = Secondary_Angle;    /* write angle here */
	a3 = 0x10;               /* tile width */
	SETW(d6, 0);
	FindWall();              /* d1 = distance to wall lower side */
	SETW(d0, saved_d1);      /* d0 = distance to wall upper side */
	Sonic_Angle();           /* update angle */
	if (W(d1) == 0)
		return;              /* branch if Sonic is 0px from wall */
	if ((s16)W(d1) >= 0)
		goto loc_1E402;      /* branch if Sonic is outside wall */
	if ((s16)W(d1) < -0xE)
		return;              /* branch if Sonic is > 14px inside wall */
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d1)); /* align to wall */
/* return_1E400: */
	return;

loc_1E402:
	SETB(d0, r8(a0 + y_vel)); /* mvabs.b y_vel(a0),d0 */
	if ((s8)B(d0) < 0)
		SETB(d0, -B(d0));
	SETB(d0, B(d0) + 4);
	if (B(d0) >= 0xE)
		SETB(d0, 0xE);
	if ((s8)B(d1) > (s8)B(d0))
		goto loc_1E420;
loc_1E41A:
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d1));
	return;

loc_1E420:
	if (r8(a0 + stick_to_convex) != 0)
		goto loc_1E41A; /* branch if Sonic is on a spinning disk (unused) */
	w8(a0 + status, r8(a0 + status) | 1 << status_player_in_air);
	w8(a0 + status, r8(a0 + status) & ~(1 << status_player_pushing));
	w8(a0 + prev_anim, AniIDSonAni_Run); /* Force character's animation to restart */
}

/* loc_1E43A */
static void Sonic_WalkCeiling(void)
{
	u16 saved_d1;

	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) - W(d0)); /* d2 = y pos of top edge of Sonic (i.e. his feet) */
	SETW(d2, W(d2) ^ 0xF);   /* add some amount */
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) + W(d0)); /* d3 = x pos of right edge of Sonic */
	a4 = Primary_Angle;      /* write angle here */
	a3 = (u32)-0x10;         /* tile height */
	SETW(d6, 0x800);         /* yflip tile */
	FindFloor();
	saved_d1 = W(d1);        /* save d1 (distance to ceiling) to stack */
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) - W(d0)); /* d2 = y pos of top edge of Sonic (i.e. his feet) */
	SETW(d2, W(d2) ^ 0xF);
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) - W(d0)); /* d3 = x pos of left edge of Sonic */
	a4 = Secondary_Angle;    /* write angle here */
	a3 = (u32)-0x10;         /* tile height */
	SETW(d6, 0x800);         /* yflip tile */
	FindFloor();             /* d1 = distance to ceiling left side */
	SETW(d0, saved_d1);      /* d0 = distance to ceiling right side */
	Sonic_Angle();           /* update angle */
	if (W(d1) == 0)
		return;              /* branch if Sonic is 0px from ceiling */
	if ((s16)W(d1) >= 0)
		goto loc_1E4B0;      /* branch if Sonic is below ceiling */
	if ((s16)W(d1) < -0xE)
		return;              /* branch if Sonic is > 14px inside ceiling */
	w16(a0 + y_pos, r16(a0 + y_pos) - W(d1)); /* align to ceiling */
/* return_1E4AE: */
	return;

loc_1E4B0:
	SETB(d0, r8(a0 + x_vel)); /* mvabs.b x_vel(a0),d0 */
	if ((s8)B(d0) < 0)
		SETB(d0, -B(d0));
	SETB(d0, B(d0) + 4);
	if (B(d0) >= 0xE)
		SETB(d0, 0xE);
	if ((s8)B(d1) > (s8)B(d0))
		goto loc_1E4CE;
loc_1E4C8:
	w16(a0 + y_pos, r16(a0 + y_pos) - W(d1)); /* align to ceiling */
	return;

loc_1E4CE:
	if (r8(a0 + stick_to_convex) != 0)
		goto loc_1E4C8; /* branch if Sonic is on a spinning disk (unused) */
	w8(a0 + status, r8(a0 + status) | 1 << status_player_in_air);
	w8(a0 + status, r8(a0 + status) & ~(1 << status_player_pushing));
	w8(a0 + prev_anim, AniIDSonAni_Run); /* Force character's animation to restart */
}

/* loc_1E4E8 */
static void Sonic_WalkVertL(void)
{
	u16 saved_d1;

	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) - W(d0)); /* d2 = y pos of upper edge of Sonic (i.e. his front or back) */
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) - W(d0)); /* d3 = x pos of bottom edge of Sonic (i.e. his feet) */
	SETW(d3, W(d3) ^ 0xF);   /* add some amount */
	a4 = Primary_Angle;      /* write angle here */
	a3 = (u32)-0x10;         /* tile width */
	SETW(d6, 0x400);         /* xflip tile */
	FindWall();
	saved_d1 = W(d1);        /* save d1 (distance to wall) to stack */
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) + W(d0)); /* d2 = y pos of lower edge of Sonic (i.e. his front or back) */
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) - W(d0)); /* d3 = x pos of bottom edge of Sonic (i.e. his feet) */
	SETW(d3, W(d3) ^ 0xF);
	a4 = Secondary_Angle;    /* write angle here */
	a3 = (u32)-0x10;         /* tile width */
	SETW(d6, 0x400);         /* xflip tile */
	FindWall();              /* d1 = distance to wall lower side */
	SETW(d0, saved_d1);      /* d0 = distance to wall upper side */
	Sonic_Angle();           /* update angle */
	if (W(d1) == 0)
		return;              /* branch if Sonic is 0px from wall */
	if ((s16)W(d1) >= 0)
		goto loc_1E55E;      /* branch if Sonic is outside wall */
	if ((s16)W(d1) < -0xE)
		return;              /* branch if Sonic is > 14px inside wall */
	w16(a0 + x_pos, r16(a0 + x_pos) - W(d1)); /* align to wall */
/* return_1E55C: */
	return;

loc_1E55E:
	SETB(d0, r8(a0 + y_vel)); /* mvabs.b y_vel(a0),d0 */
	if ((s8)B(d0) < 0)
		SETB(d0, -B(d0));
	SETB(d0, B(d0) + 4);
	if (B(d0) >= 0xE)
		SETB(d0, 0xE);
	if ((s8)B(d1) > (s8)B(d0))
		goto loc_1E57C;
loc_1E576:
	w16(a0 + x_pos, r16(a0 + x_pos) - W(d1)); /* align to wall */
	return;

loc_1E57C:
	if (r8(a0 + stick_to_convex) != 0)
		goto loc_1E576; /* branch if Sonic is on a spinning disk (unused) */
	w8(a0 + status, r8(a0 + status) | 1 << status_player_in_air);
	w8(a0 + status, r8(a0 + status) & ~(1 << status_player_pushing));
	w8(a0 + prev_anim, AniIDSonAni_Run); /* Force character's animation to restart */
}

/* ---------------------------------------------------------------------------
 * Subroutine to find which tile is in the specified location
 * d2 = y_pos
 * d3 = x_pos
 * returns relevant block ID in (a1)
 * a1 is pointer to block in chunk table
 * ---------------------------------------------------------------------------
 * loc_1E596: Floor_ChkTile: */
static void Find_Tile(void)
{
	SETW(d0, W(d2));         /* y_pos */
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) & 0xF00); /* rounded 2*y_pos */
	SETW(d1, W(d3));         /* x_pos */
	SETW(d1, W(d1) >> 3);
	SETW(d4, W(d1));
	SETW(d1, W(d1) >> 4);    /* x_pos/128 = x_of_chunk */
	SETW(d1, W(d1) & 0x7F);
	SETW(d0, W(d0) + W(d1)); /* d0 is relevant chunk ID now */
	d1 = 0xFFFF0000;         /* moveq #-1,d1 / clr.w d1: d1 is now $FFFF0000 = Chunk_Table */
	a1 = Level_Layout;
	SETB(d1, r8(a1 + EXT16(W(d0)))); /* move 128*128 chunk ID to d1 */
	SETW(d1, W(d1) + W(d1));
	/* precalculated values for Find_Tile
	 * (Sonic 1 calculated it every time instead of using a table) */
	SETW(d1, r16(word_1E5D0 + EXT16(W(d1))));
	SETW(d0, W(d2));         /* y_pos */
	SETW(d0, W(d0) & 0x70);
	SETW(d1, W(d1) + W(d0));
	SETW(d4, W(d4) & 0xE);   /* x_pos/8 */
	SETW(d1, W(d1) + W(d4));
	a1 = d1;                 /* address of block ID */
}

/* ---------------------------------------------------------------------------
 * Scans vertically for up to 2 16x16 blocks to find solid ground or ceiling.
 * d2 = y_pos
 * d3 = x_pos
 * d5 = ($c,$d) or ($e,$f) - solidity type bit (L/R/B or top)
 * d6 = $0000 for no flip, $0800 for vertical flip
 * a3 = delta-y for next location to check if current one is empty
 * a4 = pointer to angle buffer
 * returns relevant block ID in (a1)
 * returns distance in d1
 * returns angle in (a4)
 * ---------------------------------------------------------------------------
 * loc_1E7D0: */
void FindFloor(void)
{
	Find_Tile();
	SETW(d0, r16(a1));
	SETW(d4, W(d0));
	SETW(d0, W(d0) & 0x3FF);
	if (W(d0) == 0)
		goto loc_1E7E2;
	if (BTST_D5_D4())
		goto loc_1E7F0;

loc_1E7E2:
	SETW(d2, W(d2) + W(a3));
	FindFloor2();
	SETW(d2, W(d2) - W(a3));
	SETW(d1, W(d1) + 0x10);
	return;

loc_1E7F0: /* block has some solidity */
	a2 = r32(Collision_addr);        /* pointer to collision data, i.e. blockID -> collisionID array */
	SETB(d0, r8(a2 + EXT16(W(d0)))); /* get collisionID */
	SETW(d0, W(d0) & 0xFF);
	if (W(d0) == 0)
		goto loc_1E7E2;
	a2 = ColCurveMap;
	w8(a4, r8(a2 + EXT16(W(d0))));   /* get angle from AngleMap --> (a4) */
	SETW(d0, W(d0) << 4);
	SETW(d1, W(d3));                 /* x_pos */
	if (d4 & (1 << 0xA)) {           /* adv.blockID in d4 - X flipping */
		SETW(d1, ~W(d1));
		w8(a4, -r8(a4));
	}
	if (d4 & (1 << 0xB)) {           /* Y flipping */
		w8(a4, r8(a4) + 0x40);
		w8(a4, -r8(a4));
		w8(a4, r8(a4) - 0x40);
	}
	SETW(d1, W(d1) & 0xF);           /* x_pos (mod 16) */
	SETW(d1, W(d1) + W(d0));         /* d0 = 16*blockID -> offset in ColArrayVertical to look up */
	a2 = ColArrayVertical;
	SETB(d0, r8(a2 + EXT16(W(d1)))); /* heigth from ColArrayVertical */
	SETW(d0, EXT8(B(d0)));
	SETW(d4, W(d4) ^ W(d6));
	if (d4 & (1 << 0xB))             /* Y flipping */
		SETW(d0, -W(d0));
	if (W(d0) == 0)
		goto loc_1E7E2;              /* no collision */
	if ((s16)W(d0) < 0)
		goto loc_1E85E;
	if (B(d0) == 0x10)
		goto loc_1E86A;
	SETW(d1, W(d2));
	SETW(d1, W(d1) & 0xF);
	SETW(d0, W(d0) + W(d1));
	SETW(d1, 0xF);
	SETW(d1, W(d1) - W(d0));
	return;

loc_1E85E:
	SETW(d1, W(d2));
	SETW(d1, W(d1) & 0xF);
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) >= 0)
		goto loc_1E7E2;

loc_1E86A:
	SETW(d2, W(d2) - W(a3));
	FindFloor2();
	SETW(d2, W(d2) + W(a3));
	SETW(d1, W(d1) - 0x10);
}

/* ---------------------------------------------------------------------------
 * Checks a 16x16 block to find solid ground or ceiling.
 * d2 = y_pos
 * d3 = x_pos
 * d5 = ($c,$d) or ($e,$f) - solidity type bit (L/R/B or top)
 * d6 = $0000 for no flip, $0800 for vertical flip
 * a4 = pointer to angle buffer
 * returns relevant block ID in (a1)
 * returns distance in d1
 * returns angle in (a4)
 * ---------------------------------------------------------------------------
 * loc_1E878: */
void FindFloor2(void)
{
	Find_Tile();
	SETW(d0, r16(a1));
	SETW(d4, W(d0));
	SETW(d0, W(d0) & 0x3FF);
	if (W(d0) == 0)
		goto loc_1E88A;
	if (BTST_D5_D4())
		goto loc_1E898;

loc_1E88A:
	SETW(d1, 0xF);
	SETW(d0, W(d2));
	SETW(d0, W(d0) & 0xF);
	SETW(d1, W(d1) - W(d0));
	return;

loc_1E898:
	a2 = r32(Collision_addr);
	SETB(d0, r8(a2 + EXT16(W(d0))));
	SETW(d0, W(d0) & 0xFF);
	if (W(d0) == 0)
		goto loc_1E88A;
	a2 = ColCurveMap;
	w8(a4, r8(a2 + EXT16(W(d0))));
	SETW(d0, W(d0) << 4);
	SETW(d1, W(d3));
	if (d4 & (1 << 0xA)) {
		SETW(d1, ~W(d1));
		w8(a4, -r8(a4));
	}
	if (d4 & (1 << 0xB)) {
		w8(a4, r8(a4) + 0x40);
		w8(a4, -r8(a4));
		w8(a4, r8(a4) - 0x40);
	}
	SETW(d1, W(d1) & 0xF);
	SETW(d1, W(d1) + W(d0));
	a2 = ColArrayVertical;
	SETB(d0, r8(a2 + EXT16(W(d1))));
	SETW(d0, EXT8(B(d0)));
	SETW(d4, W(d4) ^ W(d6));
	if (d4 & (1 << 0xB))
		SETW(d0, -W(d0));
	if (W(d0) == 0)
		goto loc_1E88A;
	if ((s16)W(d0) < 0)
		goto loc_1E900;
	SETW(d1, W(d2));
	SETW(d1, W(d1) & 0xF);
	SETW(d0, W(d0) + W(d1));
	SETW(d1, 0xF);
	SETW(d1, W(d1) - W(d0));
	return;

loc_1E900:
	SETW(d1, W(d2));
	SETW(d1, W(d1) & 0xF);
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) >= 0)
		goto loc_1E88A;
	SETW(d1, ~W(d1));
}

/* ---------------------------------------------------------------------------
 * Checks a 16x16 block to find solid ground or ceiling. May check an additional
 * 16x16 block up for ceilings.
 * d2 = y_pos
 * d3 = x_pos
 * d5 = ($c,$d) or ($e,$f) - solidity type bit (L/R/B or top)
 * d6 = $0000 for no flip, $0800 for vertical flip
 * a4 = pointer to angle buffer
 * returns relevant block ID in (a1)
 * returns distance in d1
 * returns angle in (a4)
 * ---------------------------------------------------------------------------
 * loc_1E910: Obj_CheckInFloor: */
void Ring_FindFloor(void)
{
	Find_Tile();
	SETW(d0, r16(a1));
	SETW(d4, W(d0));
	SETW(d0, W(d0) & 0x3FF);
	if (W(d0) == 0)
		goto loc_1E922;
	if (BTST_D5_D4())
		goto loc_1E928;

loc_1E922:
	SETW(d1, 0x10);
	return;

loc_1E928:
	a2 = r32(Collision_addr);
	SETB(d0, r8(a2 + EXT16(W(d0))));
	SETW(d0, W(d0) & 0xFF);
	if (W(d0) == 0)
		goto loc_1E922;
	a2 = ColCurveMap;
	w8(a4, r8(a2 + EXT16(W(d0))));
	SETW(d0, W(d0) << 4);
	SETW(d1, W(d3));
	if (d4 & (1 << 0xA)) {
		SETW(d1, ~W(d1));
		w8(a4, -r8(a4));
	}
	if (d4 & (1 << 0xB)) {
		w8(a4, r8(a4) + 0x40);
		w8(a4, -r8(a4));
		w8(a4, r8(a4) - 0x40);
	}
	SETW(d1, W(d1) & 0xF);
	SETW(d1, W(d1) + W(d0));
	a2 = ColArrayVertical;
	SETB(d0, r8(a2 + EXT16(W(d1))));
	SETW(d0, EXT8(B(d0)));
	SETW(d4, W(d4) ^ W(d6));
	if (d4 & (1 << 0xB))
		SETW(d0, -W(d0));
	if (W(d0) == 0)
		goto loc_1E922;
	if ((s16)W(d0) < 0)
		goto loc_1E996;
	if (B(d0) == 0x10)
		goto loc_1E9A2;
	SETW(d1, W(d2));
	SETW(d1, W(d1) & 0xF);
	SETW(d0, W(d0) + W(d1));
	SETW(d1, 0xF);
	SETW(d1, W(d1) - W(d0));
	return;

loc_1E996:
	SETW(d1, W(d2));
	SETW(d1, W(d1) & 0xF);
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) >= 0)
		goto loc_1E922;

loc_1E9A2:
	SETW(d2, W(d2) - W(a3));
	FindFloor2();
	SETW(d2, W(d2) + W(a3));
	SETW(d1, W(d1) - 0x10);
}

/* ---------------------------------------------------------------------------
 * Scans horizontally for up to 2 16x16 blocks to find solid walls.
 * d2 = y_pos
 * d3 = x_pos
 * d5 = ($c,$d) or ($e,$f) - solidity type bit (L/R/B or top)
 * d6 = $0000 for no flip, $0400 for horizontal flip
 * a3 = delta-x for next location to check if current one is empty
 * a4 = pointer to angle buffer
 * returns relevant block ID in (a1)
 * returns distance to left/right in d1
 * returns angle in (a4)
 * ---------------------------------------------------------------------------
 * loc_1E9B0: */
void FindWall(void)
{
	Find_Tile();
	SETW(d0, r16(a1));
	SETW(d4, W(d0));
	SETW(d0, W(d0) & 0x3FF); /* plain blockID */
	if (W(d0) == 0)
		goto loc_1E9C2;      /* no collision */
	if (BTST_D5_D4())
		goto loc_1E9D0;

loc_1E9C2:
	SETW(d3, W(d3) + W(a3));
	FindWall2();
	SETW(d3, W(d3) - W(a3));
	SETW(d1, W(d1) + 0x10);
	return;

loc_1E9D0:
	a2 = r32(Collision_addr);
	SETB(d0, r8(a2 + EXT16(W(d0))));
	SETW(d0, W(d0) & 0xFF);          /* relevant collisionArrayEntry */
	if (W(d0) == 0)
		goto loc_1E9C2;
	a2 = ColCurveMap;
	w8(a4, r8(a2 + EXT16(W(d0))));
	SETW(d0, W(d0) << 4);            /* offset in collision array */
	SETW(d1, W(d2));                 /* y */
	if (d4 & (1 << 0xB)) {           /* y-mirror? */
		SETW(d1, ~W(d1));
		w8(a4, r8(a4) + 0x40);
		w8(a4, -r8(a4));
		w8(a4, r8(a4) - 0x40);
	}
	if (d4 & (1 << 0xA))             /* x-mirror? */
		w8(a4, -r8(a4));
	SETW(d1, W(d1) & 0xF);           /* y */
	SETW(d1, W(d1) + W(d0));         /* line to look up */
	a2 = ColArrayHorizontal;         /* rotated collision array */
	SETB(d0, r8(a2 + EXT16(W(d1)))); /* collision value */
	SETW(d0, EXT8(B(d0)));
	SETW(d4, W(d4) ^ W(d6));         /* set x-flip flag if from the right */
	if (d4 & (1 << 0xA))             /* x-mirror? */
		SETW(d0, -W(d0));
	if (W(d0) == 0)
		goto loc_1E9C2;
	if ((s16)W(d0) < 0)
		goto loc_1EA3E;
	if (B(d0) == 0x10)
		goto loc_1EA4A;
	SETW(d1, W(d3));                 /* x */
	SETW(d1, W(d1) & 0xF);
	SETW(d0, W(d0) + W(d1));
	SETW(d1, 0xF);
	SETW(d1, W(d1) - W(d0));
	return;

loc_1EA3E:
	SETW(d1, W(d3));
	SETW(d1, W(d1) & 0xF);
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) >= 0)
		goto loc_1E9C2;              /* no collision */

loc_1EA4A:
	SETW(d3, W(d3) - W(a3));
	FindWall2();
	SETW(d3, W(d3) + W(a3));
	SETW(d1, W(d1) - 0x10);
}

/* ---------------------------------------------------------------------------
 * Checks a 16x16 blocks to find solid walls.
 * d2 = y_pos
 * d3 = x_pos
 * d5 = ($c,$d) or ($e,$f) - solidity type bit (L/R/B or top)
 * d6 = $0000 for no flip, $0400 for horizontal flip
 * a4 = pointer to angle buffer
 * returns relevant block ID in (a1)
 * returns distance to left/right in d1
 * returns angle in (a4)
 * ---------------------------------------------------------------------------
 * loc_1EA58: */
void FindWall2(void)
{
	Find_Tile();
	SETW(d0, r16(a1));
	SETW(d4, W(d0));
	SETW(d0, W(d0) & 0x3FF);
	if (W(d0) == 0)
		goto loc_1EA6A;
	if (BTST_D5_D4())
		goto loc_1EA78;

loc_1EA6A:
	SETW(d1, 0xF);
	SETW(d0, W(d3));
	SETW(d0, W(d0) & 0xF);
	SETW(d1, W(d1) - W(d0));
	return;

loc_1EA78:
	a2 = r32(Collision_addr);
	SETB(d0, r8(a2 + EXT16(W(d0))));
	SETW(d0, W(d0) & 0xFF);
	if (W(d0) == 0)
		goto loc_1EA6A;
	a2 = ColCurveMap;
	w8(a4, r8(a2 + EXT16(W(d0))));
	SETW(d0, W(d0) << 4);
	SETW(d1, W(d2));
	if (d4 & (1 << 0xB)) {
		SETW(d1, ~W(d1));
		w8(a4, r8(a4) + 0x40);
		w8(a4, -r8(a4));
		w8(a4, r8(a4) - 0x40);
	}
	if (d4 & (1 << 0xA))
		w8(a4, -r8(a4));
	SETW(d1, W(d1) & 0xF);
	SETW(d1, W(d1) + W(d0));
	a2 = ColArrayHorizontal;
	SETB(d0, r8(a2 + EXT16(W(d1))));
	SETW(d0, EXT8(B(d0)));
	SETW(d4, W(d4) ^ W(d6));
	if (d4 & (1 << 0xA))
		SETW(d0, -W(d0));
	if (W(d0) == 0)
		goto loc_1EA6A;
	if ((s16)W(d0) < 0)
		goto loc_1EAE0;
	SETW(d1, W(d3));
	SETW(d1, W(d1) & 0xF);
	SETW(d0, W(d0) + W(d1));
	SETW(d1, 0xF);
	SETW(d1, W(d1) - W(d0));
	return;

loc_1EAE0:
	SETW(d1, W(d3));
	SETW(d1, W(d1) & 0xF);
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) >= 0)
		goto loc_1EA6A;
	SETW(d1, ~W(d1));
}

/* ---------------------------------------------------------------------------
 * Subroutine to calculate how much space is in front of Sonic or Tails on the ground
 * d0 = some input angle
 * d1 = output about how many pixels (up to some high enough amount)
 * ---------------------------------------------------------------------------
 * loc_1EB84: Sonic_WalkSpeed: */
void CalcRoomInFront(void)
{
	SelectCollision(a0);
	SETB(d5, r8(a0 + lrb_solid_bit)); /* Want walls or ceilings */
	d3 = r32(a0 + x_pos);
	d2 = r32(a0 + y_pos);
	SETW(d1, r16(a0 + x_vel));
	d1 = EXT16(W(d1));
	d1 <<= 8;
	d3 += d1;
	SETW(d1, r16(a0 + y_vel));
	d1 = EXT16(W(d1));
	d1 <<= 8;
	d2 += d1;
	SWAP(d2);
	SWAP(d3);
	w8(Primary_Angle, B(d0));
	w8(Secondary_Angle, B(d0));
	SETB(d1, B(d0));
	SETB(d0, B(d0) + 0x20);
	if ((s8)B(d0) >= 0)
		goto loc_1EBDC;
	SETB(d0, B(d1));
	if ((s8)B(d0) < 0)
		SETB(d0, B(d0) - 1);
	SETB(d0, B(d0) + 0x20);
	goto loc_1EBE6;

loc_1EBDC:
	SETB(d0, B(d1));
	if ((s8)B(d0) < 0)
		SETB(d0, B(d0) + 1);
	SETB(d0, B(d0) + 0x1F);

loc_1EBE6:
	SETB(d0, B(d0) & 0xC0);
	if (B(d0) == 0) {
		CheckFloorDist_Part2();   /* Player is going mostly down */
		return;
	}
	if (B(d0) == 0x80) {
		CheckCeilingDist_Part2(); /* Player is going mostly up */
		return;
	}
	SETB(d1, B(d1) & 0x38);
	if (B(d1) == 0) {
		SETW(d2, W(d2) + 8);
		if (fix.rolling_push_sensor) {
			/* Sonic's push sensor doesn't account for his smaller rolling hitbox,
			 * making it more likely that they will be stopped by a shallow slope. */
			if (r8(a0 + status) & (1 << status_player_rolling)) /* is Sonic rolling? */
				SETW(d2, W(d2) - 5);                            /* if so, move push sensor up a bit */
		}
	}
	if (B(d0) == 0x40) {
		CheckLeftWallDist_Part2(); /* Player is going mostly left */
		return;
	}
	CheckRightWallDist_Part2();    /* Player is going mostly right */
}

/* ---------------------------------------------------------------------------
 * Subroutine to calculate how much space is empty above Sonic's/Tails' head
 * d0 = input angle perpendicular to the spine
 * d1 = output about how many pixels are overhead (up to some high enough amount)
 * ---------------------------------------------------------------------------
 * sub_1EC0A: */
void CalcRoomOverHead(void)
{
	SelectCollision(a0);
	SETB(d5, r8(a0 + lrb_solid_bit));
	w8(Primary_Angle, B(d0));
	w8(Secondary_Angle, B(d0));
	SETB(d0, B(d0) + 0x20);
	SETB(d0, B(d0) & 0xC0);
	if (B(d0) == 0x40) {
		CheckLeftCeilingDist();
		return;
	}
	if (B(d0) == 0x80) {
		Sonic_CheckCeiling();
		return;
	}
	if (B(d0) == 0xC0) {
		CheckRightCeilingDist();
		return;
	}
	/* (the original falls through into Sonic_CheckFloor) */
	Sonic_CheckFloor();
}

/* ---------------------------------------------------------------------------
 * Subroutine to check if Sonic/Tails is near the floor
 * ---------------------------------------------------------------------------
 * loc_1EC4E: Sonic_HitFloor: */
void Sonic_CheckFloor(void)
{
	u16 saved_d1;

	SelectCollision(a0);
	SETB(d5, r8(a0 + top_solid_bit));
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) + W(d0));
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) + W(d0));
	a4 = Primary_Angle;
	a3 = 0x10;
	SETW(d6, 0);
	FindFloor();
	saved_d1 = W(d1);
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) + W(d0));
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) - W(d0));
	a4 = Secondary_Angle;
	a3 = 0x10;
	SETW(d6, 0);
	FindFloor();
	SETW(d0, saved_d1);
	SETB(d2, 0);
	loc_1ECC6();
}

/* Pick the nearer of the two sensors: its distance goes to d1 (the other to
 * d0) and its angle to d3, or the value in d2 if that angle is odd. */
static void loc_1ECC6(void)
{
	SETB(d3, r8(Secondary_Angle));
	if ((s16)W(d1) > (s16)W(d0)) {
		u32 exchange;
		SETB(d3, r8(Primary_Angle));
		exchange = d0; d0 = d1; d1 = exchange; /* exg d0,d1 */
	}
/* loc_1ECD4: */
	if (d3 & 1)
		SETB(d3, B(d2));
}

/* (a bit of unused/dead code here in the original: CheckFloorDist) */

/* ---------------------------------------------------------------------------
 * Checks a 16x16 block to find solid ground. May check an additional
 * 16x16 block up for ceilings.
 * d2 = y_pos
 * d3 = x_pos
 * d5 = ($c,$d) or ($e,$f) - solidity type bit (L/R/B or top)
 * returns relevant block ID in (a1)
 * returns distance in d1
 * returns angle in d3, or zero if angle was odd
 * ---------------------------------------------------------------------------
 * loc_1ECE6: */
void CheckFloorDist_Part2(void)
{
	SETW(d2, W(d2) + 0xA);
	a4 = Primary_Angle;
	a3 = 0x10;
	SETW(d6, 0);
	FindFloor();
	SETB(d2, 0);
	loc_1ECFE();
}

/* d2 what to use as angle if (Primary_Angle).w is odd
 * returns angle in d3, or value in d2 if angle was odd */
static void loc_1ECFE(void)
{
	SETB(d3, r8(Primary_Angle));
	if (d3 & 1)
		SETB(d3, B(d2));
}

/* (an unused collision checking subroutine follows here in the original) */

/* loc_1ED56: */
void ChkFloorEdge(void)
{
	SETW(d3, r16(a0 + x_pos));
	ChkFloorEdge_Part2();
}

/* loc_1ED5A: */
void ChkFloorEdge_Part2(void)
{
	SETW(d2, r16(a0 + y_pos));
	d0 = 0;
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) + W(d0));
	SelectCollision(a0);
	a4 = Primary_Angle;
	w8(a4, 0);
	a3 = 0x10;
	SETW(d6, 0);
	SETB(d5, r8(a0 + top_solid_bit));
	FindFloor();
	SETB(d3, r8(Primary_Angle));
	if (d3 & 1)
		SETB(d3, 0);
}

/* Identical to ChkFloorEdge except that this uses a1 instead of a0
 * loc_1EDA8: */
void ChkFloorEdge2(void)
{
	SETW(d3, r16(a1 + x_pos));
	SETW(d2, r16(a1 + y_pos));
	d0 = 0;
	SETB(d0, r8(a1 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) + W(d0));
	SelectCollision(a1);
	a4 = Primary_Angle;
	w8(a4, 0);
	a3 = 0x10;
	SETW(d6, 0);
	SETB(d5, r8(a1 + top_solid_bit));
	FindFloor(); /* (this overwrites a1 with the address of the block found) */
	SETB(d3, r8(Primary_Angle));
	if (d3 & 1)
		SETB(d3, 0);
/* return_1EDF8: */
}

/* ---------------------------------------------------------------------------
 * Subroutine checking if an object should interact with the floor
 * (objects such as a monitor Sonic bumps from underneath)
 * ---------------------------------------------------------------------------
 * loc_1EDFA: ObjHitFloor: */
void ObjCheckFloorDist(void)
{
	SETW(d3, r16(a0 + x_pos));
	SETW(d2, r16(a0 + y_pos));
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) + W(d0));
	a4 = Primary_Angle;
	w8(a4, 0);
	a3 = 0x10;
	SETW(d6, 0);
	d5 = 0xC;
	FindFloor();
	SETB(d3, r8(Primary_Angle));
	if (d3 & 1)
		SETB(d3, 0);
}

/* ---------------------------------------------------------------------------
 * Collision check used to let the HTZ boss fire attack to hit the ground
 * ---------------------------------------------------------------------------
 * loc_1EE30: */
void FireCheckFloorDist(void)
{
	SETW(d3, r16(a1 + x_pos));
	SETW(d2, r16(a1 + y_pos));
	SETB(d0, r8(a1 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) + W(d0));
	a4 = Primary_Angle;
	w8(a4, 0);
	a3 = 0x10;
	SETW(d6, 0);
	d5 = 0xC;
	FindFloor();
}

/* ---------------------------------------------------------------------------
 * Collision check used to let scattered rings bounce on the ground
 * ---------------------------------------------------------------------------
 * loc_1EE56: */
void RingCheckFloorDist(void)
{
	SETW(d3, r16(a0 + x_pos));
	SETW(d2, r16(a0 + y_pos));
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) + W(d0));
	a4 = Primary_Angle;
	w8(a4, 0);
	a3 = 0x10;
	SETW(d6, 0);
	d5 = 0xC;
	Ring_FindFloor();
}

/* ---------------------------------------------------------------------------
 * Stores a distance to the nearest wall above Sonic/Tails,
 * where "above" = right, into d1
 * ---------------------------------------------------------------------------
 * loc_1EE7C: */
void CheckRightCeilingDist(void)
{
	u16 saved_d1;

	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) - W(d0));
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) + W(d0));
	a4 = Primary_Angle;
	a3 = 0x10;
	SETW(d6, 0);
	FindWall();
	saved_d1 = W(d1);
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) + W(d0));
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) + W(d0));
	a4 = Secondary_Angle;
	a3 = 0x10;
	SETW(d6, 0);
	FindWall();
	SETW(d0, saved_d1);
	SETB(d2, (u8)-0x40);
	loc_1ECC6();
}

/* ---------------------------------------------------------------------------
 * Stores a distance to the nearest wall on the right of Sonic/Tails into d1
 *
 * Checks a 16x16 block to find solid walls. May check an additional
 * 16x16 block up for walls.
 * d5 = ($c,$d) or ($e,$f) - solidity type bit (L/R/B or top)
 * returns relevant block ID in (a1)
 * returns distance in d1
 * returns angle in d3, or zero if angle was odd
 * ---------------------------------------------------------------------------
 * sub_1EEDC: */
void CheckRightWallDist(void)
{
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	CheckRightWallDist_Part2();
}

/* loc_1EEE4: */
void CheckRightWallDist_Part2(void)
{
	SETW(d3, W(d3) + 0xA);
	a4 = Primary_Angle;
	a3 = 0x10;
	SETW(d6, 0);
	FindWall();
	SETB(d2, 0xC0);
	loc_1ECFE();
}

/* loc_1EF00: ObjCheckLeftWallDist: */
void ObjCheckRightWallDist(void)
{
	SETW(d3, W(d3) + r16(a0 + x_pos));
	SETW(d2, r16(a0 + y_pos));
	a4 = Primary_Angle;
	w8(a4, 0);
	a3 = 0x10;
	SETW(d6, 0);
	d5 = 0xD;
	FindWall();
	SETB(d3, r8(Primary_Angle));
	if (d3 & 1)
		SETB(d3, (u8)-0x40);
}

/* ---------------------------------------------------------------------------
 * Stores a distance from Sonic/Tails to the nearest ceiling into d1
 * ---------------------------------------------------------------------------
 * loc_1EF2E: Sonic_DontRunOnWalls: CheckCeilingDist: */
void Sonic_CheckCeiling(void)
{
	u16 saved_d1;

	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) - W(d0));
	SETW(d2, W(d2) ^ 0xF); /* flip position upside-down within the current 16x16 block? */
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) + W(d0));
	a4 = Primary_Angle;
	a3 = (u32)-0x10;
	SETW(d6, 0x800);
	FindFloor();
	saved_d1 = W(d1);
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) - W(d0));
	SETW(d2, W(d2) ^ 0xF);
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) - W(d0));
	a4 = Secondary_Angle;
	a3 = (u32)-0x10;
	SETW(d6, 0x800);
	FindFloor();
	SETW(d0, saved_d1);
	SETB(d2, 0x80);
	loc_1ECC6();
}

/* (a bit of unused/dead code here in the original: CheckCeilingDist) */

/* ---------------------------------------------------------------------------
 * Checks a 16x16 block to find solid ceiling. May check an additional
 * 16x16 block up for ceilings.
 * d2 = y_pos
 * d3 = x_pos
 * d5 = ($c,$d) or ($e,$f) - solidity type bit (L/R/B or top)
 * returns relevant block ID in (a1)
 * returns distance in d1
 * returns angle in d3, or zero if angle was odd
 * ---------------------------------------------------------------------------
 * loc_1EF9E: CheckSlopeDist: */
void CheckCeilingDist_Part2(void)
{
	SETW(d2, W(d2) - 0xA);
	SETW(d2, W(d2) ^ 0xF);
	a4 = Primary_Angle;
	a3 = (u32)-0x10;
	SETW(d6, 0x800);
	FindFloor();
	SETB(d2, 0x80);
	loc_1ECFE();
}

/* ---------------------------------------------------------------------------
 * Stores a distance to the nearest wall above the object into d1
 * ---------------------------------------------------------------------------
 * loc_1EFBE: ObjHitCeiling: */
void ObjCheckCeilingDist(void)
{
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) - W(d0));
	SETW(d2, W(d2) ^ 0xF);
	a4 = Primary_Angle;
	a3 = (u32)-0x10;
	SETW(d6, 0x800);
	d5 = 0xD;
	FindFloor();
	SETB(d3, r8(Primary_Angle));
	if (d3 & 1)
		SETB(d3, 0x80);
}

/* ---------------------------------------------------------------------------
 * Stores a distance to the nearest wall above Sonic/Tails,
 * where "above" = left, into d1
 * ---------------------------------------------------------------------------
 * loc_1EFF6: */
void CheckLeftCeilingDist(void)
{
	u16 saved_d1;

	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) - W(d0));
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) - W(d0));
	SETW(d3, W(d3) ^ 0xF);
	a4 = Primary_Angle;
	a3 = (u32)-0x10;
	SETW(d6, 0x400);
	FindWall();
	saved_d1 = W(d1);
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + x_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d2, W(d2) + W(d0));
	SETB(d0, r8(a0 + y_radius));
	SETW(d0, EXT8(B(d0)));
	SETW(d3, W(d3) - W(d0));
	SETW(d3, W(d3) ^ 0xF);
	a4 = Secondary_Angle;
	a3 = (u32)-0x10;
	SETW(d6, 0x400);
	FindWall();
	SETW(d0, saved_d1);
	SETB(d2, 0x40);
	loc_1ECC6();
}

/* ---------------------------------------------------------------------------
 * Stores a distance to the nearest wall on the left of Sonic/Tails into d1
 *
 * Checks a 16x16 block to find solid walls. May check an additional
 * 16x16 block up for walls.
 * d5 = ($c,$d) or ($e,$f) - solidity type bit (L/R/B or top)
 * returns relevant block ID in (a1)
 * returns distance in d1
 * returns angle in d3, or zero if angle was odd
 * ---------------------------------------------------------------------------
 * loc_1F05E: Sonic_HitWall: */
void CheckLeftWallDist(void)
{
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, r16(a0 + x_pos));
	CheckLeftWallDist_Part2();
}

/* loc_1F066: */
void CheckLeftWallDist_Part2(void)
{
	SETW(d3, W(d3) - 0xA);
	SETW(d3, W(d3) ^ 0xF);
	a4 = Primary_Angle;
	a3 = (u32)-0x10;
	SETW(d6, 0x400);
	FindWall();
	SETB(d2, 0x40);
	loc_1ECFE();
}

/* loc_1F086: ObjCheckRightWallDist: */
void ObjCheckLeftWallDist(void)
{
	SETW(d3, W(d3) + r16(a0 + x_pos));
	SETW(d2, r16(a0 + y_pos));
	if (fix.obj_left_wall_flip) {
		/* Colliding with left walls is erratic with this function.
		 * The cause is this: a missing instruction to flip collision on the found
		 * 16x16 block; this one: */
		SETW(d3, W(d3) ^ 0xF);
	}
	a4 = Primary_Angle;
	w8(a4, 0);
	a3 = (u32)-0x10;
	SETW(d6, 0x400);
	d5 = 0xD;
	FindWall();
	SETB(d3, r8(Primary_Angle));
	if (d3 & 1)
		SETB(d3, 0x40);
}

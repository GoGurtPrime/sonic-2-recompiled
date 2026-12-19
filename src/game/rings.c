/*
 * Rings that are part of the level layout: placing them, collecting them
 * and drawing them. s2.asm: RingsManager (loc_16F88) .. RingsManager_Setup,
 * and CollectRing (sub_11FC2), which the collision routine here ends in.
 * BuildRings_P1 and BuildRings_P2 draw them in two-player mode.
 */
#include "s2.h"

static void RingsManager_Init(void);
static void RingsManager_Main(void);
static void RingsManager_Setup(void);
static void Touch_ConsumeRing(void);
static void CollectRing_1P(void);

/* ----------------------------------------------------------------------------
 * Pseudo-object that manages where rings are placed onscreen
 * as you move through the level, and otherwise updates them.
 * ----------------------------------------------------------------------------
 * loc_16F88: */
void RingsManager(void)
{
	d0 = 0;
	SETB(d0, r8(Rings_manager_routine));
	/* off_16F96: RingsManager_States */
	switch (W(d0)) {
	case 0x0: SETW(d0, r16(RingsManager_States + 0)); RingsManager_Init(); break;
	case 0x2: SETW(d0, r16(RingsManager_States + 2)); RingsManager_Main(); break;
	default:  not_yet_fatal("RingsManager: routine outside RingsManager_States");
	}
}

/* loc_16F9A: */
static void RingsManager_Init(void)
{
	w8(Rings_manager_routine, r8(Rings_manager_routine) + 2); /* => RingsManager_Main */
	RingsManager_Setup(); /* perform initial setup */
	a1 = Ring_Positions;
	SETW(d4, r16(Camera_X_pos));
	{
		u16 before = W(d4);
		SETW(d4, before - 8);
		if (!(before > 8)) /* bhi */
			d4 = 1;        /* no negative values allowed */
	}
	while (W(d4) > r16(a1 + 2)) /* is the X pos of the ring < camera X pos? */
		a1 = a1 + 6;            /* if it is, check next ring: load next ring */
	w16(Ring_start_addr, W(a1)); /* set start addresses */
	w16(Ring_start_addr_P2, W(a1));
	SETW(d4, W(d4) + screen_width + 16); /* advance by a screen */
	while (W(d4) > r16(a1 + 2)) /* is the X pos of the ring < camera X + 336? */
		a1 = a1 + 6;            /* if it is, check next ring: load next ring */
	w16(Ring_end_addr, W(a1)); /* set end addresses */
	w16(Ring_end_addr_P2, W(a1));
}

/* loc_16FDE: */
static void RingsManager_Main(void)
{
	a2 = Ring_consumption_table;
	SETW(d1, r16(a2)); a2 += 2;
	{
		bool borrow = W(d1) < 1;
		SETW(d1, W(d1) - 1); /* are any rings currently being consumed? */
		if (borrow)
			goto update_addresses; /* if not, branch */
	}

	do {
		do {
			SETW(d0, r16(a2)); a2 += 2; /* is there a ring in this slot? */
		} while (W(d0) == 0);           /* if not, branch */
		a1 = EXT16(W(d0));              /* load ring address */
		w8(a1, r8(a1) - 1);             /* decrement timer */
		if (r8(a1) == 0) {              /* if it's not 0 yet, branch */
			w8(a1, 6);                  /* reset timer */
			w8(a1 + 1, r8(a1 + 1) + 1); /* increment frame */
			if (r8(a1 + 1) == 8) {      /* is it destruction time yet? */
				w16(a1, (u16)-1);       /* destroy ring */
				w16(a2 - 2, 0);         /* clear ring entry */
				w16(Ring_consumption_table, r16(Ring_consumption_table) - 1); /* subtract count */
			}
		}
	} while (dbf(&d1)); /* repeat for all rings in table */

update_addresses:
	/* update ring start and end addresses */
	a1 = EXT16(r16(Ring_start_addr));
	SETW(d4, r16(Camera_X_pos));
	{
		u16 before = W(d4);
		SETW(d4, before - 8);
		if (!(before > 8))
			d4 = 1;
	}
	while (W(d4) > r16(a1 + 2))
		a1 = a1 + 6;
	while (W(d4) <= r16(a1 - 4))
		a1 -= 6;
	w16(Ring_start_addr, W(a1)); /* update start address */

	a2 = EXT16(r16(Ring_end_addr));
	SETW(d4, W(d4) + screen_width + 16);
	while (W(d4) > r16(a2 + 2))
		a2 = a2 + 6;
	while (W(d4) <= r16(a2 - 4))
		a2 -= 6;
	w16(Ring_end_addr, W(a2));       /* update end address */
	if (r16(Two_player_mode) == 0) { /* are we in 2P mode? */
		                             /* if we are, update P2 addresses */
		w16(Ring_start_addr_P2, W(a1)); /* otherwise, copy over P1 addresses */
		w16(Ring_end_addr_P2, W(a2));
		return;
	}

	/* update ring start and end addresses for P2 */
	a1 = EXT16(r16(Ring_start_addr_P2));
	SETW(d4, r16(Camera_X_pos_P2));
	{
		u16 before = W(d4);
		SETW(d4, before - 8);
		if (!(before > 8))
			d4 = 1;
	}
	while (W(d4) > r16(a1 + 2))
		a1 = a1 + 6;
	while (W(d4) <= r16(a1 - 4))
		a1 -= 6;
	w16(Ring_start_addr_P2, W(a1)); /* update start address */

	a2 = EXT16(r16(Ring_end_addr_P2));
	SETW(d4, W(d4) + screen_width + 16);
	while (W(d4) > r16(a2 + 2))
		a2 = a2 + 6;
	while (W(d4) <= r16(a2 - 4))
		a2 -= 6;
	w16(Ring_end_addr_P2, W(a2)); /* update end address */
}

/* ---------------------------------------------------------------------------
 * Subroutine to handle ring collision
 * ---------------------------------------------------------------------------
 * loc_170BA: */
void Touch_Rings(void)
{
	a1 = EXT16(r16(Ring_start_addr));
	a2 = EXT16(r16(Ring_end_addr));
	if (a0 != MainCharacter) {
		a1 = EXT16(r16(Ring_start_addr_P2));
		a2 = EXT16(r16(Ring_end_addr_P2));
	}
	if (a2 == a1) /* are there no rings in this area? */
		return;   /* if so, return */
	if (r16(a0 + invulnerable_time) >= 0x5A)
		return;
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, r16(a0 + y_pos));
	SETW(d2, W(d2) - 8); /* assume X radius to be 8 */
	d5 = 0;
	SETB(d5, r8(a0 + y_radius));
	SETB(d5, B(d5) - 3);
	SETW(d3, W(d3) - W(d5)); /* subtract (Y radius - 3) from Y pos */
	{
		bool ducking;
		if (fix.ring_touch_duck_check) {
			ducking = r8(a0 + anim) == AniIDSonAni_Duck; /* is Sonic ducking? */
		} else {
			/* This logic only works for Sonic, not Tails. Also, it only applies
			 * to the last frame of his ducking animation. This is a leftover from
			 * Sonic 1, where Sonic's ducking animation only had one frame. */
			ducking = r8(a0 + mapping_frame) == 0x4D; /* is Sonic ducking? */
		}
		if (ducking) { /* if not, branch */
			SETW(d3, W(d3) + 0xC);
			d5 = 0xA;
		}
	}
	SETW(d1, 6);  /* set ring radius */
	SETW(d6, 12); /* set ring diameter */
	SETW(d4, 16); /* set Sonic's X diameter */
	SETW(d5, W(d5) + W(d5)); /* set Y diameter */

	do { /* loc_17112: Touch_Rings_Loop: */
		if (r16(a1) != 0)         /* has this ring already been collided with? */
			goto Touch_NextRing;  /* if it has, branch */
		SETW(d0, r16(a1 + 2));    /* get ring X pos */
		SETW(d0, W(d0) - W(d1));  /* get ring left edge X pos */
		{
			bool borrow = W(d0) < W(d2);
			SETW(d0, W(d0) - W(d2)); /* subtract Sonic's left edge X pos */
			if (borrow) {            /* if Sonic's to the left of the ring, branch */
				bool carry = (u32)W(d0) + W(d6) > 0xFFFF;
				SETW(d0, W(d0) + W(d6)); /* add ring diameter */
				if (!carry)              /* if Sonic's colliding, branch */
					goto Touch_NextRing; /* otherwise, test next ring */
			} else if (W(d0) > W(d4)) {  /* has Sonic crossed the ring? */
				goto Touch_NextRing;     /* if he has, branch */
			}
		}
		SETW(d0, r16(a1 + 4));    /* get ring Y pos */
		SETW(d0, W(d0) - W(d1));  /* get ring top edge pos */
		{
			bool borrow = W(d0) < W(d3);
			SETW(d0, W(d0) - W(d3)); /* subtract Sonic's top edge pos */
			if (borrow) {            /* if Sonic's above the ring, branch */
				bool carry = (u32)W(d0) + W(d6) > 0xFFFF;
				SETW(d0, W(d0) + W(d6)); /* add ring diameter */
				if (!carry)              /* if Sonic's colliding, branch */
					goto Touch_NextRing; /* otherwise, test next ring */
			} else if (W(d0) > W(d5)) {  /* has Sonic crossed the ring? */
				goto Touch_NextRing;     /* if he has, branch */
			}
		}
		w16(a1, 0x604); /* set frame and destruction timer */
		Touch_ConsumeRing();
		a3 = Ring_consumption_table + 2;

		do {
			a3 += 2;                 /* is this slot free? */
		} while (r16(a3 - 2) != 0);  /* if not, repeat until you find one */
		a3 -= 2;
		w16(a3, W(a1));              /* set ring address */
		w16(Ring_consumption_table, r16(Ring_consumption_table) + 1); /* increase count */

	/* loc_1715C: */
	Touch_NextRing:
		a1 = a1 + 6;
	} while (a2 != a1); /* are we at the last ring for this area? if not, branch */
	/* return_17166: Touch_Rings_Done: */
}

/* loc_17168: */
static void Touch_ConsumeRing(void)
{
	w16(Perfect_rings_left, r16(Perfect_rings_left) - 1);
	if (a0 == MainCharacter) /* who collected the ring? */
		CollectRing_Sonic(); /* if it was Sonic, branch here */
	else
		CollectRing_Tails(); /* if it was Tails, branch here */
}

/* ---------------------------------------------------------------------------
 * Subroutine to draw on-screen rings
 * ---------------------------------------------------------------------------
 * loc_17178: */
void BuildRings(void)
{
	a0 = EXT16(r16(Ring_start_addr));
	a4 = EXT16(r16(Ring_end_addr));
	if (a4 == a0) /* are there any rings on-screen? */
		return;   /* otherwise, return */
	a3 = Camera_X_pos;

	do { /* loc_1718A: BuildRings_Loop: */
		if ((s16)r16(a0) < 0)          /* has this ring been consumed? */
			goto BuildRings_NextRing;  /* if it has, branch */
		SETW(d3, r16(a0 + 2));         /* get ring X pos */
		SETW(d3, W(d3) - r16(a3));     /* subtract camera X pos */
		SETW(d3, W(d3) + spriteScreenPositionX(0)); /* screen top-left is 128x128 not 0x0 */
		SETW(d2, r16(a0 + 4));         /* get ring Y pos */
		SETW(d2, W(d2) - r16(a3 + 4)); /* subtract camera Y pos */
		if (fix.ring_draw_top_wrap) {
			SETW(d2, W(d2) + 8);
			SETW(d2, W(d2) & 0x7FF);
		} else {
			/* Note that this 'andi' occurs *before* an 'addi'. This can cause
			 * 'd2' to wrap incorrectly. This defect is the reason why rings
			 * disappear when they go halfway off the top of the screen. */
			SETW(d2, W(d2) & 0x7FF);
			SETW(d2, W(d2) + 8);
		}
		/* This line is completely redundant: an apparent leftover from one of the
		 * prototypes, back when the above 'andi' didn't exist. S3K gets rid of this. */
		if ((s16)W(d2) < 0)
			goto BuildRings_NextRing;
		/* The above 'andi' means that this could just be a plain 'bhs'. S3K does this. */
		if ((s16)W(d2) >= screen_height + 8 * 2)
			goto BuildRings_NextRing; /* if the ring is not on-screen, branch */
		SETW(d2, W(d2) + spriteScreenPositionY(-8));
		a1 = MapUnc_Rings;
		d1 = 0;
		SETB(d1, r8(a0 + 1));              /* get ring frame */
		if (B(d1) == 0)                    /* if this ring is using a specific frame, branch */
			SETB(d1, r8(Rings_anim_frame)); /* use global frame */
		SETW(d1, W(d1) + W(d1));
		a1 += EXT16(r16(a1 + EXT16(W(d1)))); /* get frame data address */
		SETB(d0, r8(a1)); a1 += 1;         /* get Y offset */
		SETW(d0, EXT8(B(d0)));
		SETW(d0, W(d0) + W(d2));           /* add Y offset to Y pos */
		w16(a2, W(d0)); a2 += 2;           /* set Y pos */
		w8(a2, r8(a1)); a1 += 1; a2 += 1;  /* set size */
		SETB(d5, B(d5) + 1);
		w8(a2, B(d5)); a2 += 1;            /* set link field */
		SETW(d0, r16(a1)); a1 += 2;        /* get art tile */
		SETW(d0, W(d0) + make_art_tile(ArtTile_ArtNem_Ring, 1, 0)); /* add base art tile */
		w16(a2, W(d0)); a2 += 2;           /* set art tile and flags */
		a1 += 2;                           /* skip 2P art tile */
		SETW(d0, r16(a1)); a1 += 2;        /* get X offset */
		SETW(d0, W(d0) + W(d3));           /* add base X pos */
		w16(a2, W(d0)); a2 += 2;           /* set X pos */

	/* loc_171EC: */
	BuildRings_NextRing:
		a0 = a0 + 6;
	} while (a4 != a0);
}

/* ---------------------------------------------------------------------------
 * Subroutines to draw on-screen rings for players 1 and 2 in a 2P versus game
 * ---------------------------------------------------------------------------
 * loc_171F8, loc_1720E: */
void BuildRings_P1(void)
{
	a3 = Camera_X_pos;
	if (fix.ring_draw_top_wrap)
		SETW(d6, sprite_top_boundary_2p + (-8)); /* spriteScreenPositionY2P(-8) */
	else
		/* See the below bugfixes. */
		SETW(d6, spriteScreenPositionY(-8));
	a0 = EXT16(r16(Ring_start_addr));
	a4 = EXT16(r16(Ring_end_addr));
	if (a4 != a0)             /* are there rings on-screen? */
		BuildRings_2P_Loop(); /* if there are, draw them */
}

void BuildRings_P2(void)
{
	a3 = Camera_X_pos_P2;
	if (fix.ring_draw_top_wrap)
		SETW(d6, sprite_top_boundary_2p + (screen_height - 8)); /* spriteScreenPositionY2P(screen_height-8) */
	else
		/* See the below bugfixes. */
		SETW(d6, spriteScreenPositionY(screen_height - 8));
	a0 = EXT16(r16(Ring_start_addr_P2));
	a4 = EXT16(r16(Ring_end_addr_P2));
	if (a4 != a0)             /* are there rings on-screen? */
		BuildRings_2P_Loop(); /* if there are, draw them */
}

/* loc_17224: */
void BuildRings_2P_Loop(void)
{
	do {
		if ((s16)r16(a0) < 0)             /* has this ring been consumed? */
			goto BuildRings_2P_NextRing;  /* if it has, branch */
		SETW(d3, r16(a0 + 2));            /* get ring X pos */
		SETW(d3, W(d3) - r16(a3));        /* subtract camera X pos */
		SETW(d3, W(d3) + spriteScreenPositionX(0));
		SETW(d2, r16(a0 + 4));            /* get ring Y pos */
		SETW(d2, W(d2) - r16(a3 + 4));    /* subtract camera Y pos */
		if (fix.ring_draw_top_wrap) {
			SETW(d2, W(d2) + 8);
			SETW(d2, W(d2) & 0x7FF);
		} else {
			/* Note that this 'andi' occurs *before* an 'addi'. This can cause
			 * 'd2' to wrap incorrectly. This defect is the reason why rings disappear
			 * when they go halfway off the top of the screen. To fix this, simply
			 * swap these two instructions around. */
			SETW(d2, W(d2) & 0x7FF);
			SETW(d2, W(d2) + spriteScreenPositionY(8));
		}
		/* This line is completely redundant: an apparent leftover from one of the
		 * prototypes, back when the above 'andi' didn't exist. S3K gets rid of this. */
		if ((s16)W(d2) < 0)
			goto BuildRings_2P_NextRing;
		/* The above 'andi' means that this could just be a plain 'bhs'. S3K does this. */
		if (fix.ring_draw_top_wrap) {
			if ((s16)W(d2) >= screen_height + 8 * 2)
				goto BuildRings_2P_NextRing;
		} else {
			/* Fixing the above bug exposes another issue: this instruction and
			 * the above 'addi' should not have 128 added to their values. Instead,
			 * 128 should be added to the values assigned to 'd6' in 'BuildRings_P1'
			 * and 'BuildRings_P2'. The reason that this is a problem is because it
			 * extends the vertical range in which rings are not culled, creating a
			 * 128 line region above the top of the screen where the rings are
			 * off-screen, but not culled. */
			if ((s16)W(d2) >= spriteScreenPositionY(screen_height + 8 * 2))
				goto BuildRings_2P_NextRing;
		}
		SETW(d2, W(d2) + W(d6));          /* add base Y pos */
		a1 = MapUnc_Rings;
		d1 = 0;
		SETB(d1, r8(a0 + 1));             /* use ring-specific frame */
		if (B(d1) == 0)                   /* if there is one */
			SETB(d1, r8(Rings_anim_frame)); /* otherwise use global frame */
		SETW(d1, W(d1) + W(d1));
		a1 += EXT16(r16(a1 + EXT16(W(d1))));
		SETB(d0, r8(a1)); a1 += 1;
		SETW(d0, EXT8(B(d0)));
		SETW(d0, W(d0) + W(d2));
		w16(a2, W(d0)); a2 += 2;          /* set Y pos */
		SETB(d4, r8(a1)); a1 += 1;
		/* cells are double the height in 2P mode, so halve the number of rows */
		w8(a2, r8(SpriteSizes_2P_3 + EXT16(W(d4)))); a2 += 1; /* set size */
		SETB(d5, B(d5) + 1);
		w8(a2, B(d5)); a2 += 1;           /* set link field */
		a1 += 2;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + (u16)((1 << 13) | ((ArtTile_ArtNem_Ring & tile_mask) >> 1))); /* make_art_tile_2p(ArtTile_ArtNem_Ring,1,0) */
		w16(a2, W(d0)); a2 += 2;          /* set art tile and flags */
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + W(d3));
		w16(a2, W(d0)); a2 += 2;          /* set X pos */

	BuildRings_2P_NextRing:
		a0 = a0 + 6;                      /* load next ring */
	} while (a4 != a0);                   /* are there any rings left? if there are, loop */
}

/* ---------------------------------------------------------------------------
 * Subroutine to perform initial rings manager setup
 * ---------------------------------------------------------------------------
 * loc_172A4: */
static void RingsManager_Setup(void)
{
	clearRAM(Ring_Positions, Ring_Positions_End);
	/* d0 = 0 */
	a1 = Ring_consumption_table;

	if (fix.ring_consumption_table_clear) {
		SETW(d1, bytesToLcnt(Ring_consumption_table_End - Ring_consumption_table));
	} else {
		/* Coding error, that '-$40' shouldn't be there: only half of 'Ring_consumption_table' is cleared. */
		SETW(d1, bytesToLcnt(Ring_consumption_table_End - Ring_consumption_table - 0x40));
	}
	do {
		w32(a1, d0); a1 += 4;
	} while (dbf(&d1));

	d5 = 0;
	d0 = 0;
	SETW(d0, r16(Current_ZoneAndAct));
	SETB(d0, (u8)(B(d0) >> 1 | B(d0) << 7)); /* ror.b #1,d0 */
	SETW(d0, W(d0) >> 6);
	a1 = Off_Rings;
	SETW(d0, r16(a1 + EXT16(W(d0))));
	a1 = a1 + EXT16(W(d0));
	a2 = Ring_Positions + 6; /* first ring is left blank */

	for (;;) { /* loc_172E0: RingsMgr_NextRowOrCol: */
		SETW(d2, r16(a1)); a1 += 2; /* is this the last ring? */
		if ((s16)W(d2) < 0)
			break;                  /* if it is, sort the rings */
		SETW(d3, r16(a1)); a1 += 2; /* is this a column of rings? */
		if ((s16)W(d3) < 0) {       /* if it is, branch */
			/* loc_17308: RingsMgr_RingCol: */
			SETW(d0, W(d3));
			SETW(d0, (u16)(W(d0) << 4 | W(d0) >> 12)); /* rol.w #4,d0 */
			SETW(d0, W(d0) & 7);     /* store number of rings */
			SETW(d3, W(d3) & 0xFFF); /* store Y pos */
			do { /* loc_17314: RingsMgr_NextRingInCol: */
				w16(a2, 0); a2 += 2;     /* set initial status */
				w16(a2, W(d2)); a2 += 2; /* set X pos */
				w16(a2, W(d3)); a2 += 2; /* set Y pos */
				SETW(d3, W(d3) + 0x18);  /* increment Y pos */
				SETW(d5, W(d5) + 1);     /* increment perfect counter */
			} while (dbf(&d0));
		} else {
			SETW(d0, W(d3));
			SETW(d0, (u16)(W(d0) << 4 | W(d0) >> 12)); /* rol.w #4,d0 */
			SETW(d0, W(d0) & 7);     /* store number of rings */
			SETW(d3, W(d3) & 0xFFF); /* store Y pos */
			do { /* loc_172F4: RingsMgr_NextRingInRow: */
				w16(a2, 0); a2 += 2;     /* set initial status */
				w16(a2, W(d2)); a2 += 2; /* set X pos */
				w16(a2, W(d3)); a2 += 2; /* set Y pos */
				SETW(d2, W(d2) + 0x18);  /* increment X pos */
				SETW(d5, W(d5) + 1);     /* increment perfect counter */
			} while (dbf(&d0));
		}
	}

	/* loc_17328: RingsMgr_SortRings: */
	w16(Perfect_rings_left, W(d5));
	w16(Perfect_rings_flag, 0); /* no idea what this is */
	d0 = (u32)-1;
	w32(a2, d0); a2 += 4;       /* set X pos of last ring to -1 */
	a1 = Ring_Positions + 2;    /* X pos of first ring */

	SETW(d3, 0xFE); /* sort 255 rings */
	do {
		SETW(d4, W(d3));
		a2 = a1 + 6;        /* load next ring for comparison */
		SETW(d0, r16(a1));  /* get X pos of current ring */

		do {
			if (r16(a2) != 0             /* is the next ring blank? if it is, branch */
			    && W(d0) > r16(a2)) {    /* is the X pos of current ring <= X pos of next ring? if so, branch */
				d1 = r32(a1);            /* otherwise, swap the rings */
				d0 = r32(a2);
				w32(a1, d0);
				w32(a2, d1);
				d0 = d0 << 16 | d0 >> 16;
			}
			a2 = a2 + 6;    /* load next comparison ring */
		} while (dbf(&d4)); /* repeat */

		a1 = a1 + 6;        /* load next ring */
	} while (dbf(&d3));     /* repeat */
}

/* ---------------------------------------------------------------------------
 * sub_11FC2: */
void CollectRing(void)
{
	if (r8(a0 + parent + 1) != 0) { /* did Tails collect the ring? */
		CollectRing_Tails();        /* if yes, branch */
		return;
	}
	CollectRing_Sonic();
}

void CollectRing_Sonic(void)
{
	if (r16(Rings_Collected) < 999)                 /* did Sonic collect 999 or more rings? */
		w16(Rings_Collected, r16(Rings_Collected) + 1); /* add 1 to the number of collected rings */
	CollectRing_1P();
}

static void CollectRing_1P(void)
{
	/* (gameRevision 1 and later) */
	SETW(d0, SndID_Ring);           /* prepare to play the ring sound */
	if (r16(Ring_count) >= 999)     /* does the player 1 have 999 or more rings? */
		goto play;                  /* if yes, play the ring sound */
	w16(Ring_count, r16(Ring_count) + 1); /* add 1 to the ring count */
	w8(Update_HUD_rings, r8(Update_HUD_rings) | 1); /* set flag to update the ring counter in the HUD */

	if (r16(Ring_count) < 100)      /* does the player 1 have less than 100 rings? */
		goto play;                  /* if yes, play the ring sound */
	{
		/* test and set the flag for the first extra life */
		bool was_set = (r8(Extra_life_flags) & (1 << 1)) != 0;
		w8(Extra_life_flags, r8(Extra_life_flags) | (1 << 1));
		if (was_set) {              /* if it was clear before, branch */
			if (r16(Ring_count) < 200) /* does the player 1 have less than 200 rings? */
				goto play;          /* if yes, play the ring sound */
			/* test and set the flag for the second extra life */
			was_set = (r8(Extra_life_flags) & (1 << 2)) != 0;
			w8(Extra_life_flags, r8(Extra_life_flags) | (1 << 2));
			if (was_set)            /* if it was set before, play the ring sound */
				goto play;
		}
	}
	w8(Life_count, r8(Life_count) + 1);             /* add 1 to the life count */
	w8(Update_HUD_lives, r8(Update_HUD_lives) + 1); /* add 1 to the displayed life count */
	SETW(d0, MusID_ExtraLife);                      /* prepare to play the extra life jingle */

play: /* JmpTo_PlaySound2 */
	PlaySound2();
}

void CollectRing_Tails(void)
{
	if (r16(Rings_Collected_2P) < 999)                    /* did Tails collect 999 or more rings? */
		w16(Rings_Collected_2P, r16(Rings_Collected_2P) + 1); /* add 1 to the number of collected rings */
	if (r16(Ring_count_2P) < 999)                         /* does Tails have 999 or more rings? */
		w16(Ring_count_2P, r16(Ring_count_2P) + 1);       /* add 1 to the ring count */
	if (r16(Two_player_mode) == 0) {                      /* are we in a 2P game? */
		CollectRing_1P();                                 /* if not, branch */
		return;
	}

	/* CollectRing_2P: */
	w8(Update_HUD_rings_2P, r8(Update_HUD_rings_2P) | 1); /* set flag to update the ring counter in the second player's HUD */
	SETW(d0, SndID_Ring);              /* prepare to play the ring sound */
	if (r16(Ring_count_2P) < 100)      /* does the player 2 have less than 100 rings? */
		goto play;                     /* if yes, play the ring sound */
	{
		/* test and set the flag for the first extra life */
		bool was_set = (r8(Extra_life_flags_2P) & (1 << 1)) != 0;
		w8(Extra_life_flags_2P, r8(Extra_life_flags_2P) | (1 << 1));
		if (was_set) {                 /* if it was clear before, branch */
			if (r16(Ring_count_2P) < 200) /* does the player 2 have less than 200 rings? */
				goto play;             /* if yes, play the ring sound */
			/* test and set the flag for the second extra life */
			was_set = (r8(Extra_life_flags_2P) & (1 << 2)) != 0;
			w8(Extra_life_flags_2P, r8(Extra_life_flags_2P) | (1 << 2));
			if (was_set)               /* if it was set before, play the ring sound */
				goto play;
		}
	}
	w8(Life_count_2P, r8(Life_count_2P) + 1);             /* add 1 to the life count */
	w8(Update_HUD_lives_2P, r8(Update_HUD_lives_2P) + 1); /* add 1 to the displayed life count */
	SETW(d0, MusID_ExtraLife);                            /* prepare to play the extra life jingle */

play: /* JmpTo2_PlaySound2 */
	PlaySound2();
}

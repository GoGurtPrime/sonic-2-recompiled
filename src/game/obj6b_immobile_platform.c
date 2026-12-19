/*
 * Object 6B - Immobile platform from MTZ (also the CPZ stair block).
 * s2.asm: Obj6B (Sprite_27D6C) .. Obj6B_Stair.bottomToTop
 * (Obj6B_Properties and the mappings stay in ROM).
 *
 * subtype bits: .ffftttt
 * t = platform behavior (see Obj6B_Types)
 * f = sprite frame and width (indexes Obj6B_Properties)
 * Some movement types use status.npc.x_flip to determine movement direction.
 *
 * obj6B_base_flip = objoff_2E (byte), obj6B_y_origin = objoff_30 (word),
 * obj6B_x_origin = objoff_34 (word), obj6B_acceleration = objoff_38 (byte)
 */
#include "s2.h"

void Obj6B_Init(void);
void Obj6B_Main(void);
void Obj6B_Type_Immobile(void);
void Obj6B_Horizontal(void);
void Obj6B_Horizontal_long(void);
void Obj6B_Horizontal_moveX(void);
void Obj6B_Vertical(void);
void Obj6B_Vertical_long(void);
void Obj6B_Vertical_moveY(void);
void Obj6B_Sinking(void);
void Obj6B_Sink(void);
void Obj6B_Descend(void);
void Obj6B_Stair_smallest(void);
void Obj6B_Stair_small(void);
void Obj6B_Stair_large(void);
void Obj6B_Stair_largest(void);
void Obj6B_Stair_tstCorner(void);

/* Sprite_27D6C: */
void Obj6B(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj6B_Index + EXT16(W(d0))));
	/* off_27D7A: Obj6B_Index */
	switch (W(d0)) {
	case 0: Obj6B_Init(); break;
	case 2: Obj6B_Main(); break;
	default: not_yet_fatal("Obj6B: routine outside Obj6B_Index");
	}
}

/* loc_27D86: */
void Obj6B_Init(void)
{
	bool borrow;

	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj6B_Main */
	w32(a0 + mappings, Obj65_Obj6A_Obj6B_MapUnc_26EC8);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 3, 0));
	if (r8(Current_Zone) == chemical_plant_zone) {
		w32(a0 + mappings, Obj6B_MapUnc_2800E);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CPZStairBlock, 3, 0));
	}
/* .notCPZ: */
	Adjust2PArtPointer(); /* JmpTo34_Adjust2PArtPointer */
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 3);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));  /* get sprite frame bits (.fff....) */
	SETW(d0, W(d0) >> (4 - 2));  /* ... shift into place for f*4... */
	SETW(d0, W(d0) & 0x1C);      /* ... remove other bits to index table */
	a2 = Obj6B_Properties + EXT16(W(d0));
	w8(a0 + width_pixels, r8(a2));
	a2 += 1;
	w8(a0 + y_radius, r8(a2));
	a2 += 1;
	w8(a0 + mapping_frame, r8(a2));
	a2 += 1;
	w16(a0 + obj6B_x_origin, r16(a0 + x_pos));
	w16(a0 + obj6B_y_origin, r16(a0 + y_pos));
	w8(a0 + obj6B_base_flip, r8(a0 + status));
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF);
	borrow = W(d0) < 8;
	SETW(d0, W(d0) - 8); /* is it one of the Obj6B_Stair types? */
	if (borrow) {        /* if not, branch */
		Obj6B_Main();
		return;
	}
	SETW(d0, W(d0) << 2);
	a2 = Oscillating_Data + 0x2A;
	a2 = a2 + EXT16(W(d0));
	if ((s16)r16(a2) >= 0) {
		Obj6B_Main();
		return;
	}
	w8(a0 + obj6B_base_flip, r8(a0 + obj6B_base_flip) ^ (1 << status_npc_x_flip));
	Obj6B_Main();
}

/* loc_27E0E: */
void Obj6B_Main(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */

	d0 = 0;
	SETB(d0, r8(a0 + subtype)); /* get behavior bits (....mmmm) */
	SETW(d0, W(d0) & 0xF);      /* ... remove other bits... */
	SETW(d0, W(d0) + W(d0));    /* ... and scale to m*2 to index table */
	SETW(d1, r16(Obj6B_Types + EXT16(W(d0))));
	/* off_27E4E: Obj6B_Types */
	switch (W(d0)) {
	case 0x00: Obj6B_Type_Immobile(); break;
	case 0x02: Obj6B_Horizontal(); break;
	case 0x04: Obj6B_Horizontal_long(); break;
	case 0x06: Obj6B_Vertical(); break;
	case 0x08: Obj6B_Vertical_long(); break;
	case 0x0A: Obj6B_Sinking(); break;
	case 0x0C: Obj6B_Sink(); break;
	case 0x0E: Obj6B_Descend(); break;
	case 0x10: Obj6B_Stair_smallest(); break;
	case 0x12: Obj6B_Stair_small(); break;
	case 0x14: Obj6B_Stair_large(); break;
	case 0x16: Obj6B_Stair_largest(); break;
	default: not_yet_fatal("Obj6B: subtype outside Obj6B_Types");
	}
	SETW(d4, saved_x); /* move.w (sp)+,d4 */
	if (r8(a0 + render_flags) & (1 << render_flags_on_screen)) {
		d1 = 0;
		SETB(d1, r8(a0 + width_pixels));
		SETW(d1, W(d1) + 0xB);
		d2 = 0;
		SETB(d2, r8(a0 + y_radius));
		SETW(d3, W(d2));
		SETW(d3, W(d3) + 1);
		SolidObject(); /* JmpTo14_SolidObject */
	}
/* .offScreen: */
	SETW(d0, r16(a0 + obj6B_x_origin));
	MarkObjGone2(); /* JmpTo4_MarkObjGone2 */
}

/* 0 - Platform that doesn't move
 * return_27E66: */
void Obj6B_Type_Immobile(void)
{
}

/* 1 - Horizontally moving platform, small range
 * Movement has a(n imperfect) range of $40
 * !status.npc.x_flip - Move between -$3F and 0, starting at 0
 *  status.npc.x_flip - Move between -$40 and -1, starting at -$40
 * loc_27E68: */
void Obj6B_Horizontal(void)
{
	SETW(d1, 0x40);                       /* assume a range of $40 */
	d0 = 0;
	SETB(d0, r8(Oscillating_Data + 8));   /* range: 0..$3F */
	Obj6B_Horizontal_moveX();
}

/* 2 - Horizontally moving platform, large range
 * Movement has a(n imperfect) range of $80
 * loc_27E74: */
void Obj6B_Horizontal_long(void)
{
	SETW(d1, 0x80);                       /* assume a range of $80 */
	d0 = 0;
	SETB(d0, r8(Oscillating_Data + 0x1C)); /* range: 0..$7F */
	Obj6B_Horizontal_moveX();
}

void Obj6B_Horizontal_moveX(void)
{
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		SETW(d0, -W(d0));        /* flip range */
		SETW(d0, W(d0) + W(d1)); /* '' */
	}
/* .notReverse: */
	SETW(d1, r16(a0 + obj6B_x_origin));
	SETW(d1, W(d1) - W(d0));
	w16(a0 + x_pos, W(d1));
}

/* 3 - Vertically moving platform, small range
 * loc_27E96: */
void Obj6B_Vertical(void)
{
	SETW(d1, 0x40);                       /* assume a range of $40 */
	d0 = 0;
	SETB(d0, r8(Oscillating_Data + 8));   /* range: 0..$3F */
	Obj6B_Vertical_moveY();
}

/* 4 - Vertically moving platform, large range
 * loc_27EA2: */
void Obj6B_Vertical_long(void)
{
	SETW(d1, 0x80);                       /* assume a range of $80 */
	d0 = 0;
	SETB(d0, r8(Oscillating_Data + 0x1C)); /* range: 0..$7F */
	Obj6B_Vertical_moveY();
}

/* loc_27EAC: */
void Obj6B_Vertical_moveY(void)
{
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		SETW(d0, -W(d0));        /* flip range */
		SETW(d0, W(d0) + W(d1)); /* '' */
	}
/* loc_27EB8: .notReverse: */
	SETW(d1, r16(a0 + obj6B_y_origin));
	SETW(d1, W(d1) - W(d0));
	w16(a0 + y_pos, W(d1));
}

/* 5 - Platform that sinks once stood on
 * loc_27EC4: */
void Obj6B_Sinking(void)
{
	SETB(d0, r8(Oscillating_Data));            /* range: 0..$1F */
	SETW(d0, W(d0) >> 1);                      /* range: 0..$F */
	SETW(d0, W(d0) + r16(a0 + obj6B_y_origin)); /* bob on top of the lava */
	w16(a0 + y_pos, W(d0));                    /* '' */
	SETB(d1, r8(a0 + status));
	SETB(d1, B(d1) & standing_mask);
	if (B(d1) == 0)
		return;
	w8(a0 + subtype, r8(a0 + subtype) + 1); /* => Obj6B_Sink */
}

/* 6 - Platform as it is sinking
 * Platform accelerates downward until it goes under the level's lower
 * boundary*, then stops.
 * * This doesn't work as intended in MTZ due to the screen wrapping. The
 * platform can sometimes loop around and eventually come to a stop somewhere
 * above its starting position.
 * loc_27EE2: */
void Obj6B_Sink(void)
{
	d3 = r32(a0 + y_pos);
	SETW(d0, r16(a0 + y_vel)); /* align velocity with position */
	d0 = EXT16(W(d0));         /* '' */
	d0 <<= 8;                  /* '' */
	d3 += d0;                  /* apply velocity */
	w32(a0 + y_pos, d3);       /* '' */
	w16(a0 + y_vel, r16(a0 + y_vel) + 8);
	/* this check was likey adapted from Obj18, but doesn't work right with
	 * MTZ's screen wrapping */
	SETW(d0, r16(Camera_Max_Y_pos));
	SETW(d0, W(d0) + screen_height);
	if (W(d0) >= r16(a0 + y_pos))
		return;
	w8(a0 + subtype, 0); /* => Obj6B_Type_Immobile */
}

/* 7 - Platform that descends once stood on, accelerating towards its halfway
 * point, then decelerating to ease into its destination.
 * The destination is $E1 units below its starting point.
 * loc_27F10: */
void Obj6B_Descend(void)
{
	if (r8(a0 + obj6B_acceleration) == 0) { /* has movement started? */
		SETB(d0, r8(a0 + status));
		SETB(d0, B(d0) & standing_mask);
		if (B(d0) == 0)
			return;
		w8(a0 + obj6B_acceleration, 8);
	}
/* loc_27F26: .moveY: */
	ObjectMove(); /* JmpTo14_ObjectMove */
	w16(a0 + y_pos, r16(a0 + y_pos) & 0x7FF); /* wrap position */
	if (r16(a0 + y_vel) == 0x2A8)            /* has curve reached inflection point? */
		w8(a0 + obj6B_acceleration, -r8(a0 + obj6B_acceleration)); /* reverse curvature's sign */
/* loc_27F3C: .accelerate: */
	SETB(d1, r8(a0 + obj6B_acceleration));
	SETW(d1, EXT8(B(d1)));
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d1));
	if (r16(a0 + y_vel) != 0) /* branch, if stationary point isn't reached */
		return;
	w8(a0 + subtype, 0); /* => Obj6B_Type_Immobile */
}

/* 8 - Block used to construct a rotating stairway. Follows a square path
 * clockwise around its origin point. This subtype uses a radius of $10.
 * loc_27F4E: */
void Obj6B_Stair_smallest(void)
{
	SETW(d1, 0x10);                         /* assume a radius of $10 */
	d0 = 0;
	SETB(d0, r8(Oscillating_Data + 0x28));  /* range 0..$3F */
	SETW(d0, W(d0) >> 1);                   /* scale to 0..$1F */
	SETW(d3, r16(Oscillating_Data + 0x2A));
	Obj6B_Stair_tstCorner();
}

/* 9 - radius of $30
 * loc_27F60: */
void Obj6B_Stair_small(void)
{
	SETW(d1, 0x30);                         /* assume a radius of $30 */
	d0 = 0;
	SETB(d0, r8(Oscillating_Data + 0x2C));  /* range 0..$5F */
	SETW(d3, r16(Oscillating_Data + 0x2E));
	Obj6B_Stair_tstCorner();
}

/* $A - radius of $50. Left over from S1, but unused here.
 * loc_27F70: */
void Obj6B_Stair_large(void)
{
	SETW(d1, 0x50);                         /* assume a radius of $50 */
	d0 = 0;
	SETB(d0, r8(Oscillating_Data + 0x30));  /* range 0..$9E */
	SETW(d3, r16(Oscillating_Data + 0x32));
	Obj6B_Stair_tstCorner();
}

/* $B - radius of $70. Left over from S1, but unused here.
 * loc_27F80: */
void Obj6B_Stair_largest(void)
{
	SETW(d1, 0x70);                         /* assume a radius of $70 */
	d0 = 0;
	SETB(d0, r8(Oscillating_Data + 0x34));  /* range 0..$DE */
	SETW(d3, r16(Oscillating_Data + 0x36));
	Obj6B_Stair_tstCorner();
}

/* loc_27F8E: */
void Obj6B_Stair_tstCorner(void)
{
	if (W(d3) == 0) { /* has stair block reached a corner? */
		/* When the oscillator reaches a stationary point, that means
		 * the stair block has reached a corner and needs to change its
		 * movement direction, which is acheived by changing the flip flags. */
		w8(a0 + obj6B_base_flip, r8(a0 + obj6B_base_flip) + (1 << status_npc_x_flip));
		w8(a0 + obj6B_base_flip, r8(a0 + obj6B_base_flip) & (1 << status_npc_x_flip | 1 << status_npc_y_flip));
	}
/* loc_27F9C: .moveBlock: */
	SETB(d2, r8(a0 + obj6B_base_flip));
	SETB(d2, B(d2) & (1 << status_npc_x_flip | 1 << status_npc_y_flip));
	if (B(d2) == 0) {
		/* Case ~~y_flip && ~~x_flip (.leftToRight)
		 * Move x_pos from -radius to +radius, oscillator is counting up
		 * Offset y_pos by -radius */
		SETW(d0, W(d0) - W(d1));                      /* offset range by radius... */
		SETW(d0, W(d0) + r16(a0 + obj6B_x_origin));   /* ... center around origin... */
		w16(a0 + x_pos, W(d0));                       /* ... and move horizontally */
		SETW(d1, -W(d1));                             /* use -radius for y position */
		SETW(d1, W(d1) + r16(a0 + obj6B_y_origin));   /* '' */
		w16(a0 + y_pos, W(d1));                       /* '' */
		return;
	}
/* loc_27FBC: .topToBottom:
 * Case ~~y_flip && x_flip
 * Move y_pos from -radius to +radius, oscillator is counting down
 * Offset x_pos by +radius */
	SETB(d2, B(d2) - 1);
	if (B(d2) == 0) {
		SETW(d1, W(d1) - 1);                          /* account for range being off by 1 */
		SETW(d0, W(d0) - W(d1));                      /* offset range by radius... */
		SETW(d0, -W(d0));                             /* ... reverse motion... */
		SETW(d0, W(d0) + r16(a0 + obj6B_y_origin));   /* ... center around origin... */
		w16(a0 + y_pos, W(d0));                       /* ... and move vertically */
		SETW(d1, W(d1) + 1);                          /* undo change to radius */
		SETW(d1, W(d1) + r16(a0 + obj6B_x_origin));   /* use radius for x position */
		w16(a0 + x_pos, W(d1));                       /* '' */
		return;
	}
/* loc_27FDA: .rightToLeft:
 * Case y_flip && ~~x_flip
 * Move x_pos from +radius to -radius, oscillator is counting up
 * Offset y_pos by +radius */
	SETB(d2, B(d2) - 1);
	if (B(d2) == 0) {
		SETW(d1, W(d1) - 1);                          /* account for range being off by 1 */
		SETW(d0, W(d0) - W(d1));                      /* offset range by radius... */
		SETW(d0, -W(d0));                             /* ... reverse motion... */
		SETW(d0, W(d0) + r16(a0 + obj6B_x_origin));   /* ... center around origin... */
		w16(a0 + x_pos, W(d0));                       /* ... and move horizontally */
		SETW(d1, W(d1) + 1);                          /* undo change to radius */
		SETW(d1, W(d1) + r16(a0 + obj6B_y_origin));   /* use radius for y position */
		w16(a0 + y_pos, W(d1));                       /* '' */
		return;
	}
/* loc_27FF8: .bottomToTop:
 * Case y_flip && x_flip
 * Move y_pos from +radius to -radius, oscillator is counting down
 * Offset x_pos by -radius */
	SETW(d0, W(d0) - W(d1));                      /* offset range by radius... */
	SETW(d0, W(d0) + r16(a0 + obj6B_y_origin));   /* ... center around origin... */
	w16(a0 + y_pos, W(d0));                       /* ... and move vertically */
	SETW(d1, -W(d1));                             /* use -radius for x position */
	SETW(d1, W(d1) + r16(a0 + obj6B_x_origin));   /* '' */
	w16(a0 + x_pos, W(d1));                       /* '' */
}

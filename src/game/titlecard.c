/*
 * The level title card: loading its art and the object that slides its
 * parts in and out. s2.asm: Obj34 (Sprite_13C48), LoadTitleCardSS,
 * LoadTitleCard0, LoadTitleCard (loc_157D2), and DrawLevelTitleCard
 * (loc_15584), which fills in the card's coloured areas during V-int.
 */
#include "s2.h"

static void Obj34_Init(void);
static bool Obj34_Wait(void);
static void Obj34_BackgroundIn(void);
static void Obj34_BottomPartIn(void);
static void Obj34_LeftPartIn(void);
static void Obj34_ZoneName(void);
static void Obj34_Zone(void);
static void Obj34_ActNumber(void);
void Obj34_MoveTowardsTargetPosition(void);
static void Obj34_LeftPartOut(void);
static void Obj34_BottomPartOut(void);
static void Obj34_BackgroundOutInit(void);
static void Obj34_BackgroundOut(void);
static void Obj34_WaitAndGoAway(void);
static void Obj34_LoadStandardWaterAndAnimalArt(void);
static void loc_13EC4(void);
static void loc_157EC(void);
static void loc_15670(void);
static void sub_15792(void);

#define make_block_tile(addr, flx, fly, pal, pri) \
	((u32)((((pri) & 1) << 15) | (((pal) & 3) << 13) | (((fly) & 1) << 12) | (((flx) & 1) << 11) | ((addr) & tile_mask)))
#define make_block_tile_2p(addr, flx, fly, pal, pri) \
	((u32)((((pri) & 1) << 15) | (((pal) & 3) << 13) | (((fly) & 1) << 12) | (((flx) & 1) << 11) | (((addr) & tile_mask) >> 1)))
#define make_block_tile_pair(addr, flx, fly, pal, pri) \
	((make_block_tile(addr, flx, fly, pal, pri) << 16) | make_block_tile(addr, flx, fly, pal, pri))
#define make_block_tile_pair_2p(addr, flx, fly, pal, pri) \
	((make_block_tile_2p(addr, flx, fly, pal, pri) << 16) | make_block_tile_2p(addr, flx, fly, pal, pri))

/* ----------------------------------------------------------------------------
 * Object 34 - level title card (screen with red, yellow, and blue)
 * ----------------------------------------------------------------------------
 * Sprite_13C48: */
void Obj34(void) /* (note: screen-space obj) */
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj34_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: Obj34_Init(); break;              /*   0 - create all the title card objects */
	case 0x02: Obj34_BackgroundIn(); break;      /*   2 - the background, coming in */
	case 0x04: Obj34_BottomPartIn(); break;      /*   4 - the yellow part at the bottom, coming in */
	case 0x06: Obj34_LeftPartIn(); break;        /*   6 - the red part on the left, coming in */
	case 0x08: Obj34_ZoneName(); break;          /*   8 - the name of the zone, coming in */
	case 0x0A: Obj34_Zone(); break;              /*  $A - the word "ZONE", coming in */
	case 0x0C: Obj34_ActNumber(); break;         /*  $C - the act number, coming in */
	case 0x0E: Obj34_LeftPartOut(); break;       /*  $E - red part on the left, going out */
	case 0x10: Obj34_BottomPartOut(); break;     /* $10 - yellow part at the bottom, going out */
	case 0x12: Obj34_BackgroundOutInit(); break; /* $12 - the background, going out (first frame) */
	case 0x14: Obj34_BackgroundOut(); break;     /* $14 - the background, going out */
	case 0x16: Obj34_WaitAndGoAway(); break;     /* $16 - wait and go away, used by the zone name, "ZONE" and the act number */
	default:   not_yet_fatal("Obj34: routine outside Obj34_Index");
	}
}

/* loc_13C6E: */
static void Obj34_Init(void)
{
	a1 = a0;
	a2 = Obj34_TitleCardData;

	/* Obj34_TitleCardData (word_13CD4) holds, for each of the six parts:
	 * - the initial routine counter (byte)
	 * - the initial mapping frame (byte)
	 * - the width of the object (byte)
	 * - the number of frames before it appears on screen (byte)
	 * - the X position where it starts and where it will go back (word)
	 * - the X position to reach (word)
	 * - the Y position (word) */
	d1 = (Obj34_TitleCardData_End - Obj34_TitleCardData) / 0xA - 1;
	do {
		w8(a1 + id, ObjID_TitleCard); /* load obj34 */
		w8(a1 + routine, r8(a2)); a2 += 1;
		w32(a1 + mappings, MapUnc_TitleCards);
		w8(a1 + mapping_frame, r8(a2)); a2 += 1;
		w8(a1 + width_pixels, r8(a2)); a2 += 1;
		w8(a1 + anim_frame_duration, r8(a2)); a2 += 1;
		w16(a1 + x_pixel, r16(a2));
		w16(a1 + titlecard_x_source, r16(a2)); a2 += 2;
		w16(a1 + titlecard_x_target, r16(a2)); a2 += 2;
		w16(a1 + y_pixel, r16(a2)); a2 += 2;
		w8(a1 + render_flags, 0);
		a1 = a1 + next_object; /* a1=object */
	} while (dbf(&d1));

	w16(TitleCard_Bottom + titlecard_location, 0x26);
	w16(Vscroll_Factor_FG, 0);
	w16(Vscroll_Factor_P2_FG, (u16)-screen_height);

	clearRAM(Horiz_Scroll_Buf, Horiz_Scroll_Buf + HorizontalScrollBuffer_len);
}

/* sub_13D10:
 * Returns false where the original did `addq.w #4,sp`, which is: don't run
 * the code after the call to this routine. */
static bool Obj34_Wait(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1); /* subtract 1 */
	if (r8(a0 + anim_frame_duration) != 0)                          /* if it's not 0, branch */
		return false;
	w8(a0 + anim_frame_duration, 1); /* reset to 1 */
	return true;
}

/* loc_13D22: */
static void Obj34_BackgroundIn(void) /* the blue background (green when playing as Knuckles), coming in */
{
	d0 = 0x10;
	d1 = 8;
	/* if two-player mode is on (1) then set d6 to $FF, else set d6 to $00 */
	SETB(d6, r16(Two_player_mode) != 0 ? 0xFF : 0x00);
	if (B(d6) != 0) {
		d0 = 0x20;
		d1 = 7;
	}
	SETW(d2, r16(a0 + titlecard_location));
	if (W(d2) == W(d0))
		return;
	SETW(d2, lsl_w(W(d2), d1));
	SETW(d0, VRAM_Plane_A_Name_Table);
	SETW(d0, W(d0) + W(d2));
	w16(a0 + titlecard_vram_dest, W(d0));
	if (B(d6) != 0) {
		SETW(d2, W(d2) + VRAM_Plane_A_Name_Table_2P);
		w16(a0 + titlecard_vram_dest_2P, W(d2));
	}
	w16(a0 + titlecard_location, r16(a0 + titlecard_location) + 1);
}

/* loc_13D58: */
static void Obj34_BottomPartIn(void) /* the yellow part at the bottom, coming in */
{
	if (!Obj34_Wait())
		return;
	SETW(d0, r16(a0 + titlecard_location));
	if ((s16)W(d0) < 0) {
		Obj34_MoveTowardsTargetPosition();
		return;
	}
	SETW(d0, W(d0) + W(d0));
	SETW(d1, 0x80 * 0x14 / 2); /* $14 half-cells down (for 2P mode) */
	SETB(d6, r16(Two_player_mode) != 0 ? 0xFF : 0x00);
	if (B(d6) == 0)
		SETW(d1, W(d1) + W(d1)); /* double distance down for 1P mode */
	SETW(d2, VRAM_Plane_A_Name_Table);
	SETW(d2, W(d2) + W(d0));
	SETW(d2, W(d2) + W(d1));
	w16(a0 + titlecard_vram_dest, W(d2));
	if (B(d6) != 0) {
		SETW(d1, W(d1) + VRAM_Plane_A_Name_Table_2P);
		SETW(d1, W(d1) + W(d0));
		w16(a0 + titlecard_vram_dest_2P, W(d1));
	}
	w16(a0 + titlecard_location, r16(a0 + titlecard_location) - 2);
	w16(a0 + titlecard_split_point, r16(a0 + titlecard_location));
	/* if titlecard_location(a0) is 6, then set it to $FF, else set it to $00
	 * (seq: only the high byte of the word is written) */
	w8(a0 + titlecard_location, r16(a0 + titlecard_location) == 6 ? 0xFF : 0x00);
	Obj34_MoveTowardsTargetPosition();
}

/* loc_13DA6: */
static void Obj34_LeftPartIn(void) /* the red part on the left, coming in */
{
	if (!Obj34_Wait())
		return;
	if ((s16)r16(a0 + titlecard_location) < 0) {
		Obj34_MoveTowardsTargetPosition();
		return;
	}
	w16(a0 + titlecard_vram_dest, VRAM_Plane_A_Name_Table);
	if (r16(Two_player_mode) != 0)
		w16(a0 + titlecard_vram_dest_2P, VRAM_Plane_A_Name_Table_2P);
	w16(a0 + titlecard_location, r16(a0 + titlecard_location) + 2);
	w16(a0 + titlecard_split_point, r16(a0 + titlecard_location));
	w8(a0 + titlecard_location, r16(a0 + titlecard_location) == 0xE ? 0xFF : 0x00);
	Obj34_MoveTowardsTargetPosition();
}

/* loc_13DDC: */
static void Obj34_ZoneName(void) /* the name of the zone, coming in */
{
	if (!Obj34_Wait())
		return;
	w8(a0 + mapping_frame, r8(Current_Zone));
	Obj34_MoveTowardsTargetPosition();
}

/* loc_13DE8: */
static void Obj34_Zone(void) /* the word "ZONE", coming in */
{
	if (!Obj34_Wait())
		return;
	Obj34_MoveTowardsTargetPosition();
}

/* loc_13DEE: */
static void Obj34_ActNumber(void) /* the act number, coming in */
{
	if (!Obj34_Wait())
		return;
	SETB(d0, r8(Current_Zone));       /* get the current zone */
	if (B(d0) == sky_chase_zone       /* is it Sky Chase? */
	    || B(d0) == wing_fortress_zone /* is it Wing Fortress? */
	    || B(d0) == death_egg_zone) {  /* is it Death Egg Zone? */
		DeleteObject();               /* BranchTo9_DeleteObject */
		return;
	}
	SETB(d1, r8(Current_Act));        /* get the current act */
	SETB(d1, B(d1) + 0x12);           /* add $12 to it (this is the index of the "1" frame in the mappings) */
	if (B(d0) == metropolis_zone_2)   /* are we in Metropolis Zone Act 3? */
		d1 = 0x14;                    /* use the "3" frame instead */
	w8(a0 + mapping_frame, B(d1));    /* set the mapping frame */
	Obj34_MoveTowardsTargetPosition();
}

/* sub_13E1C: */
void Obj34_MoveTowardsTargetPosition(void)
{
	d0 = 0x10; /* Movement speed */
	SETW(d1, r16(a0 + x_pixel));
	if (W(d1) != r16(a0 + titlecard_x_target)) {
		if (!(W(d1) > r16(a0 + titlecard_x_target)))
			SETW(d0, -W(d0));
		w16(a0 + x_pixel, r16(a0 + x_pixel) - W(d0));
		/* If target lies very far off-screen, then don't bother trying to display it.
		 * This is because the sprite coordinates are prone to overflow and underflow. */
		if (r16(a0 + x_pixel) > 0x200)
			return;
	}
	/* .display: */
	DisplaySprite();
}

/* loc_13E42: */
static void Obj34_LeftPartOut(void) /* red part on the left, going out */
{
	SETW(d0, r16(a0 + titlecard_location));
	if ((s16)W(d0) < 0) {
		w8(a0 + (TitleCard_Bottom - TitleCard_Left) + routine, 0x10);
		w16(a0 + (TitleCard_Bottom - TitleCard_Left) + titlecard_location, 0);
		DeleteObject(); /* BranchTo9_DeleteObject */
		return;
	}
	SETW(d0, W(d0) + W(d0));
	w16(a0 + titlecard_vram_dest, VRAM_Plane_A_Name_Table);
	w16(a0 + titlecard_vram_dest, r16(a0 + titlecard_vram_dest) + W(d0));
	if (r16(Two_player_mode) != 0) {
		w16(a0 + titlecard_vram_dest_2P, VRAM_Plane_A_Name_Table_2P);
		w16(a0 + titlecard_vram_dest_2P, r16(a0 + titlecard_vram_dest_2P) + W(d0));
	}
	w16(a0 + titlecard_location, r16(a0 + titlecard_location) - 4);
	if (r16(a0 + titlecard_location) == (u16)-2)
		w16(a0 + titlecard_location, 0);
	loc_13EC4();
}

/* loc_13E84: */
static void Obj34_BottomPartOut(void) /* yellow part at the bottom, going out */
{
	SETW(d0, r16(a0 + titlecard_location));
	if (W(d0) == 0x28) {
		w8(a0 + (TitleCard_Background - TitleCard_Bottom) + routine, 0x12);
		DeleteObject(); /* BranchTo9_DeleteObject */
		return;
	}
	SETW(d0, W(d0) + W(d0));
	SETW(d1, 0x80 * 0x14 / 2); /* $14 half-cells down (for 2P mode) */
	SETB(d6, r16(Two_player_mode) != 0 ? 0xFF : 0x00);
	if (B(d6) == 0)
		SETW(d1, W(d1) + W(d1)); /* double distance down for 1P mode */
	SETW(d2, VRAM_Plane_A_Name_Table);
	SETW(d2, W(d2) + W(d0));
	SETW(d2, W(d2) + W(d1));
	w16(a0 + titlecard_vram_dest, W(d2));
	if (B(d6) != 0) {
		SETW(d1, W(d1) + VRAM_Plane_A_Name_Table_2P);
		SETW(d1, W(d1) + W(d0));
		w16(a0 + titlecard_vram_dest_2P, W(d1));
	}
	w16(a0 + titlecard_location, r16(a0 + titlecard_location) + 4);
	loc_13EC4();
}

static void loc_13EC4(void)
{
	d0 = 0x20;
	SETW(d1, r16(a0 + x_pixel));
	if (W(d1) == r16(a0 + titlecard_x_source))
		return;
	if (!(W(d1) > r16(a0 + titlecard_x_source)))
		SETW(d0, -W(d0));
	w16(a0 + x_pixel, r16(a0 + x_pixel) - W(d0));
	/* If target lies very far off-screen, then don't bother trying to display it.
	 * This is because the sprite coordinates are prone to overflow and underflow. */
	if (r16(a0 + x_pixel) > 0x200)
		return;
	DisplaySprite();
}

/* loc_13EE6: */
static void Obj34_BackgroundOutInit(void) /* the background, going out */
{
	u32 saved_a0 = a0;
	u32 saved_d7 = d7;
	DeformBgLayer();
	d7 = saved_d7;
	a0 = saved_a0; /* load 0bj address */
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + titlecard_location, 0xF0);
	Obj34_BackgroundOut();
}

/* loc_13EFE: */
static void Obj34_BackgroundOut(void)
{
	SETW(d0, r16(a0 + titlecard_location));
	SETW(d0, W(d0) - 0x20);
	if (W(d0) == (u16)-0x30) {
		DeleteObject(); /* BranchTo9_DeleteObject */
		return;
	}
	w16(a0 + titlecard_location, W(d0));
	w16(a0 + titlecard_vram_dest, W(d0));
}

/* loc_13F18: */
static void Obj34_WaitAndGoAway(void)
{
	if (r16(a0 + anim_frame_duration) != 0) {
		w16(a0 + anim_frame_duration, r16(a0 + anim_frame_duration) - 1);
		DisplaySprite();
		return;
	}
	d0 = 0x20;
	SETW(d1, r16(a0 + x_pixel));
	if (W(d1) == r16(a0 + titlecard_x_source)) {
		Obj34_LoadStandardWaterAndAnimalArt();
		return;
	}
	if (!(W(d1) > r16(a0 + titlecard_x_source)))
		SETW(d0, -W(d0));
	w16(a0 + x_pixel, r16(a0 + x_pixel) - W(d0));
	/* If target lies very far off-screen, then don't bother trying to display it.
	 * This is because the sprite coordinates are prone to overflow and underflow. */
	if (r16(a0 + x_pixel) > 0x200) {
		Obj34_LoadStandardWaterAndAnimalArt();
		return;
	}
	DisplaySprite();
}

/* loc_13F44: */
static void Obj34_LoadStandardWaterAndAnimalArt(void)
{
	if (a0 == TitleCard_ZoneName) { /* is this the zone name object? */
		                            /* if not, just delete the title card */
		d0 = PLCID_StdWtr;          /* load the standard water graphics */
		LoadPLC();
		d0 = 0;
		SETB(d0, r8(Current_Zone));
		SETB(d0, r8(Animal_PLCTable + EXT16(W(d0)))); /* load the animal graphics for the current zone */
		LoadPLC();
	}
	DeleteObject(); /* delete the title card object */
}

/* ===========================================================================
 * loc_157A4 */
void LoadTitleCardSS(void)
{
	u32 saved_d0 = d0;
	u32 saved_a0 = a0;
	LoadTitleCard0();
	d0 = saved_d0;
	a0 = saved_a0;
	loc_157EC();
}

/* sub_157B0: */
void LoadTitleCard0(void)
{
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_TitleCard), VRAM, WRITE));
	a0 = ArtNem_TitleCard;
	NemDec();
	a4 = Level_Layout;
	a0 = ArtNem_TitleCard2;
	NemDecToRAM();
}

/* loc_157D2: */
void LoadTitleCard(void)
{
	LoadTitleCard0();
	d0 = 0;
	SETB(d0, r8(Current_Zone));
	SETB(d0, r8(Off_TitleCardLetters + EXT16(W(d0))));
	a0 = TitleCardLetters;
	a0 = a0 + EXT16(W(d0));
	d0 = vdpComm(tiles_to_bytes(ArtTile_LevelName), VRAM, WRITE);
	loc_157EC();
}

/* Sends the letters listed at a0 (pairs of: offset into the decompressed
 * letter art in units of tiles, width in units of 8 pixels; ends at a
 * negative byte) from Level_Layout to VRAM. */
static void loc_157EC(void)
{
	/* move #$2700,sr */
	a1 = Level_Layout;
	a6 = VDP_data_port;
	w32(a6 + 4, d0);

	for (;;) { /* loc_157FE: */
		d0 = 0;
		SETB(d0, r8(a0)); a0 += 1;
		if ((s8)B(d0) < 0)
			break; /* loc_1581A */
		SETW(d0, W(d0) << 5);
		a2 = a1 + EXT16(W(d0));
		d1 = 0;
		SETB(d1, r8(a0)); a0 += 1;
		SETW(d1, W(d1) << 3);
		SETW(d1, W(d1) - 1);

		do { /* loc_15812: */
			w32(a6, r32(a2)); a2 += 4;
		} while (dbf(&d1));
	}
	/* loc_1581A: move #$2300,sr */
}

/* ===========================================================================
 * loc_15584: level title card drawing function called from Vint */
void DrawLevelTitleCard(void)
{
	a6 = VDP_data_port;
	if (r16(TitleCard_ZoneName + titlecard_leaveflag) != 0) {
		loc_15670();
		return;
	}
	d5 = 0x3F;
	d6 = make_block_tile_pair(ArtTile_ArtNem_TitleCard + 0x5A, 0, 0, 0, 1);
	if (r16(Two_player_mode) != 0) {
		d5 = 0x1F;
		d6 = make_block_tile_pair_2p(ArtTile_ArtNem_TitleCard + 0x5A, 0, 0, 0, 1);
	}

	/* loc_155A8: */
	a0 = TitleCard_Background + titlecard_vram_dest;
	d7 = 1; /* Once for P1, once for P2 (if in 2p mode) */

	do { /* loc_155AE: */
		SETW(d0, r16(a0)); a0 += 2;
		if (W(d0) != 0) {
			w16(a0 - 2, 0);
			sub_15792();
			w32(a6 + (VDP_control_port - VDP_data_port), d0);
			SETW(d4, W(d5));

			do { /* loc_155C0: */
				w32(a6, d6);
			} while (dbf(&d4));
		}
		/* loc_155C6: */
	} while (dbf(&d7));
	d1 = 0x26;
	SETW(d1, W(d1) - r16(TitleCard_Bottom + titlecard_split_point));
	SETW(d1, W(d1) >> 1);
	SETW(d1, W(d1) - 1);
	d5 = 7;
	d6 = make_block_tile_pair(ArtTile_ArtNem_TitleCard + 0x5C, 0, 0, 1, 1);
	if (r16(Two_player_mode) != 0) {
		d5 = 3;
		d6 = make_block_tile_pair_2p(ArtTile_ArtNem_TitleCard + 0x5C, 0, 0, 1, 1);
	}

	/* loc_155EA: */
	a0 = TitleCard_Bottom + titlecard_vram_dest;
	d7 = 1; /* Once for P1, once for P2 (if in 2p mode) */

	do { /* loc_155F0: */
		SETW(d0, r16(a0)); a0 += 2;
		if (W(d0) != 0) {
			w16(a0 - 2, 0);
			sub_15792();
			SETW(d4, W(d5));

			do { /* loc_155FE: */
				w32(a6 + (VDP_control_port - VDP_data_port), d0);
				SETW(d3, W(d1));

				do { /* loc_15604: */
					w32(a6, d6);
				} while (dbf(&d3));
				d0 += vdpCommDelta(gameplay_plane_width / tile_width * 2);
			} while (dbf(&d4));
		}
		/* loc_15614: */
	} while (dbf(&d7));
	SETW(d1, r16(TitleCard_Left + titlecard_split_point)); /* horizontal draw from left until this position */
	SETW(d1, W(d1) - 1);
	d5 = 0xD;
	d6 = make_block_tile_pair(ArtTile_ArtNem_TitleCard + 0x58, 0, 0, 0, 1); /* VRAM location of graphic to fill on left side */
	if (r16(Two_player_mode) != 0) {
		d5 = 6;
		d6 = make_block_tile_pair_2p(ArtTile_ArtNem_TitleCard + 0x58, 0, 0, 0, 1); /* VRAM location of graphic to fill on left side (2p) */
	}

	/* loc_15634: */
	a0 = TitleCard_Left + titlecard_vram_dest; /* obj34 red title card left side part */
	d7 = 1; /* Once for P1, once for P2 (if in 2p mode) */
	w16(a6 + (VDP_control_port - VDP_data_port), 0x8F80); /* VRAM pointer increment: $0080 */

	do { /* loc_15640: */
		SETW(d0, r16(a0)); a0 += 2;
		if (W(d0) != 0) {
			w16(a0 - 2, 0);
			sub_15792();
			SETW(d4, W(d1));

			do { /* loc_1564E: */
				w32(a6 + (VDP_control_port - VDP_data_port), d0);
				SETW(d3, W(d5));

				do { /* loc_15654: */
					w32(a6, d6);
				} while (dbf(&d3));
				d0 += vdpCommDelta(0x0002);
			} while (dbf(&d4));
		}
		/* loc_15664: */
	} while (dbf(&d7));
	w16(a6 + (VDP_control_port - VDP_data_port), 0x8F02); /* VRAM pointer increment: $0002 */
}

/* The card is leaving: put back what it covered. */
static void loc_15670(void)
{
	d3 = 9;
	d4 = 3;
	d5 = make_block_tile_pair(ArtTile_ArtNem_TitleCard + 0x5A, 0, 0, 0, 1);
	d6 = make_block_tile_pair(ArtTile_ArtNem_TitleCard + 0x5C, 0, 0, 1, 1);
	if (r16(Two_player_mode) != 0) {
		d3 = 4;
		d4 = 1;
		d5 = make_block_tile_pair_2p(ArtTile_ArtNem_TitleCard + 0x5A, 0, 0, 0, 1);
		d6 = make_block_tile_pair_2p(ArtTile_ArtNem_TitleCard + 0x5C, 0, 0, 1, 1);
	}
	a0 = TitleCard_Left + titlecard_vram_dest;
	d7 = 1; /* Once for P1, once for P2 (if in 2p mode) */
	w16(a6 + (VDP_control_port - VDP_data_port), 0x8F80); /* VRAM pointer increment: $0080 */

	do { /* loc_156A2: */
		SETW(d0, r16(a0)); a0 += 2;
		if (W(d0) != 0) {
			w16(a0 - 2, 0);
			sub_15792();
			d2 = 3;

			do { /* loc_156B0: */
				w32(a6 + (VDP_control_port - VDP_data_port), d0);

				SETW(d1, W(d3));
				do {
					w32(a6, d5);
				} while (dbf(&d1));

				SETW(d1, W(d4));
				do {
					w32(a6, d6);
				} while (dbf(&d1));

				d0 += vdpCommDelta(0x0002);
			} while (dbf(&d2));
		}
		/* loc_156CE: */
	} while (dbf(&d7));
	w16(a6 + (VDP_control_port - VDP_data_port), 0x8F02); /* VRAM pointer increment: $0002 */
	d5 = 7;
	d6 = make_block_tile_pair(ArtTile_ArtNem_TitleCard + 0x5A, 0, 0, 0, 1);
	if (r16(Two_player_mode) != 0) {
		d5 = 3;
		d6 = make_block_tile_pair_2p(ArtTile_ArtNem_TitleCard + 0x5A, 0, 0, 0, 1);
	}
	a0 = TitleCard_Bottom + titlecard_vram_dest;
	d7 = 1; /* Once for P1, once for P2 (if in 2p mode) */

	do { /* loc_156F4: */
		SETW(d0, r16(a0)); a0 += 2;
		if (W(d0) != 0) {
			w16(a0 - 2, 0);
			sub_15792();

			SETW(d4, W(d5));
			do {
				w32(a6 + (VDP_control_port - VDP_data_port), d0);
				w32(a6, d6);
				w32(a6, d6);
				d0 += vdpCommDelta(gameplay_plane_width / tile_width * 2);
			} while (dbf(&d4));
		}
		/* loc_15714: */
	} while (dbf(&d7));
	SETW(d4, r16(TitleCard_Background + titlecard_vram_dest));
	if (W(d4) != 0) {
		/* Initialize plane A for both players; we have to do this here as otherwise
		 * it will appear corrupted when the title card leaves. */
		a5 = a6 + (VDP_control_port - VDP_data_port);
		if (r16(Two_player_mode) != 0) {
			a3 = Camera_X_pos_P2;
			a4 = Level_Layout;
			SETW(d2, vdpComm(VRAM_Plane_A_Name_Table_2P, VRAM, WRITE) >> 16);

			d6 = 1;
			do {
				u32 saved_d4 = d4, saved_d5 = d5, saved_d6 = d6;
				d5 = (u32)-0x10;
				SETW(d1, W(d4));
				CalculateVRAMAddressOfBlockForPlayer2();
				SETW(d4, W(d1));
				d5 = (u32)-0x10;
				d6 = 0x1F;
				DrawBlockRow_CustomWidth();
				d4 = saved_d4; d5 = saved_d5; d6 = saved_d6;
				SETW(d4, W(d4) + 0x10);
			} while (dbf(&d6));
		}

		/* loc_15758: */
		a3 = Camera_X_pos;
		a4 = Level_Layout;
		SETW(d2, vdpComm(VRAM_Plane_A_Name_Table, VRAM, WRITE) >> 16);
		SETW(d4, r16(TitleCard_Background + titlecard_vram_dest));

		d6 = 2 - 1; /* Do two rows */
		do {
			u32 saved_d4 = d4, saved_d5 = d5, saved_d6 = d6;
			d5 = (u32)-16;
			SETW(d1, W(d4));
			CalculateVRAMAddressOfBlockForPlayer1();
			SETW(d4, W(d1));
			d5 = (u32)-16;
			d6 = 64 / 2 - 1;
			DrawBlockRow_CustomWidth();
			d4 = saved_d4; d5 = saved_d5; d6 = saved_d6;
			SETW(d4, W(d4) + 16);
		} while (dbf(&d6));
	}

	/* loc_1578C: */
	w16(TitleCard_Background + titlecard_vram_dest, 0);
}

/* ---------------------------------------------------------------------------
 * Subroutine to convert a VRAM address into a 32-bit VRAM write command word
 * Input:
 *	d0	VRAM address (word)
 * Output:
 *	d0	32-bit VDP command word for a VRAM write to specified address.
 * --------------------------------------------------------------------------- */
static void sub_15792(void)
{
	d0 &= 0xFFFF;
	d0 <<= 2;
	SETW(d0, W(d0) >> 2);
	SETW(d0, W(d0) | (vdpComm(0x0000, VRAM, WRITE) >> 16));
	d0 = d0 << 16 | d0 >> 16;
}

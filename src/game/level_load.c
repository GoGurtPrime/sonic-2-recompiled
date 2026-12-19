/*
 * Loading a level's data. s2.asm: Level_SetPlayerMode, InitPlayers,
 * LoadCollisionIndexes, SetLevelEndType, CheckLoadSignpostArt, LoadZoneTiles,
 * LevelSizeLoad, InitCameraValues, loadZoneBlockMaps, loadLevelLayout,
 * ConvertCollisionArray, LoadAnimatedBlocks, the InitCam_ routines of every
 * zone, ConvertHalfOf256x256ChunkToTwo128x128Chunks.
 */
#include "s2.h"

/* ror.b #1,d0 */
#define ROR_B_1(r) SETB(r, B(r) >> 1 | B(r) << 7)

/* ---------------------------------------------------------------------------
 * Subroutine to set the player mode, which is forced to Sonic and Tails in
 * the demo mode and in 2P mode
 * ---------------------------------------------------------------------------
 * sub_4450: */
void Level_SetPlayerMode(void)
{
	if (r8(Game_Mode) != (GameModeID_TitleCard | GameModeID_Demo) /* pre-level demo mode? */
	    && r16(Two_player_mode) == 0) {                           /* 2P mode? */
		w16(Player_mode, r16(Player_option)); /* use the option chosen in the Options screen */
		return;
	}
	w16(Player_mode, 0); /* force Sonic and Tails */
}

/* sub_446E: */
void InitPlayers(void)
{
	SETW(d0, r16(Player_mode));
	if (W(d0) != 0)
		goto InitPlayers_Alone; /* branch if this isn't a Sonic and Tails game */

	w8(MainCharacter + id, ObjID_Sonic);     /* load Obj01 Sonic object at $FFFFB000 */
	w8(Sonic_Dust + id, ObjID_SpindashDust); /* load Obj08 Sonic's spindash dust/splash object at $FFFFD100 */

	if (r8(Current_Zone) == wing_fortress_zone)
		return; /* skip loading Tails if this is WFZ */
	if (r8(Current_Zone) == death_egg_zone)
		return; /* skip loading Tails if this is DEZ */
	if (r8(Current_Zone) == sky_chase_zone)
		return; /* skip loading Tails if this is SCZ */

	w8(Sidekick + id, ObjID_Tails); /* load Obj02 Tails object at $FFFFB040 */
	w16(Sidekick + x_pos, r16(MainCharacter + x_pos));
	w16(Sidekick + y_pos, r16(MainCharacter + y_pos));
	w16(Sidekick + x_pos, r16(Sidekick + x_pos) - 0x20);
	w16(Sidekick + y_pos, r16(Sidekick + y_pos) + 4);
	w8(Tails_Dust + id, ObjID_SpindashDust); /* load Obj08 Tails' spindash dust/splash object at $FFFFD140 */
	return;

/* loc_44BE: */
InitPlayers_Alone: /* either Sonic or Tails but not both */
	SETW(d0, W(d0) - 1);
	if (W(d0) != 0)
		goto InitPlayers_TailsAlone; /* branch if this is a Tails alone game */

	w8(MainCharacter + id, ObjID_Sonic);     /* load Obj01 Sonic object at $FFFFB000 */
	w8(Sonic_Dust + id, ObjID_SpindashDust); /* load Obj08 Sonic's spindash dust/splash object at $FFFFD100 */
	return;

/* loc_44D0: */
InitPlayers_TailsAlone:
	w8(MainCharacter + id, ObjID_Tails);     /* load Obj02 Tails object at $FFFFB000 */
	w8(Tails_Dust + id, ObjID_SpindashDust); /* load Obj08 Tails' spindash dust/splash object at $FFFFD100 */
	w16(MainCharacter + y_pos, r16(MainCharacter + y_pos) + 4);
}

/* sub_49BC: */
void LoadCollisionIndexes(void)
{
	u16 saved_d0;

	d0 = 0;
	SETB(d0, r8(Current_Zone));
	SETW(d0, W(d0) << 2);
	w32(Collision_addr, Primary_Collision);
	saved_d0 = W(d0); /* move.w d0,-(sp) */
	a0 = r32(Off_ColP + EXT16(W(d0)));
	a1 = Primary_Collision;
	KosDec();
	SETW(d0, saved_d0); /* move.w (sp)+,d0 */
	a0 = r32(Off_ColS + EXT16(W(d0)));
	a1 = Secondary_Collision;
	KosDec();
}

/* ---------------------------------------------------------------------------
 * Subroutine to determine if a level ends in signpost or animal capsule.
 * ---------------------------------------------------------------------------
 * sub_4BD2: */
void SetLevelEndType(void)
{
	w16(Level_Has_Signpost, 0);        /* set level type to non-signpost */
	if (r16(Two_player_mode) == 0) {   /* is this two-player mode? */
		switch (r16(Current_ZoneAndAct)) {
		case emerald_hill_zone_act_2:  /* check for EHZ2 */
		case metropolis_zone_act_3:    /* and MTZ3 */
		case wing_fortress_zone_act_1: /* and WFZ1 (useless, level has no goal) */
		case hill_top_zone_act_2:      /* and HTZ2 */
		case oil_ocean_zone_act_2:     /* and OOZ2 */
		case mystic_cave_zone_act_2:   /* and MCZ2 */
		case casino_night_zone_act_2:  /* and CNZ2 */
		case chemical_plant_zone_act_2: /* and CPZ2 */
		case death_egg_zone_act_1:     /* and DEZ1 (useless, level has no goal) */
		case aquatic_ruin_zone_act_2:  /* and ARZ2 */
		case sky_chase_zone_act_1:     /* and SCZ1 (useless, level has no goal) */
			return;
		}
	}

	/* loc_4C40: LevelEnd_SetSignpost: */
	w16(Level_Has_Signpost, 1); /* set level type to signpost */
}

/* ---------------------------------------------------------------------------
 * End-of-act signpost pattern loading subroutine. Also locks left boundary.
 * ---------------------------------------------------------------------------
 * sub_4C48: */
void CheckLoadSignpostArt(void)
{
	if (r16(Level_Has_Signpost) == 0)   /* does this level end in a signpost? */
		return;                         /* if not, do not lock screen or load art */
	if (r16(Debug_placement_mode) != 0) /* is debug mode being used? */
		return;                         /* if not, do not lock screen or load art */

	SETW(d0, r16(Camera_X_pos));     /* get current X-camera position */
	SETW(d1, r16(Camera_Max_X_pos)); /* get right level boundary */
	SETW(d1, W(d1) - 0x100);         /* check for $100 pixels before the right boundary */
	if ((s16)W(d0) < (s16)W(d1))     /* has Sonic reached the right edge of the level? */
		goto checkTails;             /* if not, branch */

	if (r8(Update_HUD_timer) == 0)   /* has time already stopped from touching the signpost? */
		goto checkTails;             /* if yes, branch */
	if (W(d1) == r16(Camera_Min_X_pos)) /* has left boundary already been locked? */
		goto checkTails;             /* if yes, branch */
	w16(Camera_Min_X_pos, W(d1));    /* lock left level boundary to current screen position */
	if (r16(Two_player_mode) != 0)   /* is this two-player mode? */
		return;                      /* if not, do not load art (2P signposts are dynamically loaded) */
	d0 = PLCID_Signpost;             /* load signpost patterns */
	LoadPLC2();                      /* add to new PLC queue */
	return;

/* loc_4C80: SignpostUpdateTailsBounds: */
checkTails:
	if (r16(Two_player_mode) == 0)   /* is this two-player mode? */
		return;                      /* if not, branch (Tails cannot lock the screen in 1P mode) */

	SETW(d0, r16(Camera_X_pos_P2));  /* get Tails' current X-camera position */
	SETW(d1, r16(Tails_Max_X_pos));  /* get Tails' right level boundary */
	SETW(d1, W(d1) - 0x100);         /* check for $100 pixels before Tails' right boundary */
	if ((s16)W(d0) < (s16)W(d1))     /* has Tails reached the right edge of the level? */
		return;                      /* if not, branch */

	if (r8(Update_HUD_timer_2P) == 0) /* has Tails' timer already stopped from touching the signpost? */
		return;                      /* if yes, branch */
	if (W(d1) == r16(Tails_Min_X_pos)) /* has Tails' left boundary already been locked? */
		return;                      /* if yes, branch */
	w16(Tails_Min_X_pos, W(d1));     /* lock Tails' left level boundary to current screen position */
}

/* ---------------------------------------------------------------------------
 * Subroutine to load 8x8 level tiles into VRAM
 * ---------------------------------------------------------------------------
 * sub_4E98: */
void LoadZoneTiles(void)
{
	u16 saved_d7;

	d0 = 0;                          /* clear d0 */
	SETB(d0, r8(Current_Zone));      /* get zone ID to load */
	SETW(d0, W(d0) + W(d0));         /* d0 = 2 */
	SETW(d0, W(d0) + W(d0));         /* d0 = 4 */
	SETW(d1, W(d0));                 /* d0 = 4, d1 = 4 */
	SETW(d0, W(d0) + W(d0));         /* d0 = 8 */
	SETW(d0, W(d0) + W(d1));         /* d0 = 12, size of a level art load block */
	a2 = LevelArtPointers;           /* load level header data */
	a2 = a2 + EXT16(W(d0));          /* advance to level header for current zone */

	d0 = r32(a2);                    /* get 8x8 data pointer from level header */
	a2 += 4;
	d0 &= 0xFFFFFF;                  /* mask out the 1st PLC entry */
	a0 = d0;                         /* move to a0 (for decompression) */
	a1 = Chunk_Table;                /* set temporary target RAM buffer for 8x8 tiles */
	KosDec();                        /* decompress Kosinski-compressed tile data to buffer */

	SETW(d3, W(a1));                 /* set location to load tiles into VRAM */
	/* a1 contains (Chunk_Table + size of decompressed data) due to the call to KosDec,
	 * which means that d3 is the length of the data that should be decompressed. */

	if (r8(Current_Zone) == hill_top_zone) { /* is this HTZ? */
		a0 = ArtKos_HTZ;             /* load 8x8 patch tiles into a0 */
		a1 = Chunk_Table + tiles_to_bytes(ArtTile_ArtKos_NumTiles_HTZ_Main); /* set temporary target RAM buffer for 8x8 patch tiles */
		KosDec();                    /* decompress Kosinski-compressed tile data to buffer */
		SETW(d3, tiles_to_bytes(ArtTile_ArtKos_NumTiles_HTZ)); /* set location to load tiles into VRAM */
	}

	/* .notHTZ: */
	if (r8(Current_Zone) == wing_fortress_zone) { /* is this WFZ? */
		a0 = ArtKos_WFZ;             /* load 8x8 patch tiles into a0 */
		a1 = Chunk_Table + tiles_to_bytes(ArtTile_ArtKos_NumTiles_WFZ_Main); /* set temporary target RAM buffer for 8x8 patch tiles */
		KosDec();                    /* decompress Kosinski-compressed tile data to buffer */
		SETW(d3, tiles_to_bytes(ArtTile_ArtKos_NumTiles_WFZ)); /* set location to load tiles into VRAM */
	}

	/* .notWFZ: */
	if (r8(Current_Zone) == death_egg_zone) /* is this DEZ? */
		SETW(d3, tiles_to_bytes(ArtTile_ArtKos_NumTiles_DEZ)); /* set location to load tiles into VRAM */

	/* .notDEZ: */
	/* How the below code works is that it calculates the length of the data in order to
	 * determine how much needs to be decompressed using the DMA queue, as Kosinski cannot
	 * directly decompress graphics to VRAM. This decompresses $1000 bytes of data at a time
	 * in order to not potentially overflow into other parts of RAM. Sonic 3 would use this
	 * as a basis for Kosinki Moduled. */
	SETW(d7, W(d3));                 /* move d3 to d7 for separate calculations */
	SETW(d3, W(d3) & 0xFFF);         /* remove high nibble of the high byte of the data, */
	SETW(d3, W(d3) >> 1);            /* half the value of d3 so we get the DMA transfer length */
	SETW(d7, W(d7) << 4 | W(d7) >> 12); /* rotate left length of decompressed data by one nibble */
	SETW(d7, W(d7) & 0xF);           /* only keep the low nibble of the low byte */

	do { /* .loop: */
		SETW(d2, W(d7));             /* move d7 to d2 */
		SETW(d2, W(d2) << 7);        /* shift d2 left by $C, d2 is now the size of the decompressed file rounded down to the nearest $1000 bytes, d2 becomes the 'destination address' */
		SETW(d2, W(d2) << 5);        /* (see above; we can only shift bits up to 7 times per instruction) */
		d1 = 0xFFFFFF;               /* fill d1 with $FF */
		SETW(d1, W(d2));             /* move d2 to d1, overwriting the last word of $FF's with d2, this turns d1 into 'Chunk_Table'+'however many $1000 bytes the decompressed art is', d1 becomes the 'source address' */
		QueueDMATransfer();          /* transfer decompressed graphics into VRAM */
		saved_d7 = W(d7);            /* store d7 in the stack */
		w8(Vint_routine, VintID_TitleCard); /* set VBlank routine to $0C */
		WaitForVint();               /* wait until VBlank has finished */
		RunPLC_RAM();                /* decompress other graphics if needed */
		SETW(d7, saved_d7);          /* restore d7 from the stack */
		SETW(d3, 0x1000 / 2);        /* force DMA transfer length to $1000/2 */
	} while (dbf(&d7));              /* loop for each $1000 bytes */
}

/* ---------------------------------------------------------------------------
 * Subroutine to load level boundaries and start locations
 * ---------------------------------------------------------------------------
 * sub_BFBC: */
void LevelSizeLoad(void)
{
	w16(Scroll_flags, 0);
	w16(Scroll_flags_BG, 0);
	w16(Scroll_flags_BG2, 0);
	w16(Scroll_flags_BG3, 0);
	w16(Scroll_flags_P2, 0);
	w16(Scroll_flags_BG_P2, 0);
	w16(Scroll_flags_BG2_P2, 0);
	w16(Scroll_flags_BG3_P2, 0);
	w16(Scroll_flags_copy, 0);
	w16(Scroll_flags_BG_copy, 0);
	w16(Scroll_flags_BG2_copy, 0);
	w16(Scroll_flags_BG3_copy, 0);
	w16(Scroll_flags_copy_P2, 0);
	w16(Scroll_flags_BG_copy_P2, 0);
	w16(Scroll_flags_BG2_copy_P2, 0);
	w16(Scroll_flags_BG3_copy_P2, 0);
	w8(Deform_lock, 0);
	w8(Screen_Shaking_Flag_HTZ, 0);
	w8(Screen_Shaking_Flag, 0);
	w8(Scroll_lock, 0);
	w8(Scroll_lock_P2, 0);
	d0 = 0;
	w8(Dynamic_Resize_Routine, B(d0)); /* load level boundaries */
	/* (gameRevision>=2 also clears WFZ_LevEvent_Subrout, WFZ_BG_Y_Speed,
	 * Camera_BG_X_offset and Camera_BG_Y_offset here) */
	SETW(d0, r16(Current_ZoneAndAct));
	ROR_B_1(d0);
	SETW(d0, W(d0) >> 4);
	a0 = LevelSize + EXT16(W(d0));
	d0 = r32(a0);
	a0 += 4;
	w32(Camera_Min_X_pos, d0);        /* Also sets Camera_Max_X_pos. */
	w32(Camera_Min_X_pos_target, d0); /* Also sets Camera_Max_X_pos_target. */
	w32(Tails_Min_X_pos, d0);         /* Also sets Tails_Max_X_pos. */
	d0 = r32(a0);
	a0 += 4;
	w32(Camera_Min_Y_pos, d0);        /* Also sets Camera_Max_Y_pos. */
	w32(Camera_Min_Y_pos_target, d0); /* Also sets Camera_Max_Y_pos_target. */
	w32(Tails_Min_Y_pos, d0);         /* Also sets Tails_Max_Y_pos. */
	w16(Horiz_block_crossed_flag, 0x1010);
	w16(Camera_Y_pos_bias, (screen_height / 2) - 16);
	w16(Camera_Y_pos_bias_P2, (screen_height / 2) - 16);

	if (r8(Last_star_pole_hit) != 0) { /* was a star pole hit yet? */
		Obj79_LoadData();              /* load the previously saved data */
		SETW(d1, r16(MainCharacter + x_pos));
		SETW(d0, r16(MainCharacter + y_pos));
	} else {
		/* Put the character at the start location for the level */
		SETW(d0, r16(Current_ZoneAndAct));
		ROR_B_1(d0);
		SETW(d0, W(d0) >> 5);
		a1 = StartLocations + EXT16(W(d0));
		d1 = 0;
		SETW(d1, r16(a1));
		a1 += 2;
		w16(MainCharacter + x_pos, W(d1));
		d0 = 0;
		SETW(d0, r16(a1));
		w16(MainCharacter + y_pos, W(d0));
	}
	if (dev_start_x >= 0) { /* test option --start (not in the original) */
		SETW(d1, dev_start_x);
		SETW(d0, dev_start_y);
		w16(MainCharacter + x_pos, W(d1));
		w16(MainCharacter + y_pos, W(d0));
	}
	{
		bool borrow = W(d1) < 0xA0;
		SETW(d1, W(d1) - 0xA0);
		if (borrow)
			d1 = 0;
	}
	SETW(d2, r16(Camera_Max_X_pos));
	if (W(d1) >= W(d2))
		SETW(d1, W(d2));
	w16(Camera_X_pos, W(d1));
	w16(Camera_X_pos_P2, W(d1));
	{
		bool borrow = W(d0) < 0x60;
		SETW(d0, W(d0) - 0x60);
		if (borrow)
			d0 = 0;
	}
	if ((s16)W(d0) >= (s16)r16(Camera_Max_Y_pos))
		SETW(d0, r16(Camera_Max_Y_pos));
	w16(Camera_Y_pos, W(d0));
	w16(Camera_Y_pos_P2, W(d0));
	InitCameraValues();
}

/* divu.w #divisor,reg */
static void divu_w(u32 *reg, u16 divisor)
{
	u32 quotient = *reg / divisor, remainder = *reg % divisor;
	if (quotient <= 0xFFFF)
		*reg = remainder << 16 | quotient;
}

/* loc_C2B8: */
void InitCam_EHZ(void)
{
	w32(Camera_BG_X_pos, 0);
	w32(Camera_BG_Y_pos, 0);
	w32(Camera_BG2_Y_pos, 0);
	w32(Camera_BG3_Y_pos, 0);
	a2 = TempArray_LayerDef;
	w32(a2, 0); a2 += 4;
	w32(a2, 0); a2 += 4;
	w32(a2, 0); a2 += 4;
	w32(Camera_BG_X_pos_P2, 0);
	w32(Camera_BG_Y_pos_P2, 0);
	w32(Camera_BG2_Y_pos_P2, 0);
	w32(Camera_BG3_Y_pos_P2, 0);
}

/* loc_C2E4: */
void InitCam_Std(void)
{
	SETW(d0, (s16)W(d0) >> 2);
	w16(Camera_BG_Y_pos, W(d0));
	SETW(d1, (s16)W(d1) >> 3);
	w16(Camera_BG_X_pos, W(d1));
}

/* wtf:
 * (Its own code only exists in REV00; from REV01 on it falls through to
 * InitCam_WZ, which is also empty, and so to InitCam_Std.) */
void InitCam_Null0(void)
{
	InitCam_Std();
}

/* Wood_Zone_BG: (see InitCam_Null0) */
void InitCam_WZ(void)
{
	InitCam_Std();
}

/* return_C2F2: */
void InitCam_Null1(void)
{
}

/* loc_C2F4: */
void InitCam_HTZ(void)
{
	w32(Camera_BG_X_pos, 0);
	w32(Camera_BG_Y_pos, 0);
	w32(Camera_BG2_Y_pos, 0);
	w32(Camera_BG3_Y_pos, 0);
	a2 = TempArray_LayerDef;
	w32(a2, 0); a2 += 4;
	w32(a2, 0); a2 += 4;
	w32(a2, 0); a2 += 4;
	w32(Camera_BG_X_pos_P2, 0);
	w32(Camera_BG_Y_pos_P2, 0);
	w32(Camera_BG2_Y_pos_P2, 0);
	w32(Camera_BG3_Y_pos_P2, 0);
}

/* return_C320: */
void InitCam_Null2(void)
{
}

/* Hidden_Palace_Zone_BG:
 * (Its code, and the leftover Spring Yard Zone code after it, only exist in
 * REV00; from REV01 on it falls through to InitCam_Null2.) */
void InitCam_HPZ(void)
{
	InitCam_Null2();
}

/* loc_C322: */
void InitCam_OOZ(void)
{
	SETW(d0, W(d0) >> 3);
	SETW(d0, W(d0) + 0x50);
	w16(Camera_BG_Y_pos, W(d0));
	w32(Camera_BG_X_pos, 0);
}

/* loc_C332: */
void InitCam_MCZ(void)
{
	w32(Camera_BG_X_pos, 0);
	w32(Camera_BG_X_pos_P2, 0);
	if (r8(Current_Act) == 0) {
		divu_w(&d0, 3);
		SETW(d0, W(d0) - 0x140);
		w16(Camera_BG_Y_pos, W(d0));
		w16(Camera_BG_Y_pos_P2, W(d0));
		return;
	}
	divu_w(&d0, 6);
	SETW(d0, W(d0) - 0x10);
	w16(Camera_BG_Y_pos, W(d0));
	w16(Camera_BG_Y_pos_P2, W(d0));
}

/* loc_C364: */
void InitCam_CNZ(void)
{
	w32(Camera_BG_X_pos, 0);
	w32(Camera_BG_Y_pos, 0);
	w32(Camera_BG_Y_pos_P2, 0);
}

/* loc_C372: */
void InitCam_CPZ(void)
{
	SETW(d0, W(d0) >> 2);
	w16(Camera_BG_Y_pos, W(d0));
	w16(Camera_BG_Y_pos_P2, W(d0));
	SETW(d1, W(d1) >> 1);
	w16(Camera_BG2_X_pos, W(d1));
	SETW(d1, W(d1) >> 2);
	w16(Camera_BG_X_pos, W(d1));
}

/* return_C38A: */
void InitCam_Null3(void)
{
}

/* loc_C38C: */
void InitCam_ARZ(void)
{
	if (r8(Current_Act) != 0) {
		SETW(d0, W(d0) - 0xE0);
		SETW(d0, W(d0) >> 1);
		w16(Camera_BG_Y_pos, W(d0));
	} else {
		SETW(d0, W(d0) - 0x180);
		w16(Camera_BG_Y_pos, W(d0));
	}

	/* loc_C3A6: */
	d1 = (u32)((s32)(s16)W(d1) * 0x119); /* muls.w #$119,d1 */
	d1 = (u32)((s32)d1 >> 8);
	w16(Camera_BG_X_pos, W(d1));
	w16(Camera_ARZ_BG_X_pos, W(d1));
	w16(Camera_BG_X_pos + 2, 0);
	w16(Camera_ARZ_BG_X_pos + 2, 0);
	w32(Camera_BG2_Y_pos, 0);
	w32(Camera_BG3_Y_pos, 0);
}

/* loc_C3C6: */
void InitCam_SCZ(void)
{
	w32(Camera_BG_X_pos, 0);
	w32(Camera_BG_Y_pos, 0);
}

/* sub_C258: */
void InitCameraValues(void)
{
	u16 zone_index;

	if (r8(Last_star_pole_hit) == 0) { /* was a star pole hit yet? */
		w16(Camera_BG_Y_pos, W(d0));
		w16(Camera_BG2_Y_pos, W(d0));
		if (fix.camera_bg3_y_init) {
			/* This is also saved/restored for lampposts, but not for initial level loads.
			 * It's technically not really needed, but should be here for consistency. */
			w16(Camera_BG3_Y_pos, W(d0));
		}
		w16(Camera_BG_X_pos, W(d1));
		w16(Camera_BG2_X_pos, W(d1));
		w16(Camera_BG3_X_pos, W(d1));
		w16(Camera_BG_Y_pos_P2, W(d0));
		w16(Camera_BG2_Y_pos_P2, W(d0));
		if (fix.camera_bg3_y_init) {
			/* Ditto. */
			w16(Camera_BG3_Y_pos_P2, W(d0));
		}
		w16(Camera_BG_X_pos_P2, W(d1));
		w16(Camera_BG2_X_pos_P2, W(d1));
		w16(Camera_BG3_X_pos_P2, W(d1));
	}
	d2 = 0;
	SETB(d2, r8(Current_Zone));
	SETW(d2, W(d2) + W(d2));
	zone_index = W(d2);
	SETW(d2, r16(InitCam_Index + EXT16(W(d2))));
	/* off_C296: InitCam_Index */
	switch (zone_index) {
	case 0x00: InitCam_EHZ(); break;   /* EHZ */
	case 0x02: InitCam_Null0(); break; /* Zone 1 */
	case 0x04: InitCam_WZ(); break;    /* WZ */
	case 0x06: InitCam_Null0(); break; /* Zone 3 */
	case 0x08: InitCam_Std(); break;   /* MTZ1,2 */
	case 0x0A: InitCam_Std(); break;   /* MTZ3 */
	case 0x0C: InitCam_Null1(); break; /* WFZ */
	case 0x0E: InitCam_HTZ(); break;   /* HTZ */
	case 0x10: InitCam_HPZ(); break;   /* HPZ */
	case 0x12: InitCam_Null2(); break; /* Zone 9 */
	case 0x14: InitCam_OOZ(); break;   /* OOZ */
	case 0x16: InitCam_MCZ(); break;   /* MCZ */
	case 0x18: InitCam_CNZ(); break;   /* CNZ */
	case 0x1A: InitCam_CPZ(); break;   /* CPZ */
	case 0x1C: InitCam_Null3(); break; /* DEZ */
	case 0x1E: InitCam_ARZ(); break;   /* ARZ */
	case 0x20: InitCam_SCZ(); break;   /* SCZ */
	default:   not_yet_fatal("InitCameraValues: zone outside InitCam_Index");
	}
}

/* ---------------------------------------------------------------------------
 * Subroutine to load basic level data
 * ---------------------------------------------------------------------------
 * sub_E3C6: */
void loadZoneBlockMaps(void)
{
	u32 saved_a2;

	/* Load Level Header */
	d0 = 0;                          /* clear d0 */
	SETB(d0, r8(Current_Zone));      /* get zone ID to load */
	SETW(d0, W(d0) + W(d0));         /* d0 = 2 */
	SETW(d0, W(d0) + W(d0));         /* d0 = 4 */
	SETW(d1, W(d0));                 /* d0 = 4, d1 = 4 */
	SETW(d0, W(d0) + W(d0));         /* d0 = 8 */
	SETW(d0, W(d0) + W(d1));         /* d0 = 12, size of a level art load block */
	a2 = LevelArtPointers;           /* load level header data */
	a2 = a2 + EXT16(W(d0));          /* advance to level header for current zone */
	saved_a2 = a2;                   /* remember header address for later */
	a2 += 4;                         /* skip 1st PLC and level gfx entry (handled in Level and LoadZoneTiles) */

	/* 16x16 Block Mappings */
	d0 = r32(a2);                    /* get 16x16 data pointer from level header */
	a2 += 4;
	d0 &= 0xFFFFFF;                  /* mask out the 2nd PLC entry */
	a0 = d0;                         /* move to a0 (for decompression) */
	a1 = Block_Table;                /* set target RAM buffer for 16x16 mappings */
	KosDec();                        /* decompress Kosinski-compressed block data to buffer */

	if (r8(Current_Zone) == hill_top_zone) { /* is this HTZ? */
		a1 = Block_Table + 0x980;    /* set target RAM buffer for 16x16 mappings */
		a0 = BM16_HTZ;               /* get 16x16 patch data */
		KosDec();                    /* decompress Kosinski-compressed block data to buffer */
	}

	/* .notHTZ: */
	if (r16(Two_player_mode) != 0) { /* is this two-player mode? */
		/* In 2P mode, adjust the block table to halve the pattern index on each block */
		a1 = Block_Table;            /* set target RAM buffer for 16x16 mappings */

		SETW(d2, bytesToWcnt(Block_Table_End - Block_Table)); /* set size of RAM buffer for 16x16 mappings */
		do { /* .readBlock: */
			SETW(d0, r16(a1));       /* read a block */
			SETW(d1, W(d0));         /* copy into d1 */
			SETW(d0, W(d0) & 0xF800); /* filter for upper five bits */
			SETW(d1, W(d1) & 0x7FF); /* filter for lower eleven bits (patternIndex) */
			SETW(d1, W(d1) >> 1);    /* halve the pattern index */
			SETW(d0, W(d0) | W(d1)); /* put the parts back together */
			w16(a1, W(d0));          /* change the entry with the adjusted value */
			a1 += 2;
		} while (dbf(&d2));          /* repeat until all blocks are converted */
	}

	/* .skip2P: */
	/* 128x128 Chunk Mappings */
	d0 = r32(a2);                    /* get 128x128 chunk data pointer from level header */
	a2 += 4;
	d0 &= 0xFFFFFF;                  /* mask out the palette entry */
	a0 = d0;                         /* move to a0 (for decompression) */
	a1 = Chunk_Table;                /* set target RAM buffer for 128x128 mappings */
	KosDec();                        /* decompress Kosinski-compressed chunk data to buffer */

	/* Level Layout (FG/BG) */
	loadLevelLayout();               /* load FG and BG layout */

	/* 2nd PLC */
	a2 = saved_a2;                   /* restore base level header pointer */
	a2 += 4;                         /* advance to 2nd PLC entry */
	d0 = 0;                          /* clear d0 */
	SETB(d0, r8(a2));                /* load 2nd PLC entry from level headers */
	if (B(d0) != 0)                  /* if 2nd PLC is 0, branch */
		LoadPLC();                   /* load secondary pattern load cues */

	/* .skipPLC: */
	/* Palette */
	a2 += 4;                         /* advance to palette entry */
	d0 = 0;                          /* clear d0 */
	SETB(d0, r8(a2));                /* load palette ID */
	PalLoad_Now();                   /* load specified palette into palette buffer */
}

/* ---------------------------------------------------------------------------
 * Level layout loading subroutine
 * ---------------------------------------------------------------------------
 * sub_E45A: */
void loadLevelLayout(void)
{
	/* Unlike Sonic 1, Sonic 2 does not convert its layout data to the
	 * interleaved format used in-game. Rather, it stores them as-is in
	 * ROM, using compression to reduce their size. */
	d0 = 0;                          /* clear d0 */
	SETW(d0, r16(Current_ZoneAndAct)); /* get current zone and act */
	ROR_B_1(d0);                     /* rotate entry right by 1 (e.g. ARZ2/$0F01 becomes $0F80) */
	SETW(d0, W(d0) >> 6);            /* then shift it right by 6 ($0F80 > $003E) */
	a0 = Off_Level;                  /* get layout index */
	SETW(d0, r16(a0 + EXT16(W(d0)))); /* advance to desired layout pointer in index */
	a0 = a0 + d0;                    /* load layout pointer from index */
	a1 = Level_Layout;               /* target RAM address for level layout buffer */
	KosDec();                        /* decompress Kosinski-compressed layout data to buffer */
}

/* return_1EAF0: FloorLog_Unk:
 * A disabled development function: on the original it returns immediately,
 * and the code after the rts (which would convert the collision array from
 * columns to rows) is never reached. */
void ConvertCollisionArray(void)
{
}

/* sub_E59C:
 * Only used by the unused (and unreachable) code before it in the original,
 * which converted Sonic 1-style 256x256 chunks to 128x128 chunks. */
void ConvertHalfOf256x256ChunkToTwo128x128Chunks(void)
{
	d0 = 8 - 1; /* 8 rows. */
	do {
		/* Do a row of chunk 1 (a chunk is 8 blocks wide and tall). */
		w32(a1, r32(a3)); a3 += 4; a1 += 4;
		w32(a1, r32(a3)); a3 += 4; a1 += 4;
		w32(a1, r32(a3)); a3 += 4; a1 += 4;
		w32(a1, r32(a3)); a3 += 4; a1 += 4;
		/* Do a row of chunk 2. */
		w32(a2, r32(a3)); a3 += 4; a2 += 4;
		w32(a2, r32(a3)); a3 += 4; a2 += 4;
		w32(a2, r32(a3)); a3 += 4; a2 += 4;
		w32(a2, r32(a3)); a3 += 4; a2 += 4;
	} while (dbf(&d0));

	a1 += 8 * 8 * 2;
	a2 += 8 * 8 * 2;
}

/* loc_402D4: */
void LoadAnimatedBlocks(void)
{
	if (r8(Current_Zone) == hill_top_zone) {
		PatchHTZTiles();
		w8(Anim_Counters + 1, 0xFF);
		w16(TempArray_LayerDef + 0x20, 0xFFFF);
	}
	if (r8(Current_Zone) == chemical_plant_zone)
		w8(Anim_Counters + 1, 0xFF);
	d0 = 0;
	SETB(d0, r8(Current_Zone));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, r16(AnimPatMaps + EXT16(W(d0))));
	a0 = AnimPatMaps + EXT16(W(d0));
	if (r16(Two_player_mode) != 0 && r8(Current_Zone) == casino_night_zone)
		a0 = APM_CNZ2P;
	if (r16(a0) == 0)
		return;
	a1 = Block_Table;
	a1 += EXT16(r16(a0));
	a0 += 2;
	SETW(d1, r16(a0));
	a0 += 2;
	if (r16(Two_player_mode) != 0)
		goto LoadLevelBlocks_2P;

	/* loc_40330: LoadLevelBlocks: */
	do {
		w16(a1, r16(a0)); /* copy blocks to RAM */
		a0 += 2; a1 += 2;
	} while (dbf(&d1));   /* loop using d1 */
	return;

/* loc_40338: */
LoadLevelBlocks_2P:
	do {
		SETW(d0, r16(a0));
		a0 += 2;
		if (fix.anim_blocks_2p_counter) {
			SETW(d2, W(d0));
			SETW(d0, W(d0) & nontile_mask); /* d0 holds the preserved non-tile data */
			SETW(d2, W(d2) & tile_mask);    /* d2 holds the tile index */
			SETW(d2, W(d2) >> 1);           /* half tile index */
			SETW(d0, W(d0) | W(d2));        /* put them back together */
		} else {
			/* 'd1', the loop counter, is overwritten with VRAM data. */
			SETW(d1, W(d0));
			SETW(d0, W(d0) & nontile_mask); /* d0 holds the preserved non-tile data */
			SETW(d1, W(d1) & tile_mask);    /* d1 holds the tile index (overwrites loop counter!) */
			SETW(d1, W(d1) >> 1);           /* half tile index */
			SETW(d0, W(d0) | W(d1));        /* put them back together */
		}
		w16(a1, W(d0));
		a1 += 2;
	} while (dbf(&d1)); /* loop using d1, which we just overwrote */
}

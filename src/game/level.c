/*
 * The level game mode. s2.asm: Level (loc_3F86..) with its main loop,
 * PauseGame, UpdateWaterSurface, WaterEffects, MoveSonicInDemo.
 */
#include "s2.h"


/* ---------------------------------------------------------------------------
 * Level
 * DEMO AND ZONE LOOP (MLS values $08, $0C; bit 7 set indicates that load routine is running)
 * --------------------------------------------------------------------------- */
void Level(void)
{
Level_Restart: /* Level: */
	w8(Game_Mode, r8(Game_Mode) | 1 << GameModeFlag_TitleCard); /* add $80 to screen mode (for pre level sequence) */
	if ((s16)r16(Demo_mode_flag) < 0)   /* is an ending sequence demo running? (unused) */
		goto Level_NoMusicFade;         /* if yes, don't fade out music */
	SETB(d0, MusID_FadeOut);            /* queue music fade-out command */
	PlaySound();                        /* fade out music */
Level_NoMusicFade:
	ClearPLC();                         /* clear any remaining PLC entries */
	Pal_FadeToBlack();                  /* fade out from the previous screen */
	if ((s16)r16(Demo_mode_flag) < 0)   /* is an ending sequence demo running? (unused) */
		goto Level_ClrRam;              /* if yes, don't load title screen or main level patterns */
	/* disable interrupts */
	ClearScreen();                      /* wipe the screen */
	LoadTitleCard();                    /* load title card patterns */
	/* enable interrupts */
	d0 = 0;                             /* clear d0 */
	w16(Level_frame_counter, W(d0));    /* reset frames since level start to 0 */
	SETB(d0, r8(Current_Zone));         /* get current Zone ID */
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d0));
	SETW(d1, W(d0));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d1));
	a2 = LevelArtPointers;              /* load level art pointers */
	a2 = a2 + EXT16(W(d0));             /* get relevant header for current level */
	d0 = 0;                             /* clear d0 */
	SETB(d0, r8(a2));                   /* get first PLC entry */
	if (B(d0) != 0)                     /* if it's null, branch (never the case) */
		LoadPLC();                      /* load level patterns for current Zone */
/* Level_NoPLC: */
	d0 = PLCID_Std2;                    /* load secondary standard patterns (monitors, etc.) */
	LoadPLC();                          /* (these can be overwritten by stuff like the signpost art) */
	Level_SetPlayerMode();              /* set the player mode (overwritten in 2P and demos) */
	d0 = PLCID_MilesLife2P;             /* load Miles' 2P life graphics */
	if (r16(Two_player_mode) == 0) {    /* is this two-player mode? */
		if (r16(Player_mode) != 2)      /* is this a Tails Alone game? */
			goto Level_ClrRam;          /* if not, branch */
		SETW(d0, W(d0) + (PLCID_MilesLife - PLCID_MilesLife2P)); /* load Miles' life graphics */
	}
	if ((s8)r8(Graphics_Flags) < 0)     /* is this a Japanese console? if yes, skip */
		SETW(d0, W(d0) + (PLCID_TailsLife2P - PLCID_MilesLife2P)); /* load Tails' life graphics */
	LoadPLC();                          /* load requested patterns */

Level_ClrRam:
	clearRAM(Object_Display_Lists, Object_Display_Lists_End); /* clear object display lists RAM */
	clearRAM(Object_RAM, LevelOnly_Object_RAM_End);           /* clear object RAM and level-only object RAM */
	clearRAM(MiscLevelVariables, MiscLevelVariables_End);     /* clear level variable RAM (camera position, etc.) */
	clearRAM(Misc_Variables, Misc_Variables_End);             /* clear various miscellanous RAM */
	clearRAM(Oscillating_Data, Oscillating_variables_End);    /* clear various timing and screen RAM (for animated tiles and such) */
	if (fix.cnz_saucer_clear_overrun)
		clearRAM(CNZ_saucer_data, CNZ_saucer_data_End);        /* clear CNZ saucer RAM */
	else
		clearRAM(CNZ_saucer_data, CNZ_saucer_data_End + 0xC0); /* clear CNZ saucer RAM (and way more than necessary) */

	if (r16(Current_ZoneAndAct) == chemical_plant_zone_act_2 /* is this CPZ2? */
	    || r8(Current_Zone) == aquatic_ruin_zone             /* is this ARZ? */
	    || r8(Current_Zone) == hidden_palace_zone) {         /* is this HPZ? */
/* Level_InitWater: */
		w8(Water_flag, 1);       /* enable water */
		w16(Two_player_mode, 0); /* disable two-player mode */
	}
	a6 = VDP_control_port;                                  /* load VDP control port */
	w16(a6, 0x8B03);                                        /* line scroll mode (per-row horizontally, full-screen vertically) */
	w16(a6, 0x8200 | (VRAM_Plane_A_Name_Table / 0x400));    /* set foreground nametable address */
	w16(a6, 0x8400 | (VRAM_Plane_B_Name_Table / 0x2000));   /* set background nametable address */
	w16(a6, 0x8500 | (VRAM_Sprite_Attribute_Table / 0x200)); /* set sprite table address */
	w16(a6, 0x9001);                                        /* 64-cell hscroll size */
	w16(a6, 0x8004);                                        /* use 8-colour mode */
	w16(a6, 0x8720);                                        /* set background colour (line 3; colour 0) */
	w16(a6, 0x8C81);                                        /* disable interlace and S/H mode */
	if (r8(Debug_options_flag) == 0)                        /* has debug cheat been entered? */
		goto Level_Chk2P;                                   /* if not, branch */
	if (r8(Ctrl_1_Held) & (1 << button_C))                  /* is C button held? */
		w16(a6, 0x8C89);                                    /* disable interlace and enable S/H mode */
/* Level_ChkDebug: */
	if (r8(Ctrl_1_Held) & (1 << button_A))                  /* is A button held? */
		w8(Debug_mode_flag, 1);                             /* enable debug mode */

Level_Chk2P:
	w16(Hint_counter_reserve, 0x8ADF);                      /* set palette change position (for water) */
	if (r16(Two_player_mode) != 0) {                        /* is this two-player mode? */
		w16(Hint_counter_reserve, 0x8A6B);                  /* set screen change position (for player 2) */
		w16(a6, 0x8014);                                    /* 8-colour mode, horizontal interrupts enabled */
		w16(a6, 0x8C87);                                    /* enable interlace and disable S/H */
	}
/* Level_ChkWater: */
	w16(a6, r16(Hint_counter_reserve));                     /* write to VDP */
	w16(VDP_Command_Buffer, 0);                             /* clear VDP command buffer */
	w32(VDP_Command_Buffer_Slot, VDP_Command_Buffer);       /* clear VDP command buffer slot */
	if (r8(Water_flag) != 0) {                              /* is this a water level? */
		w16(a6, 0x8014);                                    /* 8-colour mode, horizontal interrupts enabled */
		d0 = 0;                                             /* clear d0 */
		SETW(d0, r16(Current_ZoneAndAct));                  /* get current Zone and Act */
		SETW(d0, W(d0) - hidden_palace_zone_act_1);         /* ignore all stages before HPZ1 */
		SETB(d0, B(d0) >> 1 | B(d0) << 7);                  /* rotate bits right by 1 */
		SETW(d0, W(d0) >> 6);                               /* shift bits right by 6 (2 acts per zone, word-sized) */
		SETW(d0, W(d0) & 0xFFFE);                           /* quick-and-dirty alignment? */
		a1 = WaterHeight;                                   /* load water height array */
		SETW(d0, r16(a1 + EXT16(W(d0))));                   /* get water height entries for current stage */
		w16(Water_Level_1, W(d0));                          /* set water height (actual) */
		w16(Water_Level_2, W(d0));                          /* set water height (ignoring surface sway) */
		w16(Water_Level_3, W(d0));                          /* set water height (target) */
		w8(Water_routine, 0);                               /* clear water routine counter */
		w8(Water_fullscreen_flag, 0);                       /* clear water state */
		w8(Water_on, 1);                                    /* enable water */
	}
/* Level_LoadPal: */
	d0 = PalID_BGND;                                        /* load Sonic's palette... */
	PalLoad_Now();                                          /* ...directly to active palette (for title cards) */
	if (r8(Water_flag) != 0) {                              /* does level have water? */
		d0 = PalID_HPZ_U;                                   /* palette number $15 (HPZ) */
		if (r8(Current_Zone) != hidden_palace_zone) {       /* is this actually Hidden Palace? */
			d0 = PalID_CPZ_U;                               /* palette number $16 (CPZ) */
			if (r8(Current_Zone) != chemical_plant_zone)    /* is this actually Chemical Plant? */
				d0 = PalID_ARZ_U;                           /* palette number $17 (ARZ) */
		}
/* Level_WaterPal: */
		PalLoad_Water_Now();                                /* load underwater palette */
		if (r8(Last_star_pole_hit) != 0)                    /* are we respawning from a checkpoint? */
			w8(Water_fullscreen_flag, r8(Saved_Water_move)); /* restore water state from checkpoint */
	}
/* Level_GetBgm: */
	if ((s16)r16(Demo_mode_flag) < 0)                       /* is this a credits demo? */
		goto Level_SkipTtlCard;                             /* if yes, don't load title cards or change music */
	d0 = 0;                                                 /* clear d0 */
	SETB(d0, r8(Current_Zone));                             /* get current Zone ID */
	a1 = MusicList;                                         /* load music playlist */
	if (r16(Two_player_mode) != 0)                          /* is this two-player mode? */
		a1 = MusicList2;                                    /* load 2P music playlist */
/* Level_PlayBgm: */
	SETB(d0, r8(a1 + EXT16(W(d0))));                        /* get music ID for current level */
	w16(Level_Music, W(d0));                                /* store level music */
	PlayMusic();                                            /* play music */
	w8(TitleCard + id, ObjID_TitleCard);                    /* load title card object */

	do { /* Level_TtlCard: move in title cards, stay on them until PLCs have finished */
		w8(Vint_routine, VintID_TitleCard);                 /* set VBlank routine to $0C */
		WaitForVint();                                      /* wait until VBlank has finished */
		RunObjects();                                       /* execute title cards object */
		BuildSprites();                                     /* build sprites to show title cards */
		RunPLC_RAM();                                       /* decompress level graphics */
		SETW(d0, r16(TitleCard_ZoneName + x_pos));          /* get current position of the "ZONE NAME" element of the title cards */
	} while (W(d0) != r16(TitleCard_ZoneName + titlecard_x_target) /* has "ZONE NAME" element reached its target position? */
	         || r32(Plc_Buffer) != 0);                      /* have patterns been fully decompressed and loaded? */
	w8(Vint_routine, VintID_TitleCard);                     /* set VBlank routine to $0C */
	WaitForVint();                                          /* wait until VBlank has finished */
	Hud_Base();                                             /* load basic HUD graphics */

Level_SkipTtlCard:
	d0 = PalID_BGND;                                        /* load Sonic's palette to the fade-in buffer */
	PalLoad_ForFade();                                      /* (basically useless since Sonic 2 doesn't fade-in into levels) */
	LevelSizeLoad();                                        /* load level size and set default level boundaries */
	DeformBgLayer();                                        /* initialize background deformation */
	w16(Vscroll_Factor_FG, 0);                              /* draw an extra column at the left side of the screen during level start */
	w16(Vscroll_Factor_P2_FG, (u16)-screen_height);         /* repeat for player 2 */
	clearRAM(Horiz_Scroll_Buf, Horiz_Scroll_Buf + HorizontalScrollBuffer_len); /* clear the horizontal scroll buffer */
	LoadZoneTiles();                                        /* load main level graphics */
	loadZoneBlockMaps();                                    /* load block mappings and palettes */
	LoadAnimatedBlocks();                                   /* load animated block mappings */
	DrawInitialBG();                                        /* fully draw the foreground and background once before the level starts */
	ConvertCollisionArray();                                /* call a routine that immediately returns (this is a disabled development function) */
	LoadCollisionIndexes();                                 /* set collision index for current zone */
	WaterEffects();                                         /* initialize water features */
	InitPlayers();                                          /* load Sonic, Tails, and related objects */
	w16(Ctrl_1_Logical, 0);                                 /* clear button input states for Sonic */
	w16(Ctrl_2_Logical, 0);                                 /* clear button input states for Tails */
	w16(Ctrl_1, 0);                                         /* clear actual button input states for controller 1 */
	w16(Ctrl_2, 0);                                         /* clear actual button input states for controller 2 */
	w8(Control_Locked, 1);                                  /* lock controls for controller 1 */
	w8(Control_Locked_P2, 1);                               /* lock controls for controller 2 */
	w8(Level_started_flag, 0);                              /* mark level as not having started */
	if (r8(Water_flag) != 0) {                              /* does level have water? */
		w8(WaterSurface1 + id, ObjID_WaterSurface);         /* load water surface object A */
		w16(WaterSurface1 + x_pos, 0x60);                   /* set base X-position for surface A */
		w8(WaterSurface2 + id, ObjID_WaterSurface);         /* load water surface object B */
		w16(WaterSurface2 + x_pos, 0x120);                  /* set base X-position for surface B */
	}
	if (r8(Current_Zone) == chemical_plant_zone)            /* is this CPZ? */
		w8(CPZPylon + id, ObjID_CPZPylon);                  /* load CPZ plyon object */
	if (r8(Current_Zone) == oil_ocean_zone)                 /* is this OOZ? */
		w8(Oil + id, ObjID_Oil);                            /* load OOZ oil object */
/* Level_ClrHUD: */
	d0 = 0;                                                 /* clear d0 */
	if (r8(Last_star_pole_hit) == 0) {                      /* are we starting from a lamppost? */
		w16(Ring_count, W(d0));                             /* clear rings */
		w32(Timer, d0);                                     /* clear time */
		w8(Extra_life_flags, B(d0));                        /* clear extra lives counter */
		w16(Ring_count_2P, W(d0));                          /* ditto for player 2 */
		w32(Timer_2P, d0);                                  /* and ditto */
		w8(Extra_life_flags_2P, B(d0));                     /* and ditto */
	}
/* Level_FromCheckpoint: */
	w8(Time_Over_flag, B(d0));                              /* clear time over flag */
	w8(Time_Over_flag_2P, B(d0));                           /* ditto for player 2 */
	w8(SlotMachine_Routine, B(d0));                         /* clear CNZ slots routine */
	w16(SlotMachineInUse, W(d0));                           /* clear CNZ slots-in-use flag */
	w16(Debug_placement_mode, W(d0));                       /* exit debug mode if necessary */
	w16(Level_Inactive_flag, W(d0));                        /* clear level restart flag */
	w8(Teleport_timer, B(d0));                              /* clear teleport timer */
	w8(Teleport_flag, B(d0));                               /* clear teleport flag */
	w16(Rings_Collected, W(d0));                            /* clear rings collected by player 1 */
	w16(Rings_Collected_2P, W(d0));                         /* clear rings collected by player 2 */
	w16(Monitors_Broken, W(d0));                            /* clear monitors broken by player 1 */
	w16(Monitors_Broken_2P, W(d0));                         /* clear monitors broken by player 2 */
	w16(Loser_Time_Left, W(d0));                            /* clear 2P time limit */
	if (fix.super_sonic_kept_on_restart)
		w8(Super_Sonic_flag, B(d0));                        /* clear Super Sonic flag */
	OscillateNumInit();                                     /* initialize oscillation values */
	w8(Update_HUD_score, 1);                                /* update score counter */
	w8(Update_HUD_rings, 1);                                /* update rings counter */
	w8(Update_HUD_timer, 1);                                /* update player 1 time counter */
	w8(Update_HUD_timer_2P, 1);                             /* update player 2 time counter */
	ObjectsManager();                                       /* initialize object positions */
	RingsManager();                                         /* initialize ring positions */
	SpecialCNZBumpers();                                    /* initialize bumper positions */
	RunObjects();                                           /* execute level objects */
	BuildSprites();                                         /* build sprites to show level objects */
	AniArt_Load();                                          /* load animated stage artwork */
	SetLevelEndType();                                      /* determine if we should be using a signpost or capsule */
	w16(Demo_button_index, 0);                              /* clear button push counters for player 1 in demos */
	w16(Demo_button_index_2P, 0);                           /* clear button push counters for player 2 in demos */
	a1 = DemoScriptPointers;                                /* load demo data */
	d0 = 0;                                                 /* clear d0 */
	SETB(d0, r8(Current_Zone));                             /* get current Zone ID */
	SETW(d0, W(d0) << 2);                                   /* multiply by 4 for longword-based indexing */
	a1 = r32(a1 + EXT16(W(d0)));                            /* get demo pointer for current level */
	if ((s16)r16(Demo_mode_flag) < 0) {                     /* are we in an ending demo? (unused) */
		a1 = EndingDemoScriptPointers;                      /* load (dummied out) ending demo data */
		SETW(d0, r16(Ending_demo_number));                  /* get current credits page */
		SETW(d0, W(d0) - 1);                                /* subtract by 1 */
		SETW(d0, W(d0) << 2);                               /* multiply by 4 for longword-based indexing */
		a1 = r32(a1 + EXT16(W(d0)));                        /* get demo pointer for current credits page */
	}
/* Level_Demo: */
	w8(Demo_press_counter, r8(a1 + 1));                     /* load initial demo key press duration for player 1 */
	if (r8(Current_Zone) == emerald_hill_zone) {            /* is this EHZ1? */
		a1 = Demo_EHZ_Tails;                                /* load player 2 inputs for demo */
		w8(Demo_press_counter_2P, r8(a1 + 1));              /* load initial demo key press duration for player 2 */
	}
	w16(Demo_Time_left, 1640);                              /* run regular demo for 27 seconds */
	if ((s16)r16(Demo_mode_flag) < 0) {                     /* are we in an ending demo? (unused) */
		w16(Demo_Time_left, 540);                           /* run credits demos for 9 seconds each */
		if (r16(Ending_demo_number) == 4)                   /* is this credits demo 4? (Labyrinth in Sonic 1) */
			w16(Demo_Time_left, 510);                       /* run this specific demo for 0.5 seconds less */
	}
	if (r8(Water_flag) != 0) {                              /* is this a water level? */
		d0 = PalID_HPZ_U;                                   /* palette number $15 (HPZ) */
		if (r8(Current_Zone) != hidden_palace_zone) {       /* is this actually HPZ? */
			d0 = PalID_CPZ_U;                               /* palette number $16 (CPZ) */
			if (r8(Current_Zone) != chemical_plant_zone)    /* is this actually CPZ? */
				d0 = PalID_ARZ_U;                           /* palette number $17 (ARZ) */
		}
		PalLoad_Water_ForFade();                            /* load underwater palette (again useless) */
	}
	w16(TitleCard_ZoneName + titlecard_leaveflag, 0xFFFF);  /* mark "ZONE NAME" element to leave */
	w8(TitleCard_Left + routine, 0xE);                      /* make the left part move offscreen */
	w16(TitleCard_Left + titlecard_location, 0xA);          /* ??? not sure */

	do {
		w8(Vint_routine, VintID_TitleCard);                 /* set VBlank routine to $0C */
		WaitForVint();                                      /* wait until VBlank has finished */
		RunObjects();                                       /* execute title cards object */
		BuildSprites();                                     /* build sprites to show title cards */
		RunPLC_RAM();                                       /* decompress level graphics */
	} while (r8(TitleCard_Background + id) != 0);           /* is the title card background still present? loop until it leaves */

	a1 = TitleCard;                                         /* load title card object into a1 */
	w8(a1 + TitleCard_ZoneName - TitleCard + routine, 0x16); /* set "ZONE NAME" element routine to leave */
	w16(a1 + TitleCard_ZoneName - TitleCard + anim_frame_duration, 0x2D); /* ...after 45 frames */
	w8(a1 + TitleCard_Zone - TitleCard + routine, 0x16);    /* set "ZONE" element routine to leave */
	w16(a1 + TitleCard_Zone - TitleCard + anim_frame_duration, 0x2D); /* ...after 45 frames */
	if (r8(a1 + TitleCard_ActNumber - TitleCard + id) != 0) { /* is the "ACT X" element present? */
		w8(a1 + TitleCard_ActNumber - TitleCard + routine, 0x16); /* set "ACT X" element routine to leave */
		w16(a1 + TitleCard_ActNumber - TitleCard + anim_frame_duration, 0x2D); /* ...after 45 frames */
	}
	w8(Control_Locked, 0);                                  /* unlock player 1's controls */
	w8(Control_Locked_P2, 0);                               /* unlock player 2's controls */
	w8(Level_started_flag, 1);                              /* mark level as having started */
	w8(Game_Mode, r8(Game_Mode) & ~(1 << GameModeFlag_TitleCard)); /* subtract $80 from mode to end pre-level stuff */

/* ---------------------------------------------------------------------------
 * Main level loop (when all title card and loading sequences are finished)
 * --------------------------------------------------------------------------- */
Level_MainLoop:
	PauseGame();                                            /* handle pausing the game when pressing start */
	w8(Vint_routine, VintID_Level);                         /* set VBlank routine to $08 */
	WaitForVint();                                          /* wait until VBlank has finished */
	w16(Level_frame_counter, r16(Level_frame_counter) + 1); /* add 1 to level timer */
	MoveSonicInDemo();                                      /* simulate controls in demos (immediately returns outside demos) */
	WaterEffects();                                         /* apply water features */
	RunObjects();                                           /* execute all objects in object RAM */
	if (r16(Level_Inactive_flag) != 0)                      /* is the level set to restart? */
		goto Level_Restart;                                 /* if yes, branch */
	DeformBgLayer();                                        /* scroll planes and do background deformation */
	UpdateWaterSurface();                                   /* update water surface position (swaying motion) */
	RingsManager();                                         /* run the ring manager to load rings */
	if (r8(Current_Zone) == casino_night_zone)              /* is this CNZ? */
		SpecialCNZBumpers();                                /* run the bumper manager to load CNZ bumpers */
	AniArt_Load();                                          /* run animated stage artwork */
	PalCycle_Load();                                        /* run palette cycles */
	RunPLC_RAM();                                           /* run PLC, if any */
	OscillateNumDo();                                       /* advance oscillation values */
	ChangeRingFrame();                                      /* advance animation timers */
	CheckLoadSignpostArt();                                 /* check if signpost art needs to be loaded and lock left boundary */
	BuildSprites();                                         /* build sprite table */
	ObjectsManager();                                       /* run the object manager to load level objects */
	if (r8(Game_Mode) == GameModeID_Demo)                   /* are we in a demo? */
		goto Level_ChkDemo;                                 /* if yes, branch */
	if (r8(Game_Mode) == GameModeID_Level)                  /* is game mode still set to level? */
		goto Level_MainLoop;                                /* if yes, loop level game mode */
	return;                                                 /* if game mode changed, return to MainGameLoop */

Level_ChkDemo:
	if (r16(Level_Inactive_flag) != 0)                      /* is level set to restart? */
		goto Level_EndDemo;                                 /* if yes, branch */
	if (r16(Demo_Time_left) == 0)                           /* is there time left on the demo? */
		goto Level_EndDemo;                                 /* if not, branch */
	if (r8(Game_Mode) == GameModeID_Demo)                   /* is game mode still demo? */
		goto Level_MainLoop;                                /* if yes, loop level game mode */
	w8(Game_Mode, GameModeID_SegaScreen);                   /* otherwise, return to Sega screen */
	return;                                                 /* return to MainGameLoop */

Level_EndDemo:
	if (r8(Game_Mode) == GameModeID_Demo)                   /* is game mode still demo? */
		w8(Game_Mode, GameModeID_SegaScreen);               /* return to Sega screen */
/* Level_FadeDemo: */
	w16(Demo_Time_left, 1 * 60);                            /* run fade-out for one second */
	w16(Palette_fade_range, 0x3F);                          /* set palette fade-out position and size */
	w16(PalChangeSpeed, 0);                                 /* do first palette dimming immediately */

	do { /* Level_FDLoop: */
		w8(Vint_routine, VintID_Level);                     /* set VBlank routine to $08 */
		WaitForVint();                                      /* wait until VBlank has finished */
		MoveSonicInDemo();                                  /* continue updating demo controls during fade-out */
		RunObjects();                                       /* continue executing objects during fade-out */
		BuildSprites();                                     /* continue building sprites during fade-out */
		ObjectsManager();                                   /* continue running object manager during fade-out */
		w16(PalChangeSpeed, r16(PalChangeSpeed) - 1);       /* decrement palette fade-out delay */
		if ((s16)r16(PalChangeSpeed) < 0) {                 /* if time remains, branch */
			w16(PalChangeSpeed, 2);                         /* reset palette fade-out delay */
			Pal_FadeToBlack_UpdateAllColours();             /* dim palette further */
		}
/* Level_FDLoop_NoDim: */
	} while (r16(Demo_Time_left) != 0);                     /* has fade-out loop finished? */
}

/* ---------------------------------------------------------------------------
 * Subroutine to pause the game
 * --------------------------------------------------------------------------- */
void PauseGame(void)
{
	if (r8(Life_count) == 0) /* do you have any lives left? */
		goto Unpause;        /* if not, branch */
	if (fix.pause_after_game_over) {
		/* The game still lets you pause if player 2 got a Game Over, or if
		 * either player got a Time Over. The following code fixes this. */
		if (r8(Life_count_2P) == 0 || r8(Time_Over_flag) != 0 || r8(Time_Over_flag_2P) != 0)
			goto Unpause;
	}
	if (r16(Game_paused) == 0) {            /* is game already paused? */
		SETB(d0, r8(Ctrl_1_Press));         /* is Start button pressed? */
		SETB(d0, B(d0) | r8(Ctrl_2_Press)); /* (either player) */
		SETB(d0, B(d0) & button_start_mask);
		if (B(d0) == 0)
			return;                         /* Pause_DoNothing */
	}
	w16(Game_paused, 1);                           /* freeze time */
	w8(Sound_Queue + SoundQueue_Music0, MusID_Pause); /* pause music */

/* loc_13B2: */
Pause_Loop:
	w8(Vint_routine, VintID_Pause);
	WaitForVint();
	if (r8(Slow_motion_flag) == 0)          /* is slow-motion cheat on? */
		goto Pause_ChkStart;                /* if not, branch */
	if (r8(Ctrl_1_Press) & (1 << button_A)) { /* is button A pressed? */
		w8(Game_Mode, GameModeID_TitleScreen); /* set game mode to 4 (title screen) */
		goto Pause_Resume;
	}
/* loc_13D4: Pause_ChkBC: */
	if ((r8(Ctrl_1_Held) & (1 << button_B))      /* is button B pressed? */
	    || (r8(Ctrl_1_Press) & (1 << button_C))) /* is button C pressed? */
		goto Pause_SlowMo;

/* loc_13E4: */
Pause_ChkStart:
	SETB(d0, r8(Ctrl_1_Press));         /* is Start button pressed? */
	SETB(d0, B(d0) | r8(Ctrl_2_Press)); /* (either player) */
	SETB(d0, B(d0) & button_start_mask);
	if (B(d0) == 0)
		goto Pause_Loop;                /* if not, branch */

/* loc_13F2: */
Pause_Resume:
	w8(Sound_Queue + SoundQueue_Music0, MusID_Unpause); /* unpause the music */

/* loc_13F8: */
Unpause:
	w16(Game_paused, 0); /* unpause the game */
	return;

/* loc_1400: */
Pause_SlowMo:
	w16(Game_paused, 1);
	w8(Sound_Queue + SoundQueue_Music0, MusID_Unpause);
}

/* sub_44E4: */
void UpdateWaterSurface(void)
{
	if (r8(Water_flag) == 0)
		return;
	SETW(d1, r16(Camera_X_pos));
	if (fix.water_surface_on_pause) {
		/* This function can cause the water surface's to be cut off at the
		 * left when the game is paused. This is because this function pushes
		 * the water surface sprite to the right every frame. To fix this,
		 * just avoid pushing the sprite to the right when the game is about
		 * to be paused. */
		SETB(d0, r8(Ctrl_1_Press));         /* is Start button pressed? */
		SETB(d0, B(d0) | r8(Ctrl_2_Press)); /* (either player) */
		SETB(d0, B(d0) & button_start_mask);
		if (B(d0) != 0)
			goto match;
	}
	if (r8(Level_frame_counter + 1) & 1)
		SETW(d1, W(d1) + 0x20);
match: /* match obj x-position to screen position */
	SETW(d0, W(d1));
	SETW(d0, W(d0) + 0x60);
	w16(WaterSurface1 + x_pos, W(d0));
	SETW(d1, W(d1) + 0x120);
	w16(WaterSurface2 + x_pos, W(d1));
}

/* ---------------------------------------------------------------------------
 * Subroutine to do special water effects
 * ---------------------------------------------------------------------------
 * sub_450E: LZWaterEffects: */
void WaterEffects(void)
{
	if (r8(Water_flag) == 0) { /* does level have water? */
		NonWaterEffects();     /* if not, branch */
		return;
	}
	if (r8(Deform_lock) == 0
	    && r8(MainCharacter + routine) < 6) /* is player dead? */
		DynamicWater();
	MoveWater();
}

/* loc_4526: LZMoveWater: */
void MoveWater(void)
{
	w8(Water_fullscreen_flag, 0);
	d0 = 0;
	if (r8(Current_Zone) != aquatic_ruin_zone) { /* is level ARZ? */
		SETB(d0, r8(Oscillating_Data));
		SETW(d0, W(d0) >> 1);
	}
	SETW(d0, W(d0) + r16(Water_Level_2));
	w16(Water_Level_1, W(d0));
	/* calculate distance between water surface and top of screen */
	SETW(d0, r16(Water_Level_1));
	{
		bool borrow = W(d0) < r16(Camera_Y_pos);
		SETW(d0, W(d0) - r16(Camera_Y_pos));
		if (borrow && (s16)W(d0) < 0) {
			w8(Hint_counter_reserve + 1, screen_height - 1); /* H-INT every 224th scanline */
			w8(Water_fullscreen_flag, 1);
		}
	}
	if (W(d0) >= screen_height - 1)
		SETW(d0, screen_height - 1);
	w8(Hint_counter_reserve + 1, B(d0)); /* H-INT every d0 scanlines */
	NonWaterEffects();
}

/* loc_456A: */
void NonWaterEffects(void)
{
	if (r8(Current_Zone) == oil_ocean_zone)    /* is the level OOZ? */
		OilSlides();                           /* call oil slide routine */
	if (r8(Current_Zone) == wing_fortress_zone) /* is the level WFZ? */
		WindTunnel();                          /* call wind and block break routine */
}

/* sub_45A4: LZDynamicWater: */
void DynamicWater(void)
{
	u16 table_index;

	d0 = 0;
	SETW(d0, r16(Current_ZoneAndAct));
	SETW(d0, W(d0) - hidden_palace_zone_act_1); /* (the table starts at HPZ: useFullWaterTables is off) */
	SETB(d0, (B(d0) >> 1) | (B(d0) << 7));      /* ror.b #1,d0 */
	SETW(d0, W(d0) >> 6);
	SETW(d0, W(d0) & 0xFFFE);
	table_index = W(d0);
	SETW(d0, r16(Dynamic_water_routine_table + table_index));
	/* off_45D8: Dynamic_water_routine_table
	 * Every entry is DynamicWaterNull except Chemical Plant act 2. */
	if (table_index == 2 * (2 * (chemical_plant_zone - hidden_palace_zone) + 1))
		DynamicWaterCPZ2();
	else
		DynamicWaterNull();
	d1 = 0;
	SETB(d1, r8(Water_on));
	SETW(d0, r16(Water_Level_3));
	{
		bool borrow = W(d0) < r16(Water_Level_2);
		SETW(d0, W(d0) - r16(Water_Level_2));
		if (W(d0) == 0)
			return;
		if (borrow)
			SETW(d1, -W(d1));
	}
	w16(Water_Level_2, r16(Water_Level_2) + W(d1));
}

/* return_45F8: */
void DynamicWaterNull(void)
{
}

/* loc_45FA: */
void DynamicWaterCPZ2(void)
{
	if (r16(Camera_X_pos) >= 0x1DE0)
		w16(Water_Level_3, 0x510);
}

/* Equates: windtunnel_min_x_pos = 0, windtunnel_max_x_pos = 4,
 * windtunnel_min_y_pos = 2, windtunnel_max_y_pos = 6 (from the symbol table) */

/* FIX: windtunnel_keeps_rolljump - Entering a wind tunnel does not clear the roll-jump flag */
/* FIX: windtunnel_exit_through_top - Holding Up in a wind tunnel moves the player out through its top */

/* sub_460A: */
void WindTunnel(void)
{
	if (r16(Debug_placement_mode) != 0)
		return; /* don't interact with wind tunnels while in debug mode */
	a2 = WindTunnelsCoordinates;
	d1 = (WindTunnelsCoordinates_End - WindTunnelsCoordinates) / 8 - 1;
	a1 = MainCharacter; /* a1=character */
	do {
		/* check for current wind tunnel if the main character is inside it */
		SETW(d0, r16(a1 + x_pos));
		if (W(d0) < r16(a2 + windtunnel_min_x_pos))
			goto WindTunnel_Leave; /* branch, if main character is too far left */
		if (W(d0) >= r16(a2 + windtunnel_max_x_pos))
			goto WindTunnel_Leave; /* branch, if main character is too far right */
		SETW(d2, r16(a1 + y_pos));
		if (W(d2) < r16(a2 + windtunnel_min_y_pos))
			goto WindTunnel_Leave; /* branch, if main character is too far up */
		if (W(d2) >= r16(a2 + windtunnel_max_y_pos))
			goto WindTunnel_Leave; /* branch, if main character is too far down */

		/* (The disassembly's fixBugs build reloads the X position into d0
		 * here; d0 still holds it and is not used again, so nothing differs.) */
		if (r8(WindTunnel_holding_flag) != 0)
			return;
		if (r8(a1 + routine) >= 4)     /* is the main character hurt, dying, etc. ? */
			goto WindTunnel_LeaveHurt; /* if yes, branch */
		w8(WindTunnel_flag, 1);        /* affects character animation and bubble movement */

		w16(a1 + x_pos, r16(a1 + x_pos) - 4); /* move main character to the left */
		w16(a1 + x_vel, (u16)-0x400);
		w16(a1 + y_vel, 0);
		w8(a1 + anim, AniIDSonAni_Float2);
		w8(a1 + status, r8(a1 + status) | (1 << status_player_in_air)); /* set "in-air" bit */
		if (fix.windtunnel_keeps_rolljump)
			w8(a1 + status, r8(a1 + status) & ~(1 << status_player_rolljumping)); /* clear "roll-jump" bit */
		if (r8(Ctrl_1_Held) & (1 << button_up)) { /* is Up being pressed? */
			bool move_up = true;
			if (fix.windtunnel_exit_through_top) {
				/* Knuckles in Sonic 2 prevents players from going above wind-tunnels,
				 * likely due to how strange it looked. */
				SETW(d2, r16(a1 + y_pos));    /* get Sonic's Y-position */
				if (W(d2) <= r16(a2 + 2))     /* is Sonic about to go above the wind tunnel? */
					move_up = false;          /* if yes, branch */
			}
			if (move_up)
				w16(a1 + y_pos, r16(a1 + y_pos) - 1); /* move up */
		}
		if (r8(Ctrl_1_Held) & (1 << button_down))     /* is Down being pressed? */
			w16(a1 + y_pos, r16(a1 + y_pos) + 1);     /* move down */
		return;

	/* loc_4690: */
	WindTunnel_Leave:
		a2 += 8;
	} while (dbf(&d1)); /* check next tunnel */
	/* when all wind tunnels have been checked */
	if (r8(WindTunnel_flag) == 0)
		return;
	w8(a1 + anim, AniIDSonAni_Walk);
/* loc_46A2: */
WindTunnel_LeaveHurt: /* the main character is hurt or dying, leave the tunnel and don't check the other */
	w8(WindTunnel_flag, 0);
/* return_46A6: WindTunnel_End: */
}

static void OilSlides_Character(void);

/* sub_46B8: */
void OilSlides(void)
{
	a1 = MainCharacter; /* a1=character */
	SETB(d2, r8(Ctrl_1_Held_Logical));
	OilSlides_Character();
	a1 = Sidekick; /* a1=character */
	SETB(d2, r8(Ctrl_2_Held_Logical));
	OilSlides_Character();
}

/* The unnamed part of OilSlides that runs once per character (a1, d2). */
static void OilSlides_Character(void)
{
	if (!(r8(a1 + status) & (1 << status_player_in_air))) {
		bool found;

		SETW(d0, r16(a1 + y_pos));
		SETW(d0, W(d0) + W(d0));
		SETW(d0, W(d0) & 0xF00);
		SETW(d1, r16(a1 + x_pos));
		SETW(d1, W(d1) >> 7);
		SETW(d1, W(d1) & 0x7F);
		SETW(d0, W(d0) + W(d1));
		a2 = Level_Layout;
		SETB(d0, r8(a2 + EXT16(W(d0))));
		a2 = OilSlides_Chunks_End;

		d1 = OilSlides_Chunks_End - OilSlides_Chunks - 1;
		do {
			a2 -= 1;
			found = r8(a2) == B(d0);
		} while (!found && dbf(&d1)); /* dbeq d1,- */

		if (found)
			goto loc_4712;
	}
	if (!(r8(a1 + status_secondary) & (1 << status_secondary_sliding)))
		return;
	w16(a1 + move_lock, 5);
	w8(a1 + status_secondary, r8(a1 + status_secondary) & (~(1 << status_secondary_sliding) & 0xFF));
	return;

loc_4712:
	a2 = OilSlides_Speeds;
	SETB(d0, r8(a2 + EXT16(W(d1))));
	if (B(d0) == 0)
		goto loc_476E;
	SETB(d1, r8(a1 + inertia));
	if ((s8)B(d0) < 0) {
		if ((s8)B(d1) > (s8)B(d0))
			w16(a1 + inertia, r16(a1 + inertia) - 0x40);
	} else {
		if ((s8)B(d1) < (s8)B(d0))
			w16(a1 + inertia, r16(a1 + inertia) + 0x40);
	}
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_x_flip));
	if ((s8)B(d1) < 0)
		w8(a1 + status, r8(a1 + status) | (1 << status_player_x_flip));
	w8(a1 + anim, AniIDSonAni_Slide);
	w8(a1 + status_secondary, r8(a1 + status_secondary) | (1 << status_secondary_sliding));
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 0x1F);
	if (B(d0) != 0)
		return;
	SETW(d0, SndID_OilSlide);
	PlaySound();
	return;

loc_476E:
	SETW(d1, 4);
	SETW(d0, r16(a1 + inertia));
	if (B(d2) & (1 << button_left)) {
		w8(a1 + anim, AniIDSonAni_Walk);
		w8(a1 + status, r8(a1 + status) | (1 << status_player_x_flip));
		SETW(d0, W(d0) - W(d1));
		if ((s16)W(d0) < 0)
			SETW(d0, W(d0) - W(d1));
	}
	if (B(d2) & (1 << button_right)) {
		w8(a1 + anim, AniIDSonAni_Walk);
		w8(a1 + status, r8(a1 + status) & ~(1 << status_player_x_flip));
		SETW(d0, W(d0) + W(d1));
		if ((s16)W(d0) >= 0)
			SETW(d0, W(d0) + W(d1));
	}
	SETW(d1, 4);
	if (W(d0) != 0) {
		if ((s16)W(d0) >= 0) {
			bool higher = W(d0) > W(d1); /* bhi after sub.w d1,d0 */
			SETW(d0, W(d0) - W(d1));
			if (!higher) {
				SETW(d0, 0);
				w8(a1 + anim, AniIDSonAni_Wait);
			}
		} else {
			u32 sum = (u32)W(d0) + W(d1); /* bhi after add.w d1,d0: no carry, not zero */
			SETW(d0, sum);
			if (sum > 0xFFFF || W(d0) == 0) {
				SETW(d0, 0);
				w8(a1 + anim, AniIDSonAni_Wait);
			}
		}
	}
	w16(a1 + inertia, W(d0));
	w8(a1 + status_secondary, r8(a1 + status_secondary) | (1 << status_secondary_sliding));
}

/* ---------------------------------------------------------------------------
 * Subroutine to move the players in a demo
 * --------------------------------------------------------------------------- */
void MoveSonicInDemo(void)
{
	if (r16(Demo_mode_flag) != 0) /* is demo mode on? */
		MoveDemo_On();            /* if yes, branch */
	/* (the unused demo recording routine that follows in the original is
	 * dead code and is not translated) */
}

/* loc_48AA: */
void MoveDemo_On(void)
{
	SETB(d0, r8(Ctrl_1_Press));
	SETB(d0, B(d0) | r8(Ctrl_2_Press));
	SETB(d0, B(d0) & button_start_mask);
	if (B(d0) != 0 && (s16)r16(Demo_mode_flag) >= 0)
		w8(Game_Mode, GameModeID_TitleScreen); /* => TitleScreen */

	a1 = DemoScriptPointers; /* load pointer to input data */
	d0 = 0;
	SETB(d0, r8(Current_Zone));
	if (r8(Game_Mode) == GameModeID_SpecialStage) /* special stage mode? */
		d0 = 6;
/* loc_48DA: MoveDemo_On_P1: */
	SETW(d0, W(d0) << 2);
	a1 = r32(a1 + EXT16(W(d0)));

	SETW(d0, r16(Demo_button_index));
	a1 += EXT16(W(d0)); /* a1 now points to the current button press data */
	SETB(d0, r8(a1));   /* load button press */
	a0 = Ctrl_1_Held;
	SETB(d1, B(d0));
	if (fix.demo_input_edges) {
		/* In REV00 of Sonic 1, this instruction was 'move.b (a0),d2'. The
		 * purpose of this is to XOR the current frame's input with the
		 * previous frame's input to determine which inputs had been pressed
		 * on the current frame. The usage of '(a0)' for this is a problem
		 * because it doesn't hold the *demo* inputs from the previous frame,
		 * but rather the *player's* inputs from the *current* frame.
		 * This meant that it was possible for the player to influence the
		 * demos by pressing buttons on the joypad. In REV01 of Sonic 1, this
		 * instruction was replaced with a 'moveq #0,d2', effectively
		 * dummying-out the process of differentiating newly-pressed inputs
		 * from old held inputs, causing every input to be treated as
		 * newly-pressed on every frame. While this isn't a problem in this
		 * game, it does become a problem if Sonic or Tails is given a
		 * double-jump ability, as the ability will constantly be activated
		 * when they shouldn't be. While not exactly the intended use for this
		 * variable, 'Ctrl_1_Held_Logical' does happen to hold the inputs from
		 * the previous frame, so we can use this here instead to fix this bug
		 * properly. */
		SETB(d2, r8(a0 + Ctrl_1_Held_Logical - Ctrl_1_Held));
	} else {
		d2 = 0;
	}
	SETB(d0, B(d0) ^ B(d2)); /* determine which buttons differ between this frame and the last */
	w8(a0, B(d1));           /* save button press data from demo to Ctrl_1_Held */
	a0 += 1;
	SETB(d0, B(d0) & B(d1)); /* only keep the buttons that were pressed on this frame */
	w8(a0, B(d0));           /* save the same thing to Ctrl_1_Press */
	a0 += 1;
	{
		bool borrow = r8(Demo_press_counter) < 1;
		w8(Demo_press_counter, r8(Demo_press_counter) - 1); /* decrement counter until next press */
		if (borrow) {                                       /* if it isn't 0 yet, branch */
			w8(Demo_press_counter, r8(a1 + 3));             /* reset counter to length of next press */
			w16(Demo_button_index, r16(Demo_button_index) + 2); /* advance to next button press */
		}
	}
/* loc_4908: MoveDemo_On_P2: */
	if (r8(Current_Zone) != emerald_hill_zone) {
		/* loc_4940: MoveDemo_On_SkipP2: if it's not the EHZ demo, skip player 2 */
		w16(Ctrl_2, 0);
		return;
	}
	a1 = Demo_EHZ_Tails;

	/* same as the corresponding remainder of MoveDemo_On_P1, but for player 2 */
	SETW(d0, r16(Demo_button_index_2P));
	a1 += EXT16(W(d0));
	SETB(d0, r8(a1));
	a0 = Ctrl_2_Held;
	SETB(d1, B(d0));
	if (fix.demo_input_edges)
		SETB(d2, r8(a0 + Ctrl_1_Held_Logical - Ctrl_1_Held));
	else
		d2 = 0;
	SETB(d0, B(d0) ^ B(d2));
	w8(a0, B(d1));
	a0 += 1;
	SETB(d0, B(d0) & B(d1));
	w8(a0, B(d0));
	a0 += 1;
	{
		bool borrow = r8(Demo_press_counter_2P) < 1;
		w8(Demo_press_counter_2P, r8(Demo_press_counter_2P) - 1);
		if (borrow) {
			w8(Demo_press_counter_2P, r8(a1 + 3));
			w16(Demo_button_index_2P, r16(Demo_button_index_2P) + 2);
		}
	}
}

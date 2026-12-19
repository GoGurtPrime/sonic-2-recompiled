/*
 * The continue screen, its text and countdown icons (ObjDA), and Sonic lying
 * down / Tails nagging (ObjDB).
 * s2.asm: ContinueScreen (loc_7870) .. ObjDB_Tails_Run.
 */
#include "s2.h"

/* FIX: continue_tails_art_corrupt - After a Game Over in Hill Top Zone, queued cloud art overwrites Tails' art on the continue screen */
/* FIX: continue_super_sonic_anim - The Super Sonic flag is left set after a Game Over, so Sonic animates wrongly on the continue screen */

void ContinueScreen_LoadLetters(void);
void ObjDA_Init(void);
void loc_7AD0(void);
void loc_7B46(void);
void ObjDB_Sonic_Init(void);
void ObjDB_Sonic_Wait(void);
void ObjDB_Sonic_StartRunning(void);
void ObjDB_Sonic_Run(void);
void ObjDB_Tails_Init(void);
void ObjDB_Tails_Wait(void);
void ObjDB_Tails_StartRunning(void);
void ObjDB_Tails_Run(void);

/* ----------------------------------------------------------------------------
 * Continue Screen
 * ---------------------------------------------------------------------------- */
/* loc_7870: */
void ContinueScreen(void)
{
	Pal_FadeToBlack();
	/* move #$2700,sr */
	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) & 0xBF);
	w16(VDP_control_port, W(d0));
	a6 = VDP_control_port;
	w16(a6, 0x8004); /* H-INT disabled */
	w16(a6, 0x8700); /* Background palette/color: 0/0 */
	ClearScreen();

	clearRAM(Object_RAM, Object_RAM_End);

	if (fix.continue_tails_art_corrupt) {
		/* Clear the DMA queue. This fixes the bug where, if you get a
		 * Game Over in Hill Top Zone, then Tails' graphics will be corrupted
		 * on the Continue screen.
		 * This is caused by HTZ's transforming cloud art being loaded over
		 * Tails' Continue art: 'Dynamic_HTZ' is responsible for queueing the
		 * art to be transferred with 'QueueDMATransfer', which takes effect
		 * around the next frame. The problem here is, the art is queued, you
		 * die, get a Game Over, advance to the Continue screen, and then
		 * finally the art is loaded. */
		w16(VDP_Command_Buffer, 0);
		w32(VDP_Command_Buffer_Slot, VDP_Command_Buffer);
	}
	if (fix.continue_super_sonic_anim) {
		/* The game leaves this flag set after a Game Over, which causes
		 * Sonic to animate incorrectly. */
		w8(Super_Sonic_flag, 0);
	}

	ContinueScreen_LoadLetters();
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_ContinueTails), VRAM, WRITE));
	a0 = ArtNem_ContinueTails;
	NemDec();
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_MiniContinue), VRAM, WRITE));
	a0 = ArtNem_MiniSonic;
	if (r16(Player_mode) == 2)
		a0 = ArtNem_MiniTails;
	NemDec();
	d1 = 0xA;
	ContScrCounter();
	d0 = PalID_SS1;
	PalLoad_ForFade();
	w16(Target_palette, 0);
	SETB(d0, MusID_Continue);
	PlayMusic();
	w16(Demo_Time_left, (11 * 60) - 1); /* 11 seconds minus 1 frame */
	w8(Level_started_flag, 0);
	w32(Camera_X_pos_copy, 0);
	w32(Camera_Y_pos_copy, 0x1000000);
	w8(MainCharacter + id, ObjID_ContinueChars);   /* load ObjDB (Sonic on continue screen) */
	w8(Sidekick + id, ObjID_ContinueChars);        /* load ObjDB (Tails on continue screen) */
	w8(Sidekick + routine, 6);                     /* => ObjDB_Tails_Init */
	w8(ContinueText + id, ObjID_ContinueText);     /* load ObjDA (continue screen text) */
	w8(ContinueIcons + id, ObjID_ContinueIcons);   /* load ObjDA (continue icons) */
	w8(ContinueIcons + routine, 4);                /* => loc_7AD0 */
	RunObjects();
	BuildSprites();
	w8(Vint_routine, VintID_Menu);
	WaitForVint();
	SETW(d0, r16(VDP_Reg1_val));
	SETB(d0, B(d0) | 0x40);
	w16(VDP_control_port, W(d0));
	Pal_FadeFromBlack();

	for (;;) {
		w8(Vint_routine, VintID_Menu);
		WaitForVint();
		if (r8(MainCharacter + routine) < 4) {
			/* move #$2700,sr */
			SETW(d1, r16(Demo_Time_left));
			{
				/* divu.w #60,d1 */
				u32 quotient = d1 / 60, remainder = d1 % 60;
				if (quotient <= 0xFFFF)
					d1 = remainder << 16 | quotient;
			}
			d1 &= 0xF;
			ContScrCounter();
			/* move #$2300,sr */
		}
		RunObjects();
		BuildSprites();
		if (r16(Sidekick + x_pos) >= 0x180)
			break;
		if (r8(MainCharacter + routine) >= 4)
			continue;
		if (r16(Demo_Time_left) != 0)
			continue;
		w8(Game_Mode, GameModeID_SegaScreen); /* => SegaScreen */
		return;
	}

	w8(Game_Mode, GameModeID_Level); /* => Level (Zone play mode) */
	w8(Life_count, 3);
	w8(Life_count_2P, 3);
	d0 = 0;
	w16(Ring_count, W(d0));
	w32(Timer, d0);
	w32(Score, d0);
	w8(Last_star_pole_hit, B(d0));
	w16(Ring_count_2P, W(d0));
	w32(Timer_2P, d0);
	w32(Score_2P, d0);
	w8(Last_star_pole_hit_2P, B(d0));
	w32(Next_Extra_life_score, 5000);
	w32(Next_Extra_life_score_2P, 5000);
	w8(Continue_count, r8(Continue_count) - 1);
}

/* sub_7A04: */
void ContinueScreen_LoadLetters(void)
{
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ArtNem_TitleCard), VRAM, WRITE));
	a0 = ArtNem_TitleCard;
	NemDec();
	a4 = Level_Layout;
	a0 = ArtNem_TitleCard2;
	NemDecToRAM();
	a0 = ContinueScreen_AdditionalLetters;
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ContinueScreen_Additional), VRAM, WRITE));
	a1 = Level_Layout;
	a6 = VDP_data_port;
	for (;;) {
		d0 = 0;
		SETB(d0, r8(a0));
		a0 += 1;
		if (B(d0) & 0x80)
			return;
		SETW(d0, W(d0) << 5);
		a2 = a1 + EXT16(W(d0));
		d1 = 0;
		SETB(d1, r8(a0));
		a0 += 1;
		SETW(d1, W(d1) << 3);
		SETW(d1, W(d1) - 1);

		do {
			w32(a6, r32(a2));
			a2 += 4;
		} while (dbf(&d1));
	}
}

/* ----------------------------------------------------------------------------
 * Object DA - Continue text
 * ---------------------------------------------------------------------------- */
/* loc_7A68: */
void ObjDA(void) /* (screen-space obj) */
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjDA_Index + W(d0)));
	switch (B(d0)) {
	case 0: ObjDA_Init(); break;
	case 2: DisplaySprite(); break; /* JmpTo2_DisplaySprite */
	case 4: loc_7AD0(); break;
	case 6: loc_7B46(); break;
	default: not_yet_fatal("ObjDA: bad routine"); break;
	}
}

/* loc_7A7E: */
void ObjDA_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, ObjDA_MapUnc_7CB6);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_ContinueText, 0, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 0);
	w8(a0 + width_pixels, 120 / 2);
	w16(a0 + x_pixel, spriteScreenPositionXCentered(0));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(-48));

	/* JmpTo2_DisplaySprite */
	DisplaySprite();
}

void loc_7AD0(void)
{
	a1 = a0;
	a2 = ObjDA_XPositions;
	d1 = 0;
	SETB(d1, r8(Continue_count));
	{
		bool carry = B(d1) < 2;
		SETB(d1, B(d1) - 2);
		if (carry) {
			DeleteObject();
			return;
		}
	}
	d3 = 1;
	if (B(d1) >= 0xE) {
		d3 = 0;
		d1 = 0xE;
	}
	SETB(d2, B(d1));
	SETB(d2, B(d2) & 1);

	do {
		w8(a1 + id, ObjID_ContinueIcons); /* load objDA */
		w16(a1 + x_pixel, r16(a2));
		a2 += 2;
		if (B(d2) != 0)
			w16(a1 + x_pixel, r16(a1 + x_pixel) - 10);
		w16(a1 + y_pixel, spriteScreenPositionYCentered(-32));
		w8(a1 + mapping_frame, 4);
		w8(a1 + routine, 6);
		w32(a1 + mappings, ObjDA_MapUnc_7CB6);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_ContinueText_2, 0, 1));
		Adjust2PArtPointer2();
		w8(a1 + render_flags, 0);
		a1 += next_object; /* load obj addr */
	} while (dbf(&d1));

	a1 -= next_object; /* load obj addr */
	w8(a1 + subtype, B(d3));

	loc_7B46();
}

void loc_7B46(void)
{
	if (r8(a0 + subtype) != 0 && r8(MainCharacter + routine) >= 4) {
		SETB(d0, r8(Vint_runcount + 3));
		SETB(d0, B(d0) & 1);
		if (B(d0) == 0) {
			if (r16(MainCharacter + x_vel) != 0) {
				/* JmpTo2_DeleteObject */
				DeleteObject();
				return;
			}
			return;
		}
	}
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 0xF);
	if (B(d0) == 0)
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) ^ 1);

	/* JmpTo3_DisplaySprite */
	DisplaySprite();
}

/* ----------------------------------------------------------------------------
 * Object DB - Sonic lying down or Tails nagging (on the continue screen)
 * ---------------------------------------------------------------------------- */
/* Sprite_7B82: */
void ObjDB(void)
{
	/* a0=character */
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjDB_Index + W(d0)));
	switch (B(d0)) {
	case 0x0: ObjDB_Sonic_Init(); break;
	case 0x2: ObjDB_Sonic_Wait(); break;
	case 0x4: ObjDB_Sonic_Run(); break;
	case 0x6: ObjDB_Tails_Init(); break;
	case 0x8: ObjDB_Tails_Wait(); break;
	case 0xA: ObjDB_Tails_Run(); break;
	default: not_yet_fatal("ObjDB: bad routine"); break;
	}
	DisplaySprite();
}

/* loc_7BA2: */
void ObjDB_Sonic_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => ObjDB_Sonic_Wait */
	w16(a0 + x_pos, 0x9C);
	w16(a0 + y_pos, 0x19C);
	w32(a0 + mappings, MapUnc_Sonic);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtUnc_Sonic, 0, 0));
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 2);
	w8(a0 + anim, AniIDSonAni_Lying);

	ObjDB_Sonic_Wait();
}

/* loc_7BD2: */
void ObjDB_Sonic_Wait(void)
{
	if (r8(Ctrl_1_Press) & 0x80) { /* is start pressed? */
		ObjDB_Sonic_StartRunning(); /* if yes, branch */
		return;
	}
	Sonic_Animate();
	LoadSonicDynPLC();
}

/* loc_7BE4: */
void ObjDB_Sonic_StartRunning(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => ObjDB_Sonic_Run */
	w8(a0 + anim, AniIDSonAni_LieDown);
	w16(a0 + inertia, 0);
	SETB(d0, SndID_SpindashRev); /* super peel-out sound */
	PlaySound();

	ObjDB_Sonic_Run();
}

/* loc_7BFA: */
void ObjDB_Sonic_Run(void)
{
	if (r16(a0 + inertia) == 0x800)
		w16(a0 + x_vel, 0x1000);
	else
		w16(a0 + inertia, r16(a0 + inertia) + 0x20);
	ObjectMove();
	Sonic_Animate();
	LoadSonicDynPLC();
}

/* loc_7C22: */
void ObjDB_Tails_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => ObjDB_Tails_Wait */
	w16(a0 + x_pos, 0xB8);
	w16(a0 + y_pos, 0x1A0);
	w32(a0 + mappings, ObjDA_MapUnc_7CB6);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_ContinueTails, 0, 0));
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 2);
	w8(a0 + anim, 0); /* This is animation 0 of Ani_objDB, not Tails' usual animation script. */

	ObjDB_Tails_Wait();
}

/* loc_7C52: */
void ObjDB_Tails_Wait(void)
{
	if (r8(Ctrl_1_Press) & 0x80) { /* is start pressed? */
		ObjDB_Tails_StartRunning(); /* if yes, branch */
		return;
	}
	a1 = Ani_objDB;
	AnimateSprite();
}

/* loc_7C64: */
void ObjDB_Tails_StartRunning(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => ObjDB_Tails_Run */
	w32(a0 + mappings, MapUnc_Tails);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtUnc_Tails, 0, 0));
	w8(a0 + anim, AniIDSonAni_Walk);
	w16(a0 + inertia, 0);
	SETB(d0, SndID_SpindashRev); /* super peel-out sound */
	PlaySound();

	ObjDB_Tails_Run();
}

/* loc_7C88: */
void ObjDB_Tails_Run(void)
{
	if (r16(a0 + inertia) == 0x720)
		w16(a0 + x_vel, 0x1000);
	else
		w16(a0 + inertia, r16(a0 + inertia) + 0x18);
	ObjectMove();
	Tails_Animate();
	LoadTailsDynPLC();
}

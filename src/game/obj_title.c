/*
 * The title screen's objects. s2.asm: Obj0E (Sprite_12E18), ObjC9
 * (Sprite_132F0), TitleScreen_SetFinalState, Obj0F (Sprite_13600).
 */
#include "s2.h"

static void Obj0E_Init(void);
static void Obj0E_Sonic(void);
static void Obj0E_Tails(void);
static void Obj0E_LogoTop(void);
static void Obj0E_FlashingStar(void);
static void Obj0E_SonicHand(void);
static void Obj0E_FallingStar(void);
static void Obj0E_MaskingSprite(void);
static void Obj0E_TailsHand(void);
static void Obj0E_LoadMaskingSprite(void);
static void Obj0E_Move(void);
static void Obj0E_Animate(void);
static void Obj0E_NextRoutineSecondary(void);
static void TitleScreen_SetFinalState(void);
static void TitleScreen_InitSprite(void);
static void ObjC9_Init(void);
static void ObjC9_Main(void);
static void Obj0F_Init(void);
static void Obj0F_Main(void);

/* moveq #signextendB(id),d0 */
#define signextendB(v) ((u32)(s32)(s8)(v))

/* ----------------------------------------------------------------------------
 * Object 0E - Flashing stars from intro
 * ----------------------------------------------------------------------------
 * Sprite_12E18: */
void Obj0E(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_12E26: Obj0E_States: Obj0E_Index */
	SETW(d1, r16(Obj0E_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: Obj0E_Init(); break;
	case 0x02: Obj0E_Sonic(); break;
	case 0x04: Obj0E_Tails(); break;
	case 0x06: Obj0E_LogoTop(); break;
	case 0x08: Obj0E_FlashingStar(); break;
	case 0x0A: Obj0E_SonicHand(); break;
	case 0x0C: Obj0E_FallingStar(); break;
	case 0x0E: Obj0E_MaskingSprite(); break;
	case 0x10: Obj0E_TailsHand(); break;
	default:   not_yet_fatal("Obj0E: routine outside Obj0E_Index");
	}
}

/* loc_12E38: */
static void Obj0E_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* useless, because it's overwritten with the subtype below */
	w32(a0 + mappings, Obj0E_MapUnc_136A8);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_TitleSprites, 0, 0));
	w8(a0 + priority, 4);
	w8(a0 + routine, r8(a0 + subtype));
	Obj0E();
}

/* spawn more stars */
static void Obj0E_Sonic_Init(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Obj0E_Sonic_FadeInAndPlayMusic */
	w8(a0 + mapping_frame, 5);

	w16(a0 + x_pixel, spriteScreenPositionXCentered(-16));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(-16));

	/* Load flashing star object. */
	a1 = IntroFlashingStar;
	w8(a1 + id, ObjID_TitleIntro);
	w8(a1 + subtype, 8);

	/* Load emblem top object. */
	a1 = IntroEmblemTop;
	w8(a1 + id, ObjID_TitleIntro);
	w8(a1 + subtype, 6);

	/* Play twinkling sound. */
	d0 = signextendB(SndID_Sparkle);
	PlaySound();
}

/* loc_12EC2: */
static void Obj0E_Sonic_FadeInAndPlayMusic(void)
{
	/* Wait. */
	if (r16(a0 + obj0e_current_frame) < 56)
		return;

	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Obj0E_Sonic_LoadPalette */

	/* Load palette-changer object. */
	a1 = TitleScreenPaletteChanger3;
	w8(a1 + id, ObjID_TtlScrPalChanger);
	w8(a1 + subtype, 0);

	/* Play title screen music. */
	w8(a0 + obj0e_music_playing, 0xFF);
	d0 = signextendB(MusID_Title);
	PlayMusic();
}

/* loc_12EE8: */
static void Obj0E_Sonic_LoadPalette(void)
{
	/* Wait. */
	if (r16(a0 + obj0e_current_frame) < 128)
		return;

	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Obj0E_Sonic_Move */

	/* Load Sonic's palette to palette line 1. */
	a1 = Pal_133EC;
	a2 = Normal_palette;
	d6 = bytesToWcnt(palette_line_size);
	do {
		w16(a2, r16(a1));
		a1 += 2; a2 += 2;
	} while (dbf(&d6));
	Obj0E_LoadMaskingSprite();
}

/* sub_12F08: Obj0E_Sonic_LoadSky: */
static void Obj0E_LoadMaskingSprite(void)
{
	/* Load sprite mask object. */
	a1 = IntroMaskingSprite;
	w8(a1 + id, ObjID_TitleIntro);
	w8(a1 + subtype, 0xE);
}

/* loc_12F18: */
static void Obj0E_Sonic_Move(void)
{
	/* 'd2' is used to detect when the end of the position array has been
	 * reached. */
	d2 = Obj0E_Sonic_Positions_End - Obj0E_Sonic_Positions + 4;
	a1 = Obj0E_Sonic_Positions;
	Obj0E_Move();
}

/* loc_12F20: */
static void Obj0E_Move(void)
{
	/* Change position every 4 frames. */
	SETW(d0, r16(a0 + obj0e_counter));
	SETW(d0, W(d0) + 1);
	w16(a0 + obj0e_counter, W(d0));
	SETW(d0, W(d0) & 3);
	if (W(d0) == 0) {
		/* Advance index, while checking if we've reached the end of the
		 * position array. */
		SETW(d1, r16(a0 + obj0e_array_index));
		SETW(d1, W(d1) + 4);
		if (W(d1) >= W(d2)) {
			Obj0E_NextRoutineSecondary();
			return;
		}
		w16(a0 + obj0e_array_index, W(d1));

		/* Obtain position from the array and apply it to the object. */
		d0 = r32(a1 + EXT16(W(d1)) - 4);
		w16(a0 + y_pixel, W(d0));
		d0 = d0 << 16 | d0 >> 16;
		w16(a0 + x_pixel, W(d0));
	}
	DisplaySprite();
}

/* loc_12F52: */
static void Obj0E_Animate(void)
{
	a1 = Ani_obj0E;
	AnimateSprite();
	DisplaySprite();
}

/* Obj0E_Sonic_LastFrame: */
static void Obj0E_Sonic_AnimationFinished(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Obj0E_Sonic_SpawnTails */
	w8(a0 + mapping_frame, 0x12);

	/* Load Sonic's hand object. */
	a1 = IntroSonicHand;
	w8(a1 + id, ObjID_TitleIntro);
	w8(a1 + subtype, 0xA);

	DisplaySprite();
}

/* loc_12F7C: */
static void Obj0E_Sonic_SpawnTails(void)
{
	if (r16(a0 + obj0e_current_frame) >= 192) {
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Obj0E_Sonic_FlashBackground */

		/* Load Tails object. */
		a1 = IntroTails;
		w8(a1 + id, ObjID_TitleIntro);
		w8(a1 + subtype, 4);
	}
	DisplaySprite();
}

/* loc_12F9A: */
static void Obj0E_Sonic_FlashBackground(void)
{
	if (r16(a0 + obj0e_current_frame) >= 288) {
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Obj0E_Sonic_SpawnFallingStar */
		w16(a0 + obj0e_array_index, 0);
		w8(a0 + obj0e_intro_complete, 0xFF);

		/* Fill palette line 3 with white. */
		a1 = Normal_palette_line3;
		SETW(d0, 0xEEE);
		d6 = bytesToWcnt(palette_line_size);
		do {
			w16(a1, W(d0));
			a1 += 2;
		} while (dbf(&d6));

		/* Load palette-changer object. */
		a1 = TitleScreenPaletteChanger2;
		w8(a1 + id, ObjID_TtlScrPalChanger);
		w8(a1 + subtype, 2);

		/* Load title screen menu object. */
		w8(TitleScreenMenu + id, ObjID_TitleMenu);
	}
	DisplaySprite();
}

/* loc_12FD6: */
static void Obj0E_Sonic_SpawnFallingStar(void)
{
	/* Wait a different amount of time on PAL consoles so that it's timed
	 * right with the music. */
	if (r8(Graphics_Flags) & (1 << 6)) {
		if (r16(a0 + obj0e_current_frame) != 400) {
			DisplaySprite();
			return;
		}
	} else {
		if (r16(a0 + obj0e_current_frame) != 464) {
			DisplaySprite();
			return;
		}
	}

	/* Create falling star object. */
	a1 = IntroFallingStar;
	w8(a1 + id, ObjID_TitleIntro);
	w8(a1 + subtype, 0xC);

	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Obj0E_Sonic_MakeStarSparkle */

	/* Delete sprite mask object. */
	a1 = IntroMaskingSprite;
	DeleteObject2();

	DisplaySprite();
}

/* loc_13014: */
static void Obj0E_Sonic_MakeStarSparkle(void)
{
	/* Animate the falling star every 8 frames. */
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 7);
	if (B(d0) == 0) {
		/* Advance index, while checking if we've reached the end of the
		 * colour array. */
		SETW(d0, r16(a0 + obj0e_array_index));
		SETW(d0, W(d0) + 2);
		if (W(d0) >= CyclingPal_TitleStar_End - CyclingPal_TitleStar)
			d0 = 0;
		w16(a0 + obj0e_array_index, W(d0));

		/* Obtain colour from the array and apply it to the palette line. */
		w16(Normal_palette_line3 + 5 * 2, r16(CyclingPal_TitleStar + EXT16(W(d0))));
	}
	DisplaySprite();
}

static void Obj0E_Sonic(void)
{
	w16(a0 + obj0e_current_frame, r16(a0 + obj0e_current_frame) + 1);
	if (r16(a0 + obj0e_current_frame) < 288)
		TitleScreen_SetFinalState();
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_12E76: Obj0E_Sonic_Index */
	SETW(d1, r16(Obj0E_Sonic_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: Obj0E_Sonic_Init(); break;
	case 0x02: Obj0E_Sonic_FadeInAndPlayMusic(); break;
	case 0x04: Obj0E_Sonic_LoadPalette(); break;
	case 0x06: Obj0E_Sonic_Move(); break;
	case 0x08: Obj0E_Animate(); break;
	case 0x0A: Obj0E_Sonic_AnimationFinished(); break;
	case 0x0C: Obj0E_Sonic_SpawnTails(); break;
	case 0x0E: Obj0E_Sonic_FlashBackground(); break;
	case 0x10: Obj0E_Sonic_SpawnFallingStar(); break;
	case 0x12: Obj0E_Sonic_MakeStarSparkle(); break;
	default:   not_yet_fatal("Obj0E: routine outside Obj0E_Sonic_Index");
	}
}

/* ---- Tails ---------------------------------------------------------------- */

static void Obj0E_Tails_Init(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Obj0E_Tails_Move */
	if (fix.title_sprite_layers) {
		/* Tails' priority is never set, even though it is set in
		 * 'TitleScreen_SetFinalState', suggesting that it was meant to be.
		 * This causes Tails to be layered behind Sonic instead of in front of
		 * him. */
		w8(a0 + priority, 3);
	}
	w16(a0 + x_pixel, spriteScreenPositionXCentered(-72));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(-24));
	w8(a0 + anim, 1);
}

/* loc_13096: */
static void Obj0E_Tails_Move(void)
{
	d2 = Obj0E_Tails_Positions_End - Obj0E_Tails_Positions + 4;
	a1 = Obj0E_Tails_Positions;
	Obj0E_Move();
}

/* loc_130A2: */
static void Obj0E_Tails_AnimationFinished(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* BranchTo10_DisplaySprite */

	/* Load Tails' hand object. */
	a1 = IntroTailsHand;
	w8(a1 + id, ObjID_TitleIntro);
	w8(a1 + subtype, 0x10);

	DisplaySprite();
}

static void Obj0E_Tails(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_13074: Obj0E_Tails_Index */
	SETW(d1, r16(Obj0E_Tails_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj0E_Tails_Init(); break;
	case 0x2: Obj0E_Tails_Move(); break;
	case 0x4: Obj0E_Animate(); break;
	case 0x6: Obj0E_Tails_AnimationFinished(); break;
	case 0x8: DisplaySprite(); break; /* BranchTo10_DisplaySprite */
	default:  not_yet_fatal("Obj0E: routine outside Obj0E_Tails_Index");
	}
}

/* ---- Top of the emblem ---------------------------------------------------- */

static void Obj0E_LogoTop_Init(void)
{
	/* Don't show the trademark symbol on Japanese consoles. */
	w8(a0 + mapping_frame, 0xB);
	if ((s8)r8(Graphics_Flags) >= 0)
		w8(a0 + mapping_frame, 0xA);
	w8(a0 + priority, 2);
	w16(a0 + x_pixel, spriteScreenPositionXCentered(0));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(-8));
	Obj0E_NextRoutineSecondary();
}

/* loc_1310A: */
static void Obj0E_NextRoutineSecondary(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* BranchTo11_DisplaySprite */
	DisplaySprite();
}

static void Obj0E_LogoTop(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_130E2: Obj0E_LogoTop_Index */
	SETW(d1, r16(Obj0E_LogoTop_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj0E_LogoTop_Init(); break;
	case 0x2: DisplaySprite(); break; /* BranchTo11_DisplaySprite */
	default:  not_yet_fatal("Obj0E: routine outside Obj0E_LogoTop_Index");
	}
}

/* ---- Masking sprite ------------------------------------------------------- */

static void Obj0E_MaskingSprite_Init(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* BranchTo12_DisplaySprite */
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Title, 0, 0));
	w8(a0 + mapping_frame, 0x11);
	w8(a0 + priority, 2);
	/* Masking sprites normally must have an X coordinate of 0. I don't
	 * know why it isn't set to that here, but it is corrected to 0 in
	 * 'TitleScreen_Loop'. */
	w16(a0 + x_pixel, spriteScreenPositionXCentered(-32));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(0));

	DisplaySprite();
}

/* Obj0E_SkyPiece: */
static void Obj0E_MaskingSprite(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_13120: Obj0E_MaskingSprite_Index */
	SETW(d1, r16(Obj0E_MaskingSprite_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj0E_MaskingSprite_Init(); break;
	case 0x2: DisplaySprite(); break; /* BranchTo12_DisplaySprite */
	default:  not_yet_fatal("Obj0E: routine outside Obj0E_MaskingSprite_Index");
	}
}

/* ---- Flashing star -------------------------------------------------------- */

static void Obj0E_FlashingStar_Init(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Obj0E_Animate */
	w8(a0 + mapping_frame, 0xC);
	w16(a0 + art_tile, r16(a0 + art_tile) | high_priority);
	w8(a0 + anim, 2);
	w8(a0 + priority, 1);
	w16(a0 + x_pixel, spriteScreenPositionXCentered(-32));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(-72));
	w16(a0 + obj0e_counter, 4);
}

/* loc_13190: */
static void Obj0E_FlashingStar_Wait(void)
{
	w16(a0 + obj0e_counter, r16(a0 + obj0e_counter) - 1);
	if ((s16)r16(a0 + obj0e_counter) >= 0)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Obj0E_FlashingStar_Move */
}

/* loc_1319E: */
static void Obj0E_FlashingStar_Move(void)
{
	w8(a0 + routine_secondary, 2); /* Obj0E_Animate */
	w8(a0 + anim_frame, 0);
	w8(a0 + anim_frame_duration, 0);
	w16(a0 + obj0e_counter, 6);

	/* Advance index, while checking if we've reached the end of the
	 * position array. */
	SETW(d0, r16(a0 + obj0e_array_index));
	SETW(d0, W(d0) + 4);
	if (W(d0) >= Obj0E_FlashingStar_Positions_End - Obj0E_FlashingStar_Positions + 4) {
		DeleteObject();
		return;
	}
	w16(a0 + obj0e_array_index, W(d0));

	/* Obtain position from the array and apply it to the object. */
	d0 = r32(Obj0E_FlashingStar_Positions - 4 + EXT16(W(d0)));
	w16(a0 + y_pixel, W(d0));
	d0 = d0 << 16 | d0 >> 16;
	w16(a0 + x_pixel, W(d0));

	/* Play twinkling sound. */
	d0 = signextendB(SndID_Sparkle);
	PlaySound();
}

/* Obj0E_LargeStar: */
static void Obj0E_FlashingStar(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_13158: Obj0E_FlashingStar_Index */
	SETW(d1, r16(Obj0E_FlashingStar_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj0E_FlashingStar_Init(); break;
	case 0x2: Obj0E_Animate(); break;
	case 0x4: Obj0E_FlashingStar_Wait(); break;
	case 0x6: Obj0E_FlashingStar_Move(); break;
	default:  not_yet_fatal("Obj0E: routine outside Obj0E_FlashingStar_Index");
	}
}

/* ---- Sonic's hand --------------------------------------------------------- */

static void Obj0E_SonicHand_Init(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Obj0E_SonicHand_Move */
	w8(a0 + mapping_frame, 9);
	if (fix.title_sprite_layers) {
		/* This matches 'TitleScreen_SetFinalState'. */
		w8(a0 + priority, 2);
	} else {
		/* This is inconsistent with 'TitleScreen_SetFinalState'. */
		w8(a0 + priority, 3);
	}
	w16(a0 + x_pixel, spriteScreenPositionXCentered(37));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(-49));

	DisplaySprite();
}

/* loc_13234: */
static void Obj0E_SonicHand_Move(void)
{
	d2 = Obj0E_SonicHand_Positions_End - Obj0E_SonicHand_Positions + 4;
	a1 = Obj0E_SonicHand_Positions;
	Obj0E_Move();
}

static void Obj0E_SonicHand(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_1320E: Obj0E_SonicHand_Index */
	SETW(d1, r16(Obj0E_SonicHand_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj0E_SonicHand_Init(); break;
	case 0x2: Obj0E_SonicHand_Move(); break;
	case 0x4: DisplaySprite(); break; /* BranchTo13_DisplaySprite */
	default:  not_yet_fatal("Obj0E: routine outside Obj0E_SonicHand_Index");
	}
}

/* ---- Tails' hand ---------------------------------------------------------- */

static void Obj0E_TailsHand_Init(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Obj0E_TailsHand_Move */
	w8(a0 + mapping_frame, 0x13);
	if (fix.title_sprite_layers) {
		/* This matches 'TitleScreen_SetFinalState'. */
		w8(a0 + priority, 2);
	} else {
		/* This is inconsistent with 'TitleScreen_SetFinalState', and causes
		 * the hand to be layered behind Tails if his priority is fixed. */
		w8(a0 + priority, 3);
	}
	w16(a0 + x_pixel, spriteScreenPositionXCentered(-17));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(-27));

	DisplaySprite();
}

/* loc_13280: */
static void Obj0E_TailsHand_Move(void)
{
	d2 = Obj0E_TailsHand_Positions_End - Obj0E_TailsHand_Positions + 4;
	a1 = Obj0E_TailsHand_Positions;
	Obj0E_Move();
}

static void Obj0E_TailsHand(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_1325A: Obj0E_TailsHand_Index */
	SETW(d1, r16(Obj0E_TailsHand_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj0E_TailsHand_Init(); break;
	case 0x2: Obj0E_TailsHand_Move(); break;
	case 0x4: DisplaySprite(); break; /* BranchTo14_DisplaySprite */
	default:  not_yet_fatal("Obj0E: routine outside Obj0E_TailsHand_Index");
	}
}

/* ---- Falling star --------------------------------------------------------- */

/* Obj0E_SmallStar_Init: */
static void Obj0E_FallingStar_Init(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Obj0E_FallingStar_Main */
	w8(a0 + mapping_frame, 0xC);
	w8(a0 + priority, 5);
	w16(a0 + x_pixel, spriteScreenPositionXCentered(80));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(-112));
	w8(a0 + anim, 3);
	w16(a0 + obj0e_counter, 140);
	DisplaySprite();
}

/* loc_132D2: Obj0E_SmallStar_Main: */
static void Obj0E_FallingStar_Main(void)
{
	w16(a0 + obj0e_counter, r16(a0 + obj0e_counter) - 1);
	if ((s16)r16(a0 + obj0e_counter) < 0) {
		DeleteObject();
		return;
	}

	/* Make the star fall. */
	w16(a0 + x_pixel, r16(a0 + x_pixel) - 2);
	w16(a0 + y_pixel, r16(a0 + y_pixel) + 1);

	a1 = Ani_obj0E;
	AnimateSprite();
	DisplaySprite();
}

/* Obj0E_SmallStar: */
static void Obj0E_FallingStar(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_132A2: Obj0E_FallingStar_Index */
	SETW(d1, r16(Obj0E_FallingStar_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj0E_FallingStar_Init(); break;
	case 0x2: Obj0E_FallingStar_Main(); break;
	default:  not_yet_fatal("Obj0E: routine outside Obj0E_FallingStar_Index");
	}
}

/* ----------------------------------------------------------------------------
 * Object C9 - "Palette changing handler" from title screen
 * ----------------------------------------------------------------------------
 * Sprite_132F0: */
void ObjC9(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjC9_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjC9_Init(); break;
	case 0x2: ObjC9_Main(); break;
	default:  not_yet_fatal("ObjC9: routine outside ObjC9_Index");
	}
}

static void ObjC9_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	a1 = PaletteChangerDataIndex;
	a1 += EXT16(r16(a1 + EXT16(W(d0))));
	w32(a0 + ttlscrpalchanger_codeptr, r32(a1));
	a1 += 4;
	a2 = r32(a1);
	a1 += 4;
	SETB(d0, r8(a1));
	a1 += 1;
	w16(a0 + ttlscrpalchanger_start_offset, W(d0));
	a3 = Target_palette;
	a3 += EXT16(W(d0));
	SETB(d0, r8(a1));
	a1 += 1;
	w16(a0 + ttlscrpalchanger_length, W(d0));

	do {
		w16(a3, r16(a2));
		a2 += 2; a3 += 2;
	} while (dbf(&d0));

	SETB(d0, r8(a1));
	a1 += 1;
	w8(a0 + ttlscrpalchanger_fadein_time_left, B(d0));
	w8(a0 + ttlscrpalchanger_fadein_time, B(d0));
	w8(a0 + ttlscrpalchanger_fadein_amount, r8(a1));
	a1 += 1;
}

static void ObjC9_Main(void)
{
	w8(a0 + ttlscrpalchanger_fadein_time_left, r8(a0 + ttlscrpalchanger_fadein_time_left) - 1);
	if ((s8)r8(a0 + ttlscrpalchanger_fadein_time_left) >= 0)
		return;
	w8(a0 + ttlscrpalchanger_fadein_time_left, r8(a0 + ttlscrpalchanger_fadein_time));
	w8(a0 + ttlscrpalchanger_fadein_amount, r8(a0 + ttlscrpalchanger_fadein_amount) - 1);
	if ((s8)r8(a0 + ttlscrpalchanger_fadein_amount) < 0) {
		DeleteObject();
		return;
	}
	a2 = r32(a0 + ttlscrpalchanger_codeptr);
	a3 = a0;
	SETW(d0, r16(a0 + ttlscrpalchanger_length));
	SETW(d1, r16(a0 + ttlscrpalchanger_start_offset));
	a0 = Normal_palette;
	a0 += EXT16(W(d1));
	a1 = Target_palette;
	a1 += EXT16(W(d1));

	do {
		/* dynamic call! to Pal_FadeFromBlack.UpdateColour, loc_1344C, or loc_1348A,
		 * assuming the PaletteChangerData pointers haven't been changed */
		call_rom(a2);
	} while (dbf(&d0));

	a0 = a3;
}

/* Move one colour a step down towards its target. */
void loc_1344C(void)
{
	SETB(d2, r8(a1));
	a1 += 1;
	SETB(d2, B(d2) & 0xE);
	SETB(d3, r8(a0));
	if (B(d3) > B(d2)) {
		SETB(d3, B(d3) - 2);
		w8(a0, B(d3));
	}
	/* loc_1345C: */
	a0 += 1;
	SETB(d2, r8(a1));
	a1 += 1;
	SETB(d3, B(d2));
	SETB(d2, B(d2) & 0xE0);
	SETB(d3, B(d3) & 0xE);
	SETB(d4, r8(a0));
	SETB(d5, B(d4));
	SETB(d4, B(d4) & 0xE0);
	SETB(d5, B(d5) & 0xE);
	if (B(d4) > B(d2))
		SETB(d4, B(d4) - 0x20);
	/* loc_1347E: */
	if (B(d5) > B(d3))
		SETB(d5, B(d5) - 2);
	/* loc_13484: */
	SETB(d5, B(d5) | B(d4));
	w8(a0, B(d5));
	a0 += 1;
}

/* Move one colour a step up towards white. */
void loc_1348A(void)
{
	d2 = 0xE;
	SETB(d3, r8(a0));
	SETB(d3, B(d3) & B(d2));
	if (B(d3) < B(d2)) {
		SETB(d3, B(d3) + 2);
		w8(a0, B(d3));
	}
	/* loc_13498: */
	a0 += 1;
	SETB(d3, r8(a0));
	SETB(d4, B(d3));
	SETB(d3, B(d3) & 0xE0);
	SETB(d4, B(d4) & 0xE);
	if (B(d3) < 0xE0)
		SETB(d3, B(d3) + 0x20);
	/* loc_134B0: */
	if (B(d4) < B(d2))
		SETB(d4, B(d4) + 2);
	/* loc_134B6: */
	SETB(d4, B(d4) | B(d3));
	w8(a0, B(d4));
	a0 += 1;
}

/* Start pressed during the intro: jump straight to how the screen looks
 * once the intro has finished. */
static void TitleScreen_SetFinalState(void)
{
	if (r8(a0 + obj0e_intro_complete) != 0)
		return;

	SETB(d0, r8(Ctrl_1_Press));
	SETB(d0, B(d0) | r8(Ctrl_2_Press));
	w8(Ctrl_1_Press, r8(Ctrl_1_Press) & (button_up_mask | button_down_mask | button_left_mask | button_right_mask | button_B_mask | button_C_mask | button_A_mask));
	w8(Ctrl_2_Press, r8(Ctrl_2_Press) & (button_up_mask | button_down_mask | button_left_mask | button_right_mask | button_B_mask | button_C_mask | button_A_mask));
	SETB(d0, B(d0) & button_start_mask);
	if (B(d0) == 0)
		return;

	/* Initialise Sonic object. */
	w8(a0 + obj0e_intro_complete, 0xFF);
	w8(a0 + routine_secondary, 0x10);
	w8(a0 + mapping_frame, 0x12);
	w16(a0 + x_pixel, spriteScreenPositionXCentered(-24));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(-88));

	/* Initialise Sonic's hand object. */
	a1 = IntroSonicHand;
	TitleScreen_InitSprite();
	w8(a1 + id, ObjID_TitleIntro);
	w8(a1 + routine, 0xA);
	w8(a1 + priority, 2);
	w8(a1 + mapping_frame, 9);
	w8(a1 + routine_secondary, 4);
	w16(a1 + x_pixel, spriteScreenPositionXCentered(33));
	w16(a1 + y_pixel, spriteScreenPositionYCentered(-47));

	/* Initialise Tails object. */
	a1 = IntroTails;
	TitleScreen_InitSprite();
	w8(a1 + id, ObjID_TitleIntro);
	w8(a1 + routine, 4);
	w8(a1 + mapping_frame, 4);
	w8(a1 + routine_secondary, 6);
	w8(a1 + priority, 3);
	w16(a1 + x_pixel, spriteScreenPositionXCentered(-88));
	w16(a1 + y_pixel, spriteScreenPositionYCentered(-80));

	/* Initialise Tails' hand object. */
	a1 = IntroTailsHand;
	TitleScreen_InitSprite();
	w8(a1 + id, ObjID_TitleIntro);
	w8(a1 + routine, 0x10);
	w8(a1 + priority, 2);
	w8(a1 + mapping_frame, 0x13);
	w8(a1 + routine_secondary, 4);
	w16(a1 + x_pixel, spriteScreenPositionXCentered(-19));
	w16(a1 + y_pixel, spriteScreenPositionYCentered(-31));

	/* Initialise top-of-emblem object. */
	a1 = IntroEmblemTop;
	w8(a1 + id, ObjID_TitleIntro);
	w8(a1 + subtype, 6);

	/* Initialise sprite mask object. */
	Obj0E_LoadMaskingSprite();

	/* Initialise title screen menu object. */
	w8(TitleScreenMenu + id, ObjID_TitleMenu);

	/* Delete palette-changer object. */
	a1 = TitleScreenPaletteChanger;
	DeleteObject2();

	/* Load palette line 4. */
	a1 = Pal_1342C;
	a2 = Normal_palette_line4;
	d6 = bytesToLcnt(palette_line_size);
	do {
		w32(a2, r32(a1));
		a1 += 4; a2 += 4;
	} while (dbf(&d6));

	/* Load palette line 3. */
	a1 = Pal_1340C;
	a2 = Normal_palette_line3;
	d6 = bytesToLcnt(palette_line_size);
	do {
		w32(a2, r32(a1));
		a1 += 4; a2 += 4;
	} while (dbf(&d6));

	/* Load palette line 1. */
	a1 = Pal_133EC;
	a2 = Normal_palette;
	d6 = bytesToLcnt(palette_line_size);
	do {
		w32(a2, r32(a1));
		a1 += 4; a2 += 4;
	} while (dbf(&d6));

	/* Play title screen music if it isn't already playing. */
	if (r8(a0 + obj0e_music_playing) == 0) {
		d0 = signextendB(MusID_Title);
		PlayMusic();
	}
}

/* sub_135EA: */
static void TitleScreen_InitSprite(void)
{
	w32(a1 + mappings, Obj0E_MapUnc_136A8);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_TitleSprites, 0, 0));
	w8(a1 + priority, 4);
}

/* ----------------------------------------------------------------------------
 * Object 0F - Title screen menu
 * ----------------------------------------------------------------------------
 * Sprite_13600: */
void Obj0F(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_13612: Obj0F_States: Obj0F_Index */
	SETW(d1, r16(Obj0F_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj0F_Init(); break;
	case 0x2: Obj0F_Main(); break;
	default:  not_yet_fatal("Obj0F: routine outside Obj0F_Index");
	}
	DisplaySprite();
}

/* loc_13616: */
static void Obj0F_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj0F_Main */
	w16(a0 + x_pixel, spriteScreenPositionXCentered(8));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(92));
	w32(a0 + mappings, Obj0F_MapUnc_13B70);
	w16(a0 + art_tile, make_art_tile(ArtTile_VRAM_Start, 0, 0));
	Adjust2PArtPointer();
	w8(Title_screen_option, r8(Title_screen_option) & 1);
	w8(a0 + mapping_frame, r8(Title_screen_option));
	Obj0F_Main();
}

/* loc_13644: */
static void Obj0F_Main(void)
{
	d2 = 0;
	SETB(d2, r8(Title_screen_option));
	SETB(d0, r8(Ctrl_1_Press));
	SETB(d0, B(d0) | r8(Ctrl_2_Press));
	if (d0 & (1 << button_up)) {
		bool borrow = B(d2) < 1;
		SETB(d2, B(d2) - 1);
		if (borrow)
			SETB(d2, 2);
	}
	if (d0 & (1 << button_down)) {
		SETB(d2, B(d2) + 1);
		if (B(d2) >= 3)
			d2 = 0;
	}
	w8(a0 + mapping_frame, B(d2));
	w8(Title_screen_option, B(d2));
	SETB(d0, B(d0) & (button_up_mask | button_down_mask));
	if (B(d0) == 0)
		return;
	d0 = signextendB(SndID_Blip); /* selection blip sound */
	PlaySound();
}

/*
 * The HUD: its sprite, the score, and the routines that draw its numbers
 * into VRAM. s2.asm: BuildHUD (loc_40804), AddPoints, HudUpdate, Hud_Base,
 * HudDb_XY, Hud_Rings .. Hud_Lives.
 * BuildHUD_P1 and BuildHUD_P2 are the two-player versions of the sprite.
 */
#include "s2.h"

static void Hud_InitRings(void);
static void loc_41090(void);
static void loc_410BC(void);
static void HudDb_XY(void);
static void HudDb_XY2(void);
static void Hud_Rings(void);
static void Hud_Score(void);
static void Hud_LoadArt(void);
static void Hud_Mins(void);
static void Hud_Secs(void);
static void loc_41222(void);
static void Hud_TimeRingBonus(void);
static void Hud_Lives2(void);
static void loc_412EE(void);
static void TimeOver0(void);
static void TimeOver(void);
static void TimeOver2(void);

/* the time 9'59"59, as it is held in Timer */
#define TIMER_MAX ((9u << (8 * 2)) | (59u << (8 * 1)) | (59u << (8 * 0)))

/* tiles_to_longwords(n) */
#define tiles_to_longwords(n) ((n) * 8)

/* ---------------------------------------------------------------------------
 * Subroutine to draw the HUD
 * ---------------------------------------------------------------------------
 * loc_40804: */
void BuildHUD(void)
{
	if (r16(Ring_count) != 0) {
		d1 = 0;
		if (!(r8(Level_frame_counter + 1) & (1 << 3))) { /* only blink on certain frames */
			if (r8(Timer_minute) == 9)                   /* should the minutes counter blink? */
				SETW(d1, W(d1) + 2);                     /* set mapping frame time counter blink */
		}
	} else {
		/* blink ring count if it's 0 */
		d1 = 0;
		if (!(r8(Level_frame_counter + 1) & (1 << 3))) { /* only blink on certain frames */
			SETW(d1, W(d1) + 1);                         /* set mapping frame for ring count blink */
			if (r8(Timer_minute) == 9)
				SETW(d1, W(d1) + 2);                     /* set mapping frame for double blink */
		}
	}
	SETW(d3, spriteScreenPositionX(16));         /* set X pos */
	SETW(d2, spriteScreenPositionYCentered(24)); /* set Y pos */
	a1 = HUD_MapUnc_40A9A;
	a3 = EXT16(make_art_tile(ArtTile_ArtNem_HUD, 0, 1)); /* set art tile and flags */
	SETW(d1, W(d1) + W(d1));
	a1 += EXT16(r16(a1 + EXT16(W(d1))));
	SETW(d1, r16(a1)); a1 += 2;
	SETW(d1, W(d1) - 1);
	if ((s16)W(d1) < 0)
		return;
	DrawSprite_Loop(); /* draw frame */
}

#define spriteScreenPositionY2P(pos) (sprite_top_boundary_2p + (pos))
#define make_art_tile_2p(addr, pal, pri) \
	((u16)((((pri) & 1) << 15) | (((pal) & 3) << 13) | (((addr) & tile_mask) >> 1)))

void BuildHUD_P1(void)
{
	if (r16(Ring_count) != 0) {
		d1 = 0;
		if (!(r8(Level_frame_counter + 1) & (1 << 3))) {
			if (r8(Timer_minute) == 9)
				SETW(d1, W(d1) + 2); /* make TIME flash */
		}
	} else {
		/* BuildHUD_P1_NoRings: */
		d1 = 0;
		if (!(r8(Level_frame_counter + 1) & (1 << 3))) {
			SETW(d1, W(d1) + 1);     /* make RINGS flash */
			if (r8(Timer_minute) == 9)
				SETW(d1, W(d1) + 2); /* make TIME flash */
		}
	}
/* BuildHUD_P1_Continued: */
	SETW(d3, spriteScreenPositionX(16));
	SETW(d2, spriteScreenPositionY2P(screen_height / 2 + 24));
	a1 = HUD_MapUnc_40BEA;
	a3 = EXT16(make_art_tile_2p(ArtTile_Art_HUD_Text_2P, 0, 1));
	SETW(d1, W(d1) + W(d1));
	a1 += EXT16(r16(a1 + EXT16(W(d1))));
	SETW(d1, r16(a1)); a1 += 2;
	SETW(d1, W(d1) - 1);
	DrawSprite_2P_Loop();
	SETW(d3, spriteScreenPositionX(56));
	SETW(d2, spriteScreenPositionY2P(screen_height / 2 - 104));
	a3 = EXT16(make_art_tile_2p(ArtTile_Art_HUD_Numbers_2P, 0, 1));
	d7 = 0;
	SETB(d7, r8(Timer_minute));
	sub_4092E();
	sub_4096A();
	d7 = 0;
	SETB(d7, r8(Timer_second));
	loc_40938();
	SETW(d3, spriteScreenPositionX(64));
	SETW(d2, spriteScreenPositionY2P(screen_height / 2 - 88));
	a3 = EXT16(make_art_tile_2p(ArtTile_Art_HUD_Numbers_2P, 0, 1));
	d7 = 0;
	SETW(d7, r16(Ring_count));
	sub_40984();
	if (r8(Update_HUD_timer_2P) == 0 && r8(Update_HUD_timer) != 0) {
		SETW(d3, spriteScreenPositionX(144));
		SETW(d2, spriteScreenPositionY2P(screen_height / 2 + 72));
		a3 = EXT16(make_art_tile_2p(ArtTile_Art_HUD_Numbers_2P, 0, 1));
		d7 = 0;
		SETB(d7, r8(Loser_Time_Left));
		loc_40938();
	}
	d1 = 4;
	SETW(d3, spriteScreenPositionX(16));
	SETW(d2, spriteScreenPositionY2P(screen_height / 2 + 24));
	a1 = HUD_MapUnc_40BEA;
	a3 = EXT16(make_art_tile_2p(ArtTile_Art_HUD_Text_2P, 0, 1));
	SETW(d1, W(d1) + W(d1));
	a1 += EXT16(r16(a1 + EXT16(W(d1))));
	SETW(d1, r16(a1)); a1 += 2;
	SETW(d1, W(d1) - 1);
	DrawSprite_2P_Loop();
	d4 = 0;
}

static void loc_40940(void);

void sub_4092E(void)
{
	a4 = Hud_1;
	d6 = Hud_1_loop_counter;
	loc_40940();
}

void loc_40938(void)
{
	a4 = Hud_10;
	d6 = Hud_10_loop_counter;
	loc_40940();
}

static void loc_40940(void)
{
	do {
		d1 = 0;
		d4 = r32(a4); a4 += 4;

		/* loc_40944: */
		for (;;) {
			bool carry = d7 < d4;
			d7 -= d4;
			if (carry)
				break;
			SETW(d1, W(d1) + 1);
		}

		/* loc_4094C: */
		d7 += d4;
		a1 = HUD_MapUnc_40C82;
		SETW(d1, W(d1) + W(d1));
		a1 += EXT16(r16(a1 + EXT16(W(d1))));
		SETW(d1, r16(a1)); a1 += 2;
		SETW(d1, W(d1) - 1);
		DrawSprite_2P_Loop();
		SETW(d3, W(d3) + 8);
	} while (dbf(&d6));
}

void sub_4096A(void)
{
	d1 = 0xA;
	a1 = HUD_MapUnc_40C82;
	SETW(d1, W(d1) + W(d1));
	a1 += EXT16(r16(a1 + EXT16(W(d1))));
	SETW(d1, r16(a1)); a1 += 2;
	SETW(d1, W(d1) - 1);
	DrawSprite_2P_Loop();
	SETW(d3, W(d3) + 8);
}

void sub_40984(void)
{
	a4 = Hud_100;
	d6 = Hud_100_loop_counter;

	/* loc_4098C: */
	do {
		d1 = 0;
		d4 = r32(a4); a4 += 4;

		/* loc_40990: */
		for (;;) {
			bool carry = d7 < d4;
			d7 -= d4;
			if (carry)
				break;
			SETW(d1, W(d1) + 1);
		}

		/* loc_40998: */
		d7 += d4;
		if (W(d6) == 0)
			goto loc_409AA;
		if (W(d1) != 0)
			d6 |= 0x80000000;

		/* loc_409A6: */
		if ((s32)d6 >= 0)
			goto loc_409BE;

	loc_409AA:
		a1 = HUD_MapUnc_40C82;
		SETW(d1, W(d1) + W(d1));
		a1 += EXT16(r16(a1 + EXT16(W(d1))));
		SETW(d1, r16(a1)); a1 += 2;
		SETW(d1, W(d1) - 1);
		DrawSprite_2P_Loop();

	loc_409BE:
		SETW(d3, W(d3) + 8);
	} while (dbf(&d6));
}

void BuildHUD_P2(void)
{
	if (r16(Ring_count_2P) != 0) {
		d1 = 0;
		if (!(r8(Level_frame_counter + 1) & (1 << 3))) {
			if (r8(Timer_minute_2P) == 9)
				SETW(d1, W(d1) + 2); /* make TIME flash */
		}
	} else {
		/* BuildHUD_P2_NoRings: */
		d1 = 0;
		if (!(r8(Level_frame_counter + 1) & (1 << 3))) {
			SETW(d1, W(d1) + 1);     /* make RINGS flash */
			if (r8(Timer_minute_2P) == 9)
				SETW(d1, W(d1) + 2); /* make TIME flash */
		}
	}
/* BuildHUD_P2_Continued: */
	SETW(d3, spriteScreenPositionX(16));
	SETW(d2, spriteScreenPositionY2P(screen_height / 2 + 24) + screen_height);
	a1 = HUD_MapUnc_40BEA;
	a3 = EXT16(make_art_tile_2p(ArtTile_Art_HUD_Text_2P, 0, 1));
	SETW(d1, W(d1) + W(d1));
	a1 += EXT16(r16(a1 + EXT16(W(d1))));
	SETW(d1, r16(a1)); a1 += 2;
	SETW(d1, W(d1) - 1);
	DrawSprite_2P_Loop();
	SETW(d3, spriteScreenPositionX(56));
	SETW(d2, spriteScreenPositionY2P(screen_height / 2 - 104) + screen_height);
	a3 = EXT16(make_art_tile_2p(ArtTile_Art_HUD_Numbers_2P, 0, 1));
	d7 = 0;
	SETB(d7, r8(Timer_minute_2P));
	sub_4092E();
	sub_4096A();
	d7 = 0;
	SETB(d7, r8(Timer_second_2P));
	loc_40938();
	SETW(d3, spriteScreenPositionX(64));
	SETW(d2, spriteScreenPositionY2P(screen_height / 2 - 88) + screen_height);
	a3 = EXT16(make_art_tile_2p(ArtTile_Art_HUD_Numbers_2P, 0, 1));
	d7 = 0;
	SETW(d7, r16(Ring_count_2P));
	sub_40984();
	if (r8(Update_HUD_timer) == 0 && r8(Update_HUD_timer_2P) != 0) {
		SETW(d3, spriteScreenPositionX(144));
		SETW(d2, spriteScreenPositionY2P(screen_height / 2 + 72) + screen_height);
		a3 = EXT16(make_art_tile_2p(ArtTile_Art_HUD_Numbers_2P, 0, 1));
		d7 = 0;
		SETB(d7, r8(Loser_Time_Left));
		loc_40938();
	}
	d1 = 5;
	SETW(d3, spriteScreenPositionX(16));
	SETW(d2, spriteScreenPositionY2P(screen_height / 2 + 24) + screen_height);
	a1 = HUD_MapUnc_40BEA;
	a3 = EXT16(make_art_tile_2p(ArtTile_ArtNem_Powerups, 0, 1));
	SETW(d1, W(d1) + W(d1));
	a1 += EXT16(r16(a1 + EXT16(W(d1))));
	SETW(d1, r16(a1)); a1 += 2;
	SETW(d1, W(d1) - 1);
	DrawSprite_2P_Loop();
	d4 = 0;
}

/* ---------------------------------------------------------------------------
 * Add points subroutine
 * subroutine to add to Player 1's score
 * ---------------------------------------------------------------------------
 * sub_40D06: */
void AddPoints(void)
{
	w8(Update_HUD_score, 1);
	a3 = Score;
	w32(a3, r32(a3) + d0); /* add d0*10 to the score */
	d1 = 999999;
	if (!(d1 > r32(a3)))   /* is #999999 higher than the score? */
		w32(a3, d1);       /* set score to #999999 */
	d0 = r32(a3);
	if (d0 < r32(Next_Extra_life_score))
		return;
	w32(Next_Extra_life_score, r32(Next_Extra_life_score) + 5000);
	w8(Life_count, r8(Life_count) + 1);
	w8(Update_HUD_lives, r8(Update_HUD_lives) + 1);
	SETW(d0, MusID_ExtraLife);
	PlayMusic();
}

/* ---------------------------------------------------------------------------
 * Add points subroutine
 * subroutine to add to Player 2's score
 * (goes to AddPoints to add to Player 1's score instead if this is not Player 2)
 * ---------------------------------------------------------------------------
 * sub_40D42: */
void AddPoints2(void)
{
	if (r16(Two_player_mode) == 0 || a3 == MainCharacter) {
		AddPoints();
		return;
	}
	w8(Update_HUD_score_2P, 1);
	a3 = Score_2P;
	w32(a3, r32(a3) + d0); /* add d0*10 to the score */
	d1 = 999999;
	if (!(d1 > r32(a3)))   /* is #999999 higher than the score? */
		w32(a3, d1);       /* set score to #999999 */
	d0 = r32(a3);
	if (d0 < r32(Next_Extra_life_score_2P))
		return;
	w32(Next_Extra_life_score_2P, r32(Next_Extra_life_score_2P) + 5000);
	w8(Life_count_2P, r8(Life_count_2P) + 1);
	w8(Update_HUD_lives_2P, r8(Update_HUD_lives_2P) + 1);
	SETW(d0, MusID_ExtraLife);
	PlayMusic();
}

/* The shared tail of the three timer-advancing blocks in HudUpdate:
 *	addq.b #1,-(a1) / cmpi.b #60,(a1) / blo ... / cmpi.b #9,(a1) / blo / move.b #9,(a1)
 * a1 points just past the timer on entry. Returns true when the frame
 * counter wrapped, which is: a second has passed. */
static bool Hud_AdvanceTimer(void)
{
	a1 -= 1;
	w8(a1, r8(a1) + 1);
	if (r8(a1) < 60)
		return false;
	w8(a1, 0);
	a1 -= 1;
	w8(a1, r8(a1) + 1);
	if (r8(a1) < 60)
		return true;
	w8(a1, 0);
	a1 -= 1;
	w8(a1, r8(a1) + 1);
	if (r8(a1) < 9)
		return true;
	w8(a1, 9);
	return true;
}

/* The bonus counters, as drawn by both the normal and debug paths. */
static void Hud_Bonuses(void)
{
	w8(Update_Bonus_score, 0);
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_HUD_Bonus_Score), VRAM, WRITE));
	d1 = 0;
	SETW(d1, r16(Total_Bonus_Countdown));
	Hud_TimeRingBonus();
	d1 = 0;
	SETW(d1, r16(Bonus_Countdown_1)); /* load time bonus */
	Hud_TimeRingBonus();
	d1 = 0;
	SETW(d1, r16(Bonus_Countdown_2)); /* load ring bonus */
	Hud_TimeRingBonus();
	d1 = 0;
	SETW(d1, r16(Bonus_Countdown_3)); /* load perfect bonus */
	Hud_TimeRingBonus();
}

/* ---------------------------------------------------------------------------
 * Subroutine to update the HUD
 * ---------------------------------------------------------------------------
 * sub_40D8A: */
void HudUpdate(void)
{
	a6 = VDP_data_port;
	if (r16(Two_player_mode) != 0)
		goto loc_40F50;
	if (r16(Debug_mode_flag) != 0) /* is debug mode on? */
		goto loc_40E9A;            /* if yes, branch */
	if (r8(Update_HUD_score) != 0) { /* does the score need updating? */
		w8(Update_HUD_score, 0);
		d0 = vdpComm(tiles_to_bytes(ArtTile_HUD_Score), VRAM, WRITE); /* set VRAM address */
		d1 = r32(Score); /* load score */
		Hud_Score();
	}
	/* loc_40DBA: Hud_ChkRings: */
	if (r8(Update_HUD_rings) != 0) { /* does the ring counter need updating? */
		if ((s8)r8(Update_HUD_rings) < 0)
			Hud_InitRings();
		/* loc_40DC6: */
		w8(Update_HUD_rings, 0);
		d0 = vdpComm(tiles_to_bytes(ArtTile_HUD_Rings), VRAM, WRITE);
		d1 = 0;
		SETW(d1, r16(Ring_count));
		Hud_Rings();
	}
	/* loc_40DDA: Hud_ChkTime: */
	if (r8(Update_HUD_timer) != 0      /* does the time need updating? */
	    && r16(Game_paused) == 0) {    /* is the game paused? */
		a1 = Timer;
		a1 += 4;
		if (r32(a1 - 4) == TIMER_MAX)  /* is the time 9.59? */
			goto loc_40E84;            /* if yes, branch */
		if (Hud_AdvanceTimer()) {
			d0 = vdpComm(tiles_to_bytes(ArtTile_HUD_Minutes), VRAM, WRITE);
			d1 = 0;
			SETB(d1, r8(Timer_minute));
			Hud_Mins();
			d0 = vdpComm(tiles_to_bytes(ArtTile_HUD_Seconds), VRAM, WRITE);
			d1 = 0;
			SETB(d1, r8(Timer_second));
			Hud_Secs();
		}
	}
	/* loc_40E38: Hud_ChkLives: */
	if (r8(Update_HUD_lives) != 0) { /* does the lives counter need updating? */
		w8(Update_HUD_lives, 0);
		Hud_Lives();
	}
	/* loc_40E46: Hud_ChkBonus: */
	if (r8(Update_Bonus_score) != 0) /* do time/ring bonus counters need updating? */
		Hud_Bonuses();
	/* return_40E82: Hud_End: */
	return;

loc_40E84:
	w8(Update_HUD_timer, 0);
	a0 = MainCharacter; /* a0=character */
	a2 = a0;
	KillCharacter();
	w8(Time_Over_flag, 1);
	return;

loc_40E9A:
	HudDb_XY();
	if (r8(Update_HUD_rings) != 0) {
		if ((s8)r8(Update_HUD_rings) < 0)
			Hud_InitRings();
		/* loc_40EAA: */
		w8(Update_HUD_rings, 0);
		d0 = vdpComm(tiles_to_bytes(ArtTile_HUD_Rings), VRAM, WRITE);

		d1 = 0;
		SETW(d1, r16(Ring_count));
		Hud_Rings();
	}
	/* loc_40EBE: */
	d0 = vdpComm(tiles_to_bytes(ArtTile_HUD_Seconds), VRAM, WRITE);
	d1 = 0;
	SETB(d1, r8(Sprite_count));
	Hud_Secs();
	if (r8(Update_HUD_lives) != 0) {
		w8(Update_HUD_lives, 0);
		Hud_Lives();
	}
	/* loc_40EDC: */
	if (r8(Update_Bonus_score) != 0)
		Hud_Bonuses();
	/* loc_40F18: */
	if (r16(Game_paused) != 0)
		return;
	a1 = Timer;
	a1 += 4;
	/* You can't get a Time Over in Debug Mode, so this branch is dummied-out */
	Hud_AdvanceTimer();
	/* return_40F4E: */
	return;

loc_40F50:
	if (r16(Game_paused) != 0)
		return;
	if (r8(Update_HUD_timer) != 0) {
		a1 = Timer;
		a1 += 4;
		if (r32(a1 - 4) == TIMER_MAX) {
			TimeOver();
			return;
		}
		Hud_AdvanceTimer();
	}
	/* loc_40F90: */
	if (r8(Update_HUD_timer_2P) != 0) {
		a1 = Timer_2P;
		a1 += 4;
		if (r32(a1 - 4) == TIMER_MAX) {
			TimeOver2();
			return;
		}
		Hud_AdvanceTimer();
	}
	/* loc_40FC8: */
	if (r8(Update_HUD_lives) != 0) {
		w8(Update_HUD_lives, 0);
		Hud_Lives();
	}
	/* loc_40FD6: */
	if (r8(Update_HUD_lives_2P) != 0) {
		w8(Update_HUD_lives_2P, 0);
		Hud_Lives2();
	}
	/* loc_40FE4: */
	SETB(d0, r8(Update_HUD_timer));
	SETB(d0, B(d0) | r8(Update_HUD_timer_2P));
	if (B(d0) == 0)
		return;
	a1 = Loser_Time_Left;
	a1 += 2;
	if (r16(a1 - 2) == 0)
		return;
	a1 -= 1;
	{
		u8 before = r8(a1);
		w8(a1, before - 1);
		if (before > 1) /* bhi: no borrow and not zero */
			return;
	}
	w8(a1, 60);
	if (r8(a1 - 1) == 12) {
		SETW(d0, MusID_Countdown);
		PlayMusic();
	}
	/* loc_41010: */
	a1 -= 1;
	{
		u8 before = r8(a1);
		w8(a1, before - 1);
		if (before >= 1) /* bcc: no borrow */
			return;
	}
	w16(a1, 0);
	TimeOver0();
	/* return_4101A: */
}

/* sub_4101C: */
static void TimeOver0(void)
{
	if (r8(Update_HUD_timer) != 0) {
		TimeOver();
		return;
	}
	if (r8(Update_HUD_timer_2P) != 0)
		TimeOver2();
}

/* loc_4102A: */
static void TimeOver(void)
{
	w8(Update_HUD_timer, 0);
	a0 = MainCharacter; /* a0=character */
	a2 = a0;
	KillCharacter();
	w8(Time_Over_flag, 1);
	if (r8(Update_HUD_timer_2P) == 0)
		return;
	TimeOver2();
}

/* loc_41044: */
static void TimeOver2(void)
{
	w8(Update_HUD_timer_2P, 0);
	a0 = Sidekick; /* a0=character */
	a2 = a0;
	KillCharacter();
	w8(Time_Over_flag_2P, 1);
}

/* ---------------------------------------------------------------------------
 * Subroutine to initialize ring counter on the HUD
 * ---------------------------------------------------------------------------
 * sub_4105A: Hud_LoadZero: */
static void Hud_InitRings(void)
{
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_HUD_Rings), VRAM, WRITE));
	a2 = Hud_TilesRings;
	SETW(d2, (Hud_TilesBase_End - Hud_TilesRings) - 1);
	loc_41090();
}

/* ---------------------------------------------------------------------------
 * Subroutine to load uncompressed HUD patterns ("E", "0", colon)
 * ---------------------------------------------------------------------------
 * loc_4106E: */
void Hud_Base(void)
{
	a6 = VDP_data_port;
	Hud_Lives();
	if (r16(Two_player_mode) != 0) {
		loc_410BC();
		return;
	}
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_HUD_Score_E), VRAM, WRITE));
	a2 = Hud_TilesBase;
	SETW(d2, (Hud_TilesBase_End - Hud_TilesBase) - 1);
	loc_41090();
}

/* Draws the digits listed at a2 (Hud_TilesBase: byte_410D4, "E      0",
 * "0:00", then Hud_TilesRings: byte_410E0, "  0"; a negative byte is a
 * space). */
static void loc_41090(void)
{
	a1 = Art_Hud;

	do { /* loc_41094: */
		SETW(d1, bytesToLcnt(tiles_to_bytes(hud_letter_num_tiles)));
		SETB(d0, r8(a2)); a2 += 1;
		if ((s8)B(d0) < 0) {
			do { /* loc_410B0: */
				w32(a6, 0);
			} while (dbf(&d1));
		} else {
			SETW(d0, EXT8(B(d0)));
			SETW(d0, W(d0) << 5);
			a3 = a1 + EXT16(W(d0));

			do { /* loc_410A4: */
				w32(a6, r32(a3)); a3 += 4;
			} while (dbf(&d1));
		}
		/* loc_410AA: */
	} while (dbf(&d2));
}

static void loc_410BC(void)
{
	Hud_Lives2();
	d1 = Art_Hud;                                           /* source addreses */
	SETW(d2, tiles_to_bytes(ArtTile_Art_HUD_Numbers_2P));   /* destination VRAM address */
	SETW(d3, 22 * 16);                                      /* tiles_to_words(22): DMA transfer length (in words) */
	QueueDMATransfer();
}

/* ---------------------------------------------------------------------------
 * Subroutine to load debug mode numbers patterns
 * ---------------------------------------------------------------------------
 * sub_410E4: */
static void HudDb_XY(void)
{
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_HUD_Score_E), VRAM, WRITE));
	SETW(d1, r16(Camera_X_pos));
	d1 = d1 << 16 | d1 >> 16;
	SETW(d1, r16(MainCharacter + x_pos));
	HudDb_XY2();
	SETW(d1, r16(Camera_Y_pos));
	d1 = d1 << 16 | d1 >> 16;
	SETW(d1, r16(MainCharacter + y_pos));
	HudDb_XY2();
}

/* loc_41104: */
static void HudDb_XY2(void)
{
	d6 = 8 - 1;
	a1 = Art_Text;
	do { /* loc_4110C: HudDb_XYLoop: */
		SETW(d1, (u16)(W(d1) << 4 | W(d1) >> 12)); /* rol.w #4,d1 */
		SETW(d2, W(d1));
		SETW(d2, W(d2) & 0xF);
		if (W(d2) >= 0xA)
			SETW(d2, W(d2) + 7);
		/* loc_4111E: */
		SETW(d2, W(d2) << 5);
		a3 = a1 + EXT16(W(d2));
		for (int i = 0; i < tiles_to_longwords(1); i++) {
			w32(a6, r32(a3)); a3 += 4;
		}
		d1 = d1 << 16 | d1 >> 16;
	} while (dbf(&d6));
}

/* ---------------------------------------------------------------------------
 * Subroutine to load rings numbers patterns
 * ---------------------------------------------------------------------------
 * sub_4113C: */
static void Hud_Rings(void)
{
	a2 = Hud_100;
	d6 = Hud_100_loop_counter;
	Hud_LoadArt();
}

/* ---------------------------------------------------------------------------
 * Subroutine to load score numbers patterns
 * ---------------------------------------------------------------------------
 * sub_41146: */
static void Hud_Score(void)
{
	a2 = Hud_100000;
	d6 = Hud_100000_loop_counter;
	Hud_LoadArt();
}

/* loc_4114E: */
static void Hud_LoadArt(void)
{
	d4 = 0;
	a1 = Art_Hud;
	do { /* loc_41154: Hud_ScoreLoop: */
		d2 = 0;
		d3 = r32(a2); a2 += 4;

		for (;;) { /* loc_41158: */
			bool borrow = d1 < d3;
			d1 -= d3;
			if (borrow)
				break;
			SETW(d2, W(d2) + 1);
		}
		/* loc_41160: */
		d1 += d3;
		if (W(d2) != 0)
			SETW(d4, 1);
		/* loc_4116A: */
		if (W(d4) != 0) {
			SETW(d2, W(d2) << 6);
			w32(a6 + 4, d0);
			a3 = a1 + EXT16(W(d2));
			for (int i = 0; i < tiles_to_longwords(hud_letter_num_tiles); i++) {
				w32(a6, r32(a3)); a3 += 4;
			}
		}
		/* loc_41198: */
		d0 += hud_letter_vdp_delta;
	} while (dbf(&d6));
}

/* ---------------------------------------------------------------------------
 * Subroutine to load countdown numbers on the continue screen
 * ---------------------------------------------------------------------------
 * sub_411A4: */
void ContScrCounter(void)
{
	w32(VDP_control_port, vdpComm(tiles_to_bytes(ArtTile_ContinueCountdown), VRAM, WRITE));
	a6 = VDP_data_port;
	a2 = Hud_10;
	d6 = Hud_10_loop_counter;
	d4 = 0;
	a1 = Art_Hud;
	do { /* loc_411C2: ContScr_Loop: */
		d2 = 0;
		d3 = r32(a2); a2 += 4;

		for (;;) { /* loc_411C6: */
			bool borrow = d1 < d3;
			d1 -= d3;
			if (borrow)
				break;
			SETW(d2, W(d2) + 1);
		}
		/* loc_411CE: */
		d1 += d3;
		SETW(d2, W(d2) << 6);
		a3 = a1 + EXT16(W(d2));
		for (int i = 0; i < tiles_to_longwords(hud_letter_num_tiles); i++) {
			w32(a6, r32(a3)); a3 += 4;
		}
	} while (dbf(&d6)); /* repeat 1 more time */
}

/* ---------------------------------------------------------------------------
 * for HUD counter
 * ---------------------------------------------------------------------------
 * Hud_100000 (byte_411FC), Hud_10000, Hud_1000, Hud_100, Hud_10, Hud_1 are
 * longwords in the ROM image holding those powers of ten; each one's
 * loop_counter is its number of digits minus one. */

/* ---------------------------------------------------------------------------
 * Subroutine to load time numbers patterns
 * ---------------------------------------------------------------------------
 * sub_41214: */
static void Hud_Mins(void)
{
	a2 = Hud_1;
	d6 = Hud_1_loop_counter;
	loc_41222();
}

/* loc_4121C: */
static void Hud_Secs(void)
{
	a2 = Hud_10;
	d6 = Hud_10_loop_counter;
	loc_41222();
}

static void loc_41222(void)
{
	d4 = 0;
	a1 = Art_Hud;
	do { /* loc_41228: Hud_TimeLoop: */
		d2 = 0;
		d3 = r32(a2); a2 += 4;

		for (;;) { /* loc_4122C: */
			bool borrow = d1 < d3;
			d1 -= d3;
			if (borrow)
				break;
			SETW(d2, W(d2) + 1);
		}
		/* loc_41234: */
		d1 += d3;
		if (W(d2) != 0)
			SETW(d4, 1);
		/* loc_4123E: */
		SETW(d2, W(d2) << 6);
		w32(a6 + 4, d0);
		a3 = a1 + EXT16(W(d2));
		for (int i = 0; i < tiles_to_longwords(hud_letter_num_tiles); i++) {
			w32(a6, r32(a3)); a3 += 4;
		}
		d0 += hud_letter_vdp_delta;
	} while (dbf(&d6));
}

/* ---------------------------------------------------------------------------
 * Subroutine to load time/ring bonus numbers patterns
 * ---------------------------------------------------------------------------
 * loc_41274: */
static void Hud_TimeRingBonus(void)
{
	a2 = Hud_1000;
	d6 = Hud_1000_loop_counter;
	d4 = 0;
	a1 = Art_Hud;
	do { /* loc_41280: Hud_BonusLoop: */
		d2 = 0;
		d3 = r32(a2); a2 += 4;

		for (;;) { /* loc_41284: */
			bool borrow = d1 < d3;
			d1 -= d3;
			if (borrow)
				break;
			SETW(d2, W(d2) + 1);
		}
		/* loc_4128C: */
		d1 += d3;
		if (W(d2) != 0)
			SETW(d4, 1);
		/* loc_41296: */
		if (W(d4) != 0) {
			SETW(d2, W(d2) << 6);
			a3 = a1 + EXT16(W(d2));
			for (int i = 0; i < tiles_to_longwords(hud_letter_num_tiles); i++) {
				w32(a6, r32(a3)); a3 += 4;
			}
		} else {
			/* loc_412C6: Hud_ClrBonus: */
			d5 = bytesToLcnt(tiles_to_bytes(hud_letter_num_tiles));
			do { /* loc_412C8: Hud_ClrBonusLoop: */
				w32(a6, 0);
			} while (dbf(&d5));
		}
		/* loc_412C0: */
	} while (dbf(&d6)); /* repeat 3 more times */
}

/* ---------------------------------------------------------------------------
 * Subroutine to load uncompressed lives counter patterns (Sonic)
 * ---------------------------------------------------------------------------
 * sub_412D4: */
static void Hud_Lives2(void)
{
	d0 = vdpComm(tiles_to_bytes(ArtTile_ArtNem_2p_life_counter_lives), VRAM, WRITE);
	d1 = 0;
	SETB(d1, r8(Life_count_2P));
	loc_412EE();
}

/* ---------------------------------------------------------------------------
 * Subroutine to load uncompressed lives counter patterns (Tails)
 * ---------------------------------------------------------------------------
 * sub_412E2: */
void Hud_Lives(void)
{
	d0 = vdpComm(tiles_to_bytes(ArtTile_ArtNem_life_counter_lives), VRAM, WRITE);
	d1 = 0;
	SETB(d1, r8(Life_count));
	loc_412EE();
}

static void loc_412EE(void)
{
	a2 = Hud_10;
	d6 = Hud_10_loop_counter;
	d4 = 0;
	a1 = Art_LivesNums;
	do { /* loc_412FA: Hud_LivesLoop: */
		w32(a6 + 4, d0);
		d2 = 0;
		d3 = r32(a2); a2 += 4;
		for (;;) {
			bool borrow = d1 < d3;
			d1 -= d3;
			if (borrow)
				break;
			SETW(d2, W(d2) + 1);
		}
		/* loc_4130A: */
		d1 += d3;
		if (W(d2) != 0)
			SETW(d4, 1);
		/* loc_41314: */
		if (W(d4) != 0 || W(d6) == 0) { /* (loc_4133A: Hud_ClrLives: tst.w d6 / beq loc_41318) */
			/* loc_41318: */
			SETW(d2, W(d2) << 5);
			a3 = a1 + EXT16(W(d2));
			for (int i = 0; i < 8; i++) {
				w32(a6, r32(a3)); a3 += 4;
			}
		} else {
			d5 = 7;
			do { /* loc_41340: Hud_ClrLivesLoop: */
				w32(a6, 0);
			} while (dbf(&d5));
		}
		/* loc_4132E: */
		d0 += hud_letter_vdp_delta;
	} while (dbf(&d6)); /* repeat 1 more time */
}

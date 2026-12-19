/*
 * Object 39 - Game/Time Over text. s2.asm: Obj39 (Sprite_13F74), Obj39_Init,
 * Obj39_SlideIn, Obj39_SetTimer, Obj39_Wait, Obj39_Dismiss, Obj39_TimeOver,
 * Obj39_Check2PMode, Obj39_Display.
 */
#include "s2.h"

/* FIX: game_over_flicker - Obj39_SetTimer does not display the sprite, so the two words flicker for one frame when they meet */

/* ----------------------------------------------------------------------------
 * Object 39 - Game/Time Over text
 * ----------------------------------------------------------------------------
 * Sprite_13F74: */
void Obj39(void) /* (screen-space obj) */
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj39_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj39_Init(); break;    /* 0 */
	case 0x2: Obj39_SlideIn(); break; /* 2 */
	case 0x4: Obj39_Wait(); break;    /* 4 */
	default:  not_yet_fatal("Obj39: routine outside Obj39_Index");
	}
}

/* loc_13F88: */
void Obj39_Init(void)
{
	if (r32(Plc_Buffer) != 0)
		return; /* wait until the art is loaded */
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + x_pixel, spriteScreenPositionX(-48));
	if (r8(a0 + mapping_frame) & 1)
		w16(a0 + x_pixel, spriteScreenPositionX(screen_width + 48));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(0));
	w32(a0 + mappings, Obj39_MapUnc_14C6C);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Game_Over, 0, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 0);
	w8(a0 + priority, 0);
	Obj39_SlideIn();
}

/* loc_13FCC: */
void Obj39_SlideIn(void)
{
	d1 = 16;
	if (r16(a0 + x_pixel) == spriteScreenPositionXCentered(0)) {
		Obj39_SetTimer();
		return;
	}
	if (!(r16(a0 + x_pixel) < spriteScreenPositionXCentered(0)))
		SETW(d1, -W(d1));
	w16(a0 + x_pixel, r16(a0 + x_pixel) + W(d1));
	DisplaySprite();
}

/* loc_13FE2: */
void Obj39_SetTimer(void)
{
	w16(a0 + anim_frame_duration, 0x2D0);
	w8(a0 + routine, r8(a0 + routine) + 2);
	if (fix.game_over_flicker) {
		DisplaySprite();
	} else {
		/* There should be a branch to DisplaySprite here, but there isn't,
		 * causing a one-frame flicker when the two words combine. */
	}
}

/* loc_13FEE: */
void Obj39_Wait(void)
{
	if (r8(a0 + mapping_frame) & 1) {
		Obj39_Display();
		return;
	}
	SETB(d0, r8(Ctrl_1_Press));
	SETB(d0, B(d0) | r8(Ctrl_2_Press));
	SETB(d0, B(d0) & (button_B_mask | button_C_mask | button_A_mask));
	if (B(d0) != 0) {
		Obj39_Dismiss();
		return;
	}
	if (r16(a0 + anim_frame_duration) == 0) {
		Obj39_Dismiss();
		return;
	}
	w16(a0 + anim_frame_duration, r16(a0 + anim_frame_duration) - 1);
	DisplaySprite();
}

/* loc_14014: */
void Obj39_Dismiss(void)
{
	if (r8(Time_Over_flag) != 0) {
		Obj39_TimeOver();
		return;
	}
	if (r8(Time_Over_flag_2P) != 0) {
		Obj39_TimeOver();
		return;
	}
	w8(Game_Mode, GameModeID_ContinueScreen); /* => ContinueScreen */
	if (r8(Continue_count) == 0)
		w8(Game_Mode, GameModeID_SegaScreen); /* => SegaScreen */
	Obj39_Check2PMode();
}

/* loc_14034: */
void Obj39_TimeOver(void)
{
	w32(Saved_Timer, 0);
	w16(Level_Inactive_flag, 1);
	Obj39_Check2PMode();
}

/* loc_1403E: */
void Obj39_Check2PMode(void)
{
	if (r16(Two_player_mode) == 0) {
		Obj39_Display();
		return;
	}

	w16(Level_Inactive_flag, 0);
	w8(Game_Mode, GameModeID_2PResults); /* => TwoPlayerResults */
	w16(Results_Screen_2P, VsRSID_Act);
	if (r8(Time_Over_flag) != 0) {
		Obj39_Display();
		return;
	}
	if (r8(Time_Over_flag_2P) != 0) {
		Obj39_Display();
		return;
	}
	w16(Game_Over_2P, 1);
	w16(Results_Screen_2P, VsRSID_Zone);
	sub_8476(); /* jsrto JmpTo_sub_8476 */
	w16(a4, (u16)-1);
	if (r8(a0 + parent + 1) != 0)
		a4 += 1;
	w8(a4, (u8)-2);
	Obj39_Display();
}

/* BranchTo17_DisplaySprite */
void Obj39_Display(void)
{
	DisplaySprite();
}

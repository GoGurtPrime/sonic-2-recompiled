/*
 * Object D3 - Bomb prize from CNZ.
 * s2.asm: ObjD3 (Sprite_2B84C) .. BranchTo_JmpTo44_DeleteObject.
 * See object DC (ring prize) for SST entries (casino_prize_*).
 */
#include "s2.h"

/* Sprite_2B84C: */
void ObjD3(void)
{
	d1 = 0;
	SETW(d1, r16(a0 + casino_prize_machine_x_pos));
	d1 = d1 << 16 | d1 >> 16;
	d0 = r32(a0 + casino_prize_x_pos);
	d0 -= d1;
	d0 = (u32)((s32)d0 >> 4);
	w32(a0 + casino_prize_x_pos, r32(a0 + casino_prize_x_pos) - d0);
	w16(a0 + x_pos, r16(a0 + casino_prize_x_pos));
	d1 = 0;
	SETW(d1, r16(a0 + casino_prize_machine_y_pos));
	d1 = d1 << 16 | d1 >> 16;
	d0 = r32(a0 + casino_prize_y_pos);
	d0 -= d1;
	d0 = (u32)((s32)d0 >> 4);
	w32(a0 + casino_prize_y_pos, r32(a0 + casino_prize_y_pos) - d0);
	w16(a0 + y_pos, r16(a0 + casino_prize_y_pos));
	w16(a0 + casino_prize_display_delay, r16(a0 + casino_prize_display_delay) - 1);
	if (r16(a0 + casino_prize_display_delay) != 0) {
		DisplaySprite(); /* JmpTo28_DisplaySprite */
		return;
	}
	a1 = r32(a0 + objoff_2A);
	w16(a1, r16(a1) - 1);
	if (r16(Bonus_Countdown_3) >= 5) {
		w16(Bonus_Countdown_3, 0);
		SETW(d0, SndID_HurtBySpikes);
		PlaySound2();
	}
	/* + */
	if (r8(a0 + parent + 1) != 0) {
		if (r16(Ring_count_2P) != 0) {
			w16(Ring_count_2P, r16(Ring_count_2P) - 1);
			w8(Update_HUD_rings_2P, r8(Update_HUD_rings_2P) | 0x81);
		}
		/* + */
		if (r16(Two_player_mode) != 0) {
			DeleteObject();
			return;
		}
	}
	/* + */
	if (r16(Ring_count) != 0) {
		w16(Ring_count, r16(Ring_count) - 1);
		w8(Update_HUD_rings, r8(Update_HUD_rings) | 0x81);
	}

	/* BranchTo_JmpTo44_DeleteObject: */
	DeleteObject();
}

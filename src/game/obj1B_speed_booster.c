/*
 * Object 1B - Speed booster from CPZ.
 * s2.asm: Obj1B (Sprite_222AC) .. Obj1B_GiveBoost_Done.
 *
 * speedbooster_boostspeed = objoff_30
 */
#include "s2.h"

void Obj1B_Init(void);
void Obj1B_Main(void);
void Obj1B_GiveBoost(void);
void Obj1B_GiveBoost_Done(void);

/* Sprite_222AC: */
void Obj1B(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj1B_Index + EXT16(W(d0))));
	/* off_222BA: Obj1B_Index */
	switch (index) {
	case 0x0: Obj1B_Init(); break;
	case 0x2: Obj1B_Main(); break;
	default:  not_yet_fatal("Obj1B: routine outside Obj1B_Index");
	}
}

/* loc_222C2: */
void Obj1B_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj1B_Main */
	w32(a0 + mappings, Obj1B_MapUnc_223E2);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBooster, 3, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 64 / 2);
	w8(a0 + priority, 1);
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 2);
	w16(a0 + speedbooster_boostspeed, r16(Obj1B_BoosterSpeeds + EXT16(W(d0))));
	Obj1B_Main();
}

/* loc_222F8: */
void Obj1B_Main(void)
{
	SETB(d0, r8(Level_frame_counter + 1));
	SETB(d0, B(d0) & 2);
	w8(a0 + mapping_frame, B(d0));
	SETW(d0, r16(a0 + x_pos));
	SETW(d1, W(d0));
	SETW(d0, W(d0) - 0x10);
	SETW(d1, W(d1) + 0x10);
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, W(d2));
	SETW(d2, W(d2) - 0x10);
	SETW(d3, W(d3) + 0x10);

	a1 = MainCharacter; /* a1=character */
	if (!(r8(a1 + status) & (1 << status_player_in_air))) {
		SETW(d4, r16(a1 + x_pos));
		if (W(d4) >= W(d0) && W(d4) < W(d1)) {
			SETW(d4, r16(a1 + y_pos));
			if (W(d4) >= W(d2) && W(d4) < W(d3)) {
				u16 saved_d0 = W(d0);
				Obj1B_GiveBoost();
				SETW(d0, saved_d0);
			}
		}
	}
	a1 = Sidekick; /* a1=character */
	if (!(r8(a1 + status) & (1 << status_player_in_air))) {
		SETW(d4, r16(a1 + x_pos));
		if (W(d4) >= W(d0) && W(d4) < W(d1)) {
			SETW(d4, r16(a1 + y_pos));
			if (W(d4) >= W(d2) && W(d4) < W(d3))
				Obj1B_GiveBoost();
		}
	}
	MarkObjGone();
}

/* sub_22388: */
void Obj1B_GiveBoost(void)
{
	SETW(d0, r16(a1 + x_vel));
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		SETW(d0, -W(d0)); /* d0 = absolute value of character's x velocity */
	if ((s16)W(d0) >= 0x1000) { /* is the character already going super fast? */
		Obj1B_GiveBoost_Done(); /* if yes, branch to not change the speed */
		return;
	}
	w16(a1 + x_vel, r16(a0 + speedbooster_boostspeed)); /* make the character go super fast */
	w8(a1 + status, r8(a1 + status) & (u8)~(1 << status_player_x_flip)); /* turn him right */
	if (r8(a0 + status) & (1 << status_npc_x_flip)) { /* was that the correct direction? */
		w8(a1 + status, r8(a1 + status) | 1 << status_player_x_flip); /* turn him left */
		w16(a1 + x_vel, -r16(a1 + x_vel)); /* make the boosting direction left */
	}
	w16(a1 + move_lock, 0xF); /* don't let him turn around for a few frames */
	w16(a1 + inertia, r16(a1 + x_vel)); /* update his inertia value */
	w8(a0 + status, r8(a0 + status) & (u8)~(1 << status_npc_p1_pushing));
	w8(a0 + status, r8(a0 + status) & (u8)~(1 << status_npc_p2_pushing));
	w8(a1 + status, r8(a1 + status) & (u8)~(1 << status_player_pushing));
	Obj1B_GiveBoost_Done();
}

/* loc_223D8: */
void Obj1B_GiveBoost_Done(void)
{
	SETW(d0, SndID_Spring); /* spring boing sound */
	PlaySound();
}

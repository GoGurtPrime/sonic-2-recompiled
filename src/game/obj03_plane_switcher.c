/*
 * Object 03 - Collision plane/layer switcher.
 * s2.asm: Obj03 (Sprite_1FCDC), Obj03_Init, Obj03_Init_CheckX, Obj03_MainX,
 * Obj03_MainX_Alt, Obj03_MainY, Obj03_MainY_Alt.
 *
 * planeswitch_radius = objoff_32 (word): half-height of x-switcher or
 *   half-width of y-switcher
 * planeswitch_p1_flag = objoff_34 (byte): 0 if player 1 is above or left of
 *   switcher; 1 if below or to right
 * planeswitch_p2_flag = objoff_35 (byte): same as above, but for player 2
 */
#include "s2.h"

static void Obj03_MainX_Player(void);
static void Obj03_MainY_Player(void);

/* Sprite_1FCDC: */
void Obj03(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_1FCF0: Obj03_Index */
	SETW(d1, r16(Obj03_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj03_Init(); break;
	case 0x2: Obj03_MainX(); break;
	case 0x4: Obj03_MainY(); break;
	default:  not_yet_fatal("Obj03: routine outside Obj03_Index");
	}
	MarkObjGone3();
}

/* loc_1FCF6: */
void Obj03_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj03_MainX */
	w32(a0 + mappings, Obj03_MapUnc_1FFB8);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Ring, 1, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 5);
	SETB(d0, r8(a0 + subtype));
	if ((d0 & (1 << 2)) == 0) {
		Obj03_Init_CheckX();
		return;
	}
	/* Obj03_Init_CheckY: */
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj03_MainY */
	SETW(d0, W(d0) & 7);
	w8(a0 + mapping_frame, B(d0));
	SETW(d0, W(d0) & 3);
	SETW(d0, W(d0) + W(d0));
	w16(a0 + planeswitch_radius, r16(word_1FD68 + EXT16(W(d0))));
	SETW(d1, r16(a0 + y_pos));
	a1 = MainCharacter; /* a1=character */
	if (W(d1) < r16(a1 + y_pos))
		w8(a0 + planeswitch_p1_flag, 1);
	a1 = Sidekick; /* a1=character */
	if (W(d1) < r16(a1 + y_pos))
		w8(a0 + planeswitch_p2_flag, 1);
	Obj03_MainY();
}

/* loc_1FD70: */
void Obj03_Init_CheckX(void)
{
	SETW(d0, W(d0) & 3);
	w8(a0 + mapping_frame, B(d0));
	SETW(d0, W(d0) + W(d0));
	w16(a0 + planeswitch_radius, r16(word_1FD68 + EXT16(W(d0))));
	SETW(d1, r16(a0 + x_pos));
	a1 = MainCharacter; /* a1=character */
	if (W(d1) < r16(a1 + x_pos))
		w8(a0 + planeswitch_p1_flag, 1);
	a1 = Sidekick; /* a1=character */
	if (W(d1) < r16(a1 + x_pos))
		w8(a0 + planeswitch_p2_flag, 1);
	Obj03_MainX();
}

/* loc_1FDA4: */
void Obj03_MainX(void)
{
	if (r16(Debug_placement_mode) != 0)
		return; /* return_1FEAC */
	SETW(d1, r16(a0 + x_pos));
	a2 = a0 + planeswitch_p1_flag;
	a1 = MainCharacter; /* a1=character */
	Obj03_MainX_Player();
	a1 = Sidekick; /* a1=character */
	Obj03_MainX_Player();
}

/* the "+" after Obj03_MainX: one player */
static void Obj03_MainX_Player(void)
{
	u8 flag = r8(a2);
	a2 += 1;
	if (flag != 0) {
		Obj03_MainX_Alt();
		return;
	}
	if (W(d1) > r16(a1 + x_pos))
		return;
	w8(a2 - 1, 1);
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, W(d2));
	SETW(d4, r16(a0 + planeswitch_radius));
	SETW(d2, W(d2) - W(d4));
	SETW(d3, W(d3) + W(d4));
	SETW(d4, r16(a1 + y_pos));
	if ((s16)W(d4) < (s16)W(d2))
		return;
	if ((s16)W(d4) >= (s16)W(d3))
		return;
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0) {
		if (r8(a1 + status) & (1 << status_player_in_air))
			return;
	}
	if ((r8(a0 + render_flags) & (1 << render_flags_x_flip)) == 0) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
		if (d0 & (1 << 3)) {
			w8(a1 + top_solid_bit, 0xE);
			w8(a1 + lrb_solid_bit, 0xF);
		}
	}
	w16(a1 + art_tile, r16(a1 + art_tile) & drawing_mask);
	if ((d0 & (1 << 5)) == 0)
		return;
	w16(a1 + art_tile, r16(a1 + art_tile) | high_priority);
}

/* loc_1FE38: */
void Obj03_MainX_Alt(void)
{
	if (W(d1) <= r16(a1 + x_pos))
		return;
	w8(a2 - 1, 0);
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, W(d2));
	SETW(d4, r16(a0 + planeswitch_radius));
	SETW(d2, W(d2) - W(d4));
	SETW(d3, W(d3) + W(d4));
	SETW(d4, r16(a1 + y_pos));
	if ((s16)W(d4) < (s16)W(d2))
		return;
	if ((s16)W(d4) >= (s16)W(d3))
		return;
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0) {
		if (r8(a1 + status) & (1 << status_player_in_air))
			return;
	}
	if ((r8(a0 + render_flags) & (1 << render_flags_x_flip)) == 0) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
		if (d0 & (1 << 4)) {
			w8(a1 + top_solid_bit, 0xE);
			w8(a1 + lrb_solid_bit, 0xF);
		}
	}
	w16(a1 + art_tile, r16(a1 + art_tile) & drawing_mask);
	if ((d0 & (1 << 6)) == 0)
		return;
	w16(a1 + art_tile, r16(a1 + art_tile) | high_priority);
	/* return_1FEAC: */
}

void Obj03_MainY(void)
{
	if (r16(Debug_placement_mode) != 0)
		return; /* return_1FFB6 */
	SETW(d1, r16(a0 + y_pos));
	a2 = a0 + planeswitch_p1_flag;
	a1 = MainCharacter; /* a1=character */
	Obj03_MainY_Player();
	a1 = Sidekick; /* a1=character */
	Obj03_MainY_Player();
}

/* the "+" after Obj03_MainY: one player */
static void Obj03_MainY_Player(void)
{
	u8 flag = r8(a2);
	a2 += 1;
	if (flag != 0) {
		Obj03_MainY_Alt();
		return;
	}
	if (W(d1) > r16(a1 + y_pos))
		return;
	w8(a2 - 1, 1);
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, W(d2));
	SETW(d4, r16(a0 + planeswitch_radius));
	SETW(d2, W(d2) - W(d4));
	SETW(d3, W(d3) + W(d4));
	SETW(d4, r16(a1 + x_pos));
	if ((s16)W(d4) < (s16)W(d2))
		return;
	if ((s16)W(d4) >= (s16)W(d3))
		return;
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0) {
		if (r8(a1 + status) & (1 << status_player_in_air))
			return;
	}
	if ((r8(a0 + render_flags) & (1 << render_flags_x_flip)) == 0) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
		if (d0 & (1 << 3)) {
			w8(a1 + top_solid_bit, 0xE);
			w8(a1 + lrb_solid_bit, 0xF);
		}
	}
	w16(a1 + art_tile, r16(a1 + art_tile) & drawing_mask);
	if ((d0 & (1 << 5)) == 0)
		return;
	w16(a1 + art_tile, r16(a1 + art_tile) | high_priority);
}

/* loc_1FF42: */
void Obj03_MainY_Alt(void)
{
	if (W(d1) <= r16(a1 + y_pos))
		return;
	w8(a2 - 1, 0);
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, W(d2));
	SETW(d4, r16(a0 + planeswitch_radius));
	SETW(d2, W(d2) - W(d4));
	SETW(d3, W(d3) + W(d4));
	SETW(d4, r16(a1 + x_pos));
	if ((s16)W(d4) < (s16)W(d2))
		return;
	if ((s16)W(d4) >= (s16)W(d3))
		return;
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0) {
		if (r8(a1 + status) & (1 << status_player_in_air))
			return;
	}
	if ((r8(a0 + render_flags) & (1 << render_flags_x_flip)) == 0) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
		if (d0 & (1 << 4)) {
			w8(a1 + top_solid_bit, 0xE);
			w8(a1 + lrb_solid_bit, 0xF);
		}
	}
	w16(a1 + art_tile, r16(a1 + art_tile) & drawing_mask);
	if ((d0 & (1 << 6)) == 0)
		return;
	w16(a1 + art_tile, r16(a1 + art_tile) | high_priority);
	/* return_1FFB6: */
}

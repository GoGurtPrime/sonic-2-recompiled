/*
 * Object 76 - Spike block that slides out of the wall from MCZ.
 * s2.asm: Obj76 (Sprite_28DF8), Obj76_Init, Obj76_Main, Obj76_CheckPlayers,
 * Obj76_CheckPlayer, Obj76_SlideOut.
 *
 * sliding_spikes_remaining_movement = objoff_36
 */
#include "s2.h"

void Obj76_Init(void);
void Obj76_Main(void);
void Obj76_CheckPlayers(void);
void Obj76_CheckPlayer(void);
void Obj76_SlideOut(void);

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

void Obj76(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj76_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj76_Init(); break;
	case 2: Obj76_Main(); break;
	default: not_yet_fatal("Obj76: routine outside Obj76_Index");
	}
}

/* loc_28E0E: */
void Obj76_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj76_MapUnc_28F3A);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | (1 << render_flags_level_fg));
	w8(a0 + priority, 4);
	d0 = 0;
	SETB(d0, r8(a0 + subtype)); /* this is always 0 in the original layouts... */
	SETW(d0, W(d0) >> 2);
	SETW(d0, W(d0) & 0x1C);
	a2 = Obj76_InitData + EXT16(W(d0));
	w8(a0 + width_pixels, r8(a2));
	a2 += 1;
	w8(a0 + y_radius, r8(a2));
	a2 += 1;
	w8(a0 + mapping_frame, r8(a2));
	a2 += 1;
	w16(a0 + objoff_34, r16(a0 + x_pos));
	w16(a0 + objoff_30, r16(a0 + y_pos));
	w16(a0 + subtype, r16(a0 + subtype) & 0xF);
	Obj76_Main();
}

/* loc_28E5E: */
void Obj76_Main(void)
{
	u16 saved_x = r16(a0 + x_pos);

	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d1, r16(Obj76_Modes + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj76_CheckPlayers(); break;
	case 2: Obj76_SlideOut(); break;
	default: not_yet_fatal("Obj76: subtype outside Obj76_Modes");
	}
	SETW(d4, saved_x);
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen)))
		goto loc_28EC2;
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	d2 = 0;
	SETB(d2, r8(a0 + y_radius));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SolidObject();
	SWAP(d6);
	SETW(d6, W(d6) & touch_side_mask);
	if (W(d6) == 0)
		goto loc_28EC2;
	SETB(d0, B(d6));
	SETB(d0, B(d0) & p1_touch_side);
	if (B(d0) != 0) {
		a1 = MainCharacter; /* a1=character */
		Touch_ChkHurt2();
		w8(a0 + status, r8(a0 + status) & ~(1 << p1_pushing_bit));
	}
	SETB(d6, B(d6) & p2_touch_side);
	if (B(d6) == 0)
		goto loc_28EC2;
	a1 = Sidekick; /* a1=character */
	Touch_ChkHurt2();
	w8(a0 + status, r8(a0 + status) & ~(1 << p2_pushing_bit));

loc_28EC2:
	SETW(d0, r16(a0 + objoff_34));
	MarkObjGone2();
}

/* loc_28ECE: */
void Obj76_CheckPlayers(void)
{
	a1 = MainCharacter; /* a1=character */
	Obj76_CheckPlayer();
	a1 = Sidekick; /* a1=character */
	Obj76_CheckPlayer();
}

/* loc_28ED8: */
void Obj76_CheckPlayer(void)
{
	if (r8(a1 + status) & (1 << status_player_in_air))
		return;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + 0xC0);
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		SETW(d0, W(d0) - 0x100);
	if (W(d0) >= 0x80)
		return;
	SETW(d0, r16(a1 + y_pos));
	SETW(d0, W(d0) - r16(a0 + y_pos));
	SETW(d0, W(d0) + 0x10);
	if (W(d0) >= 0x20)
		return;
	w8(a0 + subtype, 2);
	w16(a0 + sliding_spikes_remaining_movement, 0x80);
}

/* loc_28F1E: */
void Obj76_SlideOut(void)
{
	if (r16(a0 + sliding_spikes_remaining_movement) == 0)
		return;
	w16(a0 + sliding_spikes_remaining_movement, r16(a0 + sliding_spikes_remaining_movement) - 1);
	d0 = 0xFFFFFFFF;
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		SETW(d0, -W(d0));
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
}

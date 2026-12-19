/*
 * Object 23 - Pillar that drops its lower part from ARZ.
 * s2.asm: Obj23 (Sprite_2588C) .. loc_259B8.
 */
#include "s2.h"

/* Sprite_2588C: */
void Obj23(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj23_Index + EXT16(W(d0))));
	/* off_2589A: Obj23_Index */
	switch (W(d0)) {
	case 0: Obj23_Init(); break;
	case 2: Obj23_Main(); break;
	default: not_yet_fatal("Obj23: routine outside Obj23_Index");
	}
}

/* loc_2589E: */
void Obj23_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj23_MapUnc_259E6);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 1, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + y_radius, 64 / 2);
	w8(a0 + priority, 4);
	if (AllocateObjectAfterCurrent()) {
		w8(a1 + id, r8(a0 + id)); /* load obj23 */
		w8(a1 + routine, r8(a1 + routine) + 2);
		w8(a1 + routine_secondary, r8(a1 + routine_secondary) + 2);
		w32(a1 + mappings, r32(a0 + mappings));
		w16(a1 + art_tile, r16(a0 + art_tile));
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + objoff_30, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + y_pos, r16(a1 + y_pos) + 0x30);
		w8(a1 + render_flags, r8(a0 + render_flags));
		w8(a1 + width_pixels, 32 / 2);
		w8(a1 + y_radius, 32 / 2);
		w8(a1 + priority, 4);
		w8(a1 + mapping_frame, 1);
	}
	Obj23_Main();
}

/* loc_25922: */
void Obj23_Main(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */

	loc_25948();
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	d2 = 0;
	SETB(d2, r8(a0 + y_radius));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, saved_x);
	SolidObject();
	MarkObjGone();
}

void loc_25948(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(Obj23_Modes + EXT16(W(d0))));
	/* off_25956: Obj23_Modes */
	switch (W(d0)) {
	case 0: return; /* return_2598C */
	case 2: loc_2595E(); break;
	case 4: loc_2598E(); break;
	case 6: loc_259B8(); break;
	default: not_yet_fatal("Obj23: routine_secondary outside Obj23_Modes");
	}
}

void loc_2595E(void)
{
	if (r16(Debug_placement_mode) != 0)
		return;
	a1 = MainCharacter; /* a1=character */
	loc_2596E();
	a1 = Sidekick; /* a1=character */
	loc_2596E();
}

void loc_2596E(void)
{
	bool carry;

	SETW(d0, r16(a0 + x_pos));
	carry = W(d0) < r16(a1 + x_pos);
	SETW(d0, W(d0) - r16(a1 + x_pos));
	if (carry)
		SETW(d0, -W(d0));
	if (W(d0) >= 0x80)
		return; /* return_2598C */
	w8(a0 + routine_secondary, 4);
	w16(a0 + objoff_34, 8);
}

void loc_2598E(void)
{
	bool carry;

	SETW(d0, r16(a0 + objoff_34));
	carry = W(d0) < 1;
	SETW(d0, W(d0) - 1);
	if (carry) {
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
		return;
	}
	/* loc_2599C: */
	w16(a0 + objoff_34, W(d0));
	SETB(d0, r8(byte_259B0 + EXT16(W(d0))));
	SETW(d0, EXT8(B(d0)));
	SETW(d0, W(d0) + r16(a0 + objoff_30));
	w16(a0 + x_pos, W(d0));
}

void loc_259B8(void)
{
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x38);
	ObjCheckFloorDist();
	if ((s16)W(d1) >= 0)
		return;
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w16(a0 + y_vel, 0);
	w16(a0 + objoff_32, r16(a0 + y_pos));
	w8(a0 + mapping_frame, 2);
	w8(a0 + routine_secondary, 0);
}

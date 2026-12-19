/*
 * Object D5 - Elevator from CNZ.
 * s2.asm: ObjD5 (Sprite_2BA08) .. loc_2BB08.
 */
#include "s2.h"

/* Sprite_2BA08: */
void ObjD5(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjD5_Index + EXT16(W(d0))));
	/* off_2BA16: ObjD5_Index */
	switch (W(d0)) {
	case 0: ObjD5_Init(); break;
	case 2: ObjD5_Main(); break;
	default: not_yet_fatal("ObjD5: routine outside ObjD5_Index");
	}
}

/* loc_2BA1A: */
void ObjD5_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, ObjD5_MapUnc_2BB40);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CNZElevator, 2, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	w16(a0 + objoff_32, r16(a0 + y_pos));
	w16(a0 + y_sub, 0x8000);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) << 2);
	w16(a0 + y_pos, r16(a0 + y_pos) - W(d0));
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		SETW(d0, W(d0) + W(d0));
		w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
	}
	ObjD5_Main();
}

/* loc_2BA68: */
void ObjD5_Main(void)
{
	ObjectMove();
	SETW(d0, r16(a0 + objoff_34));
	SETW(d1, r16(off_2BA94 + EXT16(W(d0))));
	/* off_2BA94 */
	switch (W(d0)) {
	case 0: loc_2BA9C(); break;
	case 2: loc_2BAB6(); break;
	case 4: loc_2BAEE(); break;
	case 6: loc_2BB08(); break;
	default: not_yet_fatal("ObjD5: objoff_34 outside off_2BA94");
	}
	if (r16(a0 + objoff_34) < 6) {
		SETW(d1, 0x10);
		SETW(d3, 9);
		SETW(d4, r16(a0 + x_pos));
		PlatformObjectD5();
	}
	/* + */
	MarkObjGone();
}

void loc_2BA9C(void)
{
	SETB(d0, r8(a0 + status));
	SETW(d0, W(d0) & standing_mask);
	if (W(d0) == 0)
		return;
	SETW(d0, SndID_CNZElevator);
	PlaySound();
	w16(a0 + objoff_34, r16(a0 + objoff_34) + 2);
}

void loc_2BAB6(void)
{
	d1 = 8;
	SETW(d0, r16(a0 + objoff_32));
	if (!(W(d0) >= r16(a0 + y_pos))) /* bhs.s + */
		SETW(d1, -W(d1));
	/* + */
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d1));
	if (r16(a0 + y_vel) != 0)
		return;
	w16(a0 + objoff_34, r16(a0 + objoff_34) + 2);
	w16(a0 + y_pos, W(d0));
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) << 2);
	w16(a0 + y_pos, r16(a0 + y_pos) - W(d0));
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		return;
	SETW(d0, W(d0) + W(d0));
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
}

void loc_2BAEE(void)
{
	SETB(d0, r8(a0 + status));
	SETW(d0, W(d0) & standing_mask);
	if (W(d0) != 0)
		return;
	SETW(d0, SndID_CNZElevator);
	PlaySound();
	w16(a0 + objoff_34, r16(a0 + objoff_34) + 2);
}

void loc_2BB08(void)
{
	d1 = 8;
	SETW(d0, r16(a0 + objoff_32));
	if (!(W(d0) >= r16(a0 + y_pos))) /* bhs.s + */
		SETW(d1, -W(d1));
	/* + */
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d1));
	if (r16(a0 + y_vel) != 0)
		return;
	w16(a0 + objoff_34, 0);
	w16(a0 + y_pos, W(d0));
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) << 2);
	w16(a0 + y_pos, r16(a0 + y_pos) - W(d0));
	if (!(r8(a0 + status) & (1 << status_npc_x_flip)))
		return;
	SETW(d0, W(d0) + W(d0));
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
}

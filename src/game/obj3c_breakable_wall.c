/*
 * Object 3C - Breakable wall (leftover from S1) (mostly unused). s2.asm:
 * Obj3C (Sprite_15D44), Obj3C_Init, Obj3C_Main, Obj3C_Fragment,
 * BreakObjectToPieces (sub_15E18), which other objects use too.
 */
#include "s2.h"

/* ----------------------------------------------------------------------------
 * Object 3C - Breakable wall (leftover from S1) (mostly unused)
 * ----------------------------------------------------------------------------
 * Sprite_15D44: */
void Obj3C(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_15D56: */
	SETW(d1, r16(Obj3C_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj3C_Init(); break;     /* 0 */
	case 0x2: Obj3C_Main(); break;     /* 2 */
	case 0x4: Obj3C_Fragment(); break; /* 4 */
	default:  not_yet_fatal("Obj3C: routine outside Obj3C_Index");
	}
	MarkObjGone();
}

/* loc_15D5C: */
void Obj3C_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj3C_MapUnc_15ECC);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_BreakWall, 2, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	w8(a0 + mapping_frame, r8(a0 + subtype));
	Obj3C_Main();
}

/* loc_15D8A: */
void Obj3C_Main(void)
{
	w16(a0 + objoff_30, r16(MainCharacter + x_vel));
	SETW(d1, 0x1B);
	SETW(d2, 0x20);
	SETW(d3, 0x20);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	if (!(r8(a0 + status) & (1 << status_npc_p1_pushing)))
		return;
	a1 = MainCharacter; /* a1=character */
	if (r8(a1 + anim) != 2)
		return;
	/* mvabs.w objoff_30(a0),d0 */
	SETW(d0, r16(a0 + objoff_30));
	if ((s16)W(d0) < 0)
		SETW(d0, -W(d0));
	if (W(d0) < 0x480)
		return;
	w16(a1 + x_vel, r16(a0 + objoff_30));
	w16(a1 + x_pos, r16(a1 + x_pos) + 4);
	a4 = Obj3C_FragmentSpeeds_LeftToRight;
	SETW(d0, r16(a0 + x_pos));
	if (!(W(d0) < r16(a1 + x_pos))) {
		w16(a1 + x_pos, r16(a1 + x_pos) - 8);
		a4 = Obj3C_FragmentSpeeds_RightToLeft;
	}
	w16(a1 + inertia, r16(a1 + x_vel));
	w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_p1_pushing));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	BreakObjectToPieces();
	Obj3C_Fragment();
}

/* loc_15E02: */
void Obj3C_Fragment(void)
{
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x70);
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* sub_15E18: splits up one object into its current mapping frame pieces */
void BreakObjectToPieces(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + mapping_frame));
	SETW(d0, W(d0) + W(d0));
	a3 = r32(a0 + mappings);
	a3 += EXT16(r16(a3 + EXT16(W(d0)))); /* put address of appropriate frame to a3 */
	SETW(d1, r16(a3)); a3 += 2;          /* amount of pieces the frame consists of */
	SETW(d1, W(d1) - 1);
	w8(a0 + render_flags, r8(a0 + render_flags) | (1 << render_flags_static_mappings));
	SETB(d4, r8(a0 + id));
	SETB(d5, r8(a0 + render_flags));
	a1 = a0;

	for (;;) {
		/* loc_15E46: BreakObjectToPieces_InitObject: */
		w8(a1 + routine, 4);
		w8(a1 + id, B(d4)); /* load object with ID of parent object and routine 4 */
		w32(a1 + mappings, a3);
		w8(a1 + render_flags, B(d5));
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + art_tile, r16(a0 + art_tile));
		w8(a1 + priority, r8(a0 + priority));
		w8(a1 + width_pixels, r8(a0 + width_pixels));
		w16(a1 + x_vel, r16(a4)); a4 += 2;
		w16(a1 + y_vel, r16(a4)); a4 += 2;
		if (!dbf(&d1))
			break;

		/* loc_15E3E: BreakObjectToPieces_Loop: */
		if (!AllocateObjectAfterCurrent())
			break; /* loc_15E82 */
		a3 += 8; /* next mapping piece */
	}

	/* loc_15E82: */
	SETW(d0, SndID_SlowSmash);
	PlaySound();
}

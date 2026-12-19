/*
 * Object 6D - Floor spike from MTZ.
 * s2.asm: Obj6D (Sprite_27794) .. Obj6D_Action_End.
 */
#include "s2.h"

void Obj6D_Init(void);
void Obj6D_Main(void);
void Obj6D_Action(void);
void Obj6D_Expanding(void);

/* Sprite_27794: */
void Obj6D(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj6D_Index + EXT16(W(d0))));
	/* off_277A2: Obj6D_Index */
	switch (W(d0)) {
	case 0: Obj6D_Init(); break;
	case 2: Obj6D_Main(); break;
	default: not_yet_fatal("Obj6D: routine outside Obj6D_Index");
	}
}

/* loc_277A6: */
void Obj6D_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj68_Obj6D_MapUnc_27750);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_MtzSpike, 1, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 8 / 2);
	w8(a0 + priority, 4);
	w16(a0 + floorspike_initial_x_pos, r16(a0 + x_pos));
	w16(a0 + floorspike_initial_y_pos, r16(a0 + y_pos));
	w8(a0 + collision_flags, col_8x32 | col_hurt);
	Obj6D_Main();
}

/* loc_277E0: */
void Obj6D_Main(void)
{
	Obj6D_Action();
	d0 = 0;
	SETB(d0, r8(a0 + floorspike_offset));
	SETW(d0, -W(d0));
	SETW(d0, W(d0) + r16(a0 + floorspike_initial_y_pos));
	w16(a0 + y_pos, W(d0));
	SETW(d0, r16(a0 + floorspike_initial_x_pos));
	MarkObjGone2(); /* JmpTo2_MarkObjGone2 */
}

/* loc_277FC: */
void Obj6D_Action(void)
{
	if (r16(a0 + floorspike_delay) != 0) {
		w16(a0 + floorspike_delay, r16(a0 + floorspike_delay) - 1);
		return;
	}
	if (r16(a0 + floorspike_waiting) != 0) {
		SETB(d0, r8(Level_frame_counter + 1));
		SETB(d0, B(d0) - r8(a0 + subtype));
		SETB(d0, B(d0) & 0x7F);
		if (B(d0) != 0)
			return;
		w16(a0 + floorspike_waiting, 0);
	}
	if (r16(a0 + floorspike_position) == 0) {
		Obj6D_Expanding();
		return;
	}
	/* Obj6D_Retracting: */
	{
		bool borrow = r16(a0 + floorspike_offset) < 0x400;
		w16(a0 + floorspike_offset, r16(a0 + floorspike_offset) - 0x400);
		if (!borrow)
			return;
	}
	w16(a0 + floorspike_offset, 0);
	w16(a0 + floorspike_position, 0);
	w16(a0 + floorspike_waiting, 1);
}

/* loc_27842: */
void Obj6D_Expanding(void)
{
	w16(a0 + floorspike_offset, r16(a0 + floorspike_offset) + 0x400);
	if (r16(a0 + floorspike_offset) < 0x2000)
		return;
	w16(a0 + floorspike_offset, 0x2000);
	w16(a0 + floorspike_position, 1);
	w16(a0 + floorspike_delay, 3);
/* Obj6D_Action_End: */
}

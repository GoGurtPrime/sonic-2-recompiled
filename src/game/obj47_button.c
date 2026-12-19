/*
 * Object 47 - Button.
 * s2.asm: Obj47 (Sprite_24CF4) .. BranchTo_JmpTo12_MarkObjGone.
 */
#include "s2.h"

static void Obj47_Init(void);
static void Obj47_Main(void);

/* Sprite_24CF4: */
void Obj47(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj47_Index + EXT16(W(d0))));
	/* off_24D02: */
	switch (W(d0)) {
	case 0: Obj47_Init(); break;
	case 2: Obj47_Main(); break;
	default: not_yet_fatal("Obj47: routine outside Obj47_Index");
	}
}

/* loc_24D06: */
static void Obj47_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj47_MapUnc_24D96);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Button, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	w16(a0 + y_pos, r16(a0 + y_pos) + 4);
	Obj47_Main();
}

/* loc_24D32: */
static void Obj47_Main(void)
{
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen)))
		goto BranchTo_JmpTo12_MarkObjGone;
	SETW(d1, 0x1B);
	SETW(d2, 4);
	SETW(d3, 5);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	w8(a0 + mapping_frame, 0);
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF);
	a3 = ButtonVine_Trigger;
	a3 = a3 + EXT16(W(d0));
	d3 = 0;
	if (r8(a0 + subtype) & (1 << 6))
		d3 = 7;
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0) {
		w8(a3, r8(a3) & ~(1 << (d3 & 7)));
		goto BranchTo_JmpTo12_MarkObjGone;
	}
	if (r8(a3) == 0) {
		SETW(d0, SndID_Blip);
		PlaySound();
	}
	w8(a3, r8(a3) | 1 << (d3 & 7));
	w8(a0 + mapping_frame, 1);

BranchTo_JmpTo12_MarkObjGone:
	MarkObjGone();
}

/*
 * Object 74 - Invisible solid block
 * s2.asm: Obj74 (Sprite_20EE0) .. Obj74_Main.
 */
#include "s2.h"

/* Sprite_20EE0: */
void Obj74(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj74_Index + EXT16(W(d0))));
	/* off_20EEE: Obj74_States: Obj74_Index */
	switch (W(d0)) {
	case 0: Obj74_Init(); break;
	case 2: Obj74_Main(); break;
	default: not_yet_fatal("Obj74: routine outside Obj74_Index");
	}
}

/* loc_20EF2: */
void Obj74_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj74_Main */
	w32(a0 + mappings, Obj74_MapUnc_20F66);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Powerups, 0, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	SETB(d0, r8(a0 + subtype));
	SETB(d1, B(d0));
	SETW(d0, W(d0) & 0xF0);
	SETW(d0, W(d0) + 0x10);
	SETW(d0, W(d0) >> 1);
	w8(a0 + width_pixels, B(d0));
	SETW(d1, W(d1) & 0xF);
	SETW(d1, W(d1) + 1);
	SETW(d1, W(d1) << 3);
	w8(a0 + y_radius, B(d1));
	Obj74_Main();
}

/* loc_20F2E: */
void Obj74_Main(void)
{
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	d2 = 0;
	SETB(d2, r8(a0 + y_radius));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, r16(a0 + x_pos));
	SolidObject_Always();
	if (r16(Two_player_mode) != 0)
		return;
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo18_DeleteObject */
		return;
	}
	/* (REV00 displayed the block in debug mode here) */
}

/*
 * Object 7C - Big pylon in foreground of CPZ
 * s2.asm: Obj7C (Sprite_20FD2) .. Obj7C_Main.
 */
#include "s2.h"

/* Sprite_20FD2: */
void Obj7C(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj7C_Index + EXT16(W(d0))));
	/* off_20FE0: Obj7C_States: Obj7C_Index */
	switch (W(d0)) {
	case 0: Obj7C_Init(); break;
	case 2: Obj7C_Main(); break;
	default: not_yet_fatal("Obj7C: routine outside Obj7C_Index");
	}
}

/* loc_20FE4: */
void Obj7C_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj7C_Main */
	w32(a0 + mappings, Obj7C_MapUnc_2103C);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CPZMetalThings, 2, 1));
	Adjust2PArtPointer();
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 7);
	Obj7C_Main();
}

/* loc_21006: */
void Obj7C_Main(void)
{
	SETW(d1, r16(Camera_X_pos));
	SETW(d1, W(d1) & 0x3FF);
	if (W(d1) >= 0x2E0)
		return; /* rts */
	SETW(d1, (u16)((s16)W(d1) >> 1));
	SETW(d0, W(d1));
	SETW(d1, (u16)((s16)W(d1) >> 1));
	SETW(d0, W(d0) + W(d1));
	SETW(d0, -W(d0));
	w16(a0 + x_pixel, W(d0));
	SETW(d1, r16(Camera_Y_pos));
	SETW(d1, (u16)((s16)W(d1) >> 1));
	SETW(d1, W(d1) & 0x3F);
	SETW(d1, -W(d1));
	SETW(d1, W(d1) + 0x100);
	w16(a0 + y_pixel, W(d1));
	DisplaySprite(); /* JmpTo10_DisplaySprite */
}

/*
 * Object 0C - Small floating platform (unused)
 * (used in CPZ in the Nick Arcade prototype)
 * s2.asm: Obj0C (Sprite_20210) .. loc_202E6.
 */
#include "s2.h"

/* Sprite_20210: */
void Obj0C(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj0C_Index + EXT16(W(d0))));
	/* off_2021E: Obj0C_Index */
	switch (W(d0)) {
	case 0: Obj0C_Init(); break;
	case 2: Obj0C_Main(); break;
	default: not_yet_fatal("Obj0C: routine outside Obj0C_Index");
	}
}

/* loc_20222: */
void Obj0C_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj0C_MapUnc_202FA);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_FloatPlatform, 3, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - 0x10);
	w16(a0 + objoff_3A, W(d0));
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF0);
	SETW(d0, W(d0) + 0x10);
	SETW(d1, W(d0));
	SETW(d0, W(d0) - 1);
	w16(a0 + objoff_30, W(d0));
	w16(a0 + objoff_32, W(d0));
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF);
	w8(a0 + objoff_3E, B(d0));
	w8(a0 + objoff_3F, B(d0));
	Obj0C_Main();
}

/* loc_20282: */
void Obj0C_Main(void)
{
	SETB(d0, r8(a0 + objoff_3C));
	if (B(d0) == 0)
		goto loc_202C0;
	if (B(d0) != 0x80)
		goto loc_202D0;
	SETB(d1, r8(a0 + objoff_3D));
	if (B(d1) != 0)
		goto loc_202A2;
	w8(a0 + objoff_3E, r8(a0 + objoff_3E) - 1);
	if ((s8)r8(a0 + objoff_3E) >= 0)
		goto loc_202A2;
	w8(a0 + objoff_3E, r8(a0 + objoff_3F));
	goto loc_202D0;

loc_202A2:
	w8(a0 + objoff_3D, r8(a0 + objoff_3D) + 1);
	SETB(d0, B(d1));
	CalcSine();
	SETW(d0, W(d0) + 8);
	SETW(d0, (u16)((s16)W(d0) >> 6));
	SETW(d0, W(d0) - 0x10);
	SETW(d0, W(d0) + r16(a0 + objoff_3A));
	w16(a0 + y_pos, W(d0));
	goto loc_202E6;

loc_202C0:
	SETW(d1, r16(Vint_runcount + 2));
	SETW(d1, W(d1) & 0x3FF);
	if (W(d1) != 0)
		goto loc_202D4;
	w8(a0 + objoff_3D, 1);

loc_202D0:
	w8(a0 + objoff_3C, r8(a0 + objoff_3C) + 1);

loc_202D4:
	CalcSine();
	SETW(d1, W(d1) + 8);
	SETW(d1, (u16)((s16)W(d1) >> 4));
	SETW(d1, W(d1) + r16(a0 + objoff_3A));
	w16(a0 + y_pos, W(d1));

loc_202E6:
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	d3 = 9;
	SETW(d4, r16(a0 + x_pos));
	PlatformObject();
	MarkObjGone(); /* JmpTo4_MarkObjGone */
}

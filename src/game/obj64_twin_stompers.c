/*
 * Object 64 - Twin stompers from MTZ.
 * s2.asm: Obj64 (Sprite_26920) .. loc_26A50.
 */
#include "s2.h"

/* Sprite_26920: */
void Obj64(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj64_Index + EXT16(W(d0))));
	/* off_2692E: Obj64_Index */
	switch (W(d0)) {
	case 0: Obj64_Init(); break;
	case 2: Obj64_Main(); break;
	default: not_yet_fatal("Obj64: routine outside Obj64_Index");
	}
}

/* loc_2693A: */
void Obj64_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) >> 2);
	SETW(d0, W(d0) & 0x1C);
	a3 = Obj64_Properties + EXT16(W(d0));
	w8(a0 + width_pixels, r8(a3));
	a3 += 1;
	w8(a0 + objoff_2E, r8(a3));
	a3 += 1;
	SETW(d0, W(d0) >> 2);
	w8(a0 + mapping_frame, B(d0));
	if (B(d0) == 0) {
		w8(a0 + y_radius, 216 / 2);
		w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_explicit_height);
	}
	w32(a0 + mappings, Obj64_MapUnc_26A5C);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 1, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	w16(a0 + objoff_34, r16(a0 + x_pos));
	w16(a0 + objoff_30, r16(a0 + y_pos));
	d0 = 0;
	SETB(d0, r8(a3));
	a3 += 1;
	w16(a0 + objoff_3C, W(d0));
	w8(a0 + subtype, r8(a0 + subtype) & 0xF);
	Obj64_Main();
}

/* loc_269A2: */
void Obj64_Main(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */

	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) + W(d0));
	SETW(d1, r16(Obj64_Modes + EXT16(W(d0))));
	/* off_269F4: Obj64_Modes */
	switch (W(d0)) {
	case 0: break; /* return_269F8 */
	case 2: loc_269FA(); break;
	default: not_yet_fatal("Obj64: subtype outside Obj64_Modes");
	}
	SETW(d4, saved_x);
	if (r8(a0 + render_flags) & (1 << render_flags_on_screen)) {
		d1 = 0;
		SETB(d1, r8(a0 + width_pixels));
		SETW(d1, W(d1) + 0xB);
		d2 = 0;
		SETB(d2, r8(a0 + objoff_2E));
		SETW(d3, W(d2));
		SETW(d3, W(d3) + 1);
		SolidObject();
	}
	SETW(d0, r16(a0 + objoff_34));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo31_DeleteObject */
		return;
	}
	DisplaySprite();
}

void loc_269FA(void)
{
	if (r8(a0 + objoff_38) != 0)
		goto loc_26A1E;
	if (r16(a0 + objoff_3A) != 0) {
		w16(a0 + objoff_3A, r16(a0 + objoff_3A) - 8);
		goto loc_26A3E;
	}
	/* loc_26A0C: */
	w16(a0 + objoff_36, r16(a0 + objoff_36) - 1);
	if ((s16)r16(a0 + objoff_36) >= 0)
		goto loc_26A3E;
	w16(a0 + objoff_36, 0x5A);
	w8(a0 + objoff_38, 1);

loc_26A1E:
	SETW(d0, r16(a0 + objoff_3A));
	if (W(d0) != r16(a0 + objoff_3C)) {
		w16(a0 + objoff_3A, r16(a0 + objoff_3A) + 8);
		goto loc_26A3E;
	}
	/* loc_26A2E: */
	w16(a0 + objoff_36, r16(a0 + objoff_36) - 1);
	if ((s16)r16(a0 + objoff_36) >= 0)
		goto loc_26A3E;
	w16(a0 + objoff_36, 0x5A);
	w8(a0 + objoff_38, 0);

loc_26A3E:
	SETW(d0, r16(a0 + objoff_3A));
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		SETW(d0, -W(d0));
		SETW(d0, W(d0) + 0x40);
	}
	/* loc_26A50: */
	SETW(d1, r16(a0 + objoff_30));
	SETW(d1, W(d1) + W(d0));
	w16(a0 + y_pos, W(d1));
}

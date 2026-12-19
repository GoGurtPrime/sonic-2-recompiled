/*
 * Object 6E - Platform moving in a circle (like at the start of MTZ3).
 * s2.asm: Obj6E (Sprite_283AC) .. loc_284BC (byte_283C0 and the mappings
 * stay in ROM).
 */
#include "s2.h"

void Obj6E_Init(void);
void loc_28432(void);
void loc_284BC(void);

/* Sprite_283AC: */
void Obj6E(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj6E_Index + EXT16(W(d0))));
	/* off_283BA: Obj6E_Index */
	switch (W(d0)) {
	case 0: Obj6E_Init(); break;
	case 2: loc_28432(); break;
	case 4: loc_284BC(); break;
	default: not_yet_fatal("Obj6E: routine outside Obj6E_Index");
	}
}

/* loc_283C8: */
void Obj6E_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj6E_MapUnc_2852C);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 3, 0));
	Adjust2PArtPointer(); /* JmpTo36_Adjust2PArtPointer */
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) >> 3);
	SETW(d0, W(d0) & 0xE);
	a3 = byte_283C0 + EXT16(W(d0));
	w8(a0 + width_pixels, r8(a3));
	a3 += 1;
	w8(a0 + y_radius, r8(a3));
	a3 += 1;
	SETW(d0, W(d0) >> 1);
	w8(a0 + mapping_frame, B(d0));
	w16(a0 + objoff_34, r16(a0 + x_pos));
	w16(a0 + objoff_30, r16(a0 + y_pos));
	if (B(d0) != 3) {
		loc_28432();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_MtzWheelIndent, 3, 0));
	Adjust2PArtPointer();
	w8(a0 + priority, 5);
	loc_284BC();
}

/* the shared tail: display while in range, else forget and delete */
static void Obj6E_DisplayOrDelete(void)
{
	SETW(d0, r16(a0 + objoff_34));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= 0x280) {
		DisplaySprite();
		return;
	}
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0) {
		u32 entry = a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0));
		w8(entry, r8(entry) & ~0x80); /* bclr #7 */
	}
	DeleteObject();
}

void loc_28432(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */

	SETB(d1, r8(Oscillating_Data + 0x20));
	SETB(d1, B(d1) - 0x38);
	SETW(d1, EXT8(B(d1)));
	SETB(d2, r8(Oscillating_Data + 0x24));
	SETB(d2, B(d2) - 0x38);
	SETW(d2, EXT8(B(d2)));
	if (r8(a0 + subtype) & 1) {
		SETW(d1, -W(d1));
		SETW(d2, -W(d2));
	}
	if (r8(a0 + subtype) & 2) {
		u32 t;
		SETW(d1, -W(d1));
		t = d1; d1 = d2; d2 = t; /* exg d1,d2 */
	}
	SETW(d1, W(d1) + r16(a0 + objoff_34));
	w16(a0 + x_pos, W(d1));
	SETW(d2, W(d2) + r16(a0 + objoff_30));
	w16(a0 + y_pos, W(d2));
	SETW(d4, saved_x); /* move.w (sp)+,d4 */
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	d2 = 0;
	SETB(d2, r8(a0 + y_radius));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SolidObject(); /* JmpTo15_SolidObject */
	Obj6E_DisplayOrDelete();
}

void loc_284BC(void)
{
	SETB(d1, r8(Oscillating_Data + 0x20));
	SETB(d1, B(d1) >> 1);
	SETB(d1, B(d1) - 0x1C);
	SETW(d1, EXT8(B(d1)));
	SETB(d2, r8(Oscillating_Data + 0x24));
	SETB(d2, B(d2) >> 1);
	SETB(d2, B(d2) - 0x1C);
	SETW(d2, EXT8(B(d2)));
	if (r8(a0 + subtype) & 1) {
		SETW(d1, -W(d1));
		SETW(d2, -W(d2));
	}
	if (r8(a0 + subtype) & 2) {
		u32 t;
		SETW(d1, -W(d1));
		t = d1; d1 = d2; d2 = t; /* exg d1,d2 */
	}
	SETW(d1, W(d1) + r16(a0 + objoff_34));
	w16(a0 + x_pos, W(d1));
	SETW(d2, W(d2) + r16(a0 + objoff_30));
	w16(a0 + y_pos, W(d2));
	Obj6E_DisplayOrDelete();
}

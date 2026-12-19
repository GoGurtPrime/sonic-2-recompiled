/*
 * Object 7E - Super Sonic's stars.
 * s2.asm: Obj7E (Sprite_1E0F0) .. JmpTo8_DeleteObject.
 */
#include "s2.h"

/* Sprite_1E0F0: */
void Obj7E(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj7E_Index + EXT16(W(d0))));
	/* off_1E0FE: Obj7E_States: Obj7E_Index */
	switch (index) {
	case 0: Obj7E_Init(); break;
	case 2: Obj7E_Main(); break;
	default: not_yet_fatal("Obj7E: routine outside Obj7E_Index");
	}
}

/* loc_1E102: */
void Obj7E_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj7E_MapUnc_1E1BE);
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 1);
	w8(a0 + width_pixels, 48 / 2);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SuperSonic_stars, 0, 0));
	Adjust2PArtPointer();
	if (r8(MainCharacter + art_tile) & (1 << high_priority_bit))
		w8(a0 + art_tile, r8(a0 + art_tile) | 1 << high_priority_bit);
	Obj7E_Main();
}

/* loc_1E138: */
void Obj7E_Main(void)
{
	if (r8(Super_Sonic_flag) == 0) {
		DeleteObject(); /* JmpTo8_DeleteObject */
		return;
	}
	if (r8(a0 + objoff_30) == 0) {
		loc_1E188();
		return;
	}
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0) {
		loc_1E170();
		return;
	}
	w8(a0 + anim_frame_duration, 1);
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
	if (r8(a0 + mapping_frame) < 6) {
		loc_1E170();
		return;
	}
	w8(a0 + mapping_frame, 0);
	w8(a0 + objoff_30, 0);
	w8(a0 + objoff_31, 1);
}

void loc_1E170(void)
{
	if (r8(a0 + objoff_31) != 0) {
		DisplaySprite(); /* JmpTo6_DisplaySprite */
		return;
	}
	loc_1E176();
}

void loc_1E176(void)
{
	w16(a0 + x_pos, r16(MainCharacter + x_pos));
	w16(a0 + y_pos, r16(MainCharacter + y_pos));
	/* JmpTo6_DisplaySprite: */
	DisplaySprite();
}

void loc_1E188(void)
{
	if (r8(MainCharacter + obj_control) != 0) {
		loc_1E1AA();
		return;
	}
	/* mvabs.w (MainCharacter+inertia).w,d0 */
	SETW(d0, r16(MainCharacter + inertia));
	if ((s16)W(d0) < 0)
		SETW(d0, -W(d0));
	if (W(d0) < 0x800) {
		loc_1E1AA();
		return;
	}
	w8(a0 + mapping_frame, 0);
	w8(a0 + objoff_30, 1);
	loc_1E176();
}

void loc_1E1AA(void)
{
	w8(a0 + objoff_30, 0);
	w8(a0 + objoff_31, 0);
}

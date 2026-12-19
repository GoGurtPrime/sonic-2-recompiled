/*
 * Object 31 - Lava collision marker
 * s2.asm: Obj31 (Sprite_20DEC) .. Obj31_Main.
 */
#include "s2.h"

/* FIX: lava_marker_visible_on_death - Lava markers have their on-screen render flag set, so they become visible when the player dies */

/* Sprite_20DEC: */
void Obj31(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj31_Index + EXT16(W(d0))));
	/* off_20DFA: Obj31_States: Obj31_Index */
	switch (W(d0)) {
	case 0: Obj31_Init(); break;
	case 2: Obj31_Main(); break;
	default: not_yet_fatal("Obj31: routine outside Obj31_Index");
	}
}

/* loc_20E02: */
void Obj31_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj31_Main */
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	w8(a0 + collision_flags, r8(Obj31_CollisionFlagsBySubtype + EXT16(W(d0))));
	if (fix.lava_marker_visible_on_death) {
		w32(a0 + mappings, Obj31_MapUnc_20E74);
	} else {
		/* This dumb code is a workaround for the bug below. */
		w32(a0 + mappings, Obj31_MapUnc_20E6C);
		if (r16(Debug_placement_mode) != 0)
			w32(a0 + mappings, Obj31_MapUnc_20E74);
	}
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Powerups, 0, 1));
	if (fix.lava_marker_visible_on_death) {
		w8(a0 + render_flags, 1 << render_flags_level_fg);
	} else {
		/* The high bit of 'render_flags' should not be set here: this causes
		 * this object to become visible when the player dies, because of how
		 * 'RunObjectsWhenPlayerIsDead' works. */
		w8(a0 + render_flags, 1 << render_flags_on_screen | 1 << render_flags_level_fg);
	}
	w8(a0 + width_pixels, 256 / 2);
	w8(a0 + priority, 4);
	w8(a0 + mapping_frame, r8(a0 + subtype));
	Obj31_Main();
}

/* loc_20E46: */
void Obj31_Main(void)
{
	if (r16(Two_player_mode) == 0) {
		SETW(d0, r16(a0 + x_pos));
		SETW(d0, W(d0) & 0xFF80);
		SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
		if (W(d0) > 0x280) {
			DeleteObject(); /* JmpTo18_DeleteObject */
			return;
		}
	}
	/* + */
	if (r16(Debug_placement_mode) != 0)
		DisplaySprite(); /* JmpTo10_DisplaySprite */
	/* + */
}

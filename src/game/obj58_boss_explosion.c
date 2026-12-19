/*
 * Object 58 - Boss explosion.
 * s2.asm: Obj58 (Sprite_2D494) .. Obj58_Main.
 */
#include "s2.h"

static void Obj58_Init(void);
static void Obj58_Main(void);

/* Sprite_2D494: */
void Obj58(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_2D4A2: Obj58_Index */
	SETW(d1, r16(Obj58_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj58_Init(); break;
	case 2: Obj58_Main(); break;
	default: not_yet_fatal("Obj58: routine outside Obj58_Index");
	}
}

/* loc_2D4A6: */
static void Obj58_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj58_MapUnc_2D50A);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_FieryExplosion, 0, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 0);
	w8(a0 + collision_flags, col_none);
	w8(a0 + width_pixels, 24 / 2);
	w8(a0 + anim_frame_duration, 7);
	w8(a0 + mapping_frame, 0);
	SETW(d0, SndID_BossExplosion);
	PlaySound();
}

/* loc_2D4EC: */
static void Obj58_Main(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) < 0) {
		w8(a0 + anim_frame_duration, 7);
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
		if (r8(a0 + mapping_frame) == 7) {
			DeleteObject();
			return;
		}
	}
	DisplaySprite();
}

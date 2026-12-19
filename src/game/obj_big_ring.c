/*
 * Giant Ring and Giant Ring flash: leftovers from Sonic 1, unreferenced dead
 * code. s2.asm: BigRing_Init .. BigRing_Delete, BigRingFlash_Init ..
 * BigRingFlash_Delete. The two dispatchers (Sprite_12504 / Sprite_125C8)
 * have no label in the disassembly and nothing reaches them.
 *
 * flash_parent = objoff_3C
 */
#include "s2.h"

/* Sprite_12504: Obj_BigRing: unlabelled dispatcher through BigRing_States,
 * unreferenced; not translated. */

/* loc_12216: */
void BigRing_Init(void)
{
	w32(a0 + mappings, Obj37_MapUnc_123E6);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_BigRing, 1, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 128 / 2);
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		BigRing_Main();
		return;
	}
	/* Got_Emerald is a boolean set after exiting a Special Stage, it should actually
	 * be using Emerald_count. */
	if (r8(Got_Emerald) == 6) {
		BigRing_Delete();
		return;
	}
	if (r16(Ring_count) < 50)
		return;
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + priority, 2);
	w8(a0 + collision_flags, col_16x32 | col_item);
	w16(BigRingGraphics, 0xC40); /* $C40 was the size of the Giant Ring graphics */
	BigRing_Main();
}

/* loc_12264: */
void BigRing_Main(void)
{
	w8(a0 + mapping_frame, r8(Rings_anim_frame));
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* loc_12282: */
void BigRing_Enter(void)
{
	w8(a0 + routine, r8(a0 + routine) - 2);
	w8(a0 + collision_flags, col_none);
	if (AllocateObject()) {
		/* Note: the object ID is not set */
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w32(a1 + objoff_3C, a0);
		SETW(d0, r16(MainCharacter + x_pos));
		if (!(W(d0) < r16(a0 + x_pos)))
			w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_x_flip);
	}
	SETW(d0, SndID_EnterGiantRing);
	PlaySound2();
	BigRing_Main();
}

/* BranchTo6_DeleteObject */
void BigRing_Delete(void)
{
	DeleteObject();
}

/* Sprite_125C8: Obj_BigRingFlash: unlabelled dispatcher through
 * BigRingFlash_States, unreferenced; not translated. */

/* loc_122D8: */
void BigRingFlash_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj37_MapUnc_124E6);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_BigRing_Flash, 1, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 0);
	w8(a0 + width_pixels, 64 / 2);
	w8(a0 + mapping_frame, 0xFF);
	BigRingFlash_Main();
}

/* loc_12306: */
void BigRingFlash_Main(void)
{
	if (BigRingFlash_Animate())
		return;
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* sub_12320: returns true where the original pops its caller's return
 * address (addq.l #4,sp). */
bool BigRingFlash_Animate(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1); /* subtract 1 from frame duration */
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return false;
	w8(a0 + anim_frame_duration, 1);                      /* reset frame duration (2 frames) */
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);   /* use next animation frame */
	if (r8(a0 + mapping_frame) >= 8) {                    /* have we reached the end of the animation frames? */
		w8(a0 + routine, r8(a0 + routine) + 2);
		w16(MainCharacter, 0);                            /* delete the player object */
		return true;
	}
	if (r8(a0 + mapping_frame) != 3)                      /* have we reached the 4th animation frame? */
		return false;
	a1 = r32(a0 + flash_parent);                          /* get the parent big ring object */
	w8(a1 + routine, 6);                                  /* set its routine to "delete" */
	w8(MainCharacter + anim, AniIDSonAni_Blank);          /* change the character's animation */
	w8(f_bigring, 1);
	a1 = MainCharacter;
	w8(a1 + status_secondary, r8(a1 + status_secondary) & ~(1 << status_secondary_invincible));
	w8(a1 + status_secondary, r8(a1 + status_secondary) & ~(1 << status_secondary_shield));
	return false;
}

/* BranchTo7_DeleteObject */
void BigRingFlash_Delete(void)
{
	DeleteObject();
}

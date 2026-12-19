/*
 * Object 24 - Bubbles in Aquatic Ruin Zone.
 * s2.asm: Obj24 (Sprite_1F8A8), Obj24_Init, loc_1F90A .. loc_1FACE,
 * loc_1FB02, loc_1FB0C.
 *
 * Small bubbles (routines 2-8) rise and wobble; a breathable bubble
 * (objoff_2E set once it is full-size) refills the player's air.
 * The bubble maker (routine $A, subtype bit 7 set) spawns them.
 */
#include "s2.h"

/* Sprite_1F8A8: */
void Obj24(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_1F8B6: Obj24_Index */
	SETW(d1, r16(Obj24_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj24_Init(); break;
	case 0x2: loc_1F924(); break;
	case 0x4: loc_1F93E(); break;
	case 0x6: loc_1F99E(); break;
	case 0x8: DeleteObject(); break; /* BranchTo_JmpTo15_DeleteObject */
	case 0xA: loc_1F9C0(); break;
	default:  not_yet_fatal("Obj24: routine outside Obj24_Index");
	}
}

/* loc_1F8C2: */
void Obj24_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj24_MapUnc_1FBF6);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_BigBubbles, 0, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_on_screen | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 1);
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) >= 0) {
		loc_1F90A();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 8);
	SETW(d0, W(d0) & 0x7F);
	w8(a0 + objoff_32, B(d0));
	w8(a0 + objoff_33, B(d0));
	w8(a0 + anim, 6);
	loc_1F9C0();
}

void loc_1F90A(void)
{
	w8(a0 + anim, B(d0));
	w16(a0 + objoff_30, r16(a0 + x_pos));
	w16(a0 + y_vel, (u16)-0x88);
	RandomNumber();
	w8(a0 + angle, B(d0));
	loc_1F924();
}

void loc_1F924(void)
{
	a1 = Ani_obj24;
	AnimateSprite();
	if (r8(a0 + mapping_frame) == 6)
		w8(a0 + objoff_2E, 1);
	loc_1F93E();
}

void loc_1F93E(void)
{
	SETW(d0, r16(Water_Level_1));
	if (W(d0) < r16(a0 + y_pos)) {
		loc_1F956();
		return;
	}
	w8(a0 + routine, 6);
	w8(a0 + anim, r8(a0 + anim) + 3);
	loc_1F99E();
}

void loc_1F956(void)
{
	SETB(d0, r8(a0 + angle));
	w8(a0 + angle, r8(a0 + angle) + 1);
	SETW(d0, W(d0) & 0x7F);
	a1 = Obj0A_WobbleData;
	SETB(d0, r8(a1 + EXT16(W(d0))));
	SETW(d0, EXT8(B(d0)));
	SETW(d0, W(d0) + r16(a0 + objoff_30));
	w16(a0 + x_pos, W(d0));
	if (r8(a0 + objoff_2E) != 0) {
		loc_1FB02();
		if (r8(a0 + routine) == 6) {
			loc_1F99E();
			return;
		}
	}
	loc_1F988();
}

void loc_1F988(void)
{
	ObjectMove();
	if ((r8(a0 + render_flags) & (1 << render_flags_on_screen)) == 0) {
		DeleteObject(); /* JmpTo13_DeleteObject */
		return;
	}
	DisplaySprite();
}

void loc_1F99E(void)
{
	a1 = Ani_obj24;
	AnimateSprite();
	if ((r8(a0 + render_flags) & (1 << render_flags_on_screen)) == 0) {
		DeleteObject(); /* JmpTo14_DeleteObject */
		return;
	}
	DisplaySprite();
}

void loc_1F9C0(void)
{
	bool was_set;

	if (r16(a0 + objoff_36) != 0) {
		/* loc_1FA22: */
		w16(a0 + objoff_38, r16(a0 + objoff_38) - 1);
		if ((s16)r16(a0 + objoff_38) >= 0)
			goto loc_1FAC2;
		goto loc_1FA2A;
	}
	SETW(d0, r16(Water_Level_1));
	if (W(d0) >= r16(a0 + y_pos))
		goto loc_1FACE;
	if ((r8(a0 + render_flags) & (1 << render_flags_on_screen)) == 0)
		goto loc_1FACE;
	w16(a0 + objoff_38, r16(a0 + objoff_38) - 1);
	if ((s16)r16(a0 + objoff_38) >= 0)
		goto loc_1FAC2;
	w16(a0 + objoff_36, 1);

	/* loc_1F9E8: */
	do {
		RandomNumber();
		SETW(d1, W(d0));
		SETW(d0, W(d0) & 7);
	} while (W(d0) >= 6);
	w8(a0 + objoff_34, B(d0));
	SETW(d1, W(d1) & 0xC);
	a1 = byte_1FAF0;
	a1 += EXT16(W(d1));
	w32(a0 + objoff_3C, a1);
	w8(a0 + objoff_32, r8(a0 + objoff_32) - 1);
	if ((s8)r8(a0 + objoff_32) < 0) {
		w8(a0 + objoff_32, r8(a0 + objoff_33));
		w8(a0 + objoff_36, r8(a0 + objoff_36) | 1 << 7);
	}
	/* BranchTo_loc_1FA2A: */

loc_1FA2A:
	RandomNumber();
	SETW(d0, W(d0) & 0x1F);
	w16(a0 + objoff_38, W(d0));
	if (!AllocateObject())
		goto loc_1FAA6;
	w8(a1 + id, r8(a0 + id)); /* load obj24 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	RandomNumber();
	SETW(d0, W(d0) & 0xF);
	SETW(d0, W(d0) - 8);
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0));
	w16(a1 + y_pos, r16(a0 + y_pos));
	d0 = 0;
	SETB(d0, r8(a0 + objoff_34));
	a2 = r32(a0 + objoff_3C); /* a2=object */
	w8(a1 + subtype, r8(a2 + EXT16(W(d0))));
	if ((r8(a0 + objoff_36) & (1 << 7)) == 0)
		goto loc_1FAA6;
	RandomNumber();
	SETW(d0, W(d0) & 3);
	if (W(d0) == 0) {
		was_set = (r8(a0 + objoff_36) & (1 << 6)) != 0;
		w8(a0 + objoff_36, r8(a0 + objoff_36) | 1 << 6);
		if (was_set)
			goto loc_1FAA6;
		w8(a1 + subtype, 2);
	}

	/* loc_1FA92: */
	if (r8(a0 + objoff_34) != 0)
		goto loc_1FAA6;
	was_set = (r8(a0 + objoff_36) & (1 << 6)) != 0;
	w8(a0 + objoff_36, r8(a0 + objoff_36) | 1 << 6);
	if (was_set)
		goto loc_1FAA6;
	w8(a1 + subtype, 2);

loc_1FAA6:
	w8(a0 + objoff_34, r8(a0 + objoff_34) - 1);
	if ((s8)r8(a0 + objoff_34) >= 0)
		goto loc_1FAC2;
	RandomNumber();
	SETW(d0, W(d0) & 0x7F);
	SETW(d0, W(d0) + 0x80);
	w16(a0 + objoff_38, r16(a0 + objoff_38) + W(d0));
	w16(a0 + objoff_36, 0);

loc_1FAC2:
	a1 = Ani_obj24;
	AnimateSprite();

loc_1FACE:
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo15_DeleteObject */
		return;
	}
	SETW(d0, r16(Water_Level_1));
	if (W(d0) < r16(a0 + y_pos)) {
		DisplaySprite(); /* JmpTo7_DisplaySprite */
		return;
	}
}

void loc_1FB02(void)
{
	a1 = MainCharacter; /* a1=character */
	loc_1FB0C();
	a1 = Sidekick; /* a1=character */
	loc_1FB0C();
}

void loc_1FB0C(void)
{
	if ((s8)r8(a1 + obj_control) < 0)
		return;
	SETW(d0, r16(a1 + x_pos));
	SETW(d1, r16(a0 + x_pos));
	SETW(d1, W(d1) - 0x10);
	if (W(d1) >= W(d0))
		return;
	SETW(d1, W(d1) + 0x20);
	if (W(d1) < W(d0))
		return;
	SETW(d0, r16(a1 + y_pos));
	SETW(d1, r16(a0 + y_pos));
	if (W(d1) >= W(d0))
		return;
	SETW(d1, W(d1) + 0x10);
	if (W(d1) < W(d0))
		return;
	ResumeMusic();
	SETW(d0, SndID_InhalingBubble);
	PlaySound();
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w16(a1 + inertia, 0);
	w8(a1 + anim, AniIDSonAni_Bubble);
	w16(a1 + move_lock, 0x23);
	w8(a1 + jumping, 0);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_rolljumping));
	if (r8(a1 + status) & (1 << status_player_rolling)) {
		if (r8(a1 + id) == 1) {
			w8(a1 + status, r8(a1 + status) & ~(1 << status_player_rolling));
			w8(a1 + y_radius, 38 / 2);
			w8(a1 + x_radius, 18 / 2);
			w16(a1 + y_pos, r16(a1 + y_pos) - 5);
		} else {
			/* loc_1FBA8: */
			w8(a1 + y_radius, 30 / 2);
			w8(a1 + x_radius, 18 / 2);
			w16(a1 + y_pos, r16(a1 + y_pos) - 1);
		}
	}
	/* loc_1FBB8: */
	if (r8(a0 + routine) == 6)
		return;
	w8(a0 + routine, 6);
	w8(a0 + anim, r8(a0 + anim) + 3);
}

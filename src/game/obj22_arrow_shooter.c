/*
 * Object 22 - Arrow shooter from ARZ.
 * s2.asm: Obj22 (Sprite_25694) .. loc_257DE.
 */
#include "s2.h"

/* Sprite_25694: */
void Obj22(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj22_Index + EXT16(W(d0))));
	/* off_256A2: Obj22_Index */
	switch (W(d0)) {
	case 0: Obj22_Init(); break;
	case 2: Obj22_Main(); break;
	case 4: Obj22_ShootArrow(); break;
	case 6: Obj22_Arrow_Init(); break;
	case 8: Obj22_Arrow(); break;
	default: not_yet_fatal("Obj22: routine outside Obj22_Index");
	}
}

/* loc_256AC: */
void Obj22_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj22_MapUnc_25804);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_ArrowAndShooter, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 3);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + mapping_frame, 1);
	w8(a0 + subtype, r8(a0 + subtype) & 0xF);
	Obj22_Main();
}

/* loc_256E0: */
void Obj22_Main(void)
{
	if (r8(a0 + anim) != 2) {
		d2 = 0;
		a1 = MainCharacter; /* a1=character */
		Obj22_DetectPlayer();
		a1 = Sidekick; /* a1=character */
		Obj22_DetectPlayer();
		if (B(d2) == 0 && r8(a0 + anim) != 0)
			d2 = 2;
		w8(a0 + anim, B(d2));
	}
	Obj22_Animate();
}

/* loc_25706: */
void Obj22_Animate(void)
{
	a1 = Ani_obj22;
	AnimateSprite();
	MarkObjGone();
}

/* loc_25714: */
void Obj22_DetectPlayer(void)
{
	bool carry;

	SETW(d0, r16(a0 + x_pos));
	carry = W(d0) < r16(a1 + x_pos);
	SETW(d0, W(d0) - r16(a1 + x_pos)); /* is the player on the left of the shooter? */
	if (carry)                          /* if yes, branch */
		SETW(d0, -W(d0));
	if (W(d0) < 0x40) /* is the player within $40 pixels of the shooter? */
		d2 = 1;       /* change the shooter's animation */
}

/* loc_2572A: */
void Obj22_ShootArrow(void)
{
	if (AllocateObject()) {
		w8(a1 + id, r8(a0 + id)); /* load obj22 */
		w8(a1 + routine, r8(a1 + routine) + 6);
		w32(a1 + mappings, r32(a0 + mappings));
		w16(a1 + art_tile, r16(a0 + art_tile));
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w8(a1 + render_flags, r8(a0 + render_flags));
		w8(a1 + status, r8(a0 + status));
		SETW(d0, SndID_PreArrowFiring);
		PlaySound();
	}
	w8(a0 + routine, r8(a0 + routine) - 2);
	a1 = Ani_obj22;
	AnimateSprite();
	MarkObjGone();
}

/* loc_2577A: */
void Obj22_Arrow_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + y_radius, 16 / 2);
	w8(a0 + x_radius, 32 / 2);
	w8(a0 + priority, 4);
	w8(a0 + collision_flags, col_16x8 | col_hurt);
	w8(a0 + width_pixels, 16 / 2);
	w8(a0 + mapping_frame, 0);
	w16(a0 + x_vel, 0x400);
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		w16(a0 + x_vel, -r16(a0 + x_vel));
	SETW(d0, SndID_ArrowFiring);
	PlaySound();
	Obj22_Arrow();
}

/* loc_257BE: */
void Obj22_Arrow(void)
{
	ObjectMove();
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		loc_257DE();
		return;
	}
	d3 = (u32)-8;
	ObjCheckLeftWallDist();
	if ((s16)W(d1) < 0) {
		DeleteObject(); /* BranchTo_JmpTo27_DeleteObject */
		return;
	}
	MarkObjGone();
}

void loc_257DE(void)
{
	d3 = 8;
	ObjCheckRightWallDist();
	if ((s16)W(d1) < 0) {
		DeleteObject(); /* BranchTo_JmpTo27_DeleteObject */
		return;
	}
	MarkObjGone();
}

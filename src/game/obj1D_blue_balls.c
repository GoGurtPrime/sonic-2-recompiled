/*
 * Object 1D - Blue balls in CPZ.
 * s2.asm: Obj1D (Sprite_22408) .. Obj1D_MoveStraight.
 *
 * blueballs_y_pos = objoff_30, blueballs_y_vel = objoff_34,
 * blueballs_x_vel = objoff_36, blueballs_x_pos = objoff_38,
 * blueballs_offset = objoff_3A; objoff_32 = wait timer
 */
#include "s2.h"

void Obj1D_Init(void);
void Obj1D_Wait(void);
void Obj1D_MoveArc(void);
void Obj1D_MoveStraight(void);

/* Sprite_22408: */
void Obj1D(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj1D_Index + EXT16(W(d0))));
	/* off_22416: Obj1D_States: Obj1D_Index */
	switch (index) {
	case 0x0: Obj1D_Init(); break;
	case 0x2: Obj1D_Wait(); break;
	case 0x4: Obj1D_MoveArc(); break;
	case 0x6: Obj1D_Wait(); break;
	case 0x8: Obj1D_MoveStraight(); break;
	default:  not_yet_fatal("Obj1D: routine outside Obj1D_Index");
	}
}

/* loc_22428: */
void Obj1D_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj1D_Wait */
	w16(a0 + y_vel, -0x480);
	d1 = 0;
	SETB(d1, r8(a0 + subtype));
	SETB(d0, B(d1));
	SETB(d1, B(d1) & 0xF); /* number of blue balls */
	d5 = 2; /* routine number */
	SETB(d0, B(d0) & 0xF0);
	if (B(d0) != 0)
		d5 = 6; /* routine number */
	SETB(d4, r8(a0 + status));
	d2 = 0;
	a1 = a0;
	goto Obj1D_InitBall;

/* loc_22452: Obj1D_LoadBall: */
Obj1D_LoadBall:
	if (!AllocateObjectAfterCurrent())
		goto next;
/* loc_22458: */
Obj1D_InitBall:
	w8(a1 + id, r8(a0 + id)); /* load obj1D */
	w8(a1 + routine, B(d5)); /* => Obj1D_Wait (either one) */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w32(a1 + mappings, Obj1D_MapUnc_22576);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZDroplet, 3, 0));
	Adjust2PArtPointer2();
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 3);
	w8(a1 + collision_flags, col_16x16 | col_hurt);
	w16(a1 + blueballs_x_pos, r16(a1 + x_pos));
	w16(a1 + blueballs_y_pos, r16(a1 + y_pos));
	w16(a1 + y_vel, r16(a0 + y_vel));
	w16(a1 + blueballs_y_vel, r16(a1 + y_vel));
	w8(a1 + width_pixels, 16 / 2);
	w16(a1 + blueballs_offset, 0x60);
	w16(a1 + blueballs_x_vel, 0xB);
	SETB(d4, B(d4) & (1 << status_player_x_flip));
	if (B(d4) != 0) {
		w16(a1 + blueballs_x_vel, -r16(a1 + blueballs_x_vel));
		w16(a1 + blueballs_offset, -r16(a1 + blueballs_offset));
	}
	w16(a1 + objoff_32, W(d2));
	SETW(d2, W(d2) + 3);
next:
	if (dbf(&d1))
		goto Obj1D_LoadBall;
}

/* loc_224D6: */
void Obj1D_Wait(void)
{
	w16(a0 + objoff_32, r16(a0 + objoff_32) - 1);
	if ((s16)r16(a0 + objoff_32) < 0) {
		w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj1D_MoveArc or Obj1D_MoveStraight */
		w16(a0 + objoff_32, 0x3B);
		SETW(d0, SndID_Gloop);
		PlaySoundLocal();
	}
/* BranchTo_JmpTo7_MarkObjGone: */
	MarkObjGone();
}

/* loc_224F4: */
void Obj1D_MoveArc(void)
{
	ObjectMove();
	SETW(d0, r16(a0 + blueballs_x_vel));
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d0));
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
	if (r16(a0 + y_vel) == 0)
		w16(a0 + blueballs_x_vel, -r16(a0 + blueballs_x_vel));
	SETW(d0, r16(a0 + blueballs_y_pos));
	if (!(W(d0) > r16(a0 + y_pos))) {
		w16(a0 + y_vel, r16(a0 + blueballs_y_vel));
		w16(a0 + x_vel, 0);
		w8(a0 + routine, r8(a0 + routine) - 2); /* => Obj1D_Wait */
	}
/* BranchTo2_JmpTo7_MarkObjGone: */
	MarkObjGone();
}

/* loc_22528: */
void Obj1D_MoveStraight(void)
{
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
	if (r16(a0 + y_vel) == 0) {
		SETW(d0, r16(a0 + blueballs_offset));
		SETW(d0, W(d0) + r16(a0 + blueballs_x_pos));
		w16(a0 + x_pos, W(d0));
	}
	if (r16(a0 + y_vel) == 0x180) {
		SETW(d0, SndID_Gloop);
		PlaySoundLocal();
	}
	SETW(d0, r16(a0 + blueballs_y_pos));
	if (!(W(d0) > r16(a0 + y_pos))) {
		w16(a0 + y_vel, r16(a0 + blueballs_y_vel));
		w16(a0 + x_pos, r16(a0 + blueballs_x_pos));
		SETW(d0, SndID_Gloop);
		PlaySoundLocal();
	}
/* BranchTo3_JmpTo7_MarkObjGone: */
	MarkObjGone();
}

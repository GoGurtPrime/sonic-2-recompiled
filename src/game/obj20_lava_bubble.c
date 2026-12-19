/*
 * Object 20 - Lava bubble from Hill Top Zone (boss weapon).
 * s2.asm: Obj20 (Sprite_22FF8) .. BranchTo_JmpTo21_DeleteObject.
 *
 * objoff_30 = initial y position
 * objoff_32 = timer, objoff_34 = timer reload
 * objoff_36 = fires left to spread
 */
#include "s2.h"

void Obj20_Init(void);
void loc_23076(void);
void loc_23084(void);
void loc_230C2(void);
void loc_2311E(void);
void loc_23144(void);
void loc_231D2(void);

/* Sprite_22FF8: */
void Obj20(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj20_Index + EXT16(W(d0))));
	/* off_23006: Obj20_Index */
	switch (index) {
	case 0x0: Obj20_Init(); break;
	case 0x2: loc_23076(); break;
	case 0x4: loc_23084(); break;
	case 0x6: loc_2311E(); break;
	case 0x8: loc_23144(); break;
	case 0xA: loc_231D2(); break;
	case 0xC: DeleteObject(); break; /* BranchTo_JmpTo21_DeleteObject */
	default:  not_yet_fatal("Obj20: routine outside Obj20_Index");
	}
}

/* loc_23014: */
void Obj20_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + y_radius, 16 / 2);
	w8(a0 + x_radius, 16 / 2);
	w32(a0 + mappings, Obj20_MapUnc_23254);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HtzFireball2, 0, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 3);
	w8(a0 + width_pixels, 16 / 2);
	w16(a0 + objoff_30, r16(a0 + y_pos));
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) << 3);
	SETW(d0, W(d0) & 0x780);
	SETW(d0, -W(d0));
	w16(a0 + x_vel, W(d0));
	w16(a0 + y_vel, W(d0));
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF);
	SETW(d0, W(d0) << 4);
	w16(a0 + objoff_32, W(d0));
	w16(a0 + objoff_34, W(d0));
	loc_23076();
}

void loc_23076(void)
{
	a1 = Ani_obj20;
	AnimateSprite();
	MarkObjGone();
}

void loc_23084(void)
{
	if (r8(a0 + anim_frame_duration) == 5) {
		if (AllocateObjectAfterCurrent()) {
			loc_230C2();
			if (AllocateObjectAfterCurrent()) {
				loc_230C2();
				w16(a1 + x_vel, -r16(a1 + x_vel));
				w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_x_flip);
			}
		}
/* loc_230A6: */
		SETW(d0, SndID_ArrowFiring);
		PlaySound();
		w8(a0 + routine, r8(a0 + routine) + 2);
	}
/* loc_230B4: */
	a1 = Ani_obj20;
	AnimateSprite();
	MarkObjGone();
}

void loc_230C2(void)
{
	w8(a1 + id, ObjID_LavaBubble); /* load obj20 */
	w8(a1 + routine, 8);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + x_vel, r16(a0 + x_vel));
	w16(a1 + y_vel, r16(a0 + y_vel));
	w8(a1 + y_radius, 16 / 2);
	w8(a1 + x_radius, 16 / 2);
	w32(a1 + mappings, r32(a0 + mappings));
	w16(a1 + art_tile, r16(a0 + art_tile));
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
	w8(a1 + priority, 3);
	w8(a1 + width_pixels, 16 / 2);
	w8(a1 + collision_flags, col_16x16 | col_hurt);
	w16(a1 + objoff_30, r16(a1 + y_pos));
}

void loc_2311E(void)
{
	w16(a0 + objoff_32, r16(a0 + objoff_32) - 1);
	if ((s16)r16(a0 + objoff_32) < 0) {
		w16(a0 + objoff_32, r16(a0 + objoff_34));
		w8(a0 + routine, 2);
		w16(a0 + anim, (0 << 8) | (1 << 0));
	}
/* loc_23136: */
	a1 = Ani_obj20;
	AnimateSprite();
	MarkObjGone();
}

void loc_23144(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) < 0) {
		w8(a0 + anim_frame_duration, 7);
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) & 1);
	}
/* loc_2315A: */
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
	SETW(d0, r16(Camera_Max_Y_pos));
	SETW(d0, W(d0) + screen_height);
	if (!(W(d0) >= r16(a0 + y_pos))) {
		DeleteObject();
		return;
	}
/* loc_23176: */
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_y_flip));
	if ((s16)r16(a0 + y_vel) < 0)
		goto BranchTo_JmpTo8_MarkObjGone;
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_y_flip);
	ObjCheckFloorDist();
	if ((s16)W(d1) >= 0)
		goto BranchTo_JmpTo8_MarkObjGone;
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + anim, 2);
	w8(a0 + mapping_frame, 4);
	w16(a0 + y_vel, 0);
	w32(a0 + mappings, Obj20_MapUnc_23294);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HtzFireball1, 0, 1));
	Adjust2PArtPointer();
	w8(a0 + mapping_frame, 0);
	w16(a0 + objoff_32, 9);
	w8(a0 + objoff_36, 3);

BranchTo_JmpTo8_MarkObjGone:
	MarkObjGone();
}

void loc_231D2(void)
{
	w16(a0 + objoff_32, r16(a0 + objoff_32) - 1);
	if ((s16)r16(a0 + objoff_32) >= 0)
		goto loc_23224;
	w16(a0 + objoff_32, 0x7F);
	w8(a0 + objoff_36, r8(a0 + objoff_36) - 1);
	if ((s8)r8(a0 + objoff_36) < 0)
		goto loc_23224;
	if (!AllocateObjectAfterCurrent())
		goto loc_23224;
	d0 = 0;

	SETW(d1, bytesToLcnt(object_size));

	do { /* loc_231F0: */
		w32(a1 + EXT16(W(d0)), r32(a0 + EXT16(W(d0))));
		SETW(d0, W(d0) + 4);
	} while (dbf(&d1));
	if (object_size & 3)
		w16(a1 + EXT16(W(d0)), r16(a0 + EXT16(W(d0))));

	w16(a1 + objoff_32, 9);
	w16(a1 + anim, (2 << 8) | (0 << 0));
	SETW(d0, 0xE);
	if ((s16)r16(a1 + x_vel) < 0)
		SETW(d0, -W(d0));
/* loc_23214: */
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0));
	{
		u32 saved_a1 = a1;
		FireCheckFloorDist();
		a1 = saved_a1; /* a1=object */
	}
	w16(a1 + y_pos, r16(a1 + y_pos) + W(d1));

loc_23224:
	a1 = Ani_obj20;
	AnimateSprite();
	MarkObjGone();
}

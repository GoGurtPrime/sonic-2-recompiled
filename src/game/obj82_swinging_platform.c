/*
 * Object 82 - Platform that is usually swinging, from ARZ.
 * s2.asm: Obj82 (Sprite_2A290) .. return_2A474.
 */
#include "s2.h"

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* FIX: obj82_pillar_height - the pillar's y_radius and solid height are off, and it lacks the accurate height flag */

/* Sprite_2A290: */
void Obj82(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj82_Index + EXT16(W(d0))));
	/* off_2A29E: Obj82_Index */
	switch (W(d0)) {
	case 0: Obj82_Init(); break;
	case 2: Obj82_Main(); break;
	default: not_yet_fatal("Obj82: routine outside Obj82_Index");
	}
}

/* loc_2A2AA: */
void Obj82_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj82_MapUnc_2A476);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 0, 0));
	Adjust2PArtPointer();
	if (fix.obj82_pillar_height) {
		w8(a0 + render_flags, r8(a0 + render_flags) | (1 << render_flags_level_fg | 1 << render_flags_explicit_height));
	} else {
		/* Same as Obj2B, this should use the accurate height flag. */
		w8(a0 + render_flags, 1 << render_flags_level_fg);
	}
	w8(a0 + priority, 3);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) >> 3);
	SETW(d0, W(d0) & 0xE);
	/* byte_2A2A2: Obj82_Properties (width_pixels, y_radius). With fixBugs
	 * entry 2 is 56/2,100/2 instead of 56/2,96/2. */
	a2 = Obj82_Properties + EXT16(W(d0));
	w8(a0 + width_pixels, r8(a2));
	a2 += 1;
	if (fix.obj82_pillar_height && W(d0) == 2)
		w8(a0 + y_radius, 100 / 2);
	else
		w8(a0 + y_radius, r8(a2));
	SETW(d0, W(d0) >> 1);
	w8(a0 + mapping_frame, B(d0));
	w16(a0 + objoff_34, r16(a0 + x_pos));
	w16(a0 + objoff_30, r16(a0 + y_pos));
	SETB(d0, r8(a0 + subtype));
	SETB(d0, B(d0) & 0xF);
	if (B(d0) != 0 && B(d0) != 7)
		w8(a0 + objoff_38, 1);
	/* + */
	w8(a0 + subtype, r8(a0 + subtype) & 0xF);
	Obj82_Main();
}

/* loc_2A312: */
void Obj82_Main(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) + W(d0));
	SETW(d1, r16(Obj82_Types + EXT16(W(d0))));
	/* off_2A358: Obj82_Types */
	switch (W(d0)) {
	case 0x0: break; /* return_2A368 */
	case 0x2: loc_2A36A(); break;
	case 0x4: loc_2A392(); break;
	case 0x6: loc_2A36A(); break;
	case 0x8: loc_2A3B6(); break;
	case 0xA: loc_2A3D8(); break;
	case 0xC: loc_2A392(); break;
	case 0xE: loc_2A3EC(); break;
	default: not_yet_fatal("Obj82: subtype outside Obj82_Types");
	}
	SETW(d4, saved_x);
	if (r8(a0 + render_flags) & (1 << render_flags_on_screen)) {
		d1 = 0;
		SETB(d1, r8(a0 + width_pixels));
		SETW(d1, W(d1) + 0xB);
		d2 = 0;
		SETB(d2, r8(a0 + y_radius));
		SETW(d3, W(d2));
		SETW(d3, W(d3) + 1);
		if (fix.obj82_pillar_height) {
			if (r8(a0 + mapping_frame) != 0) /* is this a pillar? */
				SETW(d3, W(d3) - 2);
			/* .notPillar: */
		}
		SolidObject();
		SWAP(d6);
		w8(a0 + objoff_3F, B(d6));
		loc_2A432();
	}
	/* + */
	SETW(d0, r16(a0 + objoff_34));
	MarkObjGone2();
}

void loc_2A36A(void)
{
	if (r16(a0 + objoff_36) != 0) {
		loc_2A382();
		return;
	}
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0)
		return;
	w16(a0 + objoff_36, 0x1E);
	/* return_2A380: */
}

void loc_2A382(void)
{
	w16(a0 + objoff_36, r16(a0 + objoff_36) - 1);
	if (r16(a0 + objoff_36) != 0)
		return;
	w8(a0 + subtype, r8(a0 + subtype) + 1);
	w8(a0 + objoff_38, 0);
}

void loc_2A392(void)
{
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 8);
	ObjCheckFloorDist();
	if ((s16)W(d1) >= 0)
		return;
	SETW(d1, W(d1) + 1);
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w16(a0 + y_vel, 0);
	w8(a0 + subtype, 0);
	/* return_2A3B4: */
}

void loc_2A3B6(void)
{
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) - 8);
	ObjCheckCeilingDist();
	if ((s16)W(d1) >= 0)
		return;
	w16(a0 + y_pos, r16(a0 + y_pos) - W(d1));
	w16(a0 + y_vel, 0);
	w8(a0 + subtype, 0);
	/* return_2A3D6: */
}

void loc_2A3D8(void)
{
	SETB(d0, r8(a0 + objoff_3F));
	SETB(d0, B(d0) & 3);
	if (B(d0) == 0)
		return;
	w8(a0 + subtype, r8(a0 + subtype) + 1);
	w8(a0 + objoff_38, 0);
	/* return_2A3EA: */
}

void loc_2A3EC(void)
{
	bool borrow;

	SETW(d0, r16(Water_Level_1));
	borrow = W(d0) < r16(a0 + y_pos);
	SETW(d0, W(d0) - r16(a0 + y_pos));
	if (W(d0) == 0)
		return;
	if (!borrow)
		goto loc_2A414;
	if ((s16)W(d0) < -2)
		d0 = (u32)-2;

	/* loc_2A400: */
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
	ObjCheckCeilingDist();
	if ((s16)W(d1) >= 0)
		return;
	w16(a0 + y_pos, r16(a0 + y_pos) - W(d1));
	/* return_2A412: */
	return;

loc_2A414:
	if ((s16)W(d0) > 2)
		d0 = 2;

	/* loc_2A41C: */
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
	ObjCheckFloorDist();
	if ((s16)W(d1) >= 0)
		return;
	SETW(d1, W(d1) + 1);
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	/* return_2A430: */
}

void loc_2A432(void)
{
	if (r8(a0 + objoff_38) == 0)
		return;
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) != 0)
		goto loc_2A44E;
	if (r8(a0 + objoff_3E) == 0)
		return;
	w8(a0 + objoff_3E, r8(a0 + objoff_3E) - 4);
	goto loc_2A45A;

loc_2A44E:
	if (r8(a0 + objoff_3E) == 0x40)
		return;
	w8(a0 + objoff_3E, r8(a0 + objoff_3E) + 4);

loc_2A45A:
	SETB(d0, r8(a0 + objoff_3E));
	CalcSine();
	SETW(d1, 0x400);
	d0 = (u32)((s32)(s16)W(d0) * (s32)(s16)W(d1));
	SWAP(d0);
	SETW(d0, W(d0) + r16(a0 + objoff_30));
	w16(a0 + y_pos, W(d0));
	/* return_2A474: */
}

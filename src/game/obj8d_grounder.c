/*
 * Object 8D/8E - Grounder, from ARZ; Object 8F - Wall behind which Grounder
 * hides; Object 90 - Rocks thrown by Grounder behind wall.
 * s2.asm: Obj8D (Sprite_36A76) .. loc_36B74, Obj8F (Sprite_36B88) ..
 * loc_36BA6, Obj90 (Sprite_36BD4) .. Obj90_Move, loc_36C2C .. loc_36C78.
 * (Obj8E is Obj8D: ObjPtr_GrounderInWall2.)
 */
#include "s2.h"

static inline u32 swap32(u32 v)
{
	return v << 16 | v >> 16;
}

/* ----------------------------------------------------------------------------
 * Object 8D - Grounder in wall, from ARZ
 * ----------------------------------------------------------------------------
 * Sprite_36A76: */
void Obj8D(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj8D_Index + EXT16(W(d0))));
	/* off_36A84: Obj8D_Index */
	switch (W(d0)) {
	case 0x0: Obj8D_Init(); break;
	case 0x2: loc_36ADC(); break;
	case 0x4: Obj8D_Animate(); break;
	case 0x6: loc_36B0E(); break;
	case 0x8: loc_36B34(); break;
	case 0xA: loc_36B6A(); break;
	default:  not_yet_fatal("Obj8D: routine outside Obj8D_Index");
	}
}

/* loc_36A90: */
void Obj8D_Init(void)
{
	LoadSubObject();
	{
		bool was_set = (r8(a0 + render_flags) & (1 << render_flags_y_flip)) != 0;
		w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_y_flip));
		if (was_set) {
			w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_y_flip));
			w16(a0 + art_tile, r16(a0 + art_tile) & drawing_mask);
		}
	}
	w8(a0 + y_radius, 40 / 2);
	w8(a0 + x_radius, 32 / 2);
	ObjCheckFloorDist();
	if ((s16)W(d1) < 0) {
		w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
		w16(a0 + y_vel, 0);
	}
	SETB(d0, r8(a0 + id));
	SETB(d0, B(d0) - ObjID_GrounderInWall);
	if (B(d0) == 0) {
		loc_36C64();
		return;
	}
	w8(a0 + routine, 6);
}

void loc_36ADC(void)
{
	Obj_GetOrientationToPlayer();
	if ((s16)W(d2) < 0) /* abs.w d2 */
		SETW(d2, -W(d2));
	if (W(d2) > 0x60) {
		MarkObjGone(); /* JmpTo39_MarkObjGone */
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + objoff_2B, 0xFF);
	loc_36C2C();
	MarkObjGone();
}

/* loc_36B00: */
void Obj8D_Animate(void)
{
	a1 = Ani_obj8D_b;
	AnimateSprite();
	MarkObjGone();
}

void loc_36B0E(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	Obj_GetOrientationToPlayer();
	w16(a0 + x_vel, r16(Obj8D_Directions + EXT16(W(d0))));
	w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_x_flip));
	if (W(d0) != 0)
		w8(a0 + status, r8(a0 + status) | (1 << status_npc_x_flip));
	MarkObjGone();
}

void loc_36B34(void)
{
	ObjectMove();
	ObjCheckFloorDist();
	if ((s16)W(d1) < -1) {
		loc_36B5C();
		return;
	}
	if ((s16)W(d1) >= 0xC) {
		loc_36B5C();
		return;
	}
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	a1 = Ani_obj8D_a;
	AnimateSprite();
	MarkObjGone();
}

void loc_36B5C(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + objoff_2A, 0x3B);
	MarkObjGone();
}

void loc_36B6A(void)
{
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if ((s8)r8(a0 + objoff_2A) < 0) {
		loc_36B74();
		return;
	}
	MarkObjGone();
}

void loc_36B74(void)
{
	w8(a0 + routine, 8);
	w16(a0 + x_vel, -r16(a0 + x_vel));
	w8(a0 + status, r8(a0 + status) ^ (1 << status_npc_x_flip));
	MarkObjGone();
}

/* ----------------------------------------------------------------------------
 * Object 8F - Wall behind which Grounder hides, from ARZ
 * ----------------------------------------------------------------------------
 * Sprite_36B88: */
void Obj8F(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj8F_Index + EXT16(W(d0))));
	/* off_36B96: Obj8F_Index */
	switch (W(d0)) {
	case 0x0: Obj8F_Init(); break;
	case 0x2: loc_36BA6(); break;
	case 0x4: Obj90_Move(); break; /* Obj8F_Move */
	default:  not_yet_fatal("Obj8F: routine outside Obj8F_Index");
	}
}

/* loc_36B9C: */
void Obj8F_Init(void)
{
	LoadSubObject();
	w16(a0 + art_tile, 0);
}

void loc_36BA6(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (r8(a1 + objoff_2B) == 0) {
		MarkObjGone();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	SETW(d0, r16(a0 + objoff_2E));
	w8(a0 + x_vel, r8(Obj8F_Directions + EXT16(W(d0))));
	w8(a0 + y_vel, r8(Obj8F_Directions + 1 + EXT16(W(d0))));
	MarkObjGone();
}

/* ----------------------------------------------------------------------------
 * Object 90 - Rocks thrown by Grounder behind wall, from ARZ
 * ----------------------------------------------------------------------------
 * Sprite_36BD4: */
void Obj90(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj90_Index + EXT16(W(d0))));
	/* off_36BE2: Obj90_Index */
	switch (W(d0)) {
	case 0x0: Obj90_Init(); break;
	case 0x2: Obj90_Move(); break;
	default:  not_yet_fatal("Obj90: routine outside Obj90_Index");
	}
}

/* loc_36BE6: */
void Obj90_Init(void)
{
	LoadSubObject();
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Grounder, 2, 0));
	SETW(d0, r16(a0 + objoff_2E));
	w8(a0 + x_vel, r8(Obj90_Directions + EXT16(W(d0))));
	w8(a0 + y_vel, r8(Obj90_Directions + 1 + EXT16(W(d0))));
	SETW(d0, W(d0) >> 1);
	w8(a0 + mapping_frame, r8(Obj90_Frames + EXT16(W(d0))));
	MarkObjGone();
}

/* loc_36C1C: Obj8F_Move: Obj90_Move: */
void Obj90_Move(void)
{
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	ObjectMoveAndFall();
	MarkObjGone();
}

void loc_36C2C(void)
{
	d1 = 0;

	d6 = 4;
	do {
		if (!AllocateObject())
			return;
		loc_36C40();
	} while (dbf(&d6));
}

void loc_36C40(void)
{
	w8(a1 + id, ObjID_GrounderRocks); /* load obj90 */
	w8(a1 + subtype, 6); /* <== Obj90_SubObjData2 */
	w16(a1 + objoff_2C, (u16)a0);
	w16(a1 + objoff_2E, W(d1));
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	SETW(d1, W(d1) + 2);
}

void loc_36C64(void)
{
	d1 = 0;

	d6 = 3;
	do {
		if (!AllocateObject())
			return;
		loc_36C78();
	} while (dbf(&d6));
}

void loc_36C78(void)
{
	w8(a1 + id, ObjID_GrounderWall); /* load obj8F */
	w8(a1 + subtype, 4); /* <== Obj90_SubObjData */
	w16(a1 + objoff_2C, (u16)a0);
	w16(a1 + objoff_2E, W(d1));
	d0 = r32(a0 + x_pos);
	d0 = swap32(d0);
	d2 = 0;
	SETB(d2, r8(byte_36CBC + EXT16(W(d1))));
	SETW(d2, EXT8(B(d2)));
	SETW(d0, W(d0) + W(d2));
	d0 = swap32(d0);
	w32(a1 + x_pos, d0);
	d0 = r32(a0 + y_pos);
	d0 = swap32(d0);
	d2 = 0;
	SETB(d2, r8(byte_36CBC + 1 + EXT16(W(d1))));
	SETW(d2, EXT8(B(d2)));
	SETW(d0, W(d0) + W(d2));
	d0 = swap32(d0);
	w32(a1 + y_pos, d0);
	SETW(d1, W(d1) + 2);
}

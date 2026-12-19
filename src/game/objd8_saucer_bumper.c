/*
 * Object D8 - Block thingy from CNZ that disappears after 3 hits (UFO
 * saucer-shaped bumper).
 * s2.asm: ObjD8 (Sprite_2C6AC) .. loc_2C884.
 */
#include "s2.h"

static void ObjD8_Init(void);

/* Sprite_2C6AC: */
void ObjD8(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(ObjD8_Index + EXT16(W(d0))));
	/* off_2C6BA: ObjD8_Index */
	switch (index) {
	case 0: ObjD8_Init(); break;
	case 2: loc_2C6FC(); break;
	case 4: loc_2C884(); break;
	default: not_yet_fatal("ObjD8: routine outside ObjD8_Index");
	}
}

/* loc_2C6C0: */
static void ObjD8_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, ObjD8_MapUnc_2C8C4);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CNZMiniBumper, 2, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 1);
	w8(a0 + collision_flags, col_16x16_alt | col_special);
	SETB(d0, r8(a0 + subtype));
	SETB(d0, (u8)(B(d0) << 2 | B(d0) >> 6)); /* rol.b #2,d0 */
	SETB(d0, B(d0) & 3);
	w8(a0 + anim, B(d0));
	loc_2C6FC();
}

void loc_2C6FC(void)
{
	u8 old;

	SETB(d0, r8(a0 + collision_property));
	if (B(d0) == 0) {
		if (r16(a0 + objoff_30) == 0)
			goto loc_2C740;
	}

	/* loc_2C70A: */
	a4 = a0 + objoff_30;
	if (r8(a4) != 0) {
		w8(a4, r8(a4) - 1);
	} else {
		/* loc_2C716: */
		a1 = MainCharacter; /* a1=character */
		old = r8(a0 + collision_property);
		w8(a0 + collision_property, old & ~1);
		if (old & 1)
			loc_2C74E();
	}

	/* loc_2C724: */
	a4 += 1;
	if (r8(a4) != 0) {
		w8(a4, r8(a4) - 1);
	} else {
		/* loc_2C72E: */
		a1 = Sidekick; /* a1=character */
		old = r8(a0 + collision_property);
		w8(a0 + collision_property, old & ~2);
		if (old & 2)
			loc_2C74E();
	}

	/* loc_2C73C: */
	w8(a0 + collision_property, 0);

loc_2C740:
	a1 = Ani_objD8;
	AnimateSprite();
	MarkObjGone();
}

void loc_2C74E(void)
{
	bool borrow;

	SETB(d0, r8(a0 + mapping_frame));
	borrow = B(d0) < 3;
	SETB(d0, B(d0) - 3);
	if (B(d0) == 0)
		goto loc_2C75C;
	if (!borrow)
		goto loc_2C77A;
	SETB(d0, B(d0) + 3);
	if (B(d0) != 0)
		goto loc_2C77A;

loc_2C75C:
	w8(a0 + anim, 3);
	w16(a1 + y_vel, (u16)-0x700);
	SETW(d2, r16(a0 + y_pos));
	SETW(d2, W(d2) - r16(a1 + y_pos));
	if ((s16)W(d2) >= 0)
		goto loc_2C806; /* BranchTo_loc_2C806 */
	w16(a1 + y_vel, (u16)-r16(a1 + y_vel));
	goto loc_2C806; /* BranchTo_loc_2C806 */

loc_2C77A:
	SETB(d0, B(d0) - 1);
	if (B(d0) != 0)
		goto loc_2C7EC;
	w8(a0 + anim, 4);
	SETW(d3, 0x20);
	if ((r8(a0 + status) & 1 << status_npc_x_flip) == 0)
		SETW(d3, 0x60);

	/* loc_2C794: */
	SETW(d1, r16(a1 + x_vel));
	SETW(d2, r16(a1 + y_vel));
	CalcAngle();
	SETW(d0, W(d0) - W(d3));
	SETW(d1, W(d0)); /* mvabs.w d0,d1 */
	if ((s16)W(d1) < 0)
		SETW(d1, -W(d1));
	SETW(d0, -W(d0));
	SETW(d0, W(d0) + W(d3));
	if (B(d1) >= 0x40)
		goto loc_2C7BE;
	if (B(d1) < 0x38)
		goto loc_2C7D0;
	SETW(d0, W(d3));
	goto loc_2C7D0;

loc_2C7BE:
	SETW(d1, W(d1) - 0x80);
	SETW(d1, -W(d1));
	if (B(d1) < 0x38)
		goto loc_2C7D0;
	SETW(d0, W(d3));
	SETW(d0, W(d0) + 0x80);

loc_2C7D0:
	CalcSine();
	d1 = (u32)((s32)(s16)W(d1) * -0x700);
	d1 = (u32)((s32)d1 >> 8);
	w16(a1 + x_vel, W(d1));
	d0 = (u32)((s32)(s16)W(d0) * -0x700);
	d0 = (u32)((s32)d0 >> 8);
	w16(a1 + y_vel, W(d0));
	goto loc_2C806;

loc_2C7EC:
	w8(a0 + anim, 5);
	w16(a1 + x_vel, (u16)-0x700);
	SETW(d2, r16(a0 + x_pos));
	SETW(d2, W(d2) - r16(a1 + x_pos));
	if ((s16)W(d2) >= 0)
		goto loc_2C806;
	w16(a1 + x_vel, (u16)-r16(a1 + x_vel));

loc_2C806:
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_rolljumping));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	w8(a1 + jumping, 0);
	SETW(d0, SndID_BonusBumper);
	PlaySound();
	a3 = EXT16(W(a1));
	d3 = 4;
	d0 = 1;
	borrow = r16(a0 + art_tile) < palette_line_1;
	w16(a0 + art_tile, r16(a0 + art_tile) - palette_line_1);
	if (!borrow)
		goto loc_2C85C;
	w16(a0 + art_tile, r16(a0 + art_tile) + palette_line_1);
	w8(a0 + routine, 4);
	a1 = CNZ_saucer_data;
	SETB(d1, r8(a0 + subtype));
	SETW(d1, W(d1) & 0x3F); /* This means CNZ_saucer_data is only $40 bytes large */
	a1 = a1 + EXT16(W(d1));
	w8(a1, r8(a1) + 1);
	if (r8(a1) < 3)
		goto loc_2C85C;
	d3 = 2;
	d0 = 50;

loc_2C85C:
	AddPoints2();
	if (!AllocateObject())
		goto loc_2C87E;
	w8(a1 + id, ObjID_Points); /* load obj29 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w8(a1 + mapping_frame, B(d3));

loc_2C87E:
	w8(a4, 4);
}

void loc_2C884(void)
{
	a1 = Ani_objD8;
	AnimateSprite();
	if (r8(a0 + anim) < 3) {
		DeleteObject();
		return;
	}
	MarkObjGone();
}

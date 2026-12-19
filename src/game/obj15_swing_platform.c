/*
 * Object 15 - Swinging platform from Aquatic Ruin Zone (also OOZ, MCZ).
 * s2.asm: Obj15 (Sprite_FC9C), Obj15_Init, Obj15_State2, sub_FE70,
 * loc_FF6E, loc_1000C, Obj15_Display, Obj15_State4, Obj15_State5,
 * Obj15_State6, Obj15_State7.
 */
#include "s2.h"

#define SWAP(r) ((r) << 16 | (r) >> 16)

/* Sprite_FC9C: */
void Obj15(void)
{
	if (r8(a0 + render_flags) & (1 << render_flags_multi_sprite)) {
		SETW(d0, object_display_list_size * 4);
		DisplaySprite3();
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_FCBC: Obj15_States: Obj15_Index */
	SETW(d1, r16(Obj15_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj15_Init(); break;
	case 0x2: Obj15_State2(); break;
	case 0x4: Obj15_Display(); break;
	case 0x6: Obj15_State4(); break;
	case 0x8: Obj15_State5(); break;
	case 0xA: Obj15_State6(); break;
	case 0xC: Obj15_State7(); break;
	default:  not_yet_fatal("Obj15: routine outside Obj15_Index");
	}
}

/* loc_FCCA: */
void Obj15_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj15_MapUnc_101E8);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_OOZSwingPlat, 2, 0));
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 3);
	w8(a0 + width_pixels, 64 / 2);
	w8(a0 + y_radius, 32 / 2);
	w16(a0 + objoff_38, r16(a0 + y_pos));
	w16(a0 + objoff_3A, r16(a0 + x_pos));
	if (r8(Current_Zone) == mystic_cave_zone) {
		w32(a0 + mappings, Obj15_Obj7A_MapUnc_10256);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 0, 0));
		w8(a0 + width_pixels, 48 / 2);
		w8(a0 + y_radius, 16 / 2);
	}
	if (r8(Current_Zone) == aquatic_ruin_zone) {
		w32(a0 + mappings, Obj15_Obj83_MapUnc_1021E);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 0, 0));
		w8(a0 + width_pixels, 64 / 2);
		w8(a0 + y_radius, 16 / 2);
	}
	Adjust2PArtPointer();
	d1 = 0;
	SETB(d1, r8(a0 + subtype));
	if ((s8)B(d1) < 0)
		w8(a0 + routine, r8(a0 + routine) + 4);
	SETB(d4, B(d1));
	SETB(d4, B(d4) & 0x70);
	SETW(d1, W(d1) & 0xF);
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, r16(a0 + y_pos));
	if (AllocateObjectAfterCurrent()) {
		w8(a1 + id, r8(a0 + id)); /* load obj15 */
		w32(a1 + mappings, r32(a0 + mappings));
		w16(a1 + art_tile, r16(a0 + art_tile));
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		if (B(d4) == 0x20) {
			w8(a1 + routine, 4);
			w8(a1 + priority, 4);
			w8(a1 + width_pixels, 32 / 2);
			w8(a1 + y_radius, 160 / 2);
			w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_explicit_height);
			w8(a1 + mapping_frame, 3);
			w16(a1 + x_pos, W(d2));
			SETW(d3, W(d3) + 0x40);
			w16(a1 + y_pos, W(d3));
			SETW(d3, W(d3) + 0x48);
			w16(a0 + y_pos, W(d3));
		} else {
			w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_multi_sprite);
			w8(a1 + mainspr_width, 144 / 2);
			w8(a1 + mainspr_childsprites, B(d1));
			SETB(d1, B(d1) - 1);
			a2 = a1 + subspr_data;
			do {
				w16(a2, W(d2)); a2 += 2; /* sub?_x_pos */
				w16(a2, W(d3)); a2 += 2; /* sub?_y_pos */
				w16(a2, 1); a2 += 2;     /* sub2_mapframe */
				SETW(d3, W(d3) + 0x10);
			} while (dbf(&d1));

			w8(a1 + sub2_mapframe, 2);
			w16(a1 + x_pos, r16(a1 + sub6_x_pos));
			w16(a1 + y_pos, r16(a1 + sub6_y_pos));
			w16(a1 + sub6_x_pos, W(d2));
			w16(a1 + sub6_y_pos, W(d3));
			w8(a1 + mainspr_mapframe, 1);
			SETW(d3, W(d3) + 8);
			w16(a0 + y_pos, W(d3));
			w8(a1 + mainspr_height, 160 / 2);
			w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_explicit_height);
		}
		w32(a0 + objoff_30, a1);
	}
	w16(a0 + angle, 0x8000);
	w16(a0 + objoff_3E, 0);
	SETB(d1, r8(a0 + subtype));
	SETW(d1, W(d1) & 0x70);
	w8(a0 + subtype, B(d1));
	if (B(d1) == 0x40) {
		w32(a0 + mappings, Obj15_MapUnc_102DE);
		w8(a0 + collision_flags, col_64x4 | col_hurt);
	}
	Obj15_State2();
}

/* loc_FE50: */
void Obj15_State2(void)
{
	u16 saved_x = r16(a0 + x_pos);

	sub_FE70();
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	d3 = 0;
	SETB(d3, r8(a0 + y_radius));
	SETB(d3, B(d3) + 1);
	SETW(d4, saved_x);
	PlatformObject2();
	loc_1000C();
}

void sub_FE70(void)
{
	u32 s4, s5;

	d0 = 0;
	d1 = 0;
	SETB(d0, r8(Oscillating_Data + 0x18));
	SETB(d1, r8(a0 + subtype));
	if (B(d1) == 0)
		goto loc_FEC2;
	if (B(d1) == 0x10) {
		if (B(d0) == 0x3F)
			goto knock;
		if (B(d0) >= 0x3F)
			goto loc_FEC2;
		d0 = 0x40;
		goto loc_FEC2;
knock:
		SETW(d0, SndID_PlatformKnock);
		PlaySoundLocal();
		d0 = 0x40;
		goto loc_FEC2;
	}
	if (B(d1) == 0x20)
		return;
	if (B(d1) == 0x30) {
		if (B(d0) == 0x41)
			goto knock;
		if (B(d0) < 0x41)
			goto loc_FEC2;
		d0 = 0x40;
		goto loc_FEC2;
	}
	if (B(d1) == 0x40)
		loc_FF6E();

loc_FEC2:
	SETB(d1, r8(a0 + objoff_2E));
	if (B(d1) == B(d0))
		return;
	w8(a0 + objoff_2E, B(d0));
	SETW(d1, 0x80);
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		SETW(d0, -W(d0));
		SETW(d0, W(d0) + W(d1));
	}
	CalcSine();
	SETW(d2, r16(a0 + objoff_38));
	SETW(d3, r16(a0 + objoff_3A));
	d6 = 0;
	a1 = r32(a0 + objoff_30);
	SETB(d6, r8(a1 + mainspr_childsprites));
	{
		bool borrow = W(d6) < 1;
		SETW(d6, W(d6) - 1);
		if (borrow)
			return;
	}
	d0 = SWAP(d0);
	d1 = SWAP(d1);
	d0 = (u32)((s32)d0 >> 4);
	d1 = (u32)((s32)d1 >> 4);
	d4 = 0;
	d5 = 0;
	a2 = a1 + subspr_data;

	do {
		s4 = d4; s5 = d5;
		d4 = SWAP(d4);
		d5 = SWAP(d5);
		SETW(d4, W(d4) + W(d2));
		SETW(d5, W(d5) + W(d3));
		w16(a2, W(d5)); a2 += 2; /* sub?_x_pos */
		w16(a2, W(d4)); a2 += 2; /* sub?_y_pos */
		d4 = s4; d5 = s5;
		d4 += d0;
		d5 += d1;
		a2 += next_subspr - 4;
	} while (dbf(&d6));

	s4 = d4; s5 = d5;
	d4 = SWAP(d4);
	d5 = SWAP(d5);
	SETW(d4, W(d4) + W(d2));
	SETW(d5, W(d5) + W(d3));
	SETW(d2, r16(a1 + sub6_x_pos));
	SETW(d3, r16(a1 + sub6_y_pos));
	w16(a1 + sub6_x_pos, W(d5));
	w16(a1 + sub6_y_pos, W(d4));
	w16(a1 + x_pos, W(d2));
	w16(a1 + y_pos, W(d3));
	d4 = s4; d5 = s5;
	d0 = (u32)((s32)d0 >> 1);
	d1 = (u32)((s32)d1 >> 1);
	d4 += d0;
	d5 += d1;
	d4 = SWAP(d4);
	d5 = SWAP(d5);
	SETW(d4, W(d4) + r16(a0 + objoff_38));
	SETW(d5, W(d5) + r16(a0 + objoff_3A));
	w16(a0 + y_pos, W(d4));
	w16(a0 + x_pos, W(d5));
}

void loc_FF6E(void)
{
	if (r16(a0 + objoff_36) != 0) {
		w16(a0 + objoff_36, r16(a0 + objoff_36) - 1);
		goto loc_10006;
	}
	if (r8(a0 + objoff_34) == 0) {
		SETW(d0, r16(MainCharacter + x_pos));
		SETW(d0, W(d0) - r16(a0 + objoff_3A));
		SETW(d0, W(d0) + 0x20);
		if (W(d0) >= 0x40)
			goto loc_10006;
		if (r16(Debug_placement_mode) != 0)
			goto loc_10006;
		w8(a0 + objoff_34, 1);
	}
	if (r8(a0 + objoff_3D) != 0) {
		SETW(d0, r16(a0 + objoff_3E));
		SETW(d0, W(d0) + 8);
		w16(a0 + objoff_3E, W(d0));
		w16(a0 + angle, r16(a0 + angle) + W(d0));
		if (W(d0) != 0x200)
			goto loc_10006;
		w16(a0 + objoff_3E, 0);
		w16(a0 + angle, 0x8000);
		w8(a0 + objoff_3D, 0);
		w16(a0 + objoff_36, 60);
		goto loc_10006;
	}
	SETW(d0, r16(a0 + objoff_3E));
	SETW(d0, W(d0) - 8);
	w16(a0 + objoff_3E, W(d0));
	w16(a0 + angle, r16(a0 + angle) + W(d0));
	if (W(d0) != 0xFE00)
		goto loc_10006;
	w16(a0 + objoff_3E, 0);
	w16(a0 + angle, 0x4000);
	w8(a0 + objoff_3D, 1);
	/* loc_10000: */
	w16(a0 + objoff_36, 60);

loc_10006:
	SETB(d0, r8(a0 + angle));
}

void loc_1000C(void)
{
	if (r16(Two_player_mode) != 0) {
		DisplaySprite();
		return;
	}
	SETW(d0, r16(a0 + objoff_3A));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= 0x280) {
		DisplaySprite();
		return;
	}
	a1 = r32(a0 + objoff_30);
	DeleteObject2();
	DeleteObject();
}

void Obj15_Display(void)
{
	DisplaySprite();
}

/* loc_1003E: */
void Obj15_State4(void)
{
	u16 saved_x = r16(a0 + x_pos);

	sub_FE70();
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	d3 = 0;
	SETB(d3, r8(a0 + y_radius));
	SETB(d3, B(d3) + 1);
	SETW(d4, saved_x);
	PlatformObject2();
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0)
		goto BranchTo_loc_1000C;
	if (r8(Oscillating_Data + 0x18) != 0)
		goto BranchTo_loc_1000C;
	if (!AllocateObjectAfterCurrent())
		goto loc_100E4;
	d0 = 0;

	SETW(d1, bytesToLcnt(object_size));
	do {
		w32(a1 + EXT16(W(d0)), r32(a0 + EXT16(W(d0))));
		SETW(d0, W(d0) + 4);
	} while (dbf(&d1));

	w8(a1 + routine, 0xA);
	if (r8(Current_Zone) == aquatic_ruin_zone)
		w8(a1 + routine, r8(a1 + routine) + 2);
	w16(a1 + x_vel, 0x200);
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		w16(a1 + x_vel, -r16(a1 + x_vel));
	w8(a1 + status, r8(a1 + status) | 1 << status_npc_y_flip);
	SETW(d0, W(a0));
	SETW(d0, W(d0) - (u16)Object_RAM);
	SETW(d0, W(d0) >> object_size_bits);
	SETW(d0, W(d0) & 0x7F);
	SETW(d1, W(a1));
	SETW(d1, W(d1) - (u16)Object_RAM);
	SETW(d1, W(d1) >> object_size_bits);
	SETW(d1, W(d1) & 0x7F);
	a1 = MainCharacter; /* a1=character */
	if (B(d0) == r8(a1 + interact))
		w8(a1 + interact, B(d1));
	a1 = Sidekick; /* a1=character */
	if (B(d0) == r8(a1 + interact))
		w8(a1 + interact, B(d1));

loc_100E4:
	w8(a0 + mapping_frame, 3);
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + status, r8(a0 + status) & ~standing_mask);

BranchTo_loc_1000C:
	loc_1000C();
}

/* loc_100F8: */
void Obj15_State5(void)
{
	sub_FE70();
	loc_1000C();
}

/* loc_10100: */
void Obj15_State6(void)
{
	u16 saved_x = r16(a0 + x_pos);

	if (r8(a0 + status) & (1 << status_npc_y_flip)) {
		ObjectMove();
		w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
		if (r16(a0 + y_pos) >= 0x720) {
			w16(a0 + y_pos, 0x720);
			w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_y_flip));
			w16(a0 + x_vel, 0);
			w16(a0 + y_vel, 0);
			w16(a0 + objoff_38, r16(a0 + y_pos));
		}
	} else {
		d0 = 0;
		SETB(d0, r8(Oscillating_Data + 0x14));
		SETW(d0, W(d0) >> 1);
		SETW(d0, W(d0) + r16(a0 + objoff_38));
		w16(a0 + y_pos, W(d0));
	}
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	d3 = 0;
	SETB(d3, r8(a0 + y_radius));
	SETB(d3, B(d3) + 1);
	SETW(d4, saved_x);
	PlatformObject2();
	MarkObjGone();
}

/* loc_10166: */
void Obj15_State7(void)
{
	u16 saved_x = r16(a0 + x_pos);

	ObjectMove();
	if (r8(a0 + status) & (1 << status_npc_y_flip)) {
		w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
		SETW(d0, r16(Water_Level_2));
		if (!(W(d0) > r16(a0 + y_pos))) {
			w16(a0 + y_pos, W(d0));
			w16(a0 + objoff_38, W(d0));
			w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_y_flip));
			w16(a0 + x_vel, 0x100);
			w16(a0 + y_vel, 0);
		}
	} else {
		d0 = 0;
		SETB(d0, r8(Oscillating_Data + 0x14));
		SETW(d0, W(d0) >> 1);
		SETW(d0, W(d0) + r16(a0 + objoff_38));
		w16(a0 + y_pos, W(d0));
		if (r16(a0 + x_vel) != 0) {
			d3 = 0;
			SETB(d3, r8(a0 + width_pixels));
			ObjCheckRightWallDist();
			if ((s16)W(d1) < 0) {
				w16(a0 + x_pos, r16(a0 + x_pos) + W(d1));
				w16(a0 + x_vel, 0);
			}
		}
	}
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	d3 = 0;
	SETB(d3, r8(a0 + y_radius));
	SETB(d3, B(d3) + 1);
	SETW(d4, saved_x);
	PlatformObject2();
	MarkObjGone();
}

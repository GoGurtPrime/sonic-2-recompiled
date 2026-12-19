/*
 * Object 35 - Invincibility Stars.
 * s2.asm: Obj35 (Sprite_1D97E) .. Obj35_GetSpriteParams.
 *
 * obj35_frames_addr = objoff_30
 * obj35_table_offset = objoff_34
 * obj35_other_layer_id = objoff_36
 */
#include "s2.h"

/* FIX: invincibility_stars_when_super - The invincibility stars do not go away when an invincible Sonic turns Super */

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* Sprite_1D97E: */
void Obj35(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + objoff_A));
	index = W(d0);
	SETW(d1, r16(Obj35_Index + EXT16(W(d0))));
	/* off_1D98C: Obj35_Index */
	switch (index) {
	case 0: Obj35_Main(); break;
	case 2: Obj35_Layer0Update(); break;
	case 4: Obj35_OtherLayersUpdate(); break;
	default: not_yet_fatal("Obj35: routine outside Obj35_Index");
	}
}

/* loc_1D9A4: */
void Obj35_Main(void)
{
	d2 = 0;
	a2 = Obj35_Layers - 6;
	a1 = a0;

	d1 = 3; /* 3 star layers */

	do {
		w8(a1 + id, r8(a0 + id)); /* load obj35 */
		w8(a1 + objoff_A, 4); /* => Obj35_OtherLayersUpdate */
		w32(a1 + mappings, Obj35_MapUnc_1DCBC);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Invincible_stars, 0, 0));
		Adjust2PArtPointer2();
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_multi_sprite);
		w8(a1 + mainspr_width, 32 / 2);
		w8(a1 + mainspr_childsprites, 2);
		w16(a1 + parent, r16(a0 + parent));
		w8(a1 + obj35_other_layer_id, B(d2));
		SETW(d2, W(d2) + 1);
		w32(a1 + obj35_frames_addr, r32(a2));
		a2 += 4;
		w16(a1 + objoff_34, r16(a2));
		a2 += 2;
		a1 += next_object; /* a1=object */
	} while (dbf(&d1));

	w8(a0 + objoff_A, 2); /* => Obj35_Layer0Update */
	w8(a0 + obj35_table_offset, 4);
	Obj35_Layer0Update();
}

/* loc_1DA0C: */
void Obj35_Layer0Update(void)
{
	if (fix.invincibility_stars_when_super) {
		/* If Sonic is invincible and he turns Super, then the invincibility
		 * stars will not go away. S3K fixes this by doing this: */
		if (r8(Super_Sonic_flag) != 0) {
			DeleteObject();
			return;
		}
	}
	a1 = EXT16(r16(a0 + parent)); /* a1=character */
	if (!(r8(a1 + status_secondary) & (1 << status_secondary_invincible))) {
		DeleteObject();
		return;
	}
	SETW(d0, r16(a1 + x_pos));
	w16(a0 + x_pos, W(d0));
	SETW(d1, r16(a1 + y_pos));
	w16(a0 + y_pos, W(d1));
	a2 = a0 + subspr_data;
	a3 = Obj35_Layer0Frames;
	d5 = 0;

	for (;;) {
		SETW(d2, r16(a0 + objoff_38));
		SETB(d5, r8(a3 + EXT16(W(d2)))); /* frame */
		if ((s8)B(d5) >= 0)
			break;
		w16(a0 + objoff_38, 0);
	}

	/* loc_1DA44: */
	w16(a0 + objoff_38, r16(a0 + objoff_38) + 1);
	a6 = Obj35_PositionOffsetTable;
	SETB(d6, r8(a0 + obj35_table_offset));

	Obj35_GetSpriteParams();
	w16(a2, W(d2)); a2 += 2; /* sub2_x_pos */
	w16(a2, W(d3)); a2 += 2; /* sub2_y_pos */
	w16(a2, W(d5)); a2 += 2; /* sub2_mapframe */

	SETW(d6, W(d6) + 16 * 2); /* add 16 positions (add 180 degrees to the angle) */

	Obj35_GetSpriteParams();
	w16(a2, W(d2)); a2 += 2; /* sub3_x_pos */
	w16(a2, W(d3)); a2 += 2; /* sub3_y_pos */
	w16(a2, W(d5)); a2 += 2; /* sub3_mapframe */

	d0 = 9 * 2; /* add 9 positions (18 bytes) to the table offset */
	if (r8(a1 + status) & (1 << status_player_x_flip)) /* if the player is looking to the left, negate the speed */
		SETW(d0, -W(d0));

	w8(a0 + obj35_table_offset, r8(a0 + obj35_table_offset) + B(d0));
	SETW(d0, object_display_list_size * 1);
	DisplaySprite3();
}

/* loc_1DA80: */
void Obj35_OtherLayersUpdate(void)
{
	if (fix.invincibility_stars_when_super) {
		/* If Sonic is invincible and he turns Super, then the invincibility
		 * stars will not go away. S3K fixes this by doing this: */
		if (r8(Super_Sonic_flag) != 0) {
			DeleteObject();
			return;
		}
	}
	a1 = EXT16(r16(a0 + parent)); /* a1=character */
	if (!(r8(a1 + status_secondary) & (1 << status_secondary_invincible))) {
		DeleteObject();
		return;
	}
	if (r16(Player_mode) == 2 || r8(a0 + parent + 1) != 0) {
		a5 = Tails_Pos_Record_Index;
		a6 = Tails_Pos_Record_Buf;
	} else {
		a5 = Sonic_Pos_Record_Index;
		a6 = Sonic_Pos_Record_Buf;
	}

	/* calculate the player position table offset */
	SETB(d1, r8(a0 + obj35_other_layer_id));
	SETB(d1, B(d1) << 2);
	SETW(d2, W(d1));
	SETW(d1, W(d1) + W(d1));
	SETW(d1, W(d1) + W(d2));
	SETW(d0, r16(a5));
	SETB(d0, B(d0) - B(d1)); /* d0 (offset) = obj35_other_layer_id * 12 bytes (obj35_other_layer_id * 3 positions) */
	a2 = a6 + EXT16(W(d0));
	SETW(d0, r16(a2)); a2 += 2; /* save the previous player position in d0, d1 */
	SETW(d1, r16(a2)); a2 += 2;
	w16(a0 + x_pos, W(d0));
	w16(a0 + y_pos, W(d1));
	a2 = a0 + subspr_data;
	a3 = r32(a0 + obj35_frames_addr);

	for (;;) {
		SETW(d2, r16(a0 + objoff_38));
		SETB(d5, r8(a3 + EXT16(W(d2)))); /* load frame 1 */
		if ((s8)B(d5) >= 0)
			break;
		w16(a0 + objoff_38, 0);
	}

	/* loc_1DAE4: */
	SWAP(d5);
	SETB(d2, B(d2) + r8(a0 + objoff_35));
	SETB(d5, r8(a3 + EXT16(W(d2)))); /* load frame 2 */
	w16(a0 + objoff_38, r16(a0 + objoff_38) + 1);
	a6 = Obj35_PositionOffsetTable;
	SETB(d6, r8(a0 + obj35_table_offset));

	Obj35_GetSpriteParams();
	w16(a2, W(d2)); a2 += 2; /* sub2_x_pos */
	w16(a2, W(d3)); a2 += 2; /* sub2_y_pos */
	w16(a2, W(d5)); a2 += 2; /* sub2_mapframe, use frame 2 */

	SETW(d6, W(d6) + 16 * 2); /* add 16 positions (add 180 degrees to the angle) */
	SWAP(d5);

	Obj35_GetSpriteParams();
	w16(a2, W(d2)); a2 += 2; /* sub3_x_pos */
	w16(a2, W(d3)); a2 += 2; /* sub3_y_pos */
	w16(a2, W(d5)); a2 += 2; /* sub3_mapframe, use frame 1 */

	d0 = 1 * 2; /* add 1 positions (2 bytes) to the table offset */
	if (r8(a1 + status) & (1 << status_player_x_flip)) /* if the player is looking to the left, negate the speed */
		SETW(d0, -W(d0));

	w8(a0 + obj35_table_offset, r8(a0 + obj35_table_offset) + B(d0));
	SETW(d0, object_display_list_size * 1);
	DisplaySprite3();
}

/* loc_1DB2C: */
void Obj35_GetSpriteParams(void)
{
	SETW(d6, W(d6) & 0x3E); /* 31*2, 64 bytes in the array (32 positions) */
	SETB(d2, r8(a6 + EXT16(W(d6)))); /* read the X and Y position into d2 and d3 respectively */
	SETB(d3, r8(a6 + 1 + EXT16(W(d6))));
	SETW(d2, EXT8(B(d2)));
	SETW(d3, EXT8(B(d3)));
	SETW(d2, W(d2) + W(d0)); /* add the previous player position to d2 and d3 */
	SETW(d3, W(d3) + W(d1));
}

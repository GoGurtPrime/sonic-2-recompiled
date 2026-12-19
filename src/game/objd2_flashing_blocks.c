/*
 * Object D2 - Flashing blocks that appear and disappear in a rectangular
 * shape that you can walk across, from CNZ.
 * s2.asm: ObjD2 (Sprite_2B528) .. loc_2B60C.
 */
#include "s2.h"

#define BTST_B(addr, bit) ((r8(addr) >> ((bit) & 7)) & 1)
#define BSET_B(addr, bit) w8((addr), r8(addr) | (u8)(1 << ((bit) & 7)))
#define BCLR_B(addr, bit) w8((addr), r8(addr) & (u8)~(1 << ((bit) & 7)))

/* Sprite_2B528: */
void ObjD2(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjD2_Index + EXT16(W(d0))));
	/* off_2B536: ObjD2_Index */
	switch (W(d0)) {
	case 0: ObjD2_Init(); break;
	case 2: ObjD2_Main(); break;
	default: not_yet_fatal("ObjD2: routine outside ObjD2_Index");
	}
}

/* loc_2B53A: */
void ObjD2_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, ObjD2_MapUnc_2B694);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CNZSnake, 2, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 16 / 2);
	w8(a0 + priority, 4);
	w16(a0 + objoff_30, r16(a0 + x_pos));
	w16(a0 + objoff_32, r16(a0 + y_pos));
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) << 4);
	w16(a0 + objoff_38, W(d0));
	loc_2B60C();
	ObjD2_Main();
}

/* loc_2B57E: */
void ObjD2_Main(void)
{
	if (r16(a0 + objoff_38) != 0) {
		w16(a0 + objoff_38, r16(a0 + objoff_38) - 1);
		MarkObjGone3();
		return;
	}
	/* + */
	w16(a0 + objoff_3A, r16(a0 + objoff_3A) - 1);
	if ((s16)r16(a0 + objoff_3A) >= 0)
		goto loc_2B5EC;
	w16(a0 + objoff_3A, 0xF);
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) & 0xF);
	if (r8(a0 + mapping_frame) != 0)
		goto loc_2B5EA;
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) << 4);
	w16(a0 + objoff_38, W(d0));
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) != 0) {
		bool was_set = BTST_B(a0 + status, p1_standing_bit);
		BCLR_B(a0 + status, p1_standing_bit);
		if (was_set) {
			BCLR_B(MainCharacter + status, status_player_on_object);
			BSET_B(MainCharacter + status, status_player_in_air);
		}
		/* + */
		was_set = BTST_B(a0 + status, p2_standing_bit);
		BCLR_B(a0 + status, p2_standing_bit);
		if (was_set) {
			BCLR_B(Sidekick + status, status_player_on_object);
			BSET_B(Sidekick + status, status_player_in_air);
		}
	}

	/* loc_2B5E2: */
	w16(a0 + x_pos, r16(a0 + objoff_30));
	loc_2B60C();
	return;

loc_2B5EA:
	loc_2B60C();

loc_2B5EC:
	SETW(d1, r16(a0 + objoff_34));
	SETW(d1, W(d1) + 0xB);
	SETW(d2, r16(a0 + objoff_36));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	SETW(d0, r16(a0 + objoff_30));
	MarkObjGone2();
}

void loc_2B60C(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + mapping_frame));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d0));
	a1 = byte_2B654 + EXT16(W(d0));
	SETB(d0, r8(a1));
	a1 += 1;
	SETW(d0, EXT8(B(d0)));
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		SETW(d0, -W(d0));
	/* + */
	SETW(d0, W(d0) + r16(a0 + objoff_30));
	w16(a0 + x_pos, W(d0));
	SETB(d0, r8(a1));
	a1 += 1;
	SETW(d0, EXT8(B(d0)));
	SETW(d0, W(d0) + r16(a0 + objoff_32));
	w16(a0 + y_pos, W(d0));
	d1 = 0;
	d2 = 0;
	d3 = 0;
	SETB(d1, r8(a1));
	a1 += 1;
	SETB(d2, r8(a1));
	a1 += 1;
	w16(a0 + objoff_34, W(d1));
	w8(a0 + width_pixels, B(d1));
	w16(a0 + objoff_36, W(d2));
}

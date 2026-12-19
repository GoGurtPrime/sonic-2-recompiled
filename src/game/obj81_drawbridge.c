/*
 * Object 81 - Drawbridge (MCZ).
 * s2.asm: Obj81 (Sprite_2A000) .. return_2A24C.
 */
#include "s2.h"

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* Sprite_2A000: */
void Obj81(void)
{
	if (r8(a0 + render_flags) & (1 << render_flags_multi_sprite)) {
		SETW(d0, object_display_list_size * 5);
		DisplaySprite3();
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj81_Index + EXT16(W(d0))));
	/* off_2A020: Obj81_Index */
	switch (W(d0)) {
	case 0: Obj81_Init(); break;
	case 2: Obj81_BridgeUp(); break;
	case 4: loc_2A18A(); break;
	default: not_yet_fatal("Obj81: routine outside Obj81_Index");
	}
}

/* loc_2A026: */
void Obj81_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj81_MapUnc_2A24E);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_MCZGateLog, 3, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 5);
	w8(a0 + width_pixels, 16 / 2);
	w8(a0 + status, r8(a0 + status) | 1 << status_npc_no_balancing);
	w16(a0 + objoff_30, r16(a0 + x_pos));
	w16(a0 + objoff_32, r16(a0 + y_pos));
	w16(a0 + y_pos, r16(a0 + y_pos) - 0x48);
	w8(a0 + angle, (u8)-0x40);
	d4 = (u32)-0x10;
	if (r8(a0 + status) & (1 << status_npc_y_flip)) {
		w16(a0 + y_pos, r16(a0 + y_pos) + 0x90);
		w8(a0 + angle, 0x40);
		SETW(d4, -W(d4));
	}
	SETW(d1, 0x100);
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		SETW(d1, -W(d1));
	w16(a0 + objoff_34, W(d1));
	if (!AllocateObjectAfterCurrent()) {
		Obj81_BridgeUp();
		return;
	}
	w8(a1 + id, r8(a0 + id)); /* load obj81 */
	w32(a1 + mappings, r32(a0 + mappings));
	w16(a1 + art_tile, r16(a0 + art_tile));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_multi_sprite);
	w8(a1 + mainspr_width, 128 / 2);
	SETW(d2, r16(a0 + objoff_30));
	SETW(d3, r16(a0 + objoff_32));
	d1 = 8;
	w8(a1 + mainspr_childsprites, B(d1));
	SETW(d1, W(d1) - 1);
	a2 = a1 + subspr_data;

	do {
		SETW(d3, W(d3) + W(d4));
		w16(a2, W(d2)); /* sub?_x_pos */
		a2 += 2;
		w16(a2, W(d3)); /* sub?_y_pos */
		a2 += 2;
		w16(a2, 1); /* sub?_mapframe */
		a2 += 2;
	} while (dbf(&d1));

	w16(a1 + x_pos, r16(a1 + sub6_x_pos));
	w16(a1 + y_pos, r16(a1 + sub6_y_pos));
	w32(a0 + objoff_3C, a1);
	w8(a1 + mainspr_height, 128 / 2);
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_explicit_height);
	Obj81_BridgeUp();
}

/* loc_2A0FE: */
void Obj81_BridgeUp(void)
{
	a2 = ButtonVine_Trigger;
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	if ((r8(a2 + EXT16(W(d0))) & 1) != 0 && r8(a0 + objoff_36) == 0) {
		w8(a0 + objoff_36, 1);
		SETW(d0, SndID_DrawbridgeMove);
		PlaySound2();
		if (r8(a0 + status) == (1 << status_npc_no_balancing | 1 << status_npc_x_flip)) {
			w16(a0 + x_pos, r16(a0 + objoff_30));
			w16(a0 + x_pos, r16(a0 + x_pos) - 0x48);
		}
	}
	/* + */
	if (r8(a0 + objoff_36) != 0) {
		SETW(d1, 0x48);
		if (r8(a0 + angle) == 0)
			goto loc_2A154;
		if (r8(a0 + angle) != 0x80)
			goto loc_2A180;
		SETW(d1, -W(d1));

	loc_2A154:
		w16(a0 + y_pos, r16(a0 + objoff_32));
		w16(a0 + x_pos, r16(a0 + objoff_30));
		w16(a0 + x_pos, r16(a0 + x_pos) + W(d1));
		w8(a0 + width_pixels, 128 / 2);
		w8(a0 + objoff_36, 0);
		SETW(d0, SndID_DrawbridgeDown);
		PlaySound();
		w8(a0 + routine, r8(a0 + routine) + 2);
		goto loc_2A188;

	loc_2A180:
		SETW(d0, r16(a0 + objoff_34));
		w16(a0 + angle, r16(a0 + angle) + W(d0));
	}

loc_2A188:
	loc_2A1EA();
	loc_2A18A();
}

void loc_2A18A(void)
{
	SETW(d1, 0x13);
	SETW(d2, 0x40);
	SETW(d3, 0x41);
	SETB(d0, r8(a0 + angle));
	if (B(d0) == 0)
		goto loc_2A1A8;
	if (B(d0) == 0x40)
		goto loc_2A1B4;
	if (B(d0) >= (u8)-0x40)
		goto loc_2A1B4;

loc_2A1A8:
	SETW(d1, 0x4B);
	SETW(d2, 8);
	SETW(d3, 9);

loc_2A1B4:
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	if (r16(Two_player_mode) != 0) {
		DisplaySprite();
		return;
	}
	/* + */
	SETW(d0, r16(a0 + objoff_30));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= 0x280) {
		DisplaySprite();
		return;
	}
	/* + */
	a1 = r32(a0 + objoff_3C); /* a1=object */
	DeleteObject2();
	DeleteObject();
}

void loc_2A1EA(void)
{
	if (r8(a0 + objoff_36) == 0)
		return;
	d0 = 0;
	d1 = 0;
	SETB(d0, r8(a0 + angle));
	CalcSine();
	SETW(d2, r16(a0 + objoff_32));
	SETW(d3, r16(a0 + objoff_30));
	d6 = 0;
	a1 = r32(a0 + objoff_3C); /* a1=object */
	SETB(d6, r8(a1 + mainspr_childsprites));
	{
		bool borrow = W(d6) < 1;
		SETW(d6, W(d6) - 1);
		if (borrow)
			return;
	}
	SWAP(d0);
	SWAP(d1);
	d0 = (u32)((s32)d0 >> 4);
	d1 = (u32)((s32)d1 >> 4);
	d4 = d0;
	d5 = d1;
	a2 = a1 + subspr_data;

	do {
		u32 saved_d4 = d4, saved_d5 = d5; /* movem.l d4-d5,-(sp) */
		SWAP(d4);
		SWAP(d5);
		SETW(d4, W(d4) + W(d2));
		SETW(d5, W(d5) + W(d3));
		w16(a2, W(d5)); /* sub?_x_pos */
		a2 += 2;
		w16(a2, W(d4)); /* sub?_y_pos */
		a2 += 2;
		d4 = saved_d4; d5 = saved_d5; /* movem.l (sp)+,d4-d5 */
		d4 += d0;
		d5 += d1;
		a2 += next_subspr - 4;
	} while (dbf(&d6));

	w16(a1 + x_pos, r16(a1 + sub6_x_pos));
	w16(a1 + y_pos, r16(a1 + sub6_y_pos));
	/* return_2A24C: */
}

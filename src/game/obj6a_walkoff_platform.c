/*
 * Object 6A - Platform that moves when you walk off of it, from MTZ
 * (crate in MCZ).
 * s2.asm: Obj6A (Sprite_27AB0) .. return_27CDA (the movement tables
 * byte_27CDC/byte_27CF4/byte_27D12 and the mappings stay in ROM).
 */
#include "s2.h"

void Obj6A_Init(void);
void Obj6A_InitSubObject(void);
void loc_27BC4(void);
void loc_27BD0(void);
void loc_27BDE(void);
void loc_27C66(void);
void loc_27CA2(void);

/* Sprite_27AB0: */
void Obj6A(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj6A_Index + EXT16(W(d0))));
	/* off_27ABE: Obj6A_Index */
	switch (W(d0)) {
	case 0: Obj6A_Init(); break;
	case 2: loc_27BDE(); break;
	case 4: loc_27C66(); break;
	default: not_yet_fatal("Obj6A: routine outside Obj6A_Index");
	}
}

/* loc_27AC4: */
void Obj6A_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj65_Obj6A_Obj6B_MapUnc_26EC8);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 3, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	w8(a0 + width_pixels, 64 / 2);
	w8(a0 + y_radius, 24 / 2);
	w32(a0 + objoff_2C, byte_27CDC);
	w8(a0 + mapping_frame, 1);
	if (r8(Current_Zone) != mystic_cave_zone) {
		loc_27BC4();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj6A_MapUnc_27D30);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Crate, 3, 0));
	w8(a0 + width_pixels, 64 / 2);
	w8(a0 + y_radius, 64 / 2);
	w32(a0 + objoff_2C, byte_27CF4);
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		w32(a0 + objoff_2C, byte_27D12);
	w8(a0 + mapping_frame, 0);
	if (r8(a0 + subtype) != 0x18) {
		loc_27BD0();
		return;
	}
	if (AllocateObjectAfterCurrent()) { /* JmpTo13_AllocateObjectAfterCurrent */
		Obj6A_InitSubObject();
		w16(a1 + x_pos, r16(a1 + x_pos) + 0x40);
		w16(a1 + y_pos, r16(a1 + y_pos) + 0x40);
		w8(a1 + subtype, 6);
		if (r8(a0 + status) & (1 << status_npc_x_flip))
			w8(a1 + subtype, 0xC);
		if (AllocateObjectAfterCurrent()) {
			Obj6A_InitSubObject();
			w16(a1 + x_pos, r16(a1 + x_pos) - 0x40);
			w16(a1 + y_pos, r16(a1 + y_pos) + 0x40);
			w8(a1 + subtype, 0xC);
			if (r8(a0 + status) & (1 << status_npc_x_flip))
				w8(a1 + subtype, 6);
		}
	}
	loc_27BC4();
}

/* loc_27B9E: */
void Obj6A_InitSubObject(void)
{
	w8(a1 + id, r8(a0 + id)); /* load obj6A */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + objoff_32, r16(a0 + x_pos));
	w16(a1 + objoff_30, r16(a0 + y_pos));
	w8(a1 + status, r8(a0 + status));
}

void loc_27BC4(void)
{
	w16(a0 + objoff_32, r16(a0 + x_pos));
	w16(a0 + objoff_30, r16(a0 + y_pos));
	loc_27BD0();
}

void loc_27BD0(void)
{
	Adjust2PArtPointer(); /* JmpTo33_Adjust2PArtPointer */
	w8(a0 + objoff_38, r8(a0 + subtype));
	loc_27CA2();
}

void loc_27BDE(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */

	if (r16(a0 + objoff_36) != 0)
		goto loc_27C2E;
	SETB(d1, r8(a0 + objoff_3C));
	SETB(d0, r8(a0 + status));
	if (d0 & (1 << p1_standing_bit))
		goto loc_27C0A;
	if (!(d1 & (1 << p1_standing_bit)))
		goto loc_27C0E;
	w8(a0 + objoff_36, 1);
	w8(a0 + objoff_3C, 0);
	goto loc_27C3E;

loc_27C0A:
	w8(a0 + objoff_3C, B(d0));

loc_27C0E:
	if (d0 & (1 << p2_standing_bit))
		goto loc_27C28;
	if (!(d1 & (1 << p2_standing_bit)))
		goto loc_27C3E;
	w8(a0 + objoff_36, 1);
	w8(a0 + objoff_3C, 0);
	goto loc_27C3E;

loc_27C28:
	w8(a0 + objoff_3C, B(d0));
	goto loc_27C3E;

loc_27C2E:
	ObjectMove();
	w16(a0 + objoff_34, r16(a0 + objoff_34) - 1);
	if (r16(a0 + objoff_34) != 0)
		goto loc_27C3E;
	loc_27CA2();

loc_27C3E:
	SETW(d4, saved_x); /* move.w (sp)+,d4 */
	if (r8(a0 + render_flags) & (1 << render_flags_on_screen)) {
		d1 = 0;
		SETB(d1, r8(a0 + width_pixels));
		SETW(d1, W(d1) + 0xB);
		d2 = 0;
		SETB(d2, r8(a0 + y_radius));
		SETW(d3, W(d2));
		SETW(d3, W(d3) + 1);
		SolidObject(); /* JmpTo13_SolidObject */
	}
/* loc_27C5E: */
	SETW(d0, r16(a0 + objoff_32));
	MarkObjGone2(); /* JmpTo3_MarkObjGone2 */
}

void loc_27C66(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */

	ObjectMove();
	w16(a0 + objoff_34, r16(a0 + objoff_34) - 1);
	if (r16(a0 + objoff_34) == 0)
		loc_27CA2();
/* loc_27C7A: */
	SETW(d4, saved_x); /* move.w (sp)+,d4 */
	if (r8(a0 + render_flags) & (1 << render_flags_on_screen)) {
		d1 = 0;
		SETB(d1, r8(a0 + width_pixels));
		SETW(d1, W(d1) + 0xB);
		d2 = 0;
		SETB(d2, r8(a0 + y_radius));
		SETW(d3, W(d2));
		SETW(d3, W(d3) + 1);
		SolidObject(); /* JmpTo13_SolidObject */
	}
/* loc_27C9A: */
	SETW(d0, r16(a0 + objoff_32));
	MarkObjGone2(); /* JmpTo3_MarkObjGone2 */
}

void loc_27CA2(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + objoff_38));
	a1 = r32(a0 + objoff_2C); /* a1=object */
	a1 = a1 + EXT16(W(d0));
	w16(a0 + x_vel, r16(a1));
	a1 += 2;
	w16(a0 + y_vel, r16(a1));
	a1 += 2;
	w16(a0 + objoff_34, r16(a1));
	a1 += 2;
	w16(a0 + objoff_3A, 7);
	w8(a0 + objoff_36, 0);
	w8(a0 + objoff_38, r8(a0 + objoff_38) + 6);
	if (r8(a0 + objoff_38) < 6 * 4)
		return; /* return_27CDA */
	w8(a0 + objoff_38, 0);
}

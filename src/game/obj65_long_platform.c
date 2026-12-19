/*
 * Object 65 - Long moving platform from MTZ (and its cog).
 * s2.asm: Obj65 (Sprite_26AE0) .. loc_26EC2.
 */
#include "s2.h"

/* The byte of Obj_respawn_data for this object: Obj_respawn_data-Object_Respawn_Table(a2,d0.w) */
#define RESPAWN_BYTE() (a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0)))

/* Sprite_26AE0: */
void Obj65(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj65_Index + EXT16(W(d0))));
	/* off_26AEE: Obj65_Index */
	switch (W(d0)) {
	case 0: Obj65_Init(); break;
	case 2: loc_26C1C(); break;
	case 4: loc_26EA4(); break;
	case 6: loc_26EC2(); break;
	default: not_yet_fatal("Obj65: routine outside Obj65_Index");
	}
}

/* loc_26B06: */
void Obj65_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj65_Obj6A_Obj6B_MapUnc_26EC8);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 3, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) >> 2);
	SETW(d0, W(d0) & 0x1C);
	a3 = Obj65_Properties + EXT16(W(d0));
	w8(a0 + width_pixels, r8(a3));
	a3 += 1;
	w8(a0 + y_radius, r8(a3));
	a3 += 1;
	SETW(d0, W(d0) >> 2);
	w8(a0 + mapping_frame, B(d0));
	if (B(d0) == 1)
		w8(a0 + status, r8(a0 + status) | 1 << status_npc_no_balancing);
	if (B(d0) == 2) {
		w8(a0 + routine, r8(a0 + routine) + 4);
		w32(a0 + mappings, Obj65_MapUnc_26F04);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_MtzCog, 3, 0));
		loc_26EC2();
		return;
	}
	/* loc_26B6E: */
	w16(a0 + objoff_34, r16(a0 + x_pos));
	w16(a0 + objoff_30, r16(a0 + y_pos));
	d0 = 0;
	SETB(d0, r8(a3));
	a3 += 1;
	w16(a0 + objoff_3C, W(d0));
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) >= 0)
		goto loc_26C16;
	SETB(d0, B(d0) & 0xF);
	w8(a0 + objoff_3E, B(d0));
	w8(a0 + subtype, r8(a3));
	if (r8(a3) == 7)
		w16(a0 + objoff_3A, r16(a0 + objoff_3C));
	if (AllocateObjectAfterCurrent()) {
		w8(a1 + id, r8(a0 + id)); /* load obj65 */
		w8(a1 + routine, r8(a1 + routine) + 4);
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + x_pos, r16(a1 + x_pos) + -0x4C);
		w16(a1 + y_pos, r16(a1 + y_pos) + 0x14);
		if (!(r8(a0 + status) & (1 << status_npc_x_flip))) {
			w16(a1 + x_pos, r16(a1 + x_pos) - -0x18);
			w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_x_flip);
		}
		w32(a1 + mappings, Obj65_MapUnc_26F04);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_MtzCog, 3, 0));
		w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 32 / 2);
		w8(a1 + priority, 4);
		w32(a1 + objoff_3C, a0);
	}
	/* loc_26C04: */
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0)
		w8(RESPAWN_BYTE(), r8(RESPAWN_BYTE()) & ~(1 << 7));

loc_26C16:
	w8(a0 + subtype, r8(a0 + subtype) & 0xF);
	loc_26C1C();
}

void loc_26C1C(void)
{
	w16(a0 + objoff_2E, r16(a0 + x_pos));
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) + W(d0));
	SETW(d1, r16(off_26C7E + EXT16(W(d0))));
	/* off_26C7E */
	switch (W(d0)) {
	case 0x0: break; /* return_26C8E */
	case 0x2: loc_26CA4(); break;
	case 0x4: loc_26D34(); break;
	case 0x6: loc_26D94(); break;
	case 0x8: loc_26E3C(); break;
	case 0xA: loc_26E4A(); break;
	case 0xC: loc_26C90(); break;
	case 0xE: loc_26D14(); break;
	default: not_yet_fatal("Obj65: subtype outside off_26C7E");
	}
	SETW(d4, r16(a0 + objoff_2E));
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 5);
	d2 = 0;
	SETB(d2, r8(a0 + y_radius));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SolidObject();
	SETW(d0, r16(a0 + objoff_34));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		loc_26C66();
		return;
	}
	DisplaySprite();
}

void loc_26C66(void)
{
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0)
		w8(RESPAWN_BYTE(), r8(RESPAWN_BYTE()) & ~(1 << 7));
	DeleteObject();
}

void loc_26C90(void)
{
	if (r8(a0 + objoff_38) != 0) {
		loc_26CC2(); /* BranchTo_loc_26CC2 */
		return;
	}
	w16(a0 + objoff_36, r16(a0 + objoff_36) - 1);
	if (r16(a0 + objoff_36) != 0) {
		loc_26CD0();
		return;
	}
	w8(a0 + objoff_38, 1);
	loc_26CC2(); /* BranchTo_loc_26CC2 */
}

void loc_26CA4(void)
{
	if (r8(a0 + objoff_38) != 0) {
		loc_26CC2();
		return;
	}
	a2 = ButtonVine_Trigger;
	d0 = 0;
	SETB(d0, r8(a0 + objoff_3E));
	if (!(r8(a2 + EXT16(W(d0))) & 1)) {
		loc_26CD0();
		return;
	}
	w8(a0 + objoff_38, 1);
	loc_26CC2();
}

void loc_26CC2(void)
{
	SETW(d0, r16(a0 + objoff_3C));
	if (W(d0) == r16(a0 + objoff_3A)) {
		loc_26CF2();
		return;
	}
	w16(a0 + objoff_3A, r16(a0 + objoff_3A) + 2);
	loc_26CD0();
}

void loc_26CD0(void)
{
	SETW(d0, r16(a0 + objoff_3A));
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		SETW(d0, -W(d0));
		SETW(d0, W(d0) + 0x80);
	}
	SETW(d1, r16(a0 + objoff_34));
	SETW(d1, W(d1) - W(d0));
	w16(a0 + x_pos, W(d1));
	w16(a0 + objoff_2E, W(d1));
}

void loc_26CF2(void)
{
	w8(a0 + subtype, r8(a0 + subtype) + 1);
	w16(a0 + objoff_36, 0xB4);
	w8(a0 + objoff_38, 0);
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0)
		w8(RESPAWN_BYTE(), r8(RESPAWN_BYTE()) | 1 << 0);
	loc_26CD0();
}

void loc_26D14(void)
{
	if (r8(a0 + objoff_38) == 0) {
		a2 = ButtonVine_Trigger;
		d0 = 0;
		SETB(d0, r8(a0 + objoff_3E));
		if (!(r8(a2 + EXT16(W(d0))) & 1)) {
			loc_26D50();
			return;
		}
		w8(a0 + objoff_38, 1);
	}
	loc_26D46();
}

void loc_26D34(void)
{
	if (r8(a0 + objoff_38) != 0) {
		loc_26D46();
		return;
	}
	w16(a0 + objoff_36, r16(a0 + objoff_36) - 1);
	if (r16(a0 + objoff_36) != 0) {
		loc_26D50();
		return;
	}
	w8(a0 + objoff_38, 1);
	loc_26D46();
}

void loc_26D46(void)
{
	if (r16(a0 + objoff_3A) == 0) {
		loc_26D72();
		return;
	}
	w16(a0 + objoff_3A, r16(a0 + objoff_3A) - 2);
	loc_26D50();
}

void loc_26D50(void)
{
	SETW(d0, r16(a0 + objoff_3A));
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		SETW(d0, -W(d0));
		SETW(d0, W(d0) + 0x80);
	}
	SETW(d1, r16(a0 + objoff_34));
	SETW(d1, W(d1) - W(d0));
	w16(a0 + x_pos, W(d1));
	w16(a0 + objoff_2E, W(d1));
}

void loc_26D72(void)
{
	w8(a0 + subtype, r8(a0 + subtype) - 1);
	w16(a0 + objoff_36, 0xB4);
	w8(a0 + objoff_38, 0);
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0)
		w8(RESPAWN_BYTE(), r8(RESPAWN_BYTE()) & ~(1 << 0));
	loc_26D50();
}

void loc_26D94(void)
{
	SETW(d4, r16(a0 + objoff_34));
	SETW(d5, W(d4));
	if (!(r8(a0 + status) & (1 << status_npc_x_flip))) {
		SETW(d4, W(d4) - 0x20);
		SETW(d5, W(d5) + 0x60);
	} else {
		/* loc_26DAC: */
		SETW(d4, W(d4) - 0xA0);
		SETW(d5, W(d5) - 0x20);
	}
	/* loc_26DB4: */
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, W(d2));
	SETW(d2, W(d2) - 0x10);
	SETW(d3, W(d3) + 0x40);
	d1 = 0;
	SETW(d0, r16(MainCharacter + x_pos));
	if (W(d0) >= W(d4) && W(d0) < W(d5)) {
		SETW(d0, r16(MainCharacter + y_pos));
		if (W(d0) >= W(d2) && W(d0) < W(d3))
			d1 = 1;
	}
	SETW(d0, r16(Sidekick + x_pos));
	if (W(d0) >= W(d4) && W(d0) < W(d5)) {
		SETW(d0, r16(Sidekick + y_pos));
		if (W(d0) >= W(d2) && W(d0) < W(d3))
			d1 = 1;
	}
	if (B(d1) != 0) {
		SETW(d0, r16(a0 + objoff_3C));
		if (W(d0) == r16(a0 + objoff_3A))
			return; /* return_26E3A */
		w16(a0 + objoff_3A, r16(a0 + objoff_3A) + 0x10);
	} else {
		/* loc_26E0E: */
		if (r16(a0 + objoff_3A) != 0)
			w16(a0 + objoff_3A, r16(a0 + objoff_3A) - 0x10);
	}
	/* loc_26E1A: */
	SETW(d0, r16(a0 + objoff_3A));
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		SETW(d0, -W(d0));
		SETW(d0, W(d0) + 0x40);
	}
	SETW(d1, r16(a0 + objoff_34));
	SETW(d1, W(d1) - W(d0));
	w16(a0 + x_pos, W(d1));
	w16(a0 + objoff_2E, W(d1));
}

void loc_26E3C(void)
{
	if (r8(a0 + status) & (1 << p1_standing_bit))
		w8(a0 + subtype, r8(a0 + subtype) + 1);
}

void loc_26E4A(void)
{
	if (r8(a0 + objoff_38) != 0) {
		/* loc_26E84: */
		w16(a0 + x_pos, r16(a0 + x_pos) - 2);
		if (r16(a0 + x_pos) == 0x1880)
			w8(a0 + objoff_38, 0);
	} else {
		w16(a0 + x_pos, r16(a0 + x_pos) + 2);
		if (r8(Current_Zone) == metropolis_zone_2) {
			if (r16(a0 + x_pos) == 0x1CC0 || r16(a0 + x_pos) == 0x2940)
				w8(a0 + subtype, 0); /* loc_26E6C */
		} else {
			/* loc_26E74: */
			if (r16(a0 + x_pos) == 0x1BC0)
				w8(a0 + objoff_38, 1);
		}
	}
	/* loc_26E96: */
	w16(a0 + objoff_34, r16(a0 + x_pos));
	w16(MTZ_Platform_Cog_X, r16(a0 + x_pos));
}

void loc_26EA4(void)
{
	a1 = r32(a0 + objoff_3C); /* a1=object */
	SETW(d0, r16(a1 + objoff_3A));
	loc_26EAC();
}

void loc_26EAC(void)
{
	SETW(d0, W(d0) & 7);
	w8(a0 + mapping_frame, r8(byte_26EBA + EXT16(W(d0))));
	MarkObjGone();
}

void loc_26EC2(void)
{
	SETW(d0, r16(MTZ_Platform_Cog_X));
	loc_26EAC();
}

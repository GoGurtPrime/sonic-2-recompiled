/*
 * Object 7A - Platform that moves back and forth on top of water in CPZ
 * (also used in MCZ).
 * s2.asm: Obj7A (Sprite_293A0), Obj7A_Init, Obj7A_SubObjectLoop,
 * Obj7A_LoadSubObject, Obj7A_SubObjectLoop_End, Obj7A_Main, loc_294C4,
 * JmpTo39_DeleteObject, Obj7A_SubObject, loc_294F4, loc_29516, loc_2952C,
 * loc_2953E.
 */
#include "s2.h"

void Obj7A_Init(void);
void Obj7A_Main(void);
void Obj7A_SubObject(void);
void loc_294C4(void);
void loc_294F4(void);
void loc_2953E(void);

void Obj7A(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj7A_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj7A_Init(); break;
	case 2: Obj7A_Main(); break;
	case 4: Obj7A_SubObject(); break;
	default: not_yet_fatal("Obj7A: routine outside Obj7A_Index");
	}
}

/* loc_293CC: */
void Obj7A_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj7A_MapUnc_29564);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CPZStairBlock, 3, 1));
	if (r8(Current_Zone) == mystic_cave_zone) {
		w32(a0 + mappings, Obj15_Obj7A_MapUnc_10256);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 0, 0));
	}
	Adjust2PArtPointer();
	d1 = 0;
	SETB(d1, r8(a0 + subtype));
	a2 = Obj7A_Properties + EXT16(W(d1));
	SETB(d1, r8(a2));
	a2 += 1;
	a1 = a0;
	goto Obj7A_LoadSubObject;

Obj7A_SubObjectLoop:
	/* loc_29408: */
	if (!AllocateObjectAfterCurrent())
		goto Obj7A_SubObjectLoop_End;
	w8(a1 + id, r8(a0 + id)); /* load obj7A */
	w8(a1 + routine, 4);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));

Obj7A_LoadSubObject:
	/* loc_29426: */
	w32(a1 + mappings, r32(a0 + mappings));
	w16(a1 + art_tile, r16(a0 + art_tile));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 4);
	w8(a1 + width_pixels, 48 / 2);
	w16(a1 + objoff_30, r16(a1 + x_pos));

Obj7A_SubObjectLoop_End:
	/* loc_2944A: */
	if (dbf(&d1))
		goto Obj7A_SubObjectLoop;

	w32(a1 + objoff_3C, a0);
	w32(a0 + objoff_3C, a1);
	if (r8(a0 + subtype) == 0xC)
		w8(a0 + objoff_36, 1);
	d1 = 0;
	SETB(d1, r8(a2));
	a2 += 1;
	SETW(d0, r16(a0 + objoff_30));
	SETW(d0, W(d0) - W(d1));
	w16(a0 + objoff_32, W(d0));
	w16(a1 + objoff_32, W(d0));
	SETW(d0, W(d0) + W(d1));
	SETW(d0, W(d0) + W(d1));
	w16(a0 + objoff_34, W(d0));
	w16(a1 + objoff_34, W(d0));
	SETW(d0, r16(a2));
	a2 += 2;
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	SETW(d0, r16(a2));
	a2 += 2;
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0));
	Obj7A_Main();
}

/* loc_2948E: */
void Obj7A_Main(void)
{
	loc_294F4();
	if (r16(Two_player_mode) != 0) { /* if 2P VS mode is off, branch */
		DisplaySprite();
		return;
	}
	SETW(d0, r16(a0 + objoff_32));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		SETW(d0, r16(a0 + objoff_34));
		SETW(d0, W(d0) & 0xFF80);
		SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
		if (W(d0) > 0x280) {
			loc_294C4();
			return;
		}
	}
	DisplaySprite();
}

void loc_294C4(void)
{
	a1 = r32(a0 + objoff_3C); /* a1=object */
	if (a1 != a0)
		DeleteObject2();
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0) {
		u32 addr = a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0));
		w8(addr, r8(addr) & ~(1 << 7));
	}
	/* JmpTo39_DeleteObject: */
	DeleteObject();
}

/* loc_294EA: */
void Obj7A_SubObject(void)
{
	loc_294F4();
	loc_2953E();
	DisplaySprite();
}

void loc_294F4(void)
{
	u16 saved_x = r16(a0 + x_pos);

	if (r8(a0 + objoff_36) != 0) {
		SETW(d0, r16(a0 + x_pos));
		SETW(d0, W(d0) - 1);
		if (W(d0) == r16(a0 + objoff_32))
			w8(a0 + objoff_36, 0);
		w16(a0 + x_pos, W(d0));
	} else {
		/* loc_29516: */
		SETW(d0, r16(a0 + x_pos));
		SETW(d0, W(d0) + 1);
		if (W(d0) == r16(a0 + objoff_34))
			w8(a0 + objoff_36, 1);
		w16(a0 + x_pos, W(d0));
	}
	/* loc_2952C: */
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d3, 8);
	SETW(d4, saved_x);
	PlatformObject();
}

void loc_2953E(void)
{
	a1 = r32(a0 + objoff_3C); /* a1=object */
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) - 0x18);
	SETW(d2, r16(a1 + x_pos));
	SETW(d2, W(d2) + 0x18);
	if (W(d2) != W(d0))
		return;
	w8(a0 + objoff_36, r8(a0 + objoff_36) ^ 1);
	w8(a1 + objoff_36, r8(a1 + objoff_36) ^ 1);
}

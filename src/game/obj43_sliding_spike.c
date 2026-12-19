/*
 * Object 43 - Sliding spike obstacle thing from OOZ.
 * s2.asm: Obj43 (Sprite_23E40) .. return_23FDE.
 */
#include "s2.h"

static void Obj43_Init(void);
static void loc_23F0A(void);
static void loc_23F36(void);
static void loc_23F5C(void);
static void loc_23F66(void);
static void loc_23FB0(void);

/* Sprite_23E40: */
void Obj43(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj43_Index + EXT16(W(d0))));
	/* off_23E4E: */
	switch (W(d0)) {
	case 0: Obj43_Init(); break;
	case 2: loc_23F0A(); break;
	case 4: loc_23F5C(); break;
	default: not_yet_fatal("Obj43: routine outside Obj43_Index");
	}
}

/* loc_23E66: */
static void Obj43_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpikyThing, 2, 1));
	Adjust2PArtPointer();
	d1 = 0;
	SETB(d1, r8(a0 + subtype));
	a2 = Obj43_Properties + EXT16(W(d1));
	SETB(d1, r8(a2));
	a2 += 1;
	a1 = a0;
	goto loc_23EA8;

loc_23E84:
	if (!AllocateObjectAfterCurrent())
		goto loc_23ED4;
	w8(a1 + id, r8(a0 + id)); /* load obj43 */
	w8(a1 + routine, 4);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w8(a1 + objoff_36, 1);

loc_23EA8:
	w32(a1 + mappings, Obj43_MapUnc_23FE0);
	w16(a1 + art_tile, r16(a0 + art_tile));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 4);
	w8(a1 + width_pixels, 48 / 2);
	w8(a1 + collision_flags, col_48x80 | col_hurt);
	w16(a1 + objoff_30, r16(a1 + x_pos));

loc_23ED4:
	if (dbf(&d1))
		goto loc_23E84;
	w32(a1 + objoff_3C, a0);
	w32(a0 + objoff_3C, a1);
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

	loc_23F0A();
}

static void loc_23F0A(void)
{
	loc_23F66();
	SETW(d0, r16(a0 + objoff_32));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= 0x280) {
		DisplaySprite(); /* JmpTo13_DisplaySprite */
		return;
	}
	SETW(d0, r16(a0 + objoff_34));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		loc_23F36();
		return;
	}
	DisplaySprite(); /* JmpTo13_DisplaySprite */
}

static void loc_23F36(void)
{
	a1 = r32(a0 + objoff_3C); /* a1=object */
	if (a1 != a0)
		DeleteObject2();

	/* loc_23F44: */
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0) {
		u32 addr = a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0));
		w8(addr, r8(addr) & ~(1 << 7));
	}
	DeleteObject(); /* JmpTo24_DeleteObject */
}

static void loc_23F5C(void)
{
	loc_23F66();
	loc_23FB0();
	DisplaySprite();
}

static void loc_23F66(void)
{
	if (r8(a0 + objoff_36) != 0)
		goto loc_23F8E;
	SETW(d1, r16(a0 + x_pos));
	SETW(d1, W(d1) - 1);
	if (W(d1) == r16(a0 + objoff_32)) {
		w8(a0 + objoff_36, 1);
		SETW(d0, SndID_SlidingSpike);
		PlaySoundLocal();
	}
	/* loc_23F88: */
	w16(a0 + x_pos, W(d1));
	return;

loc_23F8E:
	SETW(d1, r16(a0 + x_pos));
	SETW(d1, W(d1) + 1);
	if (W(d1) == r16(a0 + objoff_34)) {
		w8(a0 + objoff_36, 0);
		SETW(d0, SndID_SlidingSpike);
		PlaySoundLocal();
	}
	/* loc_23FAA: */
	w16(a0 + x_pos, W(d1));
}

static void loc_23FB0(void)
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
	SETW(d0, SndID_SlidingSpike);
	PlaySoundLocal();
}

/*
 * Object 73 - Solid rotating ring thing from Mystic Cave Zone
 * (unused, but can be seen in debug mode).
 * s2.asm: Obj73 (Sprite_289D4), Obj73_Init, Obj73_LoadSubObject,
 * Obj73_LoadSubObject_End, Obj73_Main, loc_28AF4, loc_28B46, Obj73_SubObject.
 */
#include "s2.h"

void Obj73_Init(void);
void Obj73_Main(void);
void Obj73_SubObject(void);
void loc_28AF4(void);
void loc_28B46(void);

static u8 ror8(u8 v, unsigned n)
{
	n &= 7;
	return (u8)((v >> n) | (v << ((8 - n) & 7)));
}

void Obj73(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj73_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj73_Init(); break;
	case 2: Obj73_Main(); break;
	case 4: Obj73_SubObject(); break;
	default: not_yet_fatal("Obj73: routine outside Obj73_Index");
	}
}

/* loc_289E8: */
void Obj73_Init(void)
{
	bool borrow;

	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj73_MapUnc_28B9C);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Ring, 1, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	w8(a0 + width_pixels, 16 / 2);
	w16(a0 + objoff_3A, r16(a0 + x_pos));
	w16(a0 + objoff_38, r16(a0 + y_pos));
	w8(a0 + collision_flags, col_none);
	w8(a0 + status, r8(a0 + status) | (1 << status_npc_no_balancing));
	SETB(d1, r8(a0 + subtype));
	SETB(d1, B(d1) & 0xF0);
	SETW(d1, EXT8(B(d1)));
	SETW(d1, W(d1) << 3);
	w16(a0 + objoff_3E, W(d1));

	/* This turns the X-flip and Y-flip bits into an angle. */
	SETB(d0, r8(a0 + status));
	SETB(d0, ror8(B(d0), status_npc_y_flip + 1));
	SETB(d0, B(d0) & 0xC0);
	w8(a0 + angle, B(d0));

	a2 = a0 + objoff_29;
	SETB(d1, r8(a0 + subtype));
	SETW(d1, W(d1) & 7);
	w8(a2, 0);
	a2 += 1;
	SETW(d3, W(d1));
	SETW(d3, W(d3) << 4);
	w8(a0 + objoff_3C, B(d3));
	borrow = W(d1) < 1;
	SETW(d1, W(d1) - 1);
	if (borrow)
		goto Obj73_LoadSubObject_End;
	if (r8(a0 + subtype) & (1 << 3)) {
		borrow = W(d1) < 1;
		SETW(d1, W(d1) - 1);
		if (borrow)
			goto Obj73_LoadSubObject_End;
	}

	/* loc_28A6E: Obj73_LoadSubObject: */
	do {
		if (!AllocateObject())
			goto Obj73_LoadSubObject_End;
		w8(a0 + objoff_29, r8(a0 + objoff_29) + 1);
		SETW(d5, W(a1));
		SETW(d5, W(d5) - (u16)Object_RAM);
		SETW(d5, W(d5) >> object_size_bits);
		SETW(d5, W(d5) & 0x7F);
		w8(a2, B(d5));
		a2 += 1;
		w8(a1 + routine, 4);
		w8(a1 + id, r8(a0 + id)); /* load obj73 */
		w32(a1 + mappings, r32(a0 + mappings));
		w16(a1 + art_tile, r16(a0 + art_tile));
		w8(a1 + render_flags, r8(a0 + render_flags));
		w8(a1 + priority, r8(a0 + priority));
		w8(a1 + width_pixels, r8(a0 + width_pixels));
		w8(a1 + collision_flags, r8(a0 + collision_flags));
		w8(a1 + status, r8(a0 + status));
		SETB(d3, B(d3) - 0x10);
		w8(a1 + objoff_3C, B(d3));
	} while (dbf(&d1));

Obj73_LoadSubObject_End:
	/* loc_28AC8: */
	SETW(d5, W(a0));
	SETW(d5, W(d5) - (u16)Object_RAM);
	SETW(d5, W(d5) >> object_size_bits);
	SETW(d5, W(d5) & 0x7F);
	w8(a2, B(d5));
	a2 += 1;
	Obj73_Main();
}

/* loc_28AD6: */
void Obj73_Main(void)
{
	u16 saved_x = r16(a0 + x_pos);

	loc_28AF4();
	SETW(d1, 8);
	SETW(d2, 8);
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, saved_x);
	SolidObject();
	loc_28B46();
}

void loc_28AF4(void)
{
	SETW(d0, r16(a0 + objoff_3E));
	w16(a0 + angle, r16(a0 + angle) + W(d0));
	SETB(d0, r8(a0 + angle));
	CalcSine();
	SETW(d2, r16(a0 + objoff_38));
	SETW(d3, r16(a0 + objoff_3A));
	a2 = a0 + objoff_29;
	d6 = 0;
	SETB(d6, r8(a2));
	a2 += 1;

	/* loc_28B16: */
	do {
		d4 = 0;
		SETB(d4, r8(a2));
		a2 += 1;
		SETW(d4, W(d4) << object_size_bits);
		d4 += Object_RAM;
		a1 = d4; /* a1=object */
		d4 = 0;
		SETB(d4, r8(a1 + objoff_3C));
		d5 = d4;
		d4 = (u32)((s32)(s16)W(d4) * (s32)(s16)W(d0));
		d4 = (u32)((s32)d4 >> 8);
		d5 = (u32)((s32)(s16)W(d5) * (s32)(s16)W(d1));
		d5 = (u32)((s32)d5 >> 8);
		SETW(d4, W(d4) + W(d2));
		SETW(d5, W(d5) + W(d3));
		w16(a1 + y_pos, W(d4));
		w16(a1 + x_pos, W(d5));
	} while (dbf(&d6));
}

void loc_28B46(void)
{
	SETW(d0, r16(a0 + objoff_3A));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= 0x280) {
		DisplaySprite();
		return;
	}
	d2 = 0;
	a2 = a0 + objoff_29;
	SETB(d2, r8(a2));
	a2 += 1;
	do {
		d0 = 0;
		SETB(d0, r8(a2));
		a2 += 1;
		SETW(d0, W(d0) << object_size_bits);
		d0 += Object_RAM;
		a1 = d0; /* a1=object */
		DeleteObject2();
	} while (dbf(&d2));
}

/* loc_28B7E: */
void Obj73_SubObject(void)
{
	SETW(d1, 8);
	SETW(d2, 8);
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, r16(a0 + objoff_36));
	SolidObject();
	w16(a0 + objoff_36, r16(a0 + x_pos));
	DisplaySprite();
}

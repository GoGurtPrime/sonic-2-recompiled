/*
 * Object 78 - Stairs from CPZ that move down to open the way.
 * s2.asm: Obj78 (Sprite_291CC), Obj78_Init, Obj78_SubObjectLoop,
 * Obj78_LoadSubObject, Obj78_Main, loc_29280, loc_292C8, loc_292E0,
 * loc_292EC, loc_29304, loc_29310, loc_29334, loc_2935E.
 */
#include "s2.h"

void Obj78_Init(void);
void Obj78_Main(void);
void loc_29280(void);
void loc_292C8(void);
void loc_292E0(void);
void loc_292EC(void);
void loc_29304(void);
void loc_29310(void);
void loc_29334(void);
void loc_2935E(void);

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

void Obj78(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj78_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj78_Init(); break;
	case 2: Obj78_Main(); break;
	case 4: loc_29280(); break;
	default: not_yet_fatal("Obj78: routine outside Obj78_Index");
	}
	SETW(d0, r16(a0 + objoff_30));
	MarkObjGone2();
}

/* loc_291E8: */
void Obj78_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	d3 = objoff_34;
	d4 = 2;
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		d3 = objoff_3A;
		d4 = (u32)-2;
	}
	SETW(d2, r16(a0 + x_pos));
	a1 = a0;
	d1 = 3;
	goto Obj78_LoadSubObject;

Obj78_SubObjectLoop:
	/* loc_29206: */
	if (!AllocateObjectAfterCurrent()) {
		Obj78_Main();
		return;
	}
	w8(a1 + routine, 4);

Obj78_LoadSubObject:
	/* loc_29214: */
	w8(a1 + id, r8(a0 + id)); /* load obj78 */
	w32(a1 + mappings, Obj6B_MapUnc_2800E);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZStairBlock, 3, 0));
	Adjust2PArtPointer2();
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 3);
	w8(a1 + width_pixels, 32 / 2);
	w8(a1 + subtype, r8(a0 + subtype));
	w16(a1 + x_pos, W(d2));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + objoff_30, r16(a0 + x_pos));
	w16(a1 + objoff_32, r16(a1 + y_pos));
	SETW(d2, W(d2) + 0x20);
	w8(a1 + objoff_2F, B(d3));
	w32(a1 + objoff_3C, a0);
	SETB(d3, B(d3) + B(d4));
	if (dbf(&d1))
		goto Obj78_SubObjectLoop;

	Obj78_Main();
}

/* loc_2926C: */
void Obj78_Main(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 7);
	SETW(d0, W(d0) + W(d0));
	SETW(d1, r16(Obj78_Types + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_292C8(); break;
	case 0x2: loc_29334(); break;
	case 0x4: loc_292EC(); break;
	case 0x6: loc_29334(); break;
	case 0x8: loc_292C8(); break;
	case 0xA: loc_2935E(); break;
	case 0xC: loc_292EC(); break;
	case 0xE: loc_2935E(); break;
	}
	loc_29280();
}

void loc_29280(void)
{
	a2 = r32(a0 + objoff_3C); /* a2=object */
	d0 = 0;
	SETB(d0, r8(a0 + objoff_2F));
	SETW(d0, r16(a2 + EXT16(W(d0))));
	SETW(d0, W(d0) + r16(a0 + objoff_32));
	w16(a0 + y_pos, W(d0));
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	SETW(d2, 0x10);
	SETW(d3, 0x11);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	SWAP(d6);
	w8(a2 + objoff_2E, r8(a2 + objoff_2E) | B(d6));
}

void loc_292C8(void)
{
	if (r16(a0 + objoff_2C) != 0) {
		loc_292E0();
		return;
	}
	SETB(d0, r8(a0 + objoff_2E));
	SETB(d0, B(d0) & touch_top_mask);
	if (B(d0) == 0)
		return; /* return_292DE */
	w16(a0 + objoff_2C, 0x1E);
}

void loc_292E0(void)
{
	w16(a0 + objoff_2C, r16(a0 + objoff_2C) - 1);
	if (r16(a0 + objoff_2C) != 0)
		return;
	w8(a0 + subtype, r8(a0 + subtype) + 1);
}

void loc_292EC(void)
{
	if (r16(a0 + objoff_2C) != 0) {
		loc_29304();
		return;
	}
	SETB(d0, r8(a0 + objoff_2E));
	SETB(d0, B(d0) & touch_bottom_mask);
	if (B(d0) == 0)
		return; /* return_29302 */
	w16(a0 + objoff_2C, 60);
}

void loc_29304(void)
{
	w16(a0 + objoff_2C, r16(a0 + objoff_2C) - 1);
	if (r16(a0 + objoff_2C) != 0) {
		loc_29310();
		return;
	}
	w8(a0 + subtype, r8(a0 + subtype) + 1);
}

void loc_29310(void)
{
	a1 = a0 + objoff_34; /* a1=object */
	SETW(d0, r16(a0 + objoff_2C));
	SETB(d0, B(d0) >> 2);
	SETB(d0, B(d0) & 1);
	w16(a1, W(d0));
	a1 += 2;
	SETB(d0, B(d0) ^ 1);
	w16(a1, W(d0));
	a1 += 2;
	SETB(d0, B(d0) ^ 1);
	w16(a1, W(d0));
	a1 += 2;
	SETB(d0, B(d0) ^ 1);
	w16(a1, W(d0));
	a1 += 2;
}

void loc_29334(void)
{
	a1 = a0 + objoff_34; /* a1=object */
	if (r16(a1) == 0x80)
		return; /* return_2935C */
	w16(a1, r16(a1) + 1);
	d1 = 0;
	SETW(d1, r16(a1));
	a1 += 2;
	SWAP(d1);
	d1 >>= 1;
	d2 = d1;
	d1 >>= 1;
	d3 = d1;
	d3 += d2;
	SWAP(d1);
	SWAP(d2);
	SWAP(d3);
	w16(a1, W(d3));
	a1 += 2;
	w16(a1, W(d2));
	a1 += 2;
	w16(a1, W(d1));
	a1 += 2;
}

void loc_2935E(void)
{
	a1 = a0 + objoff_34; /* a1=object */
	if (r16(a1) == (u16)-0x80)
		return; /* return_29386 */
	w16(a1, r16(a1) - 1);
	d1 = 0;
	SETW(d1, r16(a1));
	a1 += 2;
	SWAP(d1);
	d1 = (u32)((s32)d1 >> 1);
	d2 = d1;
	d1 = (u32)((s32)d1 >> 1);
	d3 = d1;
	d3 += d2;
	SWAP(d1);
	SWAP(d2);
	SWAP(d3);
	w16(a1, W(d3));
	a1 += 2;
	w16(a1, W(d2));
	a1 += 2;
	w16(a1, W(d1));
	a1 += 2;
}

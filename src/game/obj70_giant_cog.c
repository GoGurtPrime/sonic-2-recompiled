/*
 * Object 70 - Giant rotating cog from MTZ.
 * s2.asm: Obj70 (Sprite_285C0) .. loc_286CA (byte_28706, Obj70_Positions
 * and the mappings stay in ROM).
 */
#include "s2.h"

void Obj70_Init(void);
void Obj70_Main(void);

/* Sprite_285C0: */
void Obj70(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj70_Index + EXT16(W(d0))));
	/* off_285CE: Obj70_Index */
	switch (W(d0)) {
	case 0: Obj70_Init(); break;
	case 2: Obj70_Main(); break;
	default: not_yet_fatal("Obj70: routine outside Obj70_Index");
	}
}

/* loc_285D2: */
void Obj70_Init(void)
{
	d1 = 7;
	d4 = 0;
	a2 = Obj70_Positions;
	a1 = a0;
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, r16(a0 + y_pos));
	w8(a0 + status, r8(a0 + status) | 1 << status_npc_no_balancing);
	goto Obj70_LoadSubObject;

Obj70_SubObjectLoop:
	if (!AllocateObjectAfterCurrent()) /* JmpTo14_AllocateObjectAfterCurrent */
		goto next;
Obj70_LoadSubObject:
	w8(a1 + id, r8(a0 + id)); /* load obj70 */
	w8(a1 + routine, r8(a1 + routine) + 2);
	w32(a1 + mappings, Obj70_MapUnc_28786);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_MtzWheel, 3, 0));
	Adjust2PArtPointer2(); /* JmpTo4_Adjust2PArtPointer2 */
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 4);
	w8(a1 + width_pixels, 32 / 2);
	w16(a1 + objoff_32, W(d2));
	w16(a1 + objoff_30, W(d3));
	SETB(d0, r8(a2));
	a2 += 1;
	SETW(d0, EXT8(B(d0)));
	SETW(d0, W(d0) + W(d2));
	w16(a1 + x_pos, W(d0));
	SETB(d0, r8(a2));
	a2 += 1;
	SETW(d0, EXT8(B(d0)));
	SETW(d0, W(d0) + W(d3));
	w16(a1 + y_pos, W(d0));
	w8(a1 + mapping_frame, r8(a2));
	a2 += 1;
	w16(a1 + objoff_34, W(d4));
	SETW(d4, W(d4) + 3);
	w8(a1 + status, r8(a0 + status));
next:
	if (dbf(&d1))
		goto Obj70_SubObjectLoop;
	Obj70_Main();
}

/* loc_28652: */
void Obj70_Main(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */
	bool borrow;

	SETB(d0, r8(Level_frame_counter + 1));
	SETB(d1, B(d0));
	SETW(d0, W(d0) & 0xF);
	if (W(d0) != 0)
		goto loc_286CA;
	SETW(d1, r16(a0 + objoff_36));
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		borrow = W(d1) < 0x18;
		SETW(d1, W(d1) - 0x18);
		if (!borrow)
			goto loc_286A2;
		d1 = 0x48;
		borrow = r16(a0 + objoff_34) < 3;
		w16(a0 + objoff_34, r16(a0 + objoff_34) - 3);
		if (!borrow)
			goto loc_286A2;
		w16(a0 + objoff_34, 0x15);
		goto loc_286A2;
	}
/* loc_28684: */
	SETW(d1, W(d1) + 0x18);
	if (W(d1) < 0x60)
		goto loc_286A2;
	d1 = 0;
	w16(a0 + objoff_34, r16(a0 + objoff_34) + 3);
	if (r16(a0 + objoff_34) < 0x18)
		goto loc_286A2;
	w16(a0 + objoff_34, 0);

loc_286A2:
	w16(a0 + objoff_36, W(d1));
	SETW(d1, W(d1) + r16(a0 + objoff_34));
	a1 = Obj70_Positions + EXT16(W(d1));
	SETB(d0, r8(a1));
	a1 += 1;
	SETW(d0, EXT8(B(d0)));
	SETW(d0, W(d0) + r16(a0 + objoff_32));
	w16(a0 + x_pos, W(d0));
	SETB(d0, r8(a1));
	a1 += 1;
	SETW(d0, EXT8(B(d0)));
	SETW(d0, W(d0) + r16(a0 + objoff_30));
	w16(a0 + y_pos, W(d0));
	w8(a0 + mapping_frame, r8(a1));
	a1 += 1;

loc_286CA:
	SETB(d0, r8(a0 + mapping_frame));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) & 0x1E);
	d1 = 0;
	d2 = 0;
	SETB(d1, r8(byte_28706 + EXT16(W(d0))));
	SETB(d2, r8(byte_28706 + 1 + EXT16(W(d0))));
	SETW(d3, W(d2));
	SETW(d4, saved_x); /* move.w (sp)+,d4 */
	SolidObject(); /* JmpTo16_SolidObject */
	SETW(d0, r16(a0 + objoff_32));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= 0x280) {
		DisplaySprite();
		return;
	}
	DeleteObject();
}

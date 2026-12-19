/*
 * Object 6C - Small platform on pulleys (like at the start of MTZ2).
 * s2.asm: Obj6C (Sprite_28034) .. loc_2823E (the path tables off_28252 /
 * off_282D6 and the mappings stay in ROM).
 */
#include "s2.h"

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

bool Obj6C_Init(void);
void Obj6C_Main(void);
void loc_2817E(void);
void loc_281DA(void);

/* divs.w src,dst: 32/16 signed division; on overflow the destination is
 * left unchanged. A zero divisor takes the 68000's zero-divide trap, which
 * crashes the original too (it cannot happen here: see loc_281DA). */
static void divs_w(u32 *dst, u16 divisor)
{
	int64_t dividend = (s32)*dst, quotient, remainder;
	if (divisor == 0) {
		not_yet_fatal("Obj6C: divs.w by zero (ZeroDivide trap)");
		return;
	}
	quotient = dividend / (s16)divisor;
	remainder = dividend % (s16)divisor;
	if (quotient < -0x8000 || quotient > 0x7FFF)
		return;
	*dst = (u32)(u16)remainder << 16 | (u16)quotient;
}

/* Sprite_28034: */
void Obj6C(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj6C_Index + EXT16(W(d0))));
	/* off_2805C: Obj6C_Index */
	switch (W(d0)) {
	case 0:
		if (Obj6C_Init())
			return; /* addq.l #4,sp: the spawner returns from Obj6C too */
		break;
	case 2: Obj6C_Main(); break;
	default: not_yet_fatal("Obj6C: routine outside Obj6C_Index");
	}
	SETW(d0, r16(a0 + objoff_30));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo34_DeleteObject */
		return;
	}
	DisplaySprite(); /* JmpTo20_DisplaySprite */
}

/* loc_28060: returns true when it pops its caller's return address
 * (the sub-object spawner, loc_28112). */
bool Obj6C_Init(void)
{
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0)
		goto loc_28112;
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj6C_MapUnc_28372);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_LavaCup, 3, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	Adjust2PArtPointer(); /* JmpTo35_Adjust2PArtPointer */
	w8(a0 + mapping_frame, 0);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d1, W(d0));
	SETW(d0, W(d0) >> 3);
	SETW(d0, W(d0) & 0x1E);
	a2 = off_28252;
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	w16(a0 + objoff_38, r16(a2));
	a2 += 2;
	w32(a0 + objoff_3C, a2);
	SETW(d1, W(d1) & 0xF);
	SETW(d1, W(d1) << 2);
	w8(a0 + objoff_38, B(d1));
	w8(a0 + objoff_3A, 4);
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		w8(a0 + objoff_3A, -r8(a0 + objoff_3A));
		d1 = 0;
		SETB(d1, r8(a0 + objoff_38));
		SETB(d1, B(d1) + r8(a0 + objoff_3A));
		if (B(d1) >= r8(a0 + objoff_39)) {
			SETB(d0, B(d1));
			d1 = 0;
			if ((s8)B(d0) < 0) {
				SETB(d1, r8(a0 + objoff_39));
				SETB(d1, B(d1) - 4);
			}
		}
	/* loc_280EE: */
		w8(a0 + objoff_38, B(d1));
	}
/* loc_280F2: */
	SETW(d0, r16(a2 + EXT16(W(d1))));
	SETW(d0, W(d0) + r16(a0 + objoff_30));
	w16(a0 + objoff_34, W(d0));
	SETW(d0, r16(a2 + 2 + EXT16(W(d1))));
	SETW(d0, W(d0) + r16(a0 + objoff_32));
	w16(a0 + objoff_36, W(d0));
	loc_281DA();
	Obj6C_Main();
	return false;

loc_28112:
	SETW(d0, W(d0) & 0x7F);
	SETW(d0, W(d0) + W(d0));
	a2 = off_282D6;
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	SETW(d1, r16(a2));
	a2 += 2;
	a1 = a0;
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, r16(a0 + y_pos));
	goto Obj6C_LoadSubObject;

Obj6C_SubObjectsLoop:
	if (!AllocateObject()) /* JmpTo8_AllocateObject */
		goto next;
Obj6C_LoadSubObject:
	w8(a1 + id, ObjID_Conveyor); /* load obj6C */
	SETW(d0, r16(a2));
	a2 += 2;
	SETW(d0, W(d0) + W(d2));
	w16(a1 + x_pos, W(d0));
	SETW(d0, r16(a2));
	a2 += 2;
	SETW(d0, W(d0) + W(d3));
	w16(a1 + y_pos, W(d0));
	w16(a1 + objoff_30, W(d2));
	w16(a1 + objoff_32, W(d3));
	SETW(d0, r16(a2));
	a2 += 2;
	w8(a1 + subtype, B(d0));
	w8(a1 + status, r8(a0 + status));
next:
	if (dbf(&d1))
		goto Obj6C_SubObjectsLoop;
	return true; /* addq.l #4,sp */
}

/* loc_28168: */
void Obj6C_Main(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */

	loc_2817E();
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	d3 = 8;
	SETW(d4, saved_x); /* move.w (sp)+,d4 */
	PlatformObject(); /* JmpTo5_PlatformObject */
}

void loc_2817E(void)
{
	SETW(d0, r16(a0 + x_pos));
	if (W(d0) != r16(a0 + objoff_34))
		goto loc_281D4;
	SETW(d0, r16(a0 + y_pos));
	if (W(d0) != r16(a0 + objoff_36))
		goto loc_281D4;
	d1 = 0;
	SETB(d1, r8(a0 + objoff_38));
	SETB(d1, B(d1) + r8(a0 + objoff_3A));
	if (B(d1) >= r8(a0 + objoff_39)) {
		SETB(d0, B(d1));
		d1 = 0;
		if ((s8)B(d0) < 0) {
			SETB(d1, r8(a0 + objoff_39));
			SETB(d1, B(d1) - 4);
		}
	}
/* loc_281B0: */
	w8(a0 + objoff_38, B(d1));
	a1 = r32(a0 + objoff_3C); /* a1=object */
	SETW(d0, r16(a1 + EXT16(W(d1))));
	SETW(d0, W(d0) + r16(a0 + objoff_30));
	w16(a0 + objoff_34, W(d0));
	SETW(d0, r16(a1 + 2 + EXT16(W(d1))));
	SETW(d0, W(d0) + r16(a0 + objoff_32));
	w16(a0 + objoff_36, W(d0));
	loc_281DA();

loc_281D4:
	ObjectMove(); /* JmpTo15_ObjectMove */
}

/* Divisors: the larger of |dx|,|dy| is the divisor and the other one is only
 * divided when non-zero, so the divisor is never 0. */
void loc_281DA(void)
{
	bool borrow;

	d0 = 0;
	SETW(d2, -0x100);
	SETW(d0, r16(a0 + x_pos));
	borrow = W(d0) < r16(a0 + objoff_34);
	SETW(d0, W(d0) - r16(a0 + objoff_34));
	if (borrow) {
		SETW(d0, -W(d0));
		SETW(d2, -W(d2));
	}
/* loc_281EE: */
	d1 = 0;
	SETW(d3, -0x100);
	SETW(d1, r16(a0 + y_pos));
	borrow = W(d1) < r16(a0 + objoff_36);
	SETW(d1, W(d1) - r16(a0 + objoff_36));
	if (borrow) {
		SETW(d1, -W(d1));
		SETW(d3, -W(d3));
	}
/* loc_28202: */
	if (W(d1) < W(d0))
		goto loc_2822C;
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) - r16(a0 + objoff_34));
	if (W(d0) != 0) {
		d0 = EXT16(W(d0));
		d0 <<= 8;
		divs_w(&d0, W(d1));
		SETW(d0, -W(d0));
	}
/* loc_28218: */
	w16(a0 + x_vel, W(d0));
	w16(a0 + y_vel, W(d3));
	SWAP(d0);
	w16(a0 + x_sub, W(d0));
	w16(a0 + y_sub, 0);
	return;

loc_2822C:
	SETW(d1, r16(a0 + y_pos));
	SETW(d1, W(d1) - r16(a0 + objoff_36));
	if (W(d1) != 0) {
		d1 = EXT16(W(d1));
		d1 <<= 8;
		divs_w(&d1, W(d0));
		SETW(d1, -W(d1));
	}
/* loc_2823E: */
	w16(a0 + y_vel, W(d1));
	w16(a0 + x_vel, W(d2));
	SWAP(d1);
	w16(a0 + y_sub, W(d1));
	w16(a0 + x_sub, 0);
}

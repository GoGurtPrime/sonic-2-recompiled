/*
 * Object A8 - Grabber's legs. s2.asm: ObjA8 (Sprite_38F68), ObjA8_Init,
 * loc_38F88, loc_38FE8, loc_39022.
 */
#include "s2.h"

/* bset #n,offset(aN): byte operation on memory */
static void bset_mem(u32 addr, unsigned n) { w8(addr, (u8)(r8(addr) | (1u << (n & 7)))); }

/* ----------------------------------------------------------------------------
 * Object A8 - Grabber's legs
 * ---------------------------------------------------------------------------- */
void ObjA8(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_38F74: ObjA8_Index */
	SETW(d1, r16(ObjA8_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjA8_Init(); break;
	case 2: loc_38F88(); break;
	case 4: loc_38FE8(); break;
	case 6: loc_39022(); break;
	default: not_yet_fatal("ObjA8: routine outside ObjA8_Index");
	}
}

/* loc_38F7C: */
void ObjA8_Init(void)
{
	LoadSubObject();
	w8(a0 + mapping_frame, 3);
}

void loc_38F88(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (r8(a1 + id) != ObjID_Grabber) {
		DeleteObject();
		return;
	}
	InheritParentXYFlip();
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	SETB(d0, r8(a1 + mapping_frame));
	SETB(d0, B(d0) + 3);
	w8(a0 + mapping_frame, B(d0));
	SETB(d0, r8(a0 + collision_property));
	if (B(d0) == 0)
		goto BranchTo2_JmpTo45_DisplaySprite;
	w8(a0 + collision_property, 0);
	if (r8(a1 + routine_secondary) != 4)
		goto BranchTo2_JmpTo45_DisplaySprite;
	SETB(d0, B(d0) & 3);
	if (B(d0) == 0)
		goto BranchTo2_JmpTo45_DisplaySprite;
	w8(a0 + collision_flags, 0);
	w8(a0 + routine, r8(a0 + routine) + 2);
	SETW(d0, W(d0) + W(d0));
	w8(a1 + objoff_30, 0xFF);
	w16(a1 + objoff_32, r16(word_38FE0 - 6 + EXT16(W(d0))));
	w16(a1 + objoff_34, r16(word_38FE0 + EXT16(W(d0))));

BranchTo2_JmpTo45_DisplaySprite:
	DisplaySprite();
}

void loc_38FE8(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	SETW(d0, r16(a1 + objoff_32));
	if (W(d0) == 0) {
		/* loc_3901A: */
		w8(a0 + routine, r8(a0 + routine) + 2);
		DisplaySprite();
		return;
	}
	a2 = EXT16(W(d0)); /* a2=object */
	if (r8(a1 + id) != ObjID_Grabber) {
		/* loc_3900A: */
		w8(a2 + obj_control, 0);
		bset_mem(a2 + status, status_player_in_air);
		DeleteObject();
		return;
	}
	w16(a2 + x_pos, r16(a0 + x_pos));
	w16(a2 + y_pos, r16(a0 + y_pos));
	DisplaySprite();
}

void loc_39022(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (r8(a1 + id) != ObjID_Grabber) { /* compare to objA7 */
		DeleteObject();
		return;
	}
	DisplaySprite();
}

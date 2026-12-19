/*
 * Object 1C - Bridge stake in Emerald Hill Zone and Hill Top Zone, falling
 * oil in Oil Ocean Zone (static scenery chosen by subtype).
 * s2.asm: Obj1C (Sprite_111D4), Obj1C_Init, BranchTo_MarkObjGone.
 */
#include "s2.h"

/* FIX: htz_zipline_stake_radius - HTZ zipline stakes (Obj1C subtypes 4, 5) vanish when partly off-screen vertically */

/* Sprite_111D4: */
void Obj1C(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_111E2: Obj1C_Index */
	SETW(d1, r16(Obj1C_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj1C_Init(); break;
	case 2: MarkObjGone(); break; /* BranchTo_MarkObjGone */
	default: not_yet_fatal("Obj1C: routine outside Obj1C_Index");
	}
}

/* loc_112A4: */
void Obj1C_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d1, W(d0));
	SETW(d0, W(d0) << 3);
	a1 = Obj1C_InitData;
	a1 = a1 + EXT16(W(d0));
	w8(a0 + mapping_frame, r8(a1));
	w32(a0 + mappings, r32(a1));
	a1 += 4;
	w16(a0 + art_tile, r16(a1));
	a1 += 2;
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, r8(a1));
	a1 += 1;
	w8(a0 + priority, r8(a1));
	a1 += 1;
	a1 = Obj1C_Radii;
	if (fix.htz_zipline_stake_radius && (W(d1) == 4 || W(d1) == 5)) {
		/* Obj1C_Radii entries 4 and 5: these are the stakes that the
		 * ziplines are attached to in Hill Top Zone. Using 0 here is good
		 * for objects that are at most 32 pixels tall, but these are 40
		 * pixels tall, so they need to be explicitly set here. This fixes
		 * these objects disappearing when they're partially off-screen
		 * vertically. */
		SETB(d1, 80 / 2);
	} else {
		SETB(d1, r8(a1 + EXT16(W(d1))));
	}
	if (B(d1) != 0) { /* if the radius is zero, branch */
		w8(a0 + y_radius, B(d1));
		w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_explicit_height);
	}
	/* BranchTo_MarkObjGone: */
	MarkObjGone();
}

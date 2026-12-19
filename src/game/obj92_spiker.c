/*
 * Object 92 - Spiker (drill badnik) from HTZ; Object 93 - Drill thrown by
 * Spiker. s2.asm: Obj92 (Sprite_36F0E) .. loc_36FDC, Obj93 (Sprite_36FE6) ..
 * loc_37028, loc_3703E .. loc_37066.
 */
#include "s2.h"

/* ----------------------------------------------------------------------------
 * Object 92 - Spiker (drill badnik) from HTZ
 * ----------------------------------------------------------------------------
 * Sprite_36F0E: */
void Obj92(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj92_Index + EXT16(W(d0))));
	/* off_36F1C: Obj92_Index */
	switch (W(d0)) {
	case 0x0: Obj92_Init(); break;
	case 0x2: loc_36F3C(); break;
	case 0x4: loc_36F68(); break;
	case 0x6: loc_36F90(); break;
	default:  not_yet_fatal("Obj92: routine outside Obj92_Index");
	}
}

/* loc_36F24: */
void Obj92_Init(void)
{
	LoadSubObject();
	w8(a0 + objoff_2A, 0x40);
	w16(a0 + x_vel, 0x80);
	w8(a0 + status, r8(a0 + status) ^ (1 << status_npc_x_flip));
}

void loc_36F3C(void)
{
	if (!loc_3703E()) {
		w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
		if ((s8)r8(a0 + objoff_2A) < 0) {
			loc_36F5A();
			return;
		}
	}
	/* loc_36F48: */
	ObjectMove();
	a1 = Ani_obj92;
	AnimateSprite();
	MarkObjGone();
}

void loc_36F5A(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + objoff_2A, 0x10);
	MarkObjGone();
}

void loc_36F68(void)
{
	if (!loc_3703E()) {
		w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
		if ((s8)r8(a0 + objoff_2A) < 0) {
			loc_36F78();
			return;
		}
	}
	MarkObjGone();
}

void loc_36F78(void)
{
	w8(a0 + routine, r8(a0 + routine) - 2);
	w8(a0 + objoff_2A, 0x40);
	w16(a0 + x_vel, -r16(a0 + x_vel));
	w8(a0 + status, r8(a0 + status) ^ (1 << status_npc_x_flip));
	MarkObjGone();
}

void loc_36F90(void)
{
	SETB(d0, r8(a0 + objoff_2E));
	if (B(d0) == 8) {
		loc_36FA4();
		return;
	}
	SETB(d0, B(d0) - 1);
	w8(a0 + objoff_2E, B(d0));
	MarkObjGone();
}

void loc_36FA4(void)
{
	if (AllocateObjectAfterCurrent()) {
		w8(a0 + objoff_2B, 0xFF);
		w8(a1 + id, ObjID_SpikerDrill); /* load obj93 */
		w8(a1 + subtype, r8(a0 + subtype));
		w16(a1 + objoff_2C, (u16)a0);
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w8(a1 + mapping_frame, 4);
		w8(a0 + mapping_frame, 2);
		w8(a0 + anim, 1);
	}
	/* loc_36FDC: */
	w8(a0 + routine, r8(a0 + objoff_2F));
	MarkObjGone();
}

/* ----------------------------------------------------------------------------
 * Object 93 - Drill thrown by Spiker from HTZ
 * ----------------------------------------------------------------------------
 * Sprite_36FE6: */
void Obj93(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj93_Index + EXT16(W(d0))));
	/* off_36FF4: Obj93_Index */
	switch (W(d0)) {
	case 0x0: Obj93_Init(); break;
	case 0x2: loc_37028(); break;
	default:  not_yet_fatal("Obj93: routine outside Obj93_Index");
	}
}

/* loc_36FF8: */
void Obj93_Init(void)
{
	LoadSubObject();
	w8(a0 + render_flags, r8(a0 + render_flags) | (1 << render_flags_on_screen));
	w8(a0 + collision_flags, r8(a0 + collision_flags) | col_hurt);
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	SETB(d0, r8(a1 + render_flags));
	SETB(d0, B(d0) & 3);
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d0));
	d1 = 2;
	if (!(d0 & (1 << 1)))
		SETW(d1, -W(d1));
	w8(a0 + y_vel, B(d1));
}

void loc_37028(void)
{
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	w8(a0 + render_flags, r8(a0 + render_flags) ^ (1 << render_flags_x_flip));
	ObjectMove();
	MarkObjGone();
}

/* Is a player close enough to throw the drill at? Returns d0 != 0 (the
 * callers test it with bne). */
bool loc_3703E(void)
{
	if (r8(a0 + objoff_2B) != 0)
		goto loc_37062;
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen)))
		goto loc_37062;
	Obj_GetOrientationToPlayer();
	SETW(d2, W(d2) + 0x20);
	if (W(d2) >= 0x40)
		goto loc_37062;
	SETW(d3, W(d3) + 0x80);
	if (W(d3) < 0x100) {
		/* loc_37066: */
		w8(a0 + objoff_2F, r8(a0 + routine));
		w8(a0 + routine, 6);
		w8(a0 + objoff_2E, 0x10);
		d0 = 1;
		return true;
	}

loc_37062:
	d0 = 0;
	return false;
}

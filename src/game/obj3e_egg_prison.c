/*
 * Object 3E - Egg prison (the capsule at the end of a boss act).
 * s2.asm: Obj3E (Sprite_3F1E4), loc_3F212 .. loc_3F406.
 */
#include "s2.h"

/* ----------------------------------------------------------------------------
 * Object 3E - Egg prison
 * ----------------------------------------------------------------------------
 * Sprite_3F1E4: */
void Obj3E(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3F1F2: Obj3E_Index */
	SETW(d1, r16(Obj3E_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: loc_3F212(); break;
	case 0x02: loc_3F278(); break;
	case 0x04: loc_3F354(); break;
	case 0x06: loc_3F38E(); break;
	case 0x08: loc_3F3A8(); break;
	case 0x0A: loc_3F406(); break;
	default:   not_yet_fatal("Obj3E: routine outside Obj3E_Index");
	}
}

/* Init: the capsule body (a0 itself) and three more parts, from
 * Obj3E_ObjLoadData (byte_3F1FE). */
void loc_3F212(void)
{
	a1 = a0;
	a3 = a0 + objoff_38;
	a2 = Obj3E_ObjLoadData;
	d1 = 3;
	goto loc_3F228;

	do {
	/* loc_3F220: */
		if (!AllocateObject())
			continue;                              /* bne.s loc_3F272 */
		w16(a3, W(a1));
		a3 += 2;

	loc_3F228:
		w8(a1 + id, r8(a0 + id));                  /* load obj */
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + objoff_30, r16(a0 + y_pos));
		w32(a1 + mappings, Obj3E_MapUnc_3F436);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Capsule, 1, 0));
		w8(a1 + render_flags, 1 << render_flags_on_screen | 1 << render_flags_level_fg);
		d0 = 0;
		SETB(d0, r8(a2));
		a2 += 1;
		w16(a1 + y_pos, r16(a1 + y_pos) - W(d0));
		w16(a1 + objoff_30, r16(a1 + y_pos));
		w8(a1 + routine, r8(a2));
		a2 += 1;
		w8(a1 + width_pixels, r8(a2));
		a2 += 1;
		w8(a1 + priority, r8(a2));
		a2 += 1;
		w8(a1 + mapping_frame, r8(a2));
		a2 += 1;

	/* loc_3F272: */
	} while (dbf(&d1));
}

/* the capsule body */
void loc_3F278(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3F2AE + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: loc_3F2B4(); break;
	case 0x02: loc_3F2FC(); break;
	case 0x04: return_3F352(); break;
	default:   not_yet_fatal("loc_3F278: routine_secondary outside off_3F2AE");
	}
	SETW(d1, 0x2B);
	SETW(d2, 0x18);
	SETW(d3, 0x18);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	a1 = Ani_obj3E;
	AnimateSprite();
	MarkObjGone();
}

/* waiting for the button to be pressed */
void loc_3F2B4(void)
{
	a1 = EXT16(r16(a0 + objoff_38));                   /* a1=object */
	if (r16(a1 + objoff_32) == 0)
		return;
	a2 = EXT16(r16(a0 + objoff_3A));                   /* a2=object */
	if (AllocateObject()) {
		w8(a1 + id, ObjID_Explosion);              /* load obj */
		w8(a1 + routine, r8(a1 + routine) + 2);
		w16(a1 + x_pos, r16(a2 + x_pos));
		w16(a1 + y_pos, r16(a2 + y_pos));
	}
	w16(a2 + y_vel, (u16)-0x400);
	w16(a2 + x_vel, 0x800);
	w8(a2 + routine_secondary, r8(a2 + routine_secondary) + 2);
	w16(a0 + objoff_34, 0x1D);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
}

/* the lid has flown off: release the animals */
void loc_3F2FC(void)
{
	w16(a0 + objoff_34, r16(a0 + objoff_34) - 1);
	if ((s16)r16(a0 + objoff_34) >= 0)
		return;                                    /* bpl.s return_3F352 */
	w8(a0 + anim, 1);
	d6 = 7;
	SETW(d5, 0x9A);
	d4 = (u32)-0x1C;

	do {
		if (!AllocateObject())
			break;
		w8(a1 + id, ObjID_Animal);                 /* load obj */
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + x_pos, r16(a1 + x_pos) + W(d4));
		w8(a1 + objoff_38, 1);
		SETW(d4, W(d4) + 7);
		w16(a1 + objoff_36, W(d5));
		SETW(d5, W(d5) - 8);
	} while (dbf(&d6));

	a2 = EXT16(r16(a0 + objoff_3C));                   /* a2=object */
	w16(a2 + anim_frame_duration, 0xB4);
	w8(a2 + routine_secondary, r8(a2 + routine_secondary) + 2);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
}

void return_3F352(void)
{
}

/* the button */
void loc_3F354(void)
{
	SETW(d1, 0x1B);
	SETW(d2, 8);
	SETW(d3, 8);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	w16(a0 + y_pos, r16(a0 + objoff_30));
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) != 0) {
		w16(a0 + y_pos, r16(a0 + y_pos) + 8);
		w8(Update_HUD_timer, 0);
		w16(a0 + objoff_32, 1);
	}
	MarkObjGone();
}

/* the lid */
void loc_3F38E(void)
{
	if (r8(a0 + routine_secondary) != 0) {
		if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
			DeleteObject();                    /* JmpTo66_DeleteObject */
			return;
		}
		ObjectMoveAndFall();
	}
	MarkObjGone();
}

/* the lock: keeps spawning animals for a while */
void loc_3F3A8(void)
{
	if (r8(a0 + routine_secondary) == 0)
		return;
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 7);
	if (B(d0) != 0)
		goto loc_3F3F4;
	if (!AllocateObject())
		goto loc_3F3F4;
	w8(a1 + id, ObjID_Animal);                         /* load obj */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	RandomNumber();
	SETW(d0, W(d0) & 0x1F);
	SETW(d0, W(d0) - 6);
	if ((s16)W(d1) < 0)
		SETW(d0, -W(d0));
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0));
	w8(a1 + objoff_38, 1);
	w16(a1 + objoff_36, 0xC);

loc_3F3F4:
	w16(a0 + anim_frame_duration, r16(a0 + anim_frame_duration) - 1);
	if (r16(a0 + anim_frame_duration) != 0)
		return;
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + anim_frame_duration, 0xB4);
}

/* wait for every animal to leave, then end the act */
void loc_3F406(void)
{
	d0 = (Dynamic_Object_RAM_End - Dynamic_Object_RAM) / object_size - 1;
	d1 = ObjID_Animal;
	a1 = Dynamic_Object_RAM;

	do {
		if (r8(a1 + id) == B(d1))
			return;
		a1 += next_object;                         /* a1=object */
	} while (dbf(&d0));

	Load_EndOfAct();
	DeleteObject();
}

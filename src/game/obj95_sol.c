/*
 * Object 95 - Sol (fireball-throwing orbit badnik) from HTZ.
 * s2.asm: Obj95 (Sprite_370FE) .. loc_372B8.
 */
#include "s2.h"

/* Sprite_370FE: */
void Obj95(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj95_Index + EXT16(W(d0))));
	/* off_3710C: Obj95_Index */
	switch (W(d0)) {
	case 0x0: Obj95_Init(); break;
	case 0x2: Obj95_WaitForPlayer(); break;
	case 0x4: loc_37224(); break;
	case 0x6: Obj95_FireballUpdate(); break;
	case 0x8: loc_372B8(); break;
	default:  not_yet_fatal("Obj95: routine outside Obj95_Index");
	}
}

/* loc_37116: */
void Obj95_Init(void)
{
	w32(a0 + mappings, Obj95_MapUnc_372E6);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | (1 << render_flags_level_fg));
	w8(a0 + priority, 4);
	w8(a0 + collision_flags, col_16x16);
	w8(a0 + width_pixels, 24 / 2);
	w16(a0 + x_vel, (u16)-0x40);
	d2 = 0;
	a2 = a0 + objoff_37;
	a3 = a2;
	a2 += 1;
	d1 = 3;

	/* loc_37152: Obj95_NextFireball: */
	do {
		if (!AllocateObjectAfterCurrent())
			break; /* loc_371AE */
		w8(a3, r8(a3) + 1);
		/* (object_size = $40) */
		SETW(d5, (u16)a1);
		SETW(d5, W(d5) - (u16)MainCharacter);
		SETW(d5, W(d5) >> object_size_bits);
		SETW(d5, W(d5) & 0x7F);
		w8(a2, B(d5));
		a2 += 1;
		w8(a1 + id, r8(a0 + id)); /* load obj95 */
		w8(a1 + routine, 6);
		w32(a1 + mappings, r32(a0 + mappings));
		w16(a1 + art_tile, r16(a0 + art_tile));
		w8(a1 + render_flags, r8(a1 + render_flags) | (1 << render_flags_level_fg));
		w8(a1 + priority, 4);
		w8(a1 + width_pixels, 16 / 2);
		w8(a1 + mapping_frame, 3);
		w8(a1 + collision_flags, col_8x8 | col_hurt);
		w8(a1 + angle, B(d2));
		SETB(d2, B(d2) + 0x40);
		w32(a1 + objoff_3C, a0);
	} while (dbf(&d1));

	/* loc_371AE: */
	d0 = 1;
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		SETW(d0, -W(d0));
	/* loc_371BA: */
	w8(a0 + objoff_36, B(d0));
	w8(a0 + routine, r8(a0 + subtype));
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + x_vel, (u16)-0x40);
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		w16(a0 + x_vel, -r16(a0 + x_vel));
	/* return_371DA: */
}

/* loc_371DC: */
void Obj95_WaitForPlayer(void)
{
	bool borrow;

	SETW(d0, r16(MainCharacter + x_pos));
	borrow = W(d0) < r16(a0 + x_pos);
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if (borrow)
		SETW(d0, -W(d0));
	/* loc_371E8: */
	if (W(d0) >= 0xA0)
		goto loc_3720C;
	SETW(d0, r16(MainCharacter + y_pos));
	borrow = W(d0) < r16(a0 + y_pos);
	SETW(d0, W(d0) - r16(a0 + y_pos));
	if (borrow)
		SETW(d0, -W(d0));
	/* loc_371FA: */
	if (W(d0) >= 0x50)
		goto loc_3720C;
	if (r16(Debug_placement_mode) != 0)
		goto loc_3720C;
	w8(a0 + anim, 1);

loc_3720C:
	ObjectMove();
	a1 = Ani_obj95_a;
	AnimateSprite();
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) & 3);
	MarkObjGone();
}

void loc_37224(void)
{
	ObjectMove();
	a1 = Ani_obj95_b;
	AnimateSprite();
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) & 3);
	MarkObjGone();
}

/* loc_3723C: */
void Obj95_FireballUpdate(void)
{
	a1 = Ani_obj95_b;
	AnimateSprite();
	a1 = r32(a0 + objoff_3C); /* a1=object */
	if (r8(a1 + id) != ObjID_Sol) { /* check if parent object is still alive */
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	if (r8(a1 + mapping_frame) != 2) {
		Obj95_FireballOrbit();
		return;
	}
	if (r8(a0 + angle) != 0x40) {
		Obj95_FireballOrbit();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + anim, 0);
	w8(a1 + objoff_37, r8(a1 + objoff_37) - 1);
	if (r8(a1 + objoff_37) == 0)
		w8(a1 + routine, r8(a1 + routine) + 2);
	/* loc_37278: */
	w16(a0 + x_vel, (u16)-0x200);
	if (r8(a1 + status) & (1 << status_npc_x_flip))
		w16(a0 + x_vel, -r16(a0 + x_vel));
	DisplaySprite(); /* JmpTo45_DisplaySprite */
}

/* loc_3728E: */
void Obj95_FireballOrbit(void)
{
	SETB(d0, r8(a0 + angle));
	CalcSine();
	SETW(d1, (u16)((s16)W(d1) >> 4));
	SETW(d1, W(d1) + r16(a1 + x_pos));
	w16(a0 + x_pos, W(d1));
	SETW(d0, (u16)((s16)W(d0) >> 4));
	SETW(d0, W(d0) + r16(a1 + y_pos));
	w16(a0 + y_pos, W(d0));
	SETB(d0, r8(a1 + objoff_36));
	w8(a0 + angle, r8(a0 + angle) + B(d0));
	DisplaySprite();
}

void loc_372B8(void)
{
	ObjectMove();
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	a1 = Ani_obj95_b;
	AnimateSprite();
	DisplaySprite();
}

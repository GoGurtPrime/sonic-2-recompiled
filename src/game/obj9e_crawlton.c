/*
 * Object 9E - Crawlton (snake badnik) from MCZ.
 * s2.asm: Obj9E (Sprite_37E16) .. loc_37F74.
 */
#include "s2.h"

/* Sprite_37E16: */
void Obj9E(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + objoff_3B));
	SETW(d1, r16(Obj9E_Index + EXT16(W(d0))));
	/* off_37E24: Obj9E_Index */
	switch (W(d0)) {
	case 0x0: Obj9E_Init(); break;
	case 0x2: loc_37E42(); break;
	case 0x4: loc_37E98(); break;
	case 0x6: loc_37EB6(); break;
	case 0x8: loc_37ED4(); break;
	case 0xA: loc_37EFC(); break;
	default: not_yet_fatal("Obj9E: objoff_3B outside Obj9E_Index");
	}
}

/* loc_37E30: */
void Obj9E_Init(void)
{
	LoadSubObject();
	w8(a0 + y_radius, 256 / 2);
	w8(a0 + objoff_3B, r8(a0 + objoff_3B) + 2);
	loc_37F74();
}

void loc_37E42(void)
{
	Obj_GetOrientationToPlayer();
	SETW(d4, W(d2));
	SETW(d5, W(d3));
	SETW(d2, W(d2) + 0x80);
	if (W(d2) < 0x100) {
		SETW(d3, W(d3) + 0x80);
		if (W(d3) < 0x100) {
			loc_37E62();
			return;
		}
	}
	/* + */
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_37E62(void)
{
	w8(a0 + objoff_3B, r8(a0 + objoff_3B) + 2);
	w8(a0 + objoff_3A, 0x10);
	w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_x_flip));
	if (W(d0) != 0)
		w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
	/* + */
	SETW(d4, -W(d4));
	SETW(d4, W(d4) << 3);
	SETW(d4, W(d4) & 0xFF00);
	w16(a0 + x_vel, W(d4));
	SETW(d5, -W(d5));
	SETW(d5, W(d5) << 3);
	SETW(d5, W(d5) & 0xFF00);
	w16(a0 + y_vel, W(d5));
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_37E98(void)
{
	w8(a0 + objoff_3A, r8(a0 + objoff_3A) - 1);
	if ((s8)r8(a0 + objoff_3A) >= 0) {
		MarkObjGone(); /* JmpTo39_MarkObjGone */
		return;
	}
	/* + */
	w8(a0 + objoff_3B, r8(a0 + objoff_3B) + 2);
	w8(a0 + objoff_39, 8);
	w8(a0 + objoff_3A, 0x1C);
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_37EB6(void)
{
	w8(a0 + objoff_3A, r8(a0 + objoff_3A) - 1);
	if (r8(a0 + objoff_3A) != 0) {
		ObjectMove(); /* JmpTo26_ObjectMove */
		MarkObjGone(); /* JmpTo39_MarkObjGone */
		return;
	}
	/* + */
	w8(a0 + objoff_3B, r8(a0 + objoff_39));
	w8(a0 + objoff_3A, 0x20);
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_37ED4(void)
{
	w8(a0 + objoff_3A, r8(a0 + objoff_3A) - 1);
	if (r8(a0 + objoff_3A) != 0) {
		MarkObjGone(); /* JmpTo39_MarkObjGone */
		return;
	}
	/* + */
	w8(a0 + objoff_3B, 6);
	w8(a0 + objoff_39, 2);
	w8(a0 + objoff_3A, 0x1C);
	w16(a0 + x_vel, (u16)-r16(a0 + x_vel));
	w16(a0 + y_vel, (u16)-r16(a0 + y_vel));
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_37EFC(void)
{
	a1 = EXT16(r16(a0 + parent)); /* a1=object */
	if (r8(a1 + id) != ObjID_Crawlton) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_x_flip));
	if (r8(a1 + render_flags) & (1 << render_flags_x_flip))
		w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
	/* + */
	w8(a0 + objoff_14, 0x80);
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	if (r8(a1 + objoff_3B) != 6)
		goto loc_37F6C;
	SETW(d2, r16(a1 + x_vel));
	SETW(d2, (u16)((s16)W(d2) >> 8));
	SETW(d3, r16(a1 + y_vel));
	SETW(d3, (u16)((s16)W(d3) >> 8));
	a2 = a0 + subspr_data;
	SETB(d0, r8(a1 + objoff_3A));
	d1 = 0x18;

	d6 = 6;
	do {
		SETW(d4, r16(a2)); /* sub?_x_pos */
		SETW(d5, r16(a2 + 2)); /* sub?_y_pos */
		if (B(d0) < B(d1)) {
			SETW(d4, W(d4) + W(d2));
			SETW(d5, W(d5) + W(d3));
		}
		/* + */
		w16(a2, W(d4)); /* sub?_x_pos */
		a2 += 2;
		w16(a2, W(d5)); /* sub?_y_pos */
		a2 += 2;
		{
			bool borrow = B(d1) < 4;
			SETB(d1, B(d1) - 4);
			if (borrow)
				goto loc_37F6C;
		}
		a2 += next_subspr - 4;
	} while (dbf(&d6));

loc_37F6C:
	SETW(d0, object_display_list_size * 5);
	DisplaySprite3(); /* JmpTo5_DisplaySprite3 */
}

void loc_37F74(void)
{
	if (!AllocateObject()) /* JmpTo19_AllocateObject */
		return;
	w8(a1 + id, ObjID_Crawlton); /* load obj9E */
	w8(a1 + render_flags, r8(a0 + render_flags));
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_multi_sprite);
	w32(a1 + mappings, r32(a0 + mappings));
	w16(a1 + art_tile, r16(a0 + art_tile));
	w8(a1 + objoff_3B, 0xA);
	w8(a1 + mainspr_mapframe, 0);
	w8(a1 + mainspr_width, 256 / 2);
	w8(a1 + mainspr_childsprites, 7);
	w16(a1 + parent, (u16)a0);
	SETW(d2, r16(a0 + x_pos));
	w16(a1 + x_pos, W(d2));
	SETW(d3, r16(a0 + y_pos));
	w16(a1 + y_pos, W(d3));
	w8(a1 + objoff_14, 0x80);
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_explicit_height);
	a2 = a1 + subspr_data;

	d6 = 6;
	do {
		w16(a2, W(d2)); /* sub?_x_pos */
		a2 += 2;
		w16(a2, W(d3)); /* sub?_y_pos */
		a2 += 2;
		w16(a2, 2); /* sub?_mapframe */
		a2 += 2;
		SETW(d1, W(d1) + 0x10);
	} while (dbf(&d6));
	/* + */
}

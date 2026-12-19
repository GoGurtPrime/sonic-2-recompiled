/*
 * Object 11 - Bridge in Emerald Hill Zone and Hidden Palace Zone.
 * s2.asm: Obj11 (Sprite_F66C), Obj11_Init, Obj11_MakeBdgSegment, Obj11_EHZ,
 * Obj11_Unload, Obj11_Display, Obj11_HPZ, sub_F872, sub_F912, Obj11_Depress.
 *
 * Obj11_child1 = objoff_30 ; pointer to first set of bridge segments
 * Obj11_child2 = objoff_34 ; pointer to second set of bridge segments, if applicable
 */
#include "s2.h"

#define SWAP(r) ((r) << 16 | (r) >> 16)

/* Sprite_F66C: */
void Obj11(void)
{
	if (r8(a0 + render_flags) & (1 << render_flags_multi_sprite)) { /* is this a child sprite object? */
		/* child sprite objects only need to be drawn */
		SETW(d0, object_display_list_size * 3);
		DisplaySprite3();
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_F68C: Obj11_Index */
	SETW(d1, r16(Obj11_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj11_Init(); break;
	case 2: Obj11_EHZ(); break;
	case 4: Obj11_Display(); break;
	case 6: Obj11_HPZ(); break;
	default: not_yet_fatal("Obj11: routine outside Obj11_Index");
	}
}

/* loc_F694: Obj11_Main: */
void Obj11_Init(void)
{
	bool bls;

	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj11_MapUnc_FC70);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_EHZ_Bridge, 2, 0));
	w8(a0 + priority, 3);
	if (r8(Current_Zone) == hidden_palace_zone) { /* is this an HPZ bridge? */
		w8(a0 + routine, r8(a0 + routine) + 4);
		w32(a0 + mappings, Obj11_MapUnc_FC28);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HPZ_Bridge, 3, 0));
	}
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 256 / 2);
	SETW(d2, r16(a0 + y_pos));
	w16(a0 + objoff_3C, W(d2));
	SETW(d3, r16(a0 + x_pos));
	a2 = a0 + subtype; /* copy bridge subtype to a2 */
	d1 = 0;
	SETB(d1, r8(a2)); /* d1 = subtype */
	SETW(d0, W(d1));
	SETW(d0, W(d0) >> 1);
	SETW(d0, W(d0) << 4); /* (d0 div 2) * 16 */
	SETW(d3, W(d3) - W(d0)); /* x position of left half */
	d1 = SWAP(d1); /* store subtype in high word for later */
	SETW(d1, 8);
	Obj11_MakeBdgSegment();
	SETW(d0, r16(a1 + sub6_x_pos));
	SETW(d0, W(d0) - 8);
	w16(a1 + x_pos, W(d0)); /* center of first subsprite object */
	w32(a0 + Obj11_child1, a1); /* pointer to first subsprite object */
	d1 = SWAP(d1); /* retrieve subtype */
	bls = W(d1) <= 8;
	SETW(d1, W(d1) - 8);
	if (!bls) { /* branch, if subtype <= 8 (bridge has no more than 8 logs) */
		/* else, create a second subsprite object for the rest of the bridge */
		SETW(d4, W(d1));
		Obj11_MakeBdgSegment();
		w32(a0 + Obj11_child2, a1); /* pointer to second subsprite object */
		SETW(d0, W(d4));
		SETW(d0, W(d0) + W(d0));
		SETW(d0, W(d0) + W(d4)); /* d0*3 */
		SETW(d0, r16(a1 + sub2_x_pos + EXT16(W(d0))));
		SETW(d0, W(d0) - 8);
		w16(a1 + x_pos, W(d0)); /* center of second subsprite object */
	}
	Obj11_EHZ();
}

/* sub_F728: */
void Obj11_MakeBdgSegment(void)
{
	if (!AllocateObjectAfterCurrent())
		return;
	w8(a1 + id, r8(a0 + id)); /* load obj11 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w32(a1 + mappings, r32(a0 + mappings));
	w16(a1 + art_tile, r16(a0 + art_tile));
	w8(a1 + render_flags, r8(a0 + render_flags));
	w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_multi_sprite);
	w8(a1 + mainspr_width, 128 / 2);
	w8(a1 + mainspr_childsprites, B(d1));
	SETB(d1, B(d1) - 1);
	a2 = a1 + subspr_data; /* starting address for subsprite data */
	do {
		w16(a2, W(d3)); a2 += 2; /* sub?_x_pos */
		w16(a2, W(d2)); a2 += 2; /* sub?_y_pos */
		w16(a2, 0); a2 += 2;     /* sub?_mapframe */
		SETW(d3, W(d3) + 0x10);  /* width of a log, x_pos for next log */
	} while (dbf(&d1)); /* repeat for d1 logs */
}

/* The player-standing bookkeeping shared by Obj11_EHZ and Obj11_HPZ, up to
 * the call to Obj11_Depress. Returns true when Obj11_Depress is to be skipped
 * (beq.s loc_F7BC / loc_F852). */
static bool Obj11_StandingCheck(void)
{
	bool borrow;

	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0) {
		if (r8(a0 + objoff_3E) == 0)
			return true;
		w8(a0 + objoff_3E, r8(a0 + objoff_3E) - 4);
		return false;
	}
	SETB(d0, B(d0) & p2_standing);
	if (B(d0) != 0) {
		SETB(d0, r8(a0 + objoff_3F));
		borrow = B(d0) < r8(a0 + objoff_3B);
		SETB(d0, B(d0) - r8(a0 + objoff_3B));
		if (B(d0) != 0) {
			if (borrow)
				w8(a0 + objoff_3F, r8(a0 + objoff_3F) + 1);
			else
				w8(a0 + objoff_3F, r8(a0 + objoff_3F) - 1);
		}
	}
	if (r8(a0 + objoff_3E) != 0x40)
		w8(a0 + objoff_3E, r8(a0 + objoff_3E) + 4);
	return false;
}

/* loc_F77A: Obj11_Action: */
void Obj11_EHZ(void)
{
	if (!Obj11_StandingCheck())
		/* loc_F7B8: */
		Obj11_Depress();

	/* loc_F7BC: */
	d1 = 0;
	SETB(d1, r8(a0 + subtype));
	SETW(d1, W(d1) << 3);
	SETW(d2, W(d1));
	SETW(d1, W(d1) + 8);
	SETW(d2, W(d2) + W(d2));
	d3 = 8;
	SETW(d4, r16(a0 + x_pos));
	sub_F872();
	Obj11_Unload();
}

/* loc_F7D4: */
void Obj11_Unload(void)
{
	/* this is essentially MarkObjGone, except we need to delete our subsprite objects as well */
	if (r16(Two_player_mode) != 0) /* is it two player mode? */
		return;
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= 0x280)
		return;
	/* delete first subsprite object */
	a1 = r32(a0 + Obj11_child1); /* a1=object */
	DeleteObject2();
	if (r8(a0 + subtype) > 8) { /* if bridge has more than 8 logs, delete second subsprite object */
		a1 = r32(a0 + Obj11_child2); /* a1=object */
		DeleteObject2();
	}
	DeleteObject();
}

/* loc_F80C: BranchTo_DisplaySprite: */
void Obj11_Display(void)
{
	DisplaySprite();
}

/* loc_F810: Obj11_Action_HPZ: */
void Obj11_HPZ(void)
{
	if (!Obj11_StandingCheck())
		/* loc_F84E: */
		Obj11_Depress();

	/* loc_F852: */
	d1 = 0;
	SETB(d1, r8(a0 + subtype));
	SETW(d1, W(d1) << 3);
	SETW(d2, W(d1));
	SETW(d1, W(d1) + 8);
	SETW(d2, W(d2) + W(d2));
	d3 = 8;
	SETW(d4, r16(a0 + x_pos));
	sub_F872();
	sub_F912();
	Obj11_Unload();
}

/* The part of sub_F872 after its `bsr.s +`, for one character (a1). */
static void sub_F872_Character(void)
{
	u16 saved_d1;

	if (!(r8(a0 + status) & (1 << (d6 & 7))))
		goto loc_F8F0;
	if (r8(a1 + status) & (1 << status_player_in_air))
		goto detach;
	d0 = 0;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0)
		goto detach;
	if (W(d0) < W(d2))
		goto on_bridge;
detach:
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a0 + status, r8(a0 + status) & ~(1 << (d6 & 7)));
	d4 = 0;
	return;

on_bridge:
	SETW(d0, W(d0) >> 4);
	w8(a0 + EXT16(W(d5)), B(d0));
	a2 = r32(a0 + Obj11_child1);
	if (W(d0) >= 8) {
		a2 = r32(a0 + Obj11_child2); /* a2=object */
		SETW(d0, W(d0) - 8);
	}
	SETW(d0, W(d0) + W(d0));
	SETW(d1, W(d0));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d1));
	SETW(d0, r16(a2 + sub2_y_pos + EXT16(W(d0))));
	SETW(d0, W(d0) - 8);
	d1 = 0;
	SETB(d1, r8(a1 + y_radius));
	SETW(d0, W(d0) - W(d1));
	w16(a1 + y_pos, W(d0));
	d4 = 0;
	return;

loc_F8F0:
	saved_d1 = W(d1);
	PlatformObject11_cont();
	SETW(d1, saved_d1);
	if (!(r8(a0 + status) & (1 << (d6 & 7))))
		return;
	d0 = 0;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + W(d1));
	SETW(d0, W(d0) >> 4);
	w8(a0 + EXT16(W(d5)), B(d0));
}

void sub_F872(void)
{
	u32 s1, s2, s3, s4;

	a1 = Sidekick; /* a1=character */
	d6 = p2_standing_bit;
	d5 = objoff_3B;
	s1 = d1; s2 = d2; s3 = d3; s4 = d4;
	sub_F872_Character();
	d1 = s1; d2 = s2; d3 = s3; d4 = s4;
	a1 = MainCharacter; /* a1=character */
	SETB(d6, B(d6) - (p2_standing_bit - p1_standing_bit));
	d5 = objoff_3F;
	sub_F872_Character();
}

void sub_F912(void)
{
	d0 = 0;
	if (r16(MainCharacter + x_vel) == 0) {
		SETB(d0, r8(Vint_runcount + 3));
		SETW(d0, W(d0) & 0x1C);
		SETW(d0, W(d0) >> 1);
	}
	d2 = 0;
	SETB(d2, r8(byte_F950 + 1 + EXT16(W(d0))));
	d2 = SWAP(d2);
	SETB(d2, r8(byte_F950 + EXT16(W(d0))));
	d0 = 0;
	if (r16(Sidekick + x_vel) == 0) {
		SETB(d0, r8(Vint_runcount + 3));
		SETW(d0, W(d0) & 0x1C);
		SETW(d0, W(d0) >> 1);
	}
	d6 = 0;
	SETB(d6, r8(byte_F950 + 1 + EXT16(W(d0))));
	d6 = SWAP(d6);
	SETB(d6, r8(byte_F950 + EXT16(W(d0))));

	d3 = (u32)-2;
	d4 = (u32)-2;
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & p1_standing);
	if (B(d0) != 0)
		SETB(d3, r8(a0 + objoff_3F));
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & p2_standing);
	if (B(d0) != 0)
		SETB(d4, r8(a0 + objoff_3B));
	a1 = r32(a0 + Obj11_child1);
	a2 = a1 + sub9_mapframe + next_subspr;
	a1 = a1 + sub2_mapframe;
	d1 = 0;
	SETB(d1, r8(a0 + subtype));
	SETB(d1, B(d1) - 1);
	d5 = 0;

	do {
		d0 = 0;
		SETW(d3, W(d3) - 1);
		if (B(d5) == B(d3))
			SETW(d0, W(d2));
		SETW(d3, W(d3) + 2);
		if (B(d5) == B(d3))
			SETW(d0, W(d2));
		SETW(d3, W(d3) - 1);
		SETW(d4, W(d4) - 1);
		if (B(d5) == B(d4))
			SETW(d0, W(d6));
		SETW(d4, W(d4) + 2);
		if (B(d5) == B(d4))
			SETW(d0, W(d6));
		SETW(d4, W(d4) - 1);
		if (B(d5) == B(d3)) {
			d2 = SWAP(d2);
			SETW(d0, W(d2));
			d2 = SWAP(d2);
		}
		if (B(d5) == B(d4)) {
			d6 = SWAP(d6);
			SETW(d0, W(d6));
			d6 = SWAP(d6);
		}
		w8(a1, B(d0));
		SETW(d5, W(d5) + 1);
		a1 += 6;
		if (a1 == EXT16(W(a2))) {
			a1 = r32(a0 + Obj11_child2); /* a1=object */
			a1 = a1 + sub2_mapframe;
		}
	} while (dbf(&d1));
}

/* subroutine to make the bridge push down where Sonic or Tails walks over
 * loc_F9E8: */
void Obj11_Depress(void)
{
	bool borrow;

	SETB(d0, r8(a0 + objoff_3E));
	CalcSine();
	SETW(d4, W(d0));
	a4 = byte_FB28;
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) << 4);
	d3 = 0;
	SETB(d3, r8(a0 + objoff_3F));
	SETW(d2, W(d3));
	SETW(d3, W(d3) + W(d0));
	d5 = 0;
	a5 = Obj11_DepressionOffsets - 0x80;
	SETB(d5, r8(a5 + EXT16(W(d3))));
	SETW(d3, W(d3) & 0xF);
	SETW(d3, W(d3) << 4);
	a3 = a4 + EXT16(W(d3));
	a1 = r32(a0 + Obj11_child1);
	a2 = a1 + sub9_y_pos + next_subspr;
	a1 = a1 + sub2_y_pos;

	do {
		d0 = 0;
		SETB(d0, r8(a3));
		a3 += 1;
		SETW(d0, W(d0) + 1);
		d0 = (u32)W(d0) * (u32)W(d5);
		d0 = (u32)W(d0) * (u32)W(d4);
		d0 = SWAP(d0);
		SETW(d0, W(d0) + r16(a0 + objoff_3C));
		w16(a1, W(d0));
		a1 += 6;
		if (a1 == EXT16(W(a2))) {
			a1 = r32(a0 + Obj11_child2); /* a1=object */
			a1 = a1 + sub2_y_pos;
		}
	} while (dbf(&d2));

	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	d3 = 0;
	SETB(d3, r8(a0 + objoff_3F));
	SETB(d3, B(d3) + 1);
	SETB(d3, B(d3) - B(d0));
	SETB(d3, -B(d3));
	if ((s8)B(d3) < 0)
		return;
	SETW(d2, W(d3));
	SETW(d3, W(d3) << 4);
	a3 = a4 + EXT16(W(d3));
	a3 += EXT16(W(d2));
	borrow = W(d2) < 1;
	SETW(d2, W(d2) - 1);
	if (borrow)
		return;

	do {
		d0 = 0;
		a3 -= 1;
		SETB(d0, r8(a3));
		SETW(d0, W(d0) + 1);
		d0 = (u32)W(d0) * (u32)W(d5);
		d0 = (u32)W(d0) * (u32)W(d4);
		d0 = SWAP(d0);
		SETW(d0, W(d0) + r16(a0 + objoff_3C));
		w16(a1, W(d0));
		a1 += 6;
		if (a1 == EXT16(W(a2))) {
			a1 = r32(a0 + Obj11_child2); /* a1=object */
			a1 = a1 + sub2_y_pos;
		}
	} while (dbf(&d2));
}

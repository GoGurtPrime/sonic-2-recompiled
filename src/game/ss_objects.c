/*
 * Special stage objects that sit on the track or over the picture:
 * bombs, rings, the ring spill, the messages and the emerald.
 * s2.asm: Obj61 .. SSClearObjs (Obj61, Obj60, Obj61_TestCollision,
 * loc_3512A .. loc_3539E, Obj5B, SSRainbowPaletteColors, Obj5A and its
 * Obj5A_* routines, loc_35F76, Obj59, SSClearObjs).
 *
 * FIX: ss_object_anim_choppy - Special stage bombs, rings and the emerald animate choppily as they approach
 * FIX: ss_message_priority - Special stage messages set a priority that multi-sprite objects cannot use, so they display on the wrong layer
 * FIX: ss_rings_to_go_bcd - The "rings to go" counter breaks when more than 100 rings are needed
 * FIX: ss_clear_objs_overrun - SSClearObjs clears 4 bytes past the end of the sprite table
 */
#include "s2.h"

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)
/* muls.w src,dn */
#define MULS(dn, src) ((dn) = (u32)((s32)(s16)W(dn) * (s32)(s16)(src)))
/* asr.l #8,dn */
#define ASRL8(dn) ((dn) = (u32)((s32)(dn) >> 8))

static bool btst(u32 address, int bit)
{
	return (r8(address) >> bit) & 1;
}

static void bset(u32 address, int bit)
{
	w8(address, r8(address) | (1 << bit));
}

bool Obj61_TestCollision(void);
bool loc_350E2(void);
bool loc_3512A(void);

/* ===========================================================================
 * ----------------------------------------------------------------------------
 * Object 61 - Bombs from Special Stage
 * ----------------------------------------------------------------------------
 * Sprite_34EB0: */
void Obj61(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj61_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj61_Init(); return;
	case 2: loc_34F06(); return;
	case 4: loc_3533A(); return;
	case 6: loc_34F6A(); return;
	default: not_yet_fatal("Obj61: bad routine"); return;
	}
}

/* loc_34EC6: */
void Obj61_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + x_pos, 0x7F);
	w16(a0 + y_pos, 0x58);
	w32(a0 + mappings, Obj61_MapUnc_36508);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialBomb, 1, 0));
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 3);
	w8(a0 + collision_flags, col_24x40);
	w8(SS_unk_DB4D, 0xFF);
	if ((s8)r8(a0 + angle) >= 0)
		loc_3529C();
	loc_34F06();
}

void loc_34F06(void)
{
	if (loc_3512A())
		return;
	loc_351A0();
	a1 = Ani_obj61;
	loc_3539E();
	if (!btst(a0 + render_flags, render_flags_on_screen))
		return; /* return_34F26 */
	loc_34F28();
	DisplaySprite();
}

void loc_34F28(void)
{
	SETW(d6, 8);
	if (!Obj61_TestCollision())
		return;
	w8(a1 + collision_property, 1);
	SETW(d0, SndID_SlowSmash);
	PlaySound2();
	w8(a0 + routine, 6);
	w8(a0 + anim_frame, 0);
	w8(a0 + anim_frame_duration, 0);
	d0 = r32(a0 + objoff_34);
	if (d0 == 0)
		return;
	w32(a0 + objoff_34, 0);
	a1 = d0; /* a1=object */
	w8(a1 + objoff_2A, 0xFF);
	/* return_34F68: */
}

void loc_34F6A(void)
{
	w8(a0 + anim, 0xA);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialExplosion, 2, 0));
	loc_34F90();
	if (loc_3512A())
		return;
	loc_351A0();
	a1 = Ani_obj61;
	AnimateSprite();
	DisplaySprite();
}

void loc_34F90(void)
{
	if (r16(a0 + objoff_30) >= 4)
		return;
	w8(a0 + priority, 1);
	/* return_34F9E: */
}

/* ===========================================================================
 * ----------------------------------------------------------------------------
 * Object 60 - Rings from Special Stage
 * ----------------------------------------------------------------------------
 * Sprite_34FA0: */
void Obj60(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj60_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj60_Init(); return;
	case 2: loc_34FF0(); return;
	case 4: loc_3533A(); return;
	case 6: loc_35010(); return;
	default: not_yet_fatal("Obj60: bad routine"); return;
	}
}

/* loc_34FB6: */
void Obj60_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + x_pos, 0x7F);
	w16(a0 + y_pos, 0x58);
	w32(a0 + mappings, Obj5A_Obj5B_Obj60_MapUnc_3632A);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialRings, 3, 0));
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 3);
	w8(a0 + collision_flags, col_40x40);
	if ((s8)r8(a0 + angle) >= 0)
		loc_3529C();
	loc_34FF0();
}

void loc_34FF0(void)
{
	if (loc_3512A())
		return;
	loc_351A0();
	loc_35036();
	a1 = Ani_obj5B_obj60;
	loc_3539E();
	if (btst(a0 + render_flags, render_flags_on_screen))
		DisplaySprite();
}

void loc_35010(void)
{
	w8(a0 + anim, 0xA);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialStars, 2, 0));
	loc_34F90();
	if (loc_3512A())
		return;
	loc_351A0();
	a1 = Ani_obj5B_obj60;
	AnimateSprite();
	DisplaySprite();
}

void loc_35036(void)
{
	SETW(d6, 0xA);
	if (!Obj61_TestCollision())
		return;
	if (a1 == MainCharacter) {
		w16(Ring_count, r16(Ring_count) + 1);
	} else {
		/* loc_3504E: */
		w16(Ring_count_2P, r16(Ring_count_2P) + 1);
	}

	/* loc_35052: */
	w8(a1 + ss_rings_units, r8(a1 + ss_rings_units) + 1);
	if ((s8)r8(a1 + ss_rings_units) >= 0xA) {
		w8(a1 + ss_rings_tens, r8(a1 + ss_rings_tens) + 1);
		w8(a1 + ss_rings_units, 0);
		if ((s8)r8(a1 + ss_rings_tens) >= 0xA) {
			w8(a1 + ss_rings_hundreds, r8(a1 + ss_rings_hundreds) + 1);
			w8(a1 + ss_rings_tens, 0);
		}
	}

	/* loc_3507A: */
	w8(a0 + routine, 6);
	d0 = r32(a0 + objoff_34);
	if (d0 != 0) {
		w32(a0 + objoff_34, 0);
		a1 = d0; /* a1=object */
		w8(a1 + objoff_2A, 0xFF);
	}

	/* loc_35094: */
	SETW(d0, SndID_Ring);
	PlaySound2();
	/* return_3509E: */
}

/* ===========================================================================
 * loc_350A0:
 * Returns true (carry set) when a player touches this object; a1 = the player. */
bool Obj61_TestCollision(void)
{
	if (r8(a0 + anim) != 8)
		return false; /* loc_350DC */
	if (r8(a0 + collision_flags) == 0)
		return false; /* loc_350DC */
	a2 = MainCharacter; /* a2=object (special stage Sonic) */
	a3 = Sidekick;      /* a3=object (special stage Tails) */
	SETW(d0, r16(a2 + objoff_34));
	if (W(d0) < r16(a3 + objoff_34)) {
		/* loc_350CE: */
		a1 = a2;
		if (loc_350E2())
			return true;
		a1 = a3;
		return loc_350E2();
	}
	a1 = a3;
	if (loc_350E2())
		return true;
	a1 = a2;
	return loc_350E2();
}

bool loc_350E2(void)
{
	bool carry;

	if (r8(a1 + id) == 0)
		goto loc_3511A;
	if (r8(a1 + routine) != 2)
		goto loc_3511A;
	if (r8(a1 + routine_secondary) != 0)
		goto loc_3511A;
	SETB(d0, r8(a1 + angle));
	SETB(d1, r8(a0 + angle));
	SETB(d2, B(d1));
	carry = (unsigned)B(d1) + (unsigned)B(d6) > 0xFF;
	SETB(d1, B(d1) + B(d6));
	if (carry)
		goto loc_35110;
	carry = B(d2) < B(d6);
	SETB(d2, B(d2) - B(d6));
	if (carry)
		goto loc_35112;
	if (B(d0) >= B(d1))
		goto loc_3511A;
	if (B(d0) >= B(d2))
		goto loc_35120;
	goto loc_3511A;

loc_35110:
	SETB(d2, B(d2) - B(d6));

loc_35112:
	if (B(d0) < B(d1))
		goto loc_35120;
	if (B(d0) >= B(d2))
		goto loc_35120;

loc_3511A:
	return false;

loc_35120:
	w8(a0 + collision_flags, 0);
	return true;
}

/* ===========================================================================
 * Moves the object towards the viewer and picks its size. When the object
 * has gone past the viewer it is deleted and this returns true: the original
 * pops its return address there, so the caller must return too. */
bool loc_3512A(void)
{
	if (btst(a0 + status, status_npc_no_balancing))
		goto loc_3516C;
	if (r8(SSTrack_drawing_index) == 4) {
		w32(a0 + objoff_30, r32(a0 + objoff_30) - 0xCCCC);
		if ((s32)r32(a0 + objoff_30) <= 0)
			goto loc_3516C;
	} else {
		/* loc_35146: */
		w32(a0 + objoff_30, r32(a0 + objoff_30) - 0xCCCD);
		if ((s32)r32(a0 + objoff_30) <= 0)
			goto loc_3516C;
	}

	/* loc_35150: */
	if (r8(a0 + anim) == 0xA)
		return false; /* return_3516A */
	SETW(d0, r16(a0 + objoff_30));
	if ((s16)W(d0) > 0x1D)
		d0 = 0x1E;

	/* loc_35164: */
	if (fix.ss_object_anim_choppy) {
		/* Save the last animation value to elsewhere, related to a bugfix below. */
		w8(a0 + objoff_23, r8(a0 + anim));
	}
	w8(a0 + anim, r8(byte_35180 + EXT16(W(d0))));
	return false;

loc_3516C:
	/* move.l (sp)+,d0 */
	d0 = r32(a0 + objoff_34);
	if (d0 == 0) {
		DeleteObject();
		return true;
	}
	a1 = d0; /* a1=object */
	w8(a1 + objoff_2A, 0xFF);
	DeleteObject();
	return true;
}

/* ===========================================================================
 * Places the object (and its shadow) on the track for its distance and angle */
void loc_351A0(void)
{
	u16 saved_d7 = W(d7);

	d2 = 0;
	d3 = 0;
	d4 = 0;
	d5 = 0;
	d6 = 0;
	d7 = 0;
	a1 = r32(SS_CurrentPerspective);
	SETW(d0, r16(a0 + objoff_30));
	if (W(d0) == 0)
		goto loc_35258;
	{
		u16 count = r16(a1);
		a1 += 2;
		if ((s16)W(d0) > (s16)count)
			goto loc_35258;
	}
	SETW(d0, W(d0) - 1);
	SETW(d0, W(d0) + W(d0));
	SETW(d1, W(d0));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d1));
	if (r8(SSTrack_Orientation) != 0)
		goto loc_35260;
	SETB(d6, r8(a1 + 4 + EXT16(W(d0))));
	SETB(d7, r8(a1 + 5 + EXT16(W(d0))));
	if (B(d7) != 0) {
		SETB(d1, r8(a0 + angle));
		if (B(d1) >= B(d6)) {
			if (B(d1) < B(d7))
				goto loc_35258;
		}
	}

	/* loc_351E8: */
	SETB(d2, r8(a1 + EXT16(W(d0))));
	SETB(d4, r8(a1 + 2 + EXT16(W(d0))));
	SETB(d5, r8(a1 + 3 + EXT16(W(d0))));
	SETB(d3, r8(a1 + 1 + EXT16(W(d0))));

loc_351F8:
	if ((s8)B(d3) < 0) {
		if (B(d3) >= 0x48)
			SETW(d3, EXT8(B(d3)));
	}

	/* loc_35202: */
	SETB(d0, r8(a0 + angle));
	CalcSine();
	MULS(d1, W(d4));
	MULS(d0, W(d5));
	ASRL8(d0);
	ASRL8(d1);
	SETW(d1, W(d1) + W(d2));
	SETW(d0, W(d0) + W(d3));
	w16(a0 + x_pos, W(d1));
	w16(a0 + y_pos, W(d0));
	d0 = r32(a0 + objoff_34);
	if (d0 != 0) {
		a1 = d0; /* a1=object */
		SETB(d0, r8(a0 + angle));
		CalcSine();
		SETW(d7, W(d4));
		SETW(d7, W(d7) >> 2);
		SETW(d4, W(d4) + W(d7));
		MULS(d1, W(d4));
		SETW(d7, W(d5));
		SETW(d7, (s16)W(d7) >> 2);
		SETW(d5, W(d5) + W(d7));
		MULS(d0, W(d5));
		ASRL8(d0);
		ASRL8(d1);
		SETW(d1, W(d1) + W(d2));
		SETW(d0, W(d0) + W(d3));
		w16(a1 + x_pos, W(d1));
		w16(a1 + y_pos, W(d0));
	}

	/* loc_3524E: */
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_on_screen);

loc_35254:
	SETW(d7, saved_d7);
	return;

loc_35258:
	w8(a0 + render_flags, r8(a0 + render_flags) & (~(1 << render_flags_on_screen) & 0xFF));
	goto loc_35254;

loc_35260:
	SETB(d1, 0x80);
	SETB(d6, r8(a1 + 4 + EXT16(W(d0))));
	SETB(d7, r8(a1 + 5 + EXT16(W(d0))));
	if (B(d7) != 0) {
		SETW(d6, W(d6) - W(d1));
		SETW(d7, W(d7) - W(d1));
		SETW(d6, -W(d6));
		SETW(d7, -W(d7));
		SETB(d1, r8(a0 + angle));
		if (B(d1) >= B(d7)) {
			if (B(d1) < B(d6))
				goto loc_35258;
		}
	}

	/* loc_35282: */
	SETB(d2, r8(a1 + EXT16(W(d0))));
	SETB(d4, r8(a1 + 2 + EXT16(W(d0))));
	SETB(d5, r8(a1 + 3 + EXT16(W(d0))));
	SETW(d2, W(d2) - 0x100);
	SETW(d2, -W(d2));
	SETB(d3, r8(a1 + 1 + EXT16(W(d0))));
	goto loc_351F8;
}

/* ===========================================================================
 * Creates the object's shadow */
void loc_3529C(void)
{
	if (!SSAllocateObjectAfterCurrent())
		return; /* return_3532C */
	w32(a1 + objoff_34, a0);
	w8(a1 + id, r8(a0 + id));
	w8(a1 + routine, 4);
	w32(a1 + mappings, Obj63_MapUnc_34492);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialFlatShadow, 3, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 5);
	SETB(d0, r8(a0 + angle));
	if ((s8)B(d0) <= 0x10) {
		bset(a1 + render_flags, render_flags_x_flip);
		w8(a1 + objoff_2B, 2);
		w32(a0 + objoff_34, a1);
		return;
	}

	/* loc_352E6: */
	if ((s8)B(d0) <= 0x30) {
		bset(a1 + render_flags, render_flags_x_flip);
		w8(a1 + objoff_2B, 1);
		w32(a0 + objoff_34, a1);
		return;
	}

	/* loc_352FE: */
	if ((s8)B(d0) <= 0x50) {
		w8(a1 + objoff_2B, 0);
		w32(a0 + objoff_34, a1);
		return;
	}

	/* loc_35310: */
	if ((s8)B(d0) <= 0x70) {
		w8(a1 + objoff_2B, 1);
		w32(a0 + objoff_34, a1);
		return;
	}

	/* loc_35322: */
	w8(a1 + objoff_2B, 2);
	w32(a0 + objoff_34, a1);
	/* return_3532C: */
}

/* ===========================================================================
 * The shadow of a bomb, ring or emerald */
void loc_3533A(void)
{
	if (r8(a0 + objoff_2A) != 0) {
		DeleteObject(); /* BranchTo_JmpTo63_DeleteObject */
		return;
	}
	a1 = r32(a0 + objoff_34); /* a1=object */
	if (!btst(a1 + render_flags, render_flags_on_screen))
		return;

	/* loc_3534E: */
	d0 = 9;
	SETB(d0, B(d0) - r8(a1 + anim));
	SETB(d0, B(d0) + 1);
	if (B(d0) == 0xA)
		SETW(d0, 9);

	/* loc_35362: */
	SETW(d1, W(d0));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d1));
	d1 = 0;
	SETB(d1, r8(a0 + objoff_2B));
	if (B(d1) == 0) {
		/* loc_3538A: */
		SETW(d0, W(d0) + W(d1));
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialFlatShadow, 3, 0));
	} else if (B(d1) == 1) {
		/* loc_35380: */
		SETW(d0, W(d0) + W(d1));
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialDiagShadow, 3, 0));
	} else {
		SETW(d0, W(d0) + W(d1));
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialSideShadow, 3, 0));
	}

	/* loc_35392: */
	w8(a0 + mapping_frame, B(d0));
	DisplaySprite();
}

/* ===========================================================================
 * Animates a special stage object; a1 = animation script */
void loc_3539E(void)
{
	if (fix.ss_object_anim_choppy) {
		/* anim_frame_duration causes many of the animations to look far choppier
		 * than they should, or appear inconsistent. To solve this, we will store
		 * the proper animation elsewhere and stop decrementing the frame duration
		 * until both match up. */
		SETB(d0, r8(a0 + objoff_23));
		if (B(d0) != r8(a0 + anim))
			goto skip;
	}
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return; /* return_353E8 */
skip:
	if (fix.ss_object_anim_choppy)
		w8(a0 + objoff_23, r8(a0 + anim));
	d0 = 0;
	SETB(d0, r8(a0 + anim));
	SETW(d0, W(d0) + W(d0));
	a1 += EXT16(r16(a1 + EXT16(W(d0))));
	w8(a0 + anim_frame_duration, r8(a1));
	d1 = 0;
	SETB(d1, r8(a0 + anim_frame));
	SETB(d0, r8(a1 + 1 + EXT16(W(d1))));
	if ((s8)B(d0) < 0) {
		w8(a0 + anim_frame, 0);
		SETB(d0, r8(a1 + 1));
	}

	/* loc_353CA: */
	SETB(d0, B(d0) & 0x7F);
	w8(a0 + mapping_frame, B(d0));
	SETB(d1, r8(a0 + status));
	SETB(d1, B(d1) & (1 << status_npc_x_flip | 1 << status_npc_y_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d1));
	w8(a0 + anim_frame, r8(a0 + anim_frame) + 1);
	/* return_353E8: */
}

/* ===========================================================================
 * ----------------------------------------------------------------------------
 * Object 5B - Ring spray/spill in Special Stage
 * ----------------------------------------------------------------------------
 * Sprite_353FE: */
void Obj5B(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj5B_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj5B_Init(); return;
	case 2: Obj5B_Main(); return;
	default: not_yet_fatal("Obj5B: bad routine"); return;
	}
}

/* loc_35410: */
void Obj5B_Init(void)
{
	a3 = r32(a0 + ss_parent);
	d1 = 0;
	SETB(d1, r8(a3 + ss_rings_tens));
	if (B(d1) != 0) {
		w8(a3 + ss_rings_tens, r8(a3 + ss_rings_tens) - 1);
		SETW(d1, 0xA);
		goto loc_35458;
	}

	/* loc_35428: */
	SETB(d1, r8(a3 + ss_rings_hundreds));
	if (B(d1) != 0) {
		w8(a3 + ss_rings_hundreds, r8(a3 + ss_rings_hundreds) - 1);
		w8(a3 + ss_rings_tens, 9);
		SETW(d1, 0xA);
		goto loc_35458;
	}

	/* loc_35440: */
	SETB(d1, r8(a3 + ss_rings_units));
	if (B(d1) == 0)
		goto loc_3545C;
	w8(a3 + ss_rings_units, 0);
	if (!(d1 & 1))
		goto loc_35458;
	a2 = byte_353F4;
	goto loc_3545C;

loc_35458:
	a2 = byte_353EA;
loc_3545C:
	if (r8(a3 + id) == ObjID_SonicSS) {
		w16(Ring_count, r16(Ring_count) - W(d1));
	} else {
		/* loc_35468: */
		w16(Ring_count_2P, r16(Ring_count_2P) - W(d1));
	}

	/* loc_3546C: */
	SETW(d2, W(d1));
	SETW(d2, W(d2) - 1);
	if ((s16)W(d2) < 0) {
		DeleteObject();
		return;
	}
	a1 = a0;
	goto loc_3547E;

loc_35478:
	if (!SSAllocateObject())
		goto loc_354DE;

loc_3547E:
	w8(a1 + id, ObjID_SSRingSpill); /* load obj5B */
	w8(a1 + routine, 2);
	w32(a1 + mappings, Obj5A_Obj5B_Obj60_MapUnc_3632A);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialRings, 3, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 5);
	w8(a1 + collision_flags, col_none);
	w8(a1 + anim, 8);
	w16(a1 + x_pos, r16(a3 + x_pos));
	w16(a1 + y_pos, r16(a3 + y_pos));
	SETB(d0, r8(a3 + angle));
	SETB(d0, B(d0) + 0x40);
	SETB(d0, B(d0) + r8(a2));
	a2 += 1;
	CalcSine();
	MULS(d1, 0x400);
	ASRL8(d1);
	w16(a1 + x_vel, W(d1));
	MULS(d0, 0x1000);
	ASRL8(d0);
	w16(a1 + y_vel, W(d0));

loc_354DE:
	if (dbf(&d2))
		goto loc_35478;
}

/* loc_354E4: */
void Obj5B_Main(void)
{
	ObjectMoveAndFall();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x80);
	loc_3551C();
	if ((s16)r16(a0 + x_pos) < 0) {
		DeleteObject();
		return;
	}
	if (r16(a0 + x_pos) >= screen_width_ss) {
		DeleteObject();
		return;
	}
	if ((s16)r16(a0 + y_pos) > screen_height_ss) {
		DeleteObject();
		return;
	}
	a1 = Ani_obj5B_obj60;
	AnimateSprite();
	DisplaySprite();
}

void loc_3551C(void)
{
	if ((s16)r16(a0 + y_vel) < 0)
		return;
	w8(a0 + priority, 0);
	w8(a0 + anim, 9);
}

/* =========================================================================== */

void SSRainbowPaletteColors(void)
{
	w16(Normal_palette_line4 + 0x16, r16(word_35548 + EXT16(W(d0))));
	w16(Normal_palette_line4 + 0x18, r16(word_35548 + 2 + EXT16(W(d0))));
	w16(Normal_palette_line4 + 0x1A, r16(word_35548 + 4 + EXT16(W(d0))));
}

/* ===========================================================================
 * ----------------------------------------------------------------------------
 * Object 5A - Messages/checkpoint from Special Stage
 * ----------------------------------------------------------------------------
 * Sprite_35554: */
void Obj5A(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj5A_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: Obj5A_Init(); return;
	case 0x02: Obj5A_CheckpointRainbow(); return;
	case 0x04: Obj5A_TextFlyoutInit(); return;
	case 0x06: Obj5A_Handshake(); return;
	case 0x08: Obj5A_TextFlyout(); return;
	case 0x0A: Obj5A_MostRingsWin(); return;
	case 0x0C: Obj5A_RingCheckTrigger(); return;
	case 0x0E: Obj5A_RingsNeeded(); return;
	case 0x10: Obj5A_FlashMessage(); return;
	case 0x12: Obj5A_MoveAndFlash(); return;
	case 0x14: Obj5A_FlashOnly(); return;
	default: not_yet_fatal("Obj5A: bad routine"); return;
	}
}

/* loc_35578: */
void Obj5A_Init(void)
{
	if (r8(SS_NoCheckpoint_flag) != 0) {
		Obj5A_RingsMessageInit();
		return;
	}
	a1 = r32(SSTrack_last_mappings_copy);
	if ((s32)a1 < (s32)MapSpec_Straight4)
		return;
	if ((s32)a1 >= (s32)MapSpec_Drop1)
		return;
	d0 = 6;
	SSRainbowPaletteColors();
	w8(SS_Checkpoint_Rainbow_flag, 0xFF);
	d0 = 6;
	do {
		if (SSAllocateObject()) {
			w8(a1 + id, ObjID_SSMessage); /* load obj5A */
			w8(a1 + routine, 2);          /* => Obj5A_CheckpointRainbow */
			w32(a1 + mappings, Obj5A_Obj5B_Obj60_MapUnc_3632A);
			w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialRings, 3, 0));
			w8(a1 + render_flags, 1 << render_flags_level_fg);
			w8(a1 + priority, 5);
			w8(a1 + objoff_2A, B(d0));
			w16(a1 + objoff_30, 0);
			w8(a1 + mapping_frame, 0xFF);
		}
	} while (dbf(&d0));

	DeleteObject();
}

/* loc_355E0 */
void Obj5A_RingsMessageInit(void)
{
	w8(SS_NoCheckpoint_flag, 0);
	if (r8(SS_2p_Flag) != 0) {
		DeleteObject();
		return;
	}
	w8(SS_HideRingsToGo, 0);
	w8(SS_TriggerRingsToGo, 0);
	w16(SS_NoRingsTogoLifetime, 0);
	w8(a0 + objoff_3A, 0);
	DeleteObject();
}

/* The texts Obj5A_RingsToGoText and Obj5A_ToGoOffsets are read from ROM. */

/* loc_3561E */
void Obj5A_CreateRingsToGoText(void)
{
	w8(SS_TriggerRingsToGo, 0xFF);
	if (!SSAllocateObject())
		return; /* return_356E4 */
	w32(a1 + mappings, Obj5F_MapUnc_72D2);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialHUD, 2, 0));
	w8(a1 + id, ObjID_SSMessage); /* load obj5A */
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	if (!fix.ss_message_priority) {
		/* Multi-sprite objects cannot use the 'priority' SST as it is
		 * overwritten by 'sub3_y_pos'. */
		w8(a1 + priority, 1);
	}
	bset(a1 + render_flags, render_flags_multi_sprite);
	w8(a1 + mainspr_childsprites, 0);
	w8(a1 + routine, 0xE); /* => Obj5A_RingsNeeded */
	a2 = a1 + subspr_data;
	SETW(d1, 0x5A);
	SETW(d2, 0x38);
	d0 = 0;
	d3 = 2;

	do {
		w16(a2, W(d1)); /* sub?_x_pos */
		a2 += 2;
		w16(a2, W(d2)); /* sub?_y_pos */
		a2 += 2;
		w16(a2, W(d0)); /* sub?_mapframe */
		a2 += 2;
		SETW(d1, W(d1) - 8);
	} while (dbf(&d3));
	a3 = Obj5A_RingsToGoText;
	SETW(d1, 0x68);
	SETW(d2, 0x38);

	for (;;) {
		SETB(d0, r8(a3));
		a3 += 1;
		if ((s8)B(d0) < 0)
			break;
		if (!SSAllocateObject())
			return;
		Init_Obj5A();
		w8(a1 + routine, 0x10);
		w16(a1 + x_pos, W(d1));
		w16(a1 + y_pos, W(d2));
		w8(a1 + mapping_frame, B(d0));
		SETW(d1, W(d1) + 8);
	}

	a2 = Obj5A_ToGoOffsets;

	for (;;) {
		SETB(d0, r8(a3));
		a3 += 1;
		if ((s8)B(d0) < 0)
			break;
		if (!SSAllocateObject())
			return;
		Init_Obj5A();
		w8(a1 + routine, 0x12); /* => Obj5A_MoveAndFlash */
		w16(a1 + objoff_2A, r16(a2));
		a2 += 2;
		w16(a1 + y_pos, W(d2));
		w8(a1 + mapping_frame, B(d0));
	}

	SETB(d0, r8(a3));
	a3 += 1;
	if (!SSAllocateObject())
		return;
	Init_Obj5A();
	w8(a1 + routine, 0x14); /* => Obj5A_FlashOnly */
	w16(a1 + x_pos, r16(a2));
	a2 += 2;
	w16(a1 + y_pos, W(d2));
	w8(a1 + mapping_frame, B(d0));
	/* return_356E4: */
}

/* loc_356E6 */
void Init_Obj5A(void)
{
	w8(a1 + id, ObjID_SSMessage); /* load obj5A */
	w32(a1 + mappings, Obj5A_MapUnc_35E1E);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialMessages, 2, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	if (!fix.ss_message_priority) {
		/* Multi-sprite objects cannot use the 'priority' SST as it is
		 * overwritten by 'sub3_y_pos'. This object doesn't use the
		 * multi-sprite system, but it does share display code with one, so
		 * this might as well be removed since it won't be used. */
		w8(a1 + priority, 1);
	}
}

/* The part of Obj5A_RingsNeeded that works out the number to show */
static void Obj5A_RingsNeeded_Count(void)
{
	SETW(d0, r16(Ring_count));
	if ((s16)r16(Player_mode) < 1) {
		SETW(d0, W(d0) + r16(Ring_count_2P));
	} else if (r16(Player_mode) != 1) {
		SETW(d0, r16(Ring_count_2P));
	}
	SETW(d0, W(d0) - r16(SS_Ring_Requirement));
	SETW(d0, -W(d0));
	if ((s16)W(d0) <= 0) {
		d0 = 0;
		d2 = 1;
		w16(SS_NoRingsTogoLifetime, r16(SS_NoRingsTogoLifetime) + 1);
		if (r16(SS_NoRingsTogoLifetime) >= 0xC)
			w8(SS_HideRingsToGo, 0xFF);
		goto loc_3577A;
	}

	/* This code converts the remaining rings into binary coded decimal format. */
	d1 = 0;
	SETW(d1, W(d0));
	d0 = 0;
	if ((s16)W(d1) >= 100) {
		if (fix.ss_rings_to_go_bcd) {
			/* The following code does a more complete binary coded decimal conversion: */
			do {
				SETW(d0, W(d0) + 0x100);
				SETW(d1, W(d1) - 100);
			} while ((s16)W(d1) >= 100);
		} else {
			/* This code (the original) breaks when 101+ rings are needed: */
			do {
				SETW(d0, W(d0) + 0x100);
				SETW(d1, W(d1) - 100);
			} while ((s16)W(d1) > 0);
		}
	}
	{
		/* divu.w #10,d1 */
		u32 quotient = d1 / 10, remainder = d1 % 10;
		if (quotient <= 0xFFFF)
			d1 = remainder << 16 | quotient;
	}
	SETW(d1, W(d1) << 4);
	SETB(d0, B(d0) | B(d1));
	SWAP(d1);
	SETB(d0, B(d0) | B(d1));
	w16(SS_NoRingsTogoLifetime, 0);
	w8(SS_HideRingsToGo, 0);

loc_3577A:
	d2 = 1;
	a1 = a0 + subspr_data;
	w16(SS_RingsToGoBCD, W(d0));
	SETW(d1, W(d0));
	SETW(d1, W(d1) & 0xF);
	w8(a1 + sub2_mapframe - sub2_x_pos, B(d1));
	SETW(d0, W(d0) >> 4);
	if (W(d0) != 0) {
		SETW(d2, W(d2) + 1);
		SETW(d1, W(d0));
		SETW(d1, W(d1) & 0xF);
		w8(a1 + sub3_mapframe - sub2_x_pos, B(d1));
		SETW(d0, W(d0) >> 4);
		if (W(d0) != 0) {
			SETW(d2, W(d2) + 1);
			SETW(d0, W(d0) & 0xF);
			w8(a1 + sub4_mapframe - sub2_x_pos, B(d0));
		}
	}
	w8(a0 + mainspr_childsprites, B(d2));
}

/* loc_35706 */
void Obj5A_RingsNeeded(void)
{
	w8(SS_HideRingsToGo, r8(SS_TriggerRingsToGo));
	if (r8(SS_HideRingsToGo) != 0)
		return;
	Obj5A_RingsNeeded_Count();
	Obj5A_FlashMessage();
}

/* loc_357B2 */
void Obj5A_FlashMessage(void)
{
	if (r8(SS_NoCheckpointMsg_flag) != 0)
		return;
	if (r8(SS_HideRingsToGo) != 0)
		return;
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 7);
	if (fix.ss_message_priority) {
		/* Multi-sprite objects cannot use the 'priority' SST value, so they
		 * must use 'DisplaySprite3' instead of 'DisplaySprite'.
		 * This object's 'priority' is overwritten by 'sub3_y_pos', causing it
		 * to display on the wrong layer. */
		if (B(d0) >= 6)
			return;
		SETW(d0, object_display_list_size * 1);
		DisplaySprite3();
	} else {
		if (B(d0) < 6)
			DisplaySprite();
	}
}

/* loc_357D2 */
void Obj5A_MoveAndFlash(void)
{
	d0 = 0;
	if (r16(SS_RingsToGoBCD) < 2)
		d0 = (u32)-8;
	SETW(d0, W(d0) + r16(a0 + objoff_2A));
	w16(a0 + x_pos, W(d0));
	Obj5A_FlashMessage();
}

/* loc_357E8 */
void Obj5A_FlashOnly(void)
{
	d0 = 0;
	if (r16(SS_RingsToGoBCD) >= 2)
		Obj5A_FlashMessage();
}

/* loc_357FE */
void Obj5A_CheckpointRainbow(void)
{
	if (r8(SSTrack_drawing_index) != 4) {
		if ((s8)r8(a0 + mapping_frame) >= 0)
			DisplaySprite();
		return;
	}
	SETW(d0, r16(a0 + objoff_2C));
	w8(a0 + mapping_frame, r8(Obj5A_Rainbow_Frames + EXT16(W(d0))));
	if ((s8)r8(a0 + mapping_frame) >= 0) {
		w16(a0 + objoff_2C, r16(a0 + objoff_2C) + 1);
		d0 = 0;
		SETB(d0, r8(a0 + objoff_2A));
		SETW(d0, W(d0) + W(d0));
		SETW(d0, W(d0) + r16(a0 + objoff_30));
		w8(a0 + x_pos + 1, r8(Obj5A_Rainbow_Positions + EXT16(W(d0))));
		w8(a0 + y_pos + 1, r8(Obj5A_Rainbow_Positions + 1 + EXT16(W(d0))));
		w16(a0 + objoff_30, r16(a0 + objoff_30) + 0xE);
		DisplaySprite();
		return;
	}

	/* The rainbow has reached the viewer */
	if (r16(a0 + x_pos) != 0xE8) {
		DeleteObject();
		return;
	}
	d0 = 0;
	SSRainbowPaletteColors();
	w8(SS_Checkpoint_Rainbow_flag, 0);
	w8(SS_NoCheckpointMsg_flag, 0xFF);
	if (r8(SS_2p_Flag) == 0) /* Is it VS mode? */
		goto loc_35978;     /* Branch if not */
	SETW(d0, SndID_Checkpoint);
	PlaySound();
	w8(SS_2P_BCD_Score, r8(SS_2P_BCD_Score) + 0x10);
	d6 = 0;
	w8(Current_Special_Act, r8(Current_Special_Act) + 1);
	SETW(d0, 0xC);
	SETW(d2, r16(Ring_count));
	if ((s16)W(d2) > (s16)r16(Ring_count_2P))
		goto winner;
	if (W(d2) == r16(Ring_count_2P))
		goto tie;
	w8(SS_2P_BCD_Score, r8(SS_2P_BCD_Score) - 0x10);
	w8(SS_2P_BCD_Score, r8(SS_2P_BCD_Score) + 1);
	SETW(d0, 0xE);
	if ((s8)r8(Graphics_Flags) < 0)
		SETW(d0, 0x14);
	SETW(d6, palette_line_1);
winner:
	SETW(d3, 0x80);
	Obj5A_CreateCheckpointWingedHand();
	w16(a1 + art_tile, r16(a1 + art_tile) + W(d6));
	w16(a2 + art_tile, r16(a2 + art_tile) + W(d6));
	Obj5A_PrintPhrase();
	DeleteObject();
	return;

tie:
	w8(SS_2P_BCD_Score, r8(SS_2P_BCD_Score) - 0x10);
	SETW(d0, 0x10);
	Obj5A_PrintPhrase();
	if (r8(Current_Special_Act) != 3) {
		w16(a0 + objoff_2A, 0x46);
		w8(a0 + routine, 0xA);
		return;
	}
	Obj5A_VSReset();
	w16(a0 + objoff_2A, 0x46);
	w8(a0 + routine, 0xC);
	return;

loc_35978:
	SETW(d1, 6);
	SETW(d0, SndID_Error);
	SETW(d2, r16(Ring_count));
	SETW(d2, W(d2) + r16(Ring_count_2P));
	if ((s16)W(d2) >= (s16)r16(SS_Ring_Requirement)) {
		SETW(d1, 4);
		SETW(d0, SndID_Checkpoint);
	}
	PlaySound();
	SETW(d0, W(d1));
	Obj5A_PrintCheckpointMessage();
	DeleteObject();
}

/* loc_359A6 */
void Obj5A_MostRingsWin(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if (r16(a0 + objoff_2A) != 0)
		return;
	SETW(d0, 0xA); /* MOST RINGS WINS */
	Obj5A_PrintPhrase();
	DeleteObject();
}

/* loc_359BC */
void Obj5A_RingCheckTrigger(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if (r16(a0 + objoff_2A) != 0)
		return;
	w8(SS_Check_Rings_flag, 0xFF);
	SSClearObjs();
}

/* loc_359CE */
void Obj5A_Handshake(void)
{
	if (r8(a0 + mapping_frame) != 0x15) /* Is this the hand? */
		goto countdown;                 /* if not, branch */
	SETW(d0, r16(a0 + objoff_30));      /* Target y position for handshake */
	if (r8(a0 + objoff_2E) == 0) {
		w16(a0 + y_pos, r16(a0 + y_pos) - 1);
		SETW(d0, W(d0) - 4);
		if ((s16)W(d0) < (s16)r16(a0 + y_pos))
			goto countdown;
		SETW(d0, W(d0) + 1);
		w16(a0 + y_pos, W(d0));
		w8(a0 + objoff_2E, 0xFF);
		goto countdown;
	}
	w16(a0 + y_pos, r16(a0 + y_pos) + 1);
	SETW(d0, W(d0) + 4);
	if ((s16)W(d0) > (s16)r16(a0 + y_pos))
		goto countdown;
	SETW(d0, W(d0) - 1);
	w16(a0 + y_pos, W(d0));
	w8(a0 + objoff_2E, 0);
countdown:
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if (r16(a0 + objoff_2A) != 0) {
		DisplaySprite();
		return;
	}
	if (r8(a0 + objoff_2F) == 0)
		goto passed;
fade_out:
	SETW(d0, MusID_FadeOut);
	PlayMusic();
	w16(a0 + objoff_2A, 0x30);
	w8(a0 + routine, 0xC); /* => Obj5A_RingCheckTrigger */
	return;

passed:
	if (r8(a0 + mapping_frame) != 0x15) { /* Is this the hand? */
		DeleteObject();                   /* Branch if not */
		return;
	}
	if (r16(a0 + objoff_30) == 0) {
		DeleteObject();
		return;
	}
	if (r8(SS_2p_Flag) != 0) { /* Is this VS mode? */
		Obj5A_VSReset();
		if (r8(Current_Special_Act) == 3)
			goto fade_out;
		SETW(d0, 0xA);
		Obj5A_PrintPhrase();
		DeleteObject();
		return;
	}
	Obj5A_CreateRingReqMessage();
	DeleteObject();
}

/* loc_35A7A */
void Obj5A_VSReset(void)
{
	a3 = SS2p_RingBuffer;
	d0 = 0;
	SETB(d0, r8(Current_Special_Act));
	SETW(d0, W(d0) - 1);
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d0));
	w16(a3 + EXT16(W(d0)), r16(Ring_count));
	w16(a3 + 2 + EXT16(W(d0)), r16(Ring_count_2P));
	w16(Ring_count, 0);
	w16(Ring_count_2P, 0);
	d0 = 0;
	w16(MainCharacter + ss_rings_base, W(d0));
	w8(MainCharacter + ss_rings_units, B(d0));
	w16(Sidekick + ss_rings_base, W(d0));
	w8(Sidekick + ss_rings_units, B(d0));
}

/* loc_35AB6 */
void Obj5A_CreateCheckpointWingedHand(void)
{
	SETW(d4, 0x48);
	if (r8(SS_2p_Flag) != 0) /* Is this VS mode? */
		SETW(d4, 0x1C);
	if (!SSAllocateObject())
		return;
	w8(a1 + id, ObjID_SSMessage); /* load obj5A */
	w8(a1 + routine, 6);          /* => Obj5A_Handshake */
	w32(a1 + mappings, Obj5A_MapUnc_35E1E);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialMessages, 1, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 1);
	w16(a1 + x_pos, W(d3));
	w16(a1 + y_pos, W(d4));
	w16(a1 + objoff_2A, 0x46);
	w8(a1 + mapping_frame, 0x14); /* Checkpoint wings */
	a2 = a1;
	if (!SSAllocateObject())
		return;
	w8(a1 + id, ObjID_SSMessage); /* load obj5A */
	w8(a1 + routine, 6);          /* => Obj5A_Handshake */
	w32(a1 + mappings, Obj5A_MapUnc_35E1E);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialMessages, 1, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 0);
	w16(a1 + x_pos, W(d3));
	w16(a1 + y_pos, W(d4));
	w16(a1 + objoff_30, W(d4)); /* Target y position for handshake */
	w16(a1 + objoff_2A, 0x46);
	w8(a1 + mapping_frame, 0x15); /* Checkpoint hand */
	if (W(d0) != 6)               /* Does player have enough rings? */
		return;                   /* If yes, return */
	w8(a1 + objoff_2F, 0xFF);     /* Flag for failed checkpoint */
	bset(a1 + render_flags, render_flags_y_flip); /* Point thumb down */
}

/* loc_35B5A */
void Obj5A_TextFlyoutInit(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if (r16(a0 + objoff_2A) != 0) {
		DisplaySprite();
		return;
	}
	if ((s8)r8(a0 + mapping_frame) > 0x13) { /* Is this the hand or wings? */
		DeleteObject();                      /* If yes, branch */
		return;
	}
	w8(a0 + routine, 8); /* Obj5A_TextFlyout */
	w16(a0 + objoff_14, 8);
	SETW(d1, r16(a0 + x_pos));
	SETW(d1, W(d1) - 0x80);
	SETW(d2, r16(a0 + y_pos));
	SETW(d2, W(d2) - 0x70);
	CalcAngle();
	w8(a0 + angle, B(d0));
	DisplaySprite();
}

/* this makes special stage messages like "most rings wins!" fly off the screen
 * loc_35B96 */
void Obj5A_TextFlyout(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + angle));
	CalcSine();
	MULS(d0, r16(a0 + objoff_14));
	MULS(d1, r16(a0 + objoff_14));
	SETW(d0, (s16)W(d0) >> 8);
	SETW(d1, (s16)W(d1) >> 8);
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d1));
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
	if ((s16)r16(a0 + x_pos) < 0) {
		DeleteObject();
		return;
	}
	if ((s16)r16(a0 + x_pos) > 0x100) {
		DeleteObject();
		return;
	}
	if ((s16)r16(a0 + y_pos) < 0) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* loc_35BD6 */
void Obj5A_PrintNumber(void)
{
	if (!SSAllocateObjectAfterCurrent())
		return;
	w8(a1 + mapping_frame, B(d0));
	w32(a1 + mappings, Obj5F_MapUnc_72D2);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialHUD, 2, 0));
	w8(a1 + id, ObjID_SSMessage); /* load obj5A */
	w8(a1 + routine, 4);          /* Obj5A_TextFlyoutInit */
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 1);
	w16(a1 + x_pos, W(d1));
	w16(a1 + y_pos, W(d2));
	w16(a1 + objoff_2A, 0x46);
}

/* Subroutine to draw checkpoint or message text
 * d0 = text ID
 * d1 = x position of first letter
 * d2 = y position
 * loc_35C14 */
void Obj5A_PrintWord(void)
{
	a3 = SSMessage_TextFrames;
	a3 += EXT16(r16(a3 + EXT16(W(d0))));

	for (;;) {
		SETB(d0, r8(a3));
		a3 += 1;
		if ((s8)B(d0) < 0)
			return;
		if (!SSAllocateObjectAfterCurrent())
			return;
		w8(a1 + mapping_frame, B(d0));
		w32(a1 + mappings, Obj5A_MapUnc_35E1E);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialMessages, 2, 0));
		w8(a1 + id, ObjID_SSMessage); /* load obj5A */
		w8(a1 + routine, 4);          /* Obj5A_TextFlyoutInit */
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + priority, 1);
		w16(a1 + x_pos, W(d1));
		w16(a1 + y_pos, W(d2));
		w16(a1 + objoff_2A, 0x46);
		SETW(d1, W(d1) + 8);
	}
}

/* The words (SSMessage_TextFrames) and phrases (SSMessage_TextPhrases) are read from ROM. */

/* loc_35CE2 */
void Obj5A_CreateRingReqMessage(void)
{
	d0 = 0;         /* GET */
	SETW(d1, 0x54); /* x */
	SETW(d2, 0x6C); /* y */
	Obj5A_PrintWord();
	SSStartNewAct();
	SETW(d4, W(d1));       /* Binary coded decimal ring requirements */
	SETW(d5, W(d2));       /* Digit count - 1 (minumum 2 digits) */
	a3 = EXT16(W(d2));     /* Copy of above, but in a3. */
	SETW(d1, 0x80);        /* x position of least digit */
	if (W(d2) != 2)        /* Do we need hundreds digit? */
		SETW(d1, W(d1) - 8); /* Otherwise, move digits to the left */

	SETW(d2, 0x6C); /* y position of digits */

	do {
		SETW(d6, W(d4));       /* Copy BCD reuirements */
		SETW(d4, W(d4) >> 4);  /* Next BCD digit */
		SETW(d6, W(d6) & 0xF); /* Extract least digit */
		SETB(d0, B(d6));
		SWAP(d5);
		Obj5A_PrintNumber();
		SETW(d1, W(d1) - 8);   /* Set position for next digit */
		SWAP(d5);
	} while (dbf(&d5));

	d0 = 2; /* RINGS! */
	a2 = SSMessage_TextPhrases;
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	SETW(d2, 0x6C); /* y */
	SETW(d1, 0x84); /* x */
	if (a3 == 2)    /* Do we need space for hundreds digit? */
		SETW(d1, W(d1) + 8); /* Move digits to right */

	for (;;) {
		d0 = 0;
		SETB(d0, r8(a2));
		a2 += 1;
		if ((s8)B(d0) < 0)
			return;
		Obj5A_PrintWord();
	}
}

/* loc_35D52 */
void Obj5A_PrintCheckpointMessage(void)
{
	SETW(d3, 0x80); /* x */
	Obj5A_CreateCheckpointWingedHand();
	if ((s16)r16(Player_mode) > 1) {
		w16(a1 + art_tile, r16(a1 + art_tile) + palette_line_1);
		w16(a2 + art_tile, r16(a2 + art_tile) + palette_line_1);
	}
	loc_35D6E();
}

void loc_35D6E(void)
{
	SETW(d1, 0x74); /* x */
	SETW(d2, 0x68); /* y */
	a2 = SSMessage_TextPhrases;
	a2 += EXT16(r16(a2 + EXT16(W(d0)))); /* Fetch phrase */
	if (B(d0) != 4)                      /* Is it 'COOL!'? */
		SETW(d1, 0x5E);                  /* Move text otherwise */

	for (;;) {
		d0 = 0;
		SETB(d0, r8(a2));
		a2 += 1;
		if ((s8)B(d0) < 0)
			return;
		if (B(d0) == 2) {
			SETW(d1, 0x5E); /* x */
			SETW(d2, 0x7E); /* y */
		}
		Obj5A_PrintWord();
		SETW(d1, W(d1) + 8);
	}
}

/* loc_35DAA */
void Obj5A_PrintPhrase(void)
{
	SETW(d3, W(d0));
	SETW(d3, W(d3) - 8);
	SETW(d3, W(d3) >> 1);
	d1 = 0;
	SETB(d1, r8(byte_35DD6 + EXT16(W(d3))));
	SETW(d2, 0x48);
	a2 = SSMessage_TextPhrases;
	a2 += EXT16(r16(a2 + EXT16(W(d0))));

	for (;;) {
		d0 = 0;
		SETB(d0, r8(a2));
		a2 += 1;
		if ((s8)B(d0) < 0)
			return;
		Obj5A_PrintWord();
		SETW(d1, W(d1) + 8);
	}
}

/* =========================================================================== */

void loc_35F76(void)
{
	SETW(d0, W(d0) + W(d0));
	SETW(d1, W(d0));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d1));
	/* Special Stage Chaos Emerald palette */
	w16(Normal_palette_line4 + 0x16, r16(word_35F92 + EXT16(W(d0))));
	w16(Normal_palette_line4 + 0x18, r16(word_35F92 + 2 + EXT16(W(d0))));
	w16(Normal_palette_line4 + 0x1A, r16(word_35F92 + 4 + EXT16(W(d0))));
}

/* ===========================================================================
 * ----------------------------------------------------------------------------
 * Object 59 - Emerald from Special Stage
 * ----------------------------------------------------------------------------
 * Sprite_35FBC: */
void Obj59(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj59_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj59_Init(); return;
	case 2: loc_36022(); return;
	case 4: loc_3533A(); return;
	case 6: loc_36160(); return;
	case 8: loc_36172(); return;
	default: not_yet_fatal("Obj59: bad routine"); return;
	}
}

/* loc_35FD4: */
void Obj59_Init(void)
{
	w8(SS_NoCheckpointMsg_flag, 0xFF);
	w8(SS_Pause_Only_flag, 0xFF);
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if (r16(a0 + objoff_2A) != (u16)-0x3C)
		return;

	d0 = 0;
	SETB(d0, r8(Current_Special_Stage));
	loc_35F76();
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj59_MapUnc_3625A);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialEmerald, 3, 0));
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	w16(a0 + objoff_30, 0x36);
	w8(a0 + angle, 0x40);
	loc_3529C();
	loc_36022();
}

void loc_36022(void)
{
	loc_360F0();
	if (loc_3512A())
		return;
	loc_3603C();
	a1 = off_36228;
	loc_3539E();
	DisplaySprite();
}

void loc_3603C(void)
{
	u16 saved_d7 = W(d7);

	d2 = 0;
	d3 = 0;
	d4 = 0;
	d5 = 0;
	d6 = 0;
	d7 = 0;
	a1 = r32(SS_CurrentPerspective);
	a1 += 2;
	SETW(d0, r16(a0 + objoff_30));
	SETW(d0, W(d0) - 1);
	SETW(d0, W(d0) + W(d0));
	SETW(d1, W(d0));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d1));
	SETB(d2, r8(a1 + EXT16(W(d0))));
	SETB(d3, r8(a1 + 1 + EXT16(W(d0))));
	SETB(d4, r8(a1 + 2 + EXT16(W(d0))));
	SETB(d5, r8(a1 + 3 + EXT16(W(d0))));
	SETW(d6, W(d5));
	SWAP(d5);
	SETW(d5, W(d6));
	SETW(d6, W(d4));
	SWAP(d4);
	SETW(d4, W(d6));
	if ((s16)W(d4) < 0) {
		if (B(d3) >= 0x48)
			SETW(d3, EXT8(B(d3)));
	}

	/* loc_36088: */
	SETW(d6, W(d4));
	SETW(d4, W(d4) + W(d4));
	SETW(d4, W(d4) + W(d6));
	SETW(d4, W(d4) >> 2);
	SETW(d6, W(d5));
	SETW(d5, W(d5) + W(d5));
	SETW(d5, W(d5) + W(d6));
	SETW(d5, W(d5) >> 2);
	SETB(d0, r8(a0 + angle));
	CalcSine();
	MULS(d1, W(d4));
	MULS(d0, W(d5));
	ASRL8(d0);
	ASRL8(d1);
	SETW(d1, W(d1) + W(d2));
	SETW(d0, W(d0) + W(d3));
	w16(a0 + x_pos, W(d1));
	w16(a0 + y_pos, W(d0));
	w8(a0 + objoff_3A, B(d1));
	w8(a0 + objoff_3B, B(d0));
	SWAP(d4);
	SWAP(d5);
	a1 = r32(a0 + objoff_34); /* a1=object */
	SETB(d0, r8(a0 + angle));
	CalcSine();
	SETW(d6, W(d4));
	SETW(d6, W(d6) >> 2);
	SETW(d4, W(d4) + W(d6));
	MULS(d1, W(d4));
	SETW(d6, W(d5));
	SETW(d6, (s16)W(d6) >> 2);
	SETW(d5, W(d5) + W(d6));
	MULS(d0, W(d5));
	ASRL8(d0);
	ASRL8(d1);
	SETW(d1, W(d1) + W(d2));
	SETW(d0, W(d0) + W(d3));
	w16(a1 + x_pos, W(d1));
	w16(a1 + y_pos, W(d0));
	SETW(d7, saved_d7);
}

void loc_360F0(void)
{
	if (r8(a0 + anim) < 3)
		return; /* return_36140 */
	if (r8(a0 + objoff_3E) == 0) {
		SETW(d0, MusID_FadeOut);
		PlayMusic();
		w8(a0 + objoff_3E, 0xFF);
	}

	/* loc_3610C: */
	if (r8(a0 + anim) < 6)
		return;
	SETW(d2, r16(Ring_count));
	SETW(d2, W(d2) + r16(Ring_count_2P));
	if ((s16)W(d2) < (s16)r16(SS_Ring_Requirement)) {
		loc_36142();
		return;
	}
	if (r8(a0 + anim) < 9)
		return;
	w16(a0 + objoff_2A, 0x63);
	w8(a0 + routine, 8);
	SETW(d0, MusID_Emerald);
	PlayMusic();
	/* return_36140: */
}

void loc_36142(void)
{
	w32(SS_New_Speed_Factor, 0);
	w8(a0 + routine, 6);
	w16(a0 + objoff_2A, 0x4F);
	SETW(d0, 6);
	loc_35D6E();
}

void loc_36160(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) >= 0) {
		DisplaySprite();
		return;
	}
	w8(SS_Check_Rings_flag, 0xFF);
	SSClearObjs();
}

void loc_36172(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) >= 0) {
		loc_361A4();
		return;
	}
	d0 = 0;
	SETB(d0, r8(Current_Special_Stage));
	a0 = Got_Emeralds_array;
	w8(a0 + EXT16(W(d0)), 0xFF);
	w8(Got_Emerald, 0xFF);
	w8(Current_Special_Stage, r8(Current_Special_Stage) + 1);
	w8(Emerald_count, r8(Emerald_count) + 1);
	w8(SS_Check_Rings_flag, 0xFF);
	SSClearObjs();
	/* move.l (sp)+,d0 / rts: the original drops its return address here, so
	 * it returns from RunObjects itself and no later object runs this frame
	 * (a0 no longer points at an object). In C the same is had by ending
	 * RunObject's loop: with the count at 0 its dbf falls through. The only
	 * difference is what is left in d0, d7 and a0 afterwards. */
	SETW(d7, 0);
}

void loc_361A4(void)
{
	w8(a0 + objoff_3C, r8(a0 + objoff_3C) + 1);
	d0 = 0;
	d2 = 0;
	SETB(d2, r8(a0 + objoff_3B));
	SETB(d0, r8(a0 + objoff_3C));
	SETW(d0, W(d0) >> 2);
	SETW(d0, W(d0) & 3);
	SETB(d2, B(d2) + r8(byte_361C8 + EXT16(W(d0))));
	w16(a0 + y_pos, W(d2));
	DisplaySprite();
}

/* ===========================================================================
 * loc_361CC */
void SSClearObjs(void)
{
	a1 = Object_RAM; /* movea.l #(Object_RAM&$FFFFFF),a1 */

	SETW(d0, (Object_RAM_End - Object_RAM) / 0x10 - 1);
	d1 = 0;

	/* loc_361D8: */
	do {
		for (int i = 0; i < 0x10 / 4; i++) {
			w32(a1, d1);
			a1 += 4;
		}
	} while (dbf(&d0));
	for (unsigned i = 0; i < ((Object_RAM_End - Object_RAM) % 0x10) / 4; i++) {
		w32(a1, d1);
		a1 += 4;
	}
	for (unsigned i = 0; i < (((Object_RAM_End - Object_RAM) % 0x10) & 2); i++) {
		w16(a1, W(d1));
		a1 += 2;
	}

	if (fix.ss_clear_objs_overrun) {
		clearRAM(Sprite_Table, Sprite_Table_End);
	} else {
		/* The '+4' shouldn't be here; clearRAM accidentally clears an additional 4 bytes. */
		clearRAM(Sprite_Table, Sprite_Table_End + 4);
	}
}

/* The routine after SSClearObjs in the disassembly (loc_36208, loc_36210) is
 * unused/dead code and is not translated. */

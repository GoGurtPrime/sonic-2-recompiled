/*
 * Object 2F - Smashable ground in Hill Top Zone.
 * s2.asm: Obj2F (Sprite_23300) .. Obj2F_Fragment.
 * (SmashableObject_LoadPoints is in obj32_breakable_block.c.)
 *
 * objoff_32 / objoff_33 = main character's / sidekick's anim before SolidObject
 * objoff_38 = saved Chain_Bonus_counter
 */
#include "s2.h"

void Obj2F_Init(void);
void Obj2F_Main(void);
void loc_2343E(void);
void loc_23444(void);
void loc_2345C(void);
void Obj2F_Fragment(void);

/* Sprite_23300: */
void Obj2F(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj2F_Index + EXT16(W(d0))));
	/* off_2330E: Obj2F_Index */
	switch (index) {
	case 0x0: Obj2F_Init(); break;
	case 0x2: Obj2F_Main(); break;
	case 0x4: Obj2F_Fragment(); break;
	default:  not_yet_fatal("Obj2F: routine outside Obj2F_Index");
	}
}

/* loc_2331E: */
void Obj2F_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj2F_MapUnc_236FA);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 2, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0x1E);
	a2 = Obj2F_Properties + EXT16(W(d0));
	w8(a0 + y_radius, r8(a2));
	a2 += 1;
	w8(a0 + mapping_frame, r8(a2));
	a2 += 1;
	w8(a0 + y_radius, 64 / 2);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_explicit_height);
	Obj2F_Main();
}

/* loc_23368: */
void Obj2F_Main(void)
{
	w16(a0 + objoff_38, r16(Chain_Bonus_counter));
	w8(a0 + objoff_32, r8(MainCharacter + anim));
	w8(a0 + objoff_33, r8(Sidekick + anim));
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	d2 = 0;
	SETB(d2, r8(a0 + y_radius));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0)
		goto BranchTo_JmpTo9_MarkObjGone;

	if (B(d0) != standing_mask)
		goto loc_23408;
	if (r8(a0 + objoff_32) == AniIDSonAni_Roll) {
		if ((s8)r8(a0 + subtype) < 0)
			goto loc_233F0;
		if (r8(MainCharacter + top_solid_bit) == 0xE)
			goto loc_233F0;
	}
/* loc_233C0: */
	w8(MainCharacter + top_solid_bit, 0xC);
	w8(MainCharacter + lrb_solid_bit, 0xD);
	if (r8(a0 + objoff_33) == AniIDSonAni_Roll) {
		if ((s8)r8(a0 + subtype) < 0)
			goto loc_233F0;
		if (r8(Sidekick + top_solid_bit) == 0xE)
			goto loc_233F0;
	}
/* loc_233E2: */
	w8(Sidekick + top_solid_bit, 0xC);
	w8(Sidekick + lrb_solid_bit, 0xD);
	goto BranchTo_JmpTo9_MarkObjGone;

loc_233F0:
	a1 = MainCharacter; /* a1=character */
	SETB(d0, r8(a0 + objoff_32));
	loc_2343E();
	a1 = Sidekick; /* a1=character */
	SETB(d0, r8(a0 + objoff_33));
	loc_2343E();
	goto loc_234A4;

loc_23408:
	SETB(d1, B(d0));
	SETB(d1, B(d1) & p1_standing);
	if (B(d1) == 0)
		goto loc_23470;
	if (r8(a0 + objoff_32) == AniIDSonAni_Roll) {
		if ((s8)r8(a0 + subtype) < 0)
			goto loc_23436;
		if (r8(MainCharacter + top_solid_bit) == 0xE)
			goto loc_23436;
	}
/* loc_23426: */
	w8(MainCharacter + top_solid_bit, 0xC);
	w8(MainCharacter + lrb_solid_bit, 0xD);
	goto BranchTo_JmpTo9_MarkObjGone;

loc_23436:
	a1 = MainCharacter; /* a1=character */
	loc_23444();
	goto loc_234A4;

loc_23470:
	SETB(d0, B(d0) & p2_standing);
	if (B(d0) == 0)
		goto BranchTo_JmpTo9_MarkObjGone;
	if (r8(a0 + objoff_33) == AniIDSonAni_Roll) {
		if ((s8)r8(a0 + subtype) < 0)
			goto loc_2349E;
		if (r8(Sidekick + top_solid_bit) == 0xE)
			goto loc_2349E;
	}
/* loc_2348E: */
	w8(Sidekick + top_solid_bit, 0xC);
	w8(Sidekick + lrb_solid_bit, 0xD);
	goto BranchTo_JmpTo9_MarkObjGone;

loc_2349E:
	a1 = Sidekick; /* a1=character */
	loc_23444();

loc_234A4:
	w16(Chain_Bonus_counter, r16(a0 + objoff_38));
	w8(a0 + status, r8(a0 + status) & (u8)~standing_mask);
	a4 = Obj2F_FragmentVelocities;
	d0 = 0;
	SETB(d0, r8(a0 + mapping_frame));
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
	d1 = d0;
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d0));
	a4 = a4 + EXT16(W(d0));
	SETW(d1, -W(d1));
	SETW(d1, W(d1) + 9);
	SETW(d2, 0x18);
	BreakObjectToPieces();
	SmashableObject_LoadPoints();
	Obj2F_Fragment();
	return;

BranchTo_JmpTo9_MarkObjGone:
	MarkObjGone();
}

void loc_2343E(void)
{
	if (B(d0) != AniIDSonAni_Roll) {
		loc_2345C();
		return;
	}
	loc_23444();
}

void loc_23444(void)
{
	w8(a1 + status, r8(a1 + status) | 1 << status_player_rolling);
	w8(a1 + y_radius, 28 / 2);
	w8(a1 + x_radius, 14 / 2);
	w8(a1 + anim, AniIDSonAni_Roll);
	loc_2345C();
}

void loc_2345C(void)
{
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & (u8)~(1 << status_player_on_object));
	w8(a1 + routine, 2);
}

/* loc_234DC: */
void Obj2F_Fragment(void)
{
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

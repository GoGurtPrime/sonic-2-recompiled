/*
 * Object 32 - Breakable block/rock from CPZ and HTZ.
 * s2.asm: Obj32 (Sprite_2351A) .. Obj32_Fragment, SmashableObject_LoadPoints.
 *
 * breakableblock_mainchar_anim = objoff_32
 * breakableblock_sidekick_anim = objoff_33
 * objoff_38 = saved Chain_Bonus_counter
 * objoff_3C = fragment velocity array
 */
#include "s2.h"

void Obj32_Init(void);
void Obj32_Main(void);
void Obj32_SupportingSomeone(void);
void Obj32_SupportingOnePlayerOnly(void);
void Obj32_SetCharacterOffBlock(void);
void Obj32_BouncePlayer(void);
void Obj32_SupportingSidekick(void);
void Obj32_Destroy(void);
void Obj32_Fragment(void);
void SmashableObject_LoadPoints(void);

/* The '+' in Obj32_SetCharacterOffBlock / Obj32_BouncePlayer. */
static void Obj32_SetInAir(void)
{
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & (u8)~(1 << status_player_on_object));
	w8(a1 + routine, 2);
}

/* Sprite_2351A: */
void Obj32(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj32_Index + EXT16(W(d0))));
	/* off_23528: Obj32_Index */
	switch (index) {
	case 0x0: Obj32_Init(); break;
	case 0x2: Obj32_Main(); break;
	case 0x4: Obj32_Fragment(); break;
	default:  not_yet_fatal("Obj32: routine outside Obj32_Index");
	}
}

/* loc_2352E: */
void Obj32_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj32_MapUnc_23852);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HtzRock, 2, 0));
	w8(a0 + width_pixels, 48 / 2);
	w32(a0 + objoff_3C, Obj32_VelArray1);
	if (r8(Current_Zone) == chemical_plant_zone) {
		w32(a0 + mappings, Obj32_MapUnc_23886);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CPZMetalBlock, 3, 0));
		w8(a0 + width_pixels, 32 / 2);
		w32(a0 + objoff_3C, Obj32_VelArray2);
	}
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	Obj32_Main();
}

/* loc_23582: */
void Obj32_Main(void)
{
	w16(a0 + objoff_38, r16(Chain_Bonus_counter));
	w8(a0 + breakableblock_mainchar_anim, r8(MainCharacter + anim));
	w8(a0 + breakableblock_sidekick_anim, r8(Sidekick + anim));
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	SETW(d2, 0x10);
	SETW(d3, 0x11);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask); /* is at least one player standing on the object? */
	if (B(d0) != 0) {
		Obj32_SupportingSomeone();
		return;
	}
/* BranchTo2_JmpTo9_MarkObjGone: */
	MarkObjGone();
}

/* loc_235BC: */
void Obj32_SupportingSomeone(void)
{
	if (B(d0) != standing_mask) { /* are BOTH players standing on the object? */
		Obj32_SupportingOnePlayerOnly(); /* if not, branch */
		return;
	}
	if (r8(a0 + breakableblock_mainchar_anim) != AniIDSonAni_Roll) {
		if (r8(a0 + breakableblock_sidekick_anim) != AniIDSonAni_Roll) {
			MarkObjGone(); /* BranchTo2_JmpTo9_MarkObjGone */
			return;
		}
	}
	a1 = MainCharacter; /* a1=character */
	SETB(d0, r8(a0 + breakableblock_mainchar_anim));
	Obj32_SetCharacterOffBlock();
	a1 = Sidekick; /* a1=character */
	SETB(d0, r8(a0 + breakableblock_sidekick_anim));
	Obj32_SetCharacterOffBlock();
	Obj32_Destroy();
}

/* loc_235EA: */
void Obj32_SupportingOnePlayerOnly(void)
{
	SETB(d1, B(d0));
	SETB(d1, B(d1) & p1_standing); /* is the main character standing on the object? */
	if (B(d1) == 0) {
		Obj32_SupportingSidekick(); /* if not, branch */
		return;
	}
	if (r8(a0 + breakableblock_mainchar_anim) != AniIDSonAni_Roll) {
		MarkObjGone(); /* BranchTo2_JmpTo9_MarkObjGone */
		return;
	}
	a1 = MainCharacter; /* a1=character */
	Obj32_BouncePlayer();
	Obj32_Destroy();
}

/* loc_23602: */
void Obj32_SetCharacterOffBlock(void)
{
	if (B(d0) != AniIDSonAni_Roll) {
		Obj32_SetInAir();
		return;
	}
	Obj32_BouncePlayer();
}

/* loc_23608: */
void Obj32_BouncePlayer(void)
{
	w8(a1 + status, r8(a1 + status) | 1 << status_player_rolling);
	w8(a1 + y_radius, 28 / 2);
	w8(a1 + x_radius, 14 / 2);
	w8(a1 + anim, AniIDSonAni_Roll);
	w16(a1 + y_vel, -0x300);
	Obj32_SetInAir();
}

/* loc_2363A: */
void Obj32_SupportingSidekick(void)
{
	SETB(d0, B(d0) & p2_standing); /* is the sidekick standing on the object? (at this point, it should...) */
	if (B(d0) == 0) {
		MarkObjGone(); /* if, by miracle, he's not, branch */
		return;
	}
	if (r8(a0 + breakableblock_sidekick_anim) != 2) {
		MarkObjGone();
		return;
	}
	a1 = Sidekick; /* a1=character */
	Obj32_BouncePlayer();
	Obj32_Destroy();
}

/* loc_23652: */
void Obj32_Destroy(void)
{
	w16(Chain_Bonus_counter, r16(a0 + objoff_38));
	w8(a0 + status, r8(a0 + status) & (u8)~standing_mask);
	a4 = r32(a0 + objoff_3C);
	BreakObjectToPieces();
	SmashableObject_LoadPoints();
	Obj32_Fragment();
}

/* loc_2366A: */
void Obj32_Fragment(void)
{
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* loc_236A8: */
void SmashableObject_LoadPoints(void)
{
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_Points); /* load obj29 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	SETW(d2, r16(Chain_Bonus_counter));
	w16(Chain_Bonus_counter, r16(Chain_Bonus_counter) + 2);
	if (W(d2) >= 6)
		d2 = 6;
	d0 = 0;
	SETW(d0, r16(SmashableObject_ScoreBonus + EXT16(W(d2))));
	if (r16(Chain_Bonus_counter) >= 0x20) {
		SETW(d0, 1000);
		d2 = 0xA;
	}
	AddPoints();
	SETW(d2, W(d2) >> 1);
	w8(a1 + mapping_frame, B(d2));
}

/*
 * Object 1A - Collapsing platform from HPZ (and GHZ, OOZ)
 * Object 1F - Collapsing platform from ARZ, MCZ and OOZ (and MZ, SLZ and SBZ)
 * s2.asm: Obj1A (Sprite_108BC), Obj1A_Init, Obj1A_Main, sub_1099E,
 * Obj1A_Fragment, sub_109DC, Obj1A_FragmentFall, Obj1F (Sprite_10A08),
 * Obj1F_Init, Obj1F_Main, sub_10AF8, Obj1F_Fragment, sub_10B36,
 * Obj1F_FragmentFall, Obj1F_CreateFragments, Obj1A_CreateFragments.
 *
 * collapsing_platform_delay_pointer = objoff_34
 * collapsing_platform_delay_counter = objoff_38
 * collapsing_platform_stood_on_flag = objoff_3A
 * collapsing_platform_slope_pointer = objoff_3C
 */
#include "s2.h"

/* FIX: ghz_collapsing_platform_width - GHZ collapsing platform is too wide, player teleports down when running off it */

static void CollapsingPlatform_CreateFragments(void);

/* Sprite_108BC: */
void Obj1A(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_108CA: Obj1A_Index */
	SETW(d1, r16(Obj1A_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj1A_Init(); break;
	case 2: Obj1A_Main(); break;
	case 4: Obj1A_Fragment(); break;
	default: not_yet_fatal("Obj1A: routine outside Obj1A_Index");
	}
}

/* loc_108D0: */
void Obj1A_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj1A_MapUnc_10C6C);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 2, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	w8(a0 + collapsing_platform_delay_counter, 7);
	w8(a0 + mapping_frame, r8(a0 + subtype));
	w32(a0 + collapsing_platform_delay_pointer, Obj1A_DelayData);
	if (r8(Current_Zone) == hidden_palace_zone) {
		w32(a0 + mappings, Obj1A_MapUnc_1101C);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HPZPlatform, 2, 0));
		Adjust2PArtPointer();
		w8(a0 + width_pixels, 96 / 2);
		w32(a0 + collapsing_platform_slope_pointer, Obj1A_HPZ_SlopeData);
		w32(a0 + collapsing_platform_delay_pointer, Obj1A_HPZ_DelayData);
		Obj1A_Main();
		return;
	}
	if (r8(Current_Zone) == oil_ocean_zone) {
		w32(a0 + mappings, Obj1F_MapUnc_110C6);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_OOZPlatform, 3, 0));
		Adjust2PArtPointer();
		w8(a0 + width_pixels, 128 / 2);
		w32(a0 + collapsing_platform_slope_pointer, Obj1A_OOZ_SlopeData);
		Obj1A_Main();
		return;
	}
	w32(a0 + collapsing_platform_slope_pointer, Obj1A_GHZ_SlopeData);
	if (fix.ghz_collapsing_platform_width) {
		w8(a0 + width_pixels, 96 / 2);
	} else {
		/* This is too wide, causing the player to teleport downwards when
		 * running off the platform. Sonic 1 used a width of $30 for the
		 * collision and $64 for width_pixels, but in Sonic 2 they must be
		 * the same. $64 seems to be overkill, as $30 still results in good
		 * sprite culling. */
		w8(a0 + width_pixels, 104 / 2);
	}
	w8(a0 + y_radius, 112 / 2);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_explicit_height);
	Obj1A_Main();
}

/* loc_1097C: */
void Obj1A_Main(void)
{
	if (r8(a0 + collapsing_platform_stood_on_flag) != 0) {
		if (r8(a0 + collapsing_platform_delay_counter) == 0) {
			Obj1A_CreateFragments(); /* time up; collapse */
			return;
		}
		w8(a0 + collapsing_platform_delay_counter, r8(a0 + collapsing_platform_delay_counter) - 1);
	}
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) != 0)
		w8(a0 + collapsing_platform_stood_on_flag, 1);
	sub_1099E();
}

void sub_1099E(void)
{
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	a2 = r32(a0 + collapsing_platform_slope_pointer); /* a2=object */
	SETW(d4, r16(a0 + x_pos));
	SlopedPlatform();
	MarkObjGone();
}

/* loc_109B4: */
void Obj1A_Fragment(void)
{
	if (r8(a0 + collapsing_platform_delay_counter) == 0) {
		Obj1A_FragmentFall(); /* time up; collapse */
		return;
	}
	if (r8(a0 + collapsing_platform_stood_on_flag) == 0) {
		w8(a0 + collapsing_platform_delay_counter, r8(a0 + collapsing_platform_delay_counter) - 1);
		DisplaySprite();
		return;
	}
	sub_1099E();
	w8(a0 + collapsing_platform_delay_counter, r8(a0 + collapsing_platform_delay_counter) - 1);
	if (r8(a0 + collapsing_platform_delay_counter) != 0)
		return;
	a1 = MainCharacter; /* a1=character */
	sub_109DC();
	a1 = Sidekick; /* a1=character */
	sub_109DC();
}

void sub_109DC(void)
{
	if (!(r8(a1 + status) & (1 << status_player_on_object)))
		return;
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	w8(a1 + prev_anim, AniIDSonAni_Run); /* Force player's animation to restart */
}

/* loc_109F8: */
void Obj1A_FragmentFall(void)
{
	ObjectMoveAndFall();
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* Sprite_10A08: */
void Obj1F(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_10A16: Obj1F_Index */
	SETW(d1, r16(Obj1F_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj1F_Init(); break;
	case 2: Obj1F_Main(); break;
	case 4: Obj1F_Fragment(); break;
	default: not_yet_fatal("Obj1F: routine outside Obj1F_Index");
	}
}

/* loc_10A1C: */
void Obj1F_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj1F_MapUnc_10F0C);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_MZ_Platform, 2, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	w8(a0 + collapsing_platform_delay_counter, 7);
	w8(a0 + width_pixels, 136 / 2);
	a4 = Obj1F_DelayData_EvenSubtype;
	if (r8(a0 + subtype) & 1)
		a4 = Obj1F_DelayData_OddSubtype;
	w32(a0 + collapsing_platform_delay_pointer, a4);
	if (r8(Current_Zone) == oil_ocean_zone) {
		w32(a0 + mappings, Obj1F_MapUnc_110C6);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_OOZPlatform, 3, 0));
		Adjust2PArtPointer();
		w8(a0 + width_pixels, 128 / 2);
		w32(a0 + collapsing_platform_delay_pointer, Obj1F_OOZ_DelayData);
	}
	if (r8(Current_Zone) == mystic_cave_zone) {
		w32(a0 + mappings, Obj1F_MapUnc_11106);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_MCZCollapsePlat, 3, 0));
		Adjust2PArtPointer();
		w8(a0 + width_pixels, 64 / 2);
		w32(a0 + collapsing_platform_delay_pointer, Obj1F_MCZ_DelayData);
	}
	if (r8(Current_Zone) == aquatic_ruin_zone) {
		w32(a0 + mappings, Obj1F_MapUnc_1115E);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 2, 0));
		Adjust2PArtPointer();
		w8(a0 + width_pixels, 64 / 2);
		w32(a0 + collapsing_platform_delay_pointer, Obj1F_ARZ_DelayData);
	}
	Obj1F_Main();
}

/* loc_10AD6: */
void Obj1F_Main(void)
{
	if (r8(a0 + collapsing_platform_stood_on_flag) != 0) {
		if (r8(a0 + collapsing_platform_delay_counter) == 0) {
			Obj1F_CreateFragments(); /* time up; collapse */
			return;
		}
		w8(a0 + collapsing_platform_delay_counter, r8(a0 + collapsing_platform_delay_counter) - 1);
	}
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) != 0)
		w8(a0 + collapsing_platform_stood_on_flag, 1);
	sub_10AF8();
}

void sub_10AF8(void)
{
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d3, 0x10);
	SETW(d4, r16(a0 + x_pos));
	PlatformObject();
	MarkObjGone();
}

/* loc_10B0E: */
void Obj1F_Fragment(void)
{
	if (r8(a0 + collapsing_platform_delay_counter) == 0) {
		Obj1F_FragmentFall(); /* time up; collapse */
		return;
	}
	if (r8(a0 + collapsing_platform_stood_on_flag) == 0) {
		w8(a0 + collapsing_platform_delay_counter, r8(a0 + collapsing_platform_delay_counter) - 1);
		DisplaySprite();
		return;
	}
	sub_10AF8();
	w8(a0 + collapsing_platform_delay_counter, r8(a0 + collapsing_platform_delay_counter) - 1);
	if (r8(a0 + collapsing_platform_delay_counter) != 0)
		return;
	a1 = MainCharacter; /* a1=character */
	sub_10B36();
	a1 = Sidekick; /* a1=character */
	sub_10B36();
}

void sub_10B36(void)
{
	if (!(r8(a1 + status) & (1 << status_player_on_object)))
		return;
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	w8(a1 + prev_anim, AniIDSonAni_Run); /* Force player's animation to restart */
}

/* loc_10B52: */
void Obj1F_FragmentFall(void)
{
	ObjectMoveAndFall();
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* loc_10B62: */
void Obj1F_CreateFragments(void)
{
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
	CollapsingPlatform_CreateFragments();
}

/* loc_10B68: */
void Obj1A_CreateFragments(void)
{
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 2);
	CollapsingPlatform_CreateFragments();
}

/* The common part of Obj1F_CreateFragments and Obj1A_CreateFragments. */
static void CollapsingPlatform_CreateFragments(void)
{
	a4 = r32(a0 + collapsing_platform_delay_pointer);
	d0 = 0;
	SETB(d0, r8(a0 + mapping_frame));
	SETW(d0, W(d0) + W(d0));
	a3 = r32(a0 + mappings);
	a3 += EXT16(r16(a3 + EXT16(W(d0))));
	SETW(d1, r16(a3));
	a3 += 2;
	SETW(d1, W(d1) - 1);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_static_mappings);
	SETB(d4, r8(a0 + id));
	SETB(d5, r8(a0 + render_flags));
	a1 = a0;
	goto fragment_setup;

	do {
		if (!AllocateObject())
			goto fragment_done;
		a3 += 8;
fragment_setup:
		w8(a1 + routine, 4);
		w8(a1 + id, B(d4)); /* load obj1F */
		w32(a1 + mappings, a3);
		w8(a1 + render_flags, B(d5));
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + art_tile, r16(a0 + art_tile));
		w8(a1 + priority, r8(a0 + priority));
		w8(a1 + width_pixels, r8(a0 + width_pixels));
		w8(a1 + y_radius, r8(a0 + y_radius));
		w8(a1 + collapsing_platform_delay_counter, r8(a4));
		a4 += 1;
		if (a1 < a0)
			DisplaySprite2();
	} while (dbf(&d1));

fragment_done:
	DisplaySprite();
	SETW(d0, SndID_Smash);
	PlaySound();
}

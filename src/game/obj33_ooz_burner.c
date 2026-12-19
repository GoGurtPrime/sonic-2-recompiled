/*
 * Object 33 - Green platform from OOZ (burner lid with its flame).
 * s2.asm: Obj33 (Sprite_23AF4) .. Obj33_FlameOff.
 */
#include "s2.h"

static void Obj33_Init(void);
static void Obj33_Main(void);
static void Obj33_Flame(void);
static void loc_23BC6(void);
static void loc_23BEA(void);
static void loc_23C26(void);
static void loc_23C26_Char(void);
static void loc_23CA0(void);
static void loc_23D20(void);
static void loc_23D60(void);
static void Obj33_FlameOff(void);

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

void Obj33(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj33_Index + EXT16(W(d0))));
	/* off_23B02: */
	switch (W(d0)) {
	case 0: Obj33_Init(); break;
	case 2: Obj33_Main(); break;
	case 4: Obj33_Flame(); break;
	default: not_yet_fatal("Obj33: routine outside Obj33_Index");
	}
}

/* loc_23B08: */
static void Obj33_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj33_MapUnc_23DDC);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_BurnerLid, 3, 0));
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 3);
	w8(a0 + width_pixels, 48 / 2);
	w16(a0 + objoff_30, r16(a0 + y_pos));
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_36, 0x78);
	if (r8(a0 + subtype) != 0)
		w8(a0 + routine_secondary, 4);
	if (AllocateObjectAfterCurrent()) {
		w8(a1 + id, r8(a0 + id)); /* load obj33 */
		w8(a1 + routine, 4);
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + y_pos, r16(a1 + y_pos) - 0x10);
		w32(a1 + mappings, Obj33_MapUnc_23DF0);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_OOZBurn, 3, 0));
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + priority, 4);
		w8(a1 + width_pixels, 32 / 2);
		w32(a1 + objoff_3C, a0);
	}
	Obj33_Main();
}

/* loc_23B90: */
static void Obj33_Main(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(Obj33_Modes + EXT16(W(d0))));
	/* off_23BBC: Obj33_Modes */
	switch (W(d0)) {
	case 0: loc_23BC6(); break;
	case 2: loc_23BEA(); break;
	case 4: loc_23C26(); break;
	case 6: loc_23D20(); break;
	case 8: break; /* return_23D98 */
	default: not_yet_fatal("Obj33: routine_secondary outside Obj33_Modes");
	}
	SETW(d4, saved_x);
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	d2 = 8;
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SolidObject();
	MarkObjGone();
}

static void loc_23BC6(void)
{
	w16(a0 + objoff_36, r16(a0 + objoff_36) - 1);
	if ((s16)r16(a0 + objoff_36) >= 0)
		return;
	w16(a0 + objoff_36, 0x78);
	w32(a0 + objoff_32, (u32)-0x96800);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	SETW(d0, SndID_OOZLidPop);
	PlaySoundLocal();
}

static void loc_23BEA(void)
{
	d1 = r32(a0 + y_pos);
	d1 += r32(a0 + objoff_32);
	w32(a0 + y_pos, d1);
	w32(a0 + objoff_32, r32(a0 + objoff_32) + 0x3800);
	SWAP(d1);
	if (W(d1) < r16(a0 + objoff_30))
		return;
	d0 = r32(a0 + objoff_32);
	if (d0 < 0x10000)
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) - 2);
	d0 >>= 2;
	d0 = (u32)-(s32)d0;
	w32(a0 + objoff_32, d0);
	w16(a0 + y_pos, r16(a0 + objoff_30));
}

static void loc_23C26(void)
{
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, W(d2));
	SETW(d2, W(d2) - 0x10);
	SETW(d3, W(d3) + 0x10);
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0)
		return;
	if (B(d0) == standing_mask) {
		loc_23CA0();
		return;
	}
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	loc_23C26_Char();
	a1 = Sidekick; /* a1=character */
	SETB(d6, B(d6) + (p2_standing_bit - p1_standing_bit));
	loc_23C26_Char();
}

/* the '+' subroutine of loc_23C26 */
static void loc_23C26_Char(void)
{
	if (!(r8(a0 + status) & (1 << (d6 & 7))))
		return;
	SETW(d0, r16(a1 + x_pos));
	if (W(d0) < W(d2))
		return;
	if (W(d0) >= W(d3))
		return;

	w8(a1 + obj_control, 1);
	w16(a1 + inertia, 0);
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	w8(a1 + art_tile, r8(a1 + art_tile) & ~(1 << high_priority_bit));
	w32(a0 + objoff_32, (u32)-0x96800);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	SETW(d0, SndID_OOZLidPop);
	PlaySoundLocal();
}

static void loc_23CA0(void)
{
	a1 = MainCharacter; /* a1=character */
	SETW(d0, r16(a1 + x_pos));
	if (W(d0) < W(d2))
		return;
	if (W(d0) >= W(d3))
		return;
	a2 = Sidekick; /* a2=character */
	SETW(d0, r16(a2 + x_pos));
	if (W(d0) < W(d2))
		return;
	if (W(d0) >= W(d3))
		return;

	w8(a1 + obj_control, 1);
	w16(a1 + inertia, 0);
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	w8(a1 + art_tile, r8(a1 + art_tile) & ~(1 << high_priority_bit));
	w8(a2 + obj_control, 1);
	w16(a2 + inertia, 0);
	w16(a2 + x_vel, 0);
	w16(a2 + y_vel, 0);
	w8(a2 + status, r8(a2 + status) & ~(1 << status_player_pushing));
	w8(a2 + art_tile, r8(a2 + art_tile) & ~(1 << high_priority_bit));
	w32(a0 + objoff_32, (u32)-0x96800);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	SETW(d0, SndID_OOZLidPop);
	PlaySoundLocal();
}

static void loc_23D20(void)
{
	d1 = r32(a0 + y_pos);
	d1 += r32(a0 + objoff_32);
	w32(a0 + y_pos, d1);
	w32(a0 + objoff_32, r32(a0 + objoff_32) + 0x3800);
	SWAP(d1);
	SETW(d0, r16(a0 + objoff_30));
	SETW(d0, W(d0) - 0x7D);
	if (W(d1) != W(d0))
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	a1 = MainCharacter; /* a1=character */
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & p1_standing);
	loc_23D60();
	a1 = Sidekick; /* a1=character */
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & p2_standing);
	loc_23D60();
}

static void loc_23D60(void)
{
	if (B(d0) == 0)
		return;
	w16(a1 + x_pos, r16(a0 + x_pos));
	w8(a1 + anim, AniIDSonAni_Roll);
	w16(a1 + inertia, 0x800);
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w16(a1 + y_vel, (u16)-0x1000);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a1 + obj_control, 0);
	SETW(d0, SndID_Spring);
	PlaySoundLocal();
}

/* loc_23D9A: */
static void Obj33_Flame(void)
{
	a1 = r32(a0 + objoff_3C); /* a1=object */
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - r16(a1 + y_pos));
	if ((s16)W(d0) < 0x14) {
		Obj33_FlameOff();
		return;
	}
	w8(a0 + collision_flags, col_16x8 | col_hurt);
	a1 = Ani_obj33;
	AnimateSprite();
	MarkObjGone();
}

/* loc_23DC2: */
static void Obj33_FlameOff(void)
{
	w8(a0 + collision_flags, col_none);
	w8(a0 + anim_frame, 0);
}

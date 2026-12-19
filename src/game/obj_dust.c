/*
 * Object 08 - Water splash in Aquatic Ruin Zone, Spindash dust.
 * s2.asm: Obj08 (Sprite_1DD20) .. Obj08_LoadDustOrSplashArt.
 *
 * obj08_previous_frame = objoff_30
 * obj08_dust_timer = objoff_32
 * obj08_belongs_to_tails = objoff_34
 * obj08_vram_address = objoff_3C
 */
#include "s2.h"

static void Obj08_Init(void);
static void Obj08_Main(void);
static void Obj08_Display(void);
static void Obj08_ResetDisplayMode(void);
static void Obj08_CheckSkid(void);
static void Obj08_LoadDustOrSplashArt(void);

/* Sprite_1DD20: */
void Obj08(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj08_Index + EXT16(W(d0))));
	/* off_1DD2E: Obj08_Index */
	switch (index) {
	case 0: Obj08_Init(); break;
	case 2: Obj08_Main(); break;
	case 4: DeleteObject(); break; /* BranchTo16_DeleteObject */
	case 6: Obj08_CheckSkid(); break;
	default: not_yet_fatal("Obj08: routine outside Obj08_Index");
	}
}

/* loc_1DD36: */
static void Obj08_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj08_MapUnc_1DF5E);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 1);
	w8(a0 + width_pixels, 32 / 2);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SonicDust, 0, 0));
	w16(a0 + parent, (u16)MainCharacter);
	w16(a0 + obj08_vram_address, tiles_to_bytes(ArtTile_ArtNem_SonicDust));
	if (a0 != Sonic_Dust) {
		w8(a0 + obj08_belongs_to_tails, 1);
		if (r16(Player_mode) != 2) {
			w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_TailsDust, 0, 0));
			w16(a0 + parent, (u16)Sidekick);
			w16(a0 + obj08_vram_address, tiles_to_bytes(ArtTile_ArtNem_TailsDust));
		}
	}
	Adjust2PArtPointer();
	Obj08_Main();
}

/* loc_1DD90: */
static void Obj08_Main(void)
{
	u16 index;

	a2 = EXT16(r16(a0 + parent)); /* a2=character */
	d0 = 0;
	SETB(d0, r8(a0 + anim)); /* use current animation as a secondary routine counter */
	SETW(d0, W(d0) + W(d0));
	index = W(d0);
	SETW(d1, r16(Obj08_DisplayModes + EXT16(W(d0))));
	/* off_1DDA4: Obj08_DisplayModes */
	switch (index) {
	case 0:
		Obj08_Display();
		return;

	case 2:
	/* loc_1DDAC: Obj08_MdSplash: */
		w16(a0 + y_pos, r16(Water_Level_1));
		if (r8(a0 + prev_anim) != 0) {
			Obj08_Display();
			return;
		}
		w16(a0 + x_pos, r16(a2 + x_pos));
		w8(a0 + status, 0);
		w16(a0 + art_tile, r16(a0 + art_tile) & drawing_mask);
		Obj08_Display();
		return;

	case 4:
	/* loc_1DDCC: Obj08_MdSpindashDust: */
		if (r8(a2 + air_left) < 12) {
			Obj08_ResetDisplayMode();
			return;
		}
		if (r8(a2 + routine) >= 4) {
			Obj08_ResetDisplayMode();
			return;
		}
		if (r8(a2 + spindash_flag) == 0) {
			Obj08_ResetDisplayMode();
			return;
		}
		w16(a0 + x_pos, r16(a2 + x_pos));
		w16(a0 + y_pos, r16(a2 + y_pos));
		w8(a0 + status, r8(a2 + status));
		w8(a0 + status, r8(a0 + status) & (1 << status_npc_x_flip));
		if (r8(a0 + obj08_belongs_to_tails) != 0)
			w16(a0 + y_pos, r16(a0 + y_pos) - 4); /* Tails is shorter than Sonic */
		if (r8(a0 + prev_anim) != 0) {
			Obj08_Display();
			return;
		}
		w16(a0 + art_tile, r16(a0 + art_tile) & drawing_mask);
		if ((s16)r16(a2 + art_tile) >= 0) {
			Obj08_Display();
			return;
		}
		w16(a0 + art_tile, r16(a0 + art_tile) | high_priority);
		Obj08_Display();
		return;

	case 6:
	/* loc_1DE20: Obj08_MdSkidDust: */
		if (r8(a2 + air_left) < 12) {
			Obj08_ResetDisplayMode();
			return;
		}
		Obj08_Display();
		return;

	default:
		not_yet_fatal("Obj08_Main: anim outside Obj08_DisplayModes");
	}
}

/* loc_1DE28: */
static void Obj08_Display(void)
{
	a1 = Ani_obj08;
	AnimateSprite();
	Obj08_LoadDustOrSplashArt();
	DisplaySprite();
}

/* loc_1DE3E: */
static void Obj08_ResetDisplayMode(void)
{
	w8(a0 + anim, 0);
}

/* loc_1DE4A: */
static void Obj08_CheckSkid(void)
{
	a2 = EXT16(r16(a0 + parent)); /* a2=character */
	if (r8(a2 + anim) != AniIDSonAni_Stop) { /* SonAni_Stop */
		w8(a0 + routine, 2);
		w8(a0 + obj08_dust_timer, 0);
		return;
	}

/* loc_1DE64: Obj08_SkidDust: */
	w8(a0 + obj08_dust_timer, r8(a0 + obj08_dust_timer) - 1);
	if ((s8)r8(a0 + obj08_dust_timer) >= 0)
		goto loc_1DEE0;
	w8(a0 + obj08_dust_timer, 3);
	if (!AllocateObject())
		goto loc_1DEE0;
	w8(a1 + id, r8(a0 + id)); /* load obj08 */
	w16(a1 + x_pos, r16(a2 + x_pos));
	w16(a1 + y_pos, r16(a2 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) + 0x10);
	if (r8(a0 + obj08_belongs_to_tails) != 0)
		w16(a1 + y_pos, r16(a1 + y_pos) - 4); /* Tails is shorter than Sonic */
	w8(a1 + status, 0);
	w8(a1 + anim, 3);
	w8(a1 + routine, r8(a1 + routine) + 2);
	w32(a1 + mappings, r32(a0 + mappings));
	w8(a1 + render_flags, r8(a0 + render_flags));
	w8(a1 + priority, 1);
	w8(a1 + width_pixels, 8 / 2);
	w16(a1 + art_tile, r16(a0 + art_tile));
	w16(a1 + parent, r16(a0 + parent));
	w16(a1 + art_tile, r16(a1 + art_tile) & drawing_mask);
	if ((s16)r16(a2 + art_tile) >= 0)
		goto loc_1DEE0;
	w16(a1 + art_tile, r16(a1 + art_tile) | high_priority);

loc_1DEE0:
	Obj08_LoadDustOrSplashArt();
}

/* loc_1DEE4: */
static void Obj08_LoadDustOrSplashArt(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + mapping_frame));
	if (B(d0) == r8(a0 + obj08_previous_frame))
		return;
	w8(a0 + obj08_previous_frame, B(d0));
	a2 = Obj08_MapRUnc_1E074;
	SETW(d0, W(d0) + W(d0));
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d5, W(d5) - 1);
	if ((s16)W(d5) < 0)
		return;
	SETW(d4, r16(a0 + obj08_vram_address));
	do {
		d1 = 0;
		SETW(d1, r16(a2));
		a2 += 2;
		SETW(d3, W(d1));
		SETW(d3, W(d3) >> 8);
		SETW(d3, W(d3) & 0xF0);
		SETW(d3, W(d3) + 0x10);
		SETW(d1, W(d1) & 0xFFF);
		d1 <<= 5;
		d1 += ArtUnc_SplashAndDust;
		SETW(d2, W(d4));
		SETW(d4, W(d4) + W(d3));
		SETW(d4, W(d4) + W(d3));
		QueueDMATransfer();
	} while (dbf(&d5));
/* return_1DF36: */
}

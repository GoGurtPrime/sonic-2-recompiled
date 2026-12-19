/*
 * Object 83 - 3 adjoined platforms from ARZ that rotate in a circle.
 * s2.asm: Obj83 (Sprite_2A4FC) .. Obj83_PlatformSubObject.
 */
#include "s2.h"

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* Sprite_2A4FC: */
void Obj83(void)
{
	if (r8(a0 + render_flags) & (1 << render_flags_multi_sprite)) {
		/* .isMultispriteObject: */
		SETW(d0, object_display_list_size * 5);
		DisplaySprite3();
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj83_Index + EXT16(W(d0))));
	/* off_2A51C: Obj83_Index */
	switch (W(d0)) {
	case 0: Obj83_Init(); break;
	case 2: Obj83_Main(); break;
	case 4: Obj83_PlatformSubObject(); break;
	default: not_yet_fatal("Obj83: routine outside Obj83_Index");
	}
}

/* loc_2A522: */
void Obj83_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj15_Obj83_MapUnc_1021E);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	w8(a0 + width_pixels, 64 / 2);
	w16(a0 + Obj83_initial_x_pos, r16(a0 + x_pos));
	w16(a0 + Obj83_initial_y_pos, r16(a0 + y_pos));

	/* Setup subtype variables (rotation speed and other unused variable) */
	SETB(d1, r8(a0 + subtype));
	SETB(d0, B(d1));
	SETW(d1, W(d1) & 0xF); /* The lower 4 bits of subtype are unused, making these instructions useless */
	SETB(d0, B(d0) & 0xF0);
	SETW(d0, EXT8(B(d0)));
	SETW(d0, W(d0) << 3);
	w16(a0 + Obj83_speed, W(d0));

	/* Set angle according to X-flip and Y-flip */
	SETB(d0, r8(a0 + status));
	{
		u8 v = B(d0);
		unsigned n = (status_npc_y_flip + 1) & 7;
		SETB(d0, (u8)(v >> n | v << (8 - n)));
	}
	SETB(d0, B(d0) & 0xC0);
	w8(a0 + angle, B(d0));

	/* Create child object (chain multisprite) */
	if (AllocateObjectAfterCurrent()) {
		w8(a1 + id, r8(a0 + id)); /* load obj83 */
		w32(a1 + mappings, r32(a0 + mappings));
		w16(a1 + art_tile, r16(a0 + art_tile));
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_multi_sprite);
		w8(a1 + mainspr_width, 128 / 2);
		d1 = 8;
		w8(a1 + mainspr_childsprites, B(d1));
		SETW(d1, W(d1) - 1);
		a2 = a1 + subspr_data;

		do {
			/* .nextChildSprite: */
			a2 += next_subspr - 2;
			w16(a2, 1); /* sub?_mapframe */
			a2 += 2;
		} while (dbf(&d1));

		w8(a1 + mainspr_mapframe, 1);
		w8(a1 + mainspr_height, 128 / 2);
		w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_explicit_height);
		w32(a0 + Obj83_childobjptr_chains, a1);

		/* Create remaining child objects: platform 2 and 3 */
		Obj83_LoadSubObject();
		w32(a0 + Obj83_childobjptr_platform2, a1);
		Obj83_LoadSubObject();
		w32(a0 + Obj83_childobjptr_platform3, a1);
	}
	/* .noRAMforChildObjects: */
	Obj83_Main();
}

/* loc_2A5DE: */
void Obj83_LoadSubObject(void)
{
	if (!AllocateObjectAfterCurrent())
		return; /* .noRAMforChildObject */
	w8(a1 + routine, r8(a1 + routine) + 4);
	w8(a1 + id, r8(a0 + id)); /* load obj */
	w32(a1 + mappings, r32(a0 + mappings));
	w16(a1 + art_tile, r16(a0 + art_tile));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + priority, 4);
	w8(a1 + width_pixels, 64 / 2);
	w16(a1 + Obj83_initial_x_pos, r16(a0 + x_pos));
	w16(a1 + Obj83_initial_y_pos, r16(a0 + y_pos));
	w16(a1 + Obj83_last_x_pos, r16(a0 + x_pos));
}

/* swap d0/d1, asr.l #4 both, as each row of chains does after CalcSine */
static void Obj83_ScaleSine(void)
{
	SWAP(d0);
	SWAP(d1);
	d0 = (u32)((s32)d0 >> 4);
	d1 = (u32)((s32)d1 >> 4);
}

/* loc_2A620: */
void Obj83_Main(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */
	d0 = 0;
	d1 = 0;
	SETW(d0, r16(a0 + Obj83_speed));
	w16(a0 + angle, r16(a0 + angle) + W(d0));
	SETW(d2, r16(a0 + Obj83_initial_y_pos));
	SETW(d3, r16(a0 + Obj83_initial_x_pos));
	d6 = 0;
	a1 = r32(a0 + Obj83_childobjptr_chains); /* a1=object */
	a2 = a1 + subspr_data;

	/* Update first row of chains */
	SETB(d0, r8(a0 + angle));
	CalcSine();
	Obj83_ScaleSine();
	d4 = d0;
	d5 = d1;
	SWAP(d4);
	SWAP(d5);
	SETW(d4, W(d4) + W(d2));
	SETW(d5, W(d5) + W(d3));
	w16(a1 + x_pos, W(d5)); /* update chainlink mainsprite x_pos */
	w16(a1 + y_pos, W(d4)); /* update chainlink mainsprite y_pos */
	d4 = d0;
	d5 = d1;
	d4 += d0;
	d5 += d1;
	d6 = 1; /* Update 2 chainlink childsprites (the third chainlink is the mainsprite, which has already been updated) */
	Obj83_UpdateChainSpritePosition();
	SWAP(d4);
	SWAP(d5);
	SETW(d4, W(d4) + W(d2));
	SETW(d5, W(d5) + W(d3));
	w16(a0 + x_pos, W(d5));
	w16(a0 + y_pos, W(d4));

	/* Update second row of chains */
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) + 256 / 3); /* 360 degrees = 256 */
	CalcSine();
	Obj83_ScaleSine();
	d4 = d0;
	d5 = d1;
	d6 = 2; /* Update 3 chainlink childsprites */
	Obj83_UpdateChainSpritePosition();
	SWAP(d4);
	SWAP(d5);
	SETW(d4, W(d4) + W(d2));
	SETW(d5, W(d5) + W(d3));
	a1 = r32(a0 + Obj83_childobjptr_platform2); /* a1=object */
	w16(a1 + x_pos, W(d5));
	w16(a1 + y_pos, W(d4));

	/* Update third row of chains */
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) - 256 / 3); /* 360 degrees = 256 */
	CalcSine();
	Obj83_ScaleSine();
	d4 = d0;
	d5 = d1;
	d6 = 2; /* Update 3 chainlink childsprites */
	Obj83_UpdateChainSpritePosition();
	SWAP(d4);
	SWAP(d5);
	SETW(d4, W(d4) + W(d2));
	SETW(d5, W(d5) + W(d3));
	a1 = r32(a0 + Obj83_childobjptr_platform3); /* a1=object */
	w16(a1 + x_pos, W(d5));
	w16(a1 + y_pos, W(d4));

	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	SETW(d2, 8);
	SETW(d3, 9);
	SETW(d4, saved_x);
	PlatformObject();
	if (r16(Two_player_mode) != 0) {
		DisplaySprite();
		return;
	}
	/* .notTwoPlayerMode: */
	SETW(d0, r16(a0 + Obj83_initial_x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= 0x280) {
		DisplaySprite();
		return;
	}
	/* .objectOffscreen: */
	a1 = r32(a0 + Obj83_childobjptr_chains); /* a1=object */
	DeleteObject2();
	DeleteObject();
}

/* loc_2A72E: */
void Obj83_UpdateChainSpritePosition(void)
{
	do {
		/* .nextChainSprite: */
		u32 saved_d4 = d4, saved_d5 = d5; /* movem.l d4-d5,-(sp) */
		SWAP(d4);
		SWAP(d5);
		SETW(d4, W(d4) + W(d2));
		SETW(d5, W(d5) + W(d3));
		w16(a2, W(d5)); /* sub?_x_pos */
		a2 += 2;
		w16(a2, W(d4)); /* sub?_y_pos */
		a2 += 2;
		d4 = saved_d4; d5 = saved_d5; /* movem.l (sp)+,d4-d5 */
		d4 += d0;
		d5 += d1;
		a2 += next_subspr - 4;
	} while (dbf(&d6));
}

/* loc_2A74E: Obj83_SubObject: */
void Obj83_PlatformSubObject(void)
{
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	SETW(d2, 8);
	SETW(d3, 9);
	SETW(d4, r16(a0 + Obj83_last_x_pos));
	PlatformObject();
	w16(a0 + Obj83_last_x_pos, r16(a0 + x_pos));
	SETW(d0, r16(a0 + Obj83_initial_x_pos));
	MarkObjGone2();
}

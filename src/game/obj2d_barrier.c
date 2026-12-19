/*
 * Object 2D - One way barrier from CPZ and DEZ (also HTZ, MTZ, ARZ).
 * s2.asm: Obj2D (Sprite_1169A), Obj2D_Init, Obj2D_Main, Obj2D_CheckCharacter.
 */
#include "s2.h"

/* FIX: barrier_subtype - CPZ and DEZ one-way barriers use the wrong subtype (frame) */

/* Sprite_1169A: */
void Obj2D(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_116A8: Obj2D_Index */
	SETW(d1, r16(Obj2D_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj2D_Init(); break;
	case 2: Obj2D_Main(); break;
	default: not_yet_fatal("Obj2D: routine outside Obj2D_Index");
	}
}

/* loc_116AC: */
void Obj2D_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj2D_MapUnc_11822);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HtzValveBarrier, 1, 0));
	w8(a0 + width_pixels, 16 / 2);
	if (r8(Current_Zone) == metropolis_zone || r8(Current_Zone) == metropolis_zone_2) {
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtKos_LevelArt, 3, 0));
		w8(a0 + width_pixels, 24 / 2);
	}
	if (r8(Current_Zone) == chemical_plant_zone) {
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_ConstructionStripes_2, 1, 0));
		w8(a0 + width_pixels, 16 / 2);
		if (fix.barrier_subtype) {
			/* This is sort of a hack. Chemical Plant and Death Egg use the
			 * wrong subtype, so a more proper fix would be to replace all
			 * instances with subtype 3. */
			w8(a0 + subtype, 3);
		}
	}
	if (r8(Current_Zone) == death_egg_zone) {
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_ConstructionStripes_1, 1, 0));
		w8(a0 + width_pixels, 16 / 2);
		if (fix.barrier_subtype) {
			/* This is sort of a hack. Chemical Plant and Death Egg use the
			 * wrong subtype, so a more proper fix would be to replace all
			 * instances with subtype 3. */
			w8(a0 + subtype, 3);
		}
	}
	if (r8(Current_Zone) == aquatic_ruin_zone) {
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_ARZBarrierThing, 1, 0));
		w8(a0 + width_pixels, 16 / 2);
	}
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + priority, 4);
	w16(a0 + objoff_32, r16(a0 + y_pos));
	w8(a0 + mapping_frame, r8(a0 + subtype));
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, W(d2));
	SETW(d2, W(d2) - 0x200);
	SETW(d3, W(d3) + 0x18);
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		SETW(d2, W(d2) - (u16)-0x1E8);
		SETW(d3, W(d3) + 0x1E8);
	}
	w16(a0 + objoff_38, W(d2));
	w16(a0 + objoff_3A, W(d3));
	Obj2D_Main();
}

/* loc_1175E: */
void Obj2D_Main(void)
{
	if (!(r8(a0 + status) & (1 << status_npc_x_flip))) {
		SETW(d2, r16(a0 + objoff_38));
		SETW(d3, r16(a0 + x_pos));
		if (r8(a0 + routine_secondary) != 0) /* check if barrier is moving up */
			SETW(d3, r16(a0 + objoff_3A));
	} else {
		SETW(d2, r16(a0 + x_pos));
		SETW(d3, r16(a0 + objoff_3A));
		if (r8(a0 + routine_secondary) != 0) /* check if barrier is moving up */
			SETW(d2, r16(a0 + objoff_38));
	}
	SETW(d4, r16(a0 + objoff_32));
	SETW(d5, W(d4));
	SETW(d4, W(d4) - 0x20);
	SETW(d5, W(d5) + 0x20);
	w8(a0 + routine_secondary, 0); /* set barrier to move down, check if characters are in area */
	a1 = MainCharacter; /* a1=character */
	Obj2D_CheckCharacter();
	a1 = Sidekick; /* a1=character */
	Obj2D_CheckCharacter();
	if (r8(a0 + routine_secondary) != 0) { /* check if barrier is moving up */
		if (r16(a0 + objoff_30) == 0x40) /* check if barrier is high enough */
			goto solid;
		w16(a0 + objoff_30, r16(a0 + objoff_30) + 8); /* move barrier up */
	} else {
		if (r16(a0 + objoff_30) == 0) /* check if barrier is not in original position */
			goto solid;
		w16(a0 + objoff_30, r16(a0 + objoff_30) - 8); /* move barrier down */
	}
	SETW(d0, r16(a0 + objoff_32)); /* set the barrier y position */
	SETW(d0, W(d0) - r16(a0 + objoff_30));
	w16(a0 + y_pos, W(d0));
solid:
	d1 = 0; /* perform solid object collision */
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	SETW(d2, 0x20);
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	MarkObjGone(); /* delete object if off screen */
}

/* sub_117F4: rect ltrb (d2, d4, d3, d5) */
void Obj2D_CheckCharacter(void)
{
	SETW(d0, r16(a1 + x_pos));
	if ((s16)W(d0) < (s16)W(d2))
		return;
	if (W(d0) >= W(d3))
		return;
	SETW(d0, r16(a1 + y_pos));
	if (W(d0) < W(d4))
		return;
	if (W(d0) >= W(d5))
		return;
	if ((s8)r8(a1 + obj_control) < 0)
		return;
	w8(a0 + routine_secondary, 2); /* set barrier to move up */
}

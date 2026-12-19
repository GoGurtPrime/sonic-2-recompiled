/*
 * Object 27 - An explosion, giving off an animal and 100 points
 * s2.asm: Obj27 (Sprite_21088) .. Obj27_Main.
 */
#include "s2.h"

/* Sprite_21088: */
void Obj27(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj27_Index + EXT16(W(d0))));
	/* off_21096: Obj27_States: Obj27_Index */
	switch (W(d0)) {
	case 0: Obj27_InitWithAnimal(); break;
	case 2: Obj27_Init(); break;
	case 4: Obj27_Main(); break;
	default: not_yet_fatal("Obj27: routine outside Obj27_Index");
	}
}

/* loc_2109C: Obj27_Init: */
void Obj27_InitWithAnimal(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj27_Init */
	if (AllocateObject()) { /* JmpTo2_AllocateObject */
		w8(a1 + id, ObjID_Animal); /* load obj28 (Animal and 100 points) */
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + objoff_3E, r16(a0 + objoff_3E)); /* Set by Touch_KillEnemy */
	}
	Obj27_Init();
}

/* loc_210BE: Obj27_Init2: */
void Obj27_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj27_Main */
	w32(a0 + mappings, Obj27_MapUnc_21120);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Explosion, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 1);
	w8(a0 + collision_flags, col_none);
	w8(a0 + width_pixels, 24 / 2);
	w8(a0 + anim_frame_duration, 3);
	w8(a0 + mapping_frame, 0);
	SETW(d0, SndID_Explosion);
	PlaySound();
	Obj27_Main();
}

/* loc_21102: */
void Obj27_Main(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) < 0) {
		w8(a0 + anim_frame_duration, 7);
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
		if (r8(a0 + mapping_frame) == 5) {
			DeleteObject(); /* JmpTo18_DeleteObject */
			return;
		}
	}
	/* + */
	DisplaySprite(); /* JmpTo10_DisplaySprite */
}

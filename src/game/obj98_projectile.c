/*
 * Object 98 - Projectile with optional gravity (EHZ coconut, CPZ spiny, etc.)
 * s2.asm: Obj98 (Sprite_376E8) .. Obj98_WallTurretShotMove.
 * The movement routine is a code pointer in objoff_2A (set by the spawner).
 */
#include "s2.h"

/* Sprite_376E8: */
void Obj98(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj98_Index + EXT16(W(d0))));
	/* off_376F6: Obj98_States: Obj98_Index */
	switch (W(d0)) {
	case 0x0: Obj98_Init(); break;
	case 0x2: Obj98_Main(); break;
	default:  not_yet_fatal("Obj98: routine outside Obj98_Index");
	}
}

/* loc_376FA: */
void Obj98_Init(void)
{
	LoadSubObject();
}

/* loc_376FE: */
void Obj98_Main(void)
{
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	a1 = r32(a0 + objoff_2A);
	/* dynamic call! to Obj98_NebulaBombFall, Obj98_TurtloidShotMove,
	 * Obj98_CoconutFall, Obj98_CluckerShotMove, Obj98_SpinyShotFall, or
	 * Obj98_WallTurretShotMove (or ObjectMove), assuming the code hasn't been
	 * changed */
	call_rom(a1);
	MarkObjGone();
}

/* for obj99
 * loc_37710: */
void Obj98_NebulaBombFall(void)
{
	/* bchg #palette_bit_0,art_tile(a0): a byte operation on the high byte */
	w8(a0 + art_tile, r8(a0 + art_tile) ^ (1 << palette_bit_0)); /* bypass the animation system and make it blink */
	ObjectMoveAndFall();
}

/* for obj9A
 * loc_3771A: */
void Obj98_TurtloidShotMove(void)
{
	ObjectMove();
	a1 = Ani_TurtloidShot;
	AnimateSprite();
}

/* for obj9D
 * loc_37728: */
void Obj98_CoconutFall(void)
{
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x20); /* apply gravity (less than normal) */
	ObjectMove();
}

/* for objAE
 * loc_37734: */
void Obj98_CluckerShotMove(void)
{
	ObjectMove();
	a1 = Ani_CluckerShot;
	AnimateSprite();
}

/* for objA6
 * loc_37742: */
void Obj98_SpinyShotFall(void)
{
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x20); /* apply gravity (less than normal) */
	ObjectMove();
	a1 = Ani_SpinyShot;
	AnimateSprite();
}

/* for objB8
 * loc_37756: */
void Obj98_WallTurretShotMove(void)
{
	ObjectMove();
	a1 = Ani_WallTurretShot;
	AnimateSprite();
}

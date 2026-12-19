/*
 * Object 8C - Whisp (blowfly badnik) from ARZ.
 * s2.asm: Obj8C (Sprite_36924) .. Obj8C_FlyAway.
 *
 * obj8C_timer = objoff_2A
 * obj8C_attacks_remaining = objoff_2B
 */
#include "s2.h"


/* Sprite_36924: */
void Obj8C(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj8C_Index + EXT16(W(d0))));
	/* off_36932: Obj8C_States: Obj8C_Index */
	switch (W(d0)) {
	case 0x0: Obj8C_Init(); break;
	case 0x2: Obj8C_WaitUntilOnscreen(); break;
	case 0x4: Obj8C_ChasePlayer(); break;
	case 0x6: Obj8C_WaitUntilTimerExpires(); break;
	case 0x8: Obj8C_FlyAway(); break;
	default:  not_yet_fatal("Obj8C: routine outside Obj8C_Index");
	}
}

/* loc_3693C: */
void Obj8C_Init(void)
{
	LoadSubObject();
	w8(a0 + obj8C_timer, 0x10);
	w8(a0 + obj8C_attacks_remaining, 4);
}

/* loc_3694E: */
void Obj8C_WaitUntilOnscreen(void)
{
	if (r8(a0 + render_flags) & (1 << render_flags_on_screen)) {
		loc_36970();
		return;
	}
	Obj8C_Animate();
}

/* loc_36958: */
void Obj8C_WaitUntilTimerExpires(void)
{
	w8(a0 + obj8C_timer, r8(a0 + obj8C_timer) - 1);
	if ((s8)r8(a0 + obj8C_timer) < 0) {
		loc_36970();
		return;
	}
	Obj8C_Animate();
}

/* loc_3695E: */
void Obj8C_Animate(void)
{
	a1 = Ani_obj8C;
	AnimateSprite();
	MarkObjGone();
}

void loc_36970(void)
{
	w8(a0 + obj8C_attacks_remaining, r8(a0 + obj8C_attacks_remaining) - 1);
	if ((s8)r8(a0 + obj8C_attacks_remaining) >= 0) {
		loc_36996();
		return;
	}
	w8(a0 + routine, 8);
	w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_x_flip));
	w16(a0 + y_vel, 0);
	w16(a0 + x_vel, (u16)-0x200);
	w16(a0 + y_vel, (u16)-0x200);
	Obj8C_FlyAway();
}

void loc_36996(void)
{
	w8(a0 + routine, 4);
	w16(a0 + y_vel, (u16)-0x100);
	w8(a0 + obj8C_timer, 96);
	Obj8C_ChasePlayer();
}

/* loc_369A8: */
void Obj8C_ChasePlayer(void)
{
	w8(a0 + obj8C_timer, r8(a0 + obj8C_timer) - 1);
	if ((s8)r8(a0 + obj8C_timer) < 0) {
		loc_369F8();
		return;
	}
	Obj_GetOrientationToPlayer();
	w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_x_flip));
	if (W(d0) != 0)
		w8(a0 + status, r8(a0 + status) | (1 << status_npc_x_flip));
	/* loc_369C2: */
	SETW(d2, r16(Obj8C_MovementDeltas + EXT16(W(d0))));
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d2));
	SETW(d2, r16(Obj8C_MovementDeltas + EXT16(W(d1))));
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d2));
	SETW(d0, 0x200);
	SETW(d1, W(d0));
	Obj_CapSpeed();
	ObjectMove();
	a1 = Ani_obj8C;
	AnimateSprite();
	MarkObjGone();
}

void loc_369F8(void)
{
	w8(a0 + routine, 6);
	RandomNumber();
	d0 = r32(RNG_seed);
	SETB(d0, B(d0) & 0x1F);
	w8(a0 + obj8C_timer, B(d0));
	Obj_MoveStop();
	a1 = Ani_obj8C;
	AnimateSprite();
	MarkObjGone();
}

/* loc_36A26: */
void Obj8C_FlyAway(void)
{
	ObjectMove();
	a1 = Ani_obj8C;
	AnimateSprite();
	MarkObjGone();
}

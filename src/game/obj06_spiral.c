/*
 * Object 06 - Rotating cylinder in MTZ, twisting spiral pathway in EHZ
 * s2.asm: Obj06 (Sprite_214C4) .. return_2191E.
 */
#include "s2.h"

static void Obj06_Spiral_Character(void);
static void Obj06_Cylinder_Character(void);

/* Sprite_214C4: */
void Obj06(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj06_Index + EXT16(W(d0))));
	/* off_214F4: Obj06_Index */
	switch (W(d0)) {
	case 0: Obj06_Init(); break;
	case 2: Obj06_Spiral(); break;
	case 4: Obj06_Cylinder(); break;
	default: not_yet_fatal("Obj06: routine outside Obj06_Index");
	}
	if (r16(Two_player_mode) == 0) {
		Obj06_ChkDel();
		return;
	}
}

/* seems to be an optimization to delete the object the instant it goes
 * offscreen only in 1-player mode, because it would screw up the other player
 * loc_214DA: */
void Obj06_ChkDel(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo19_DeleteObject */
		return;
	}
}

/* loc_214FA: */
void Obj06_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj06_Spiral */
	w8(a0 + width_pixels, 416 / 2);
	if ((s8)r8(a0 + subtype) >= 0) {
		Obj06_Spiral();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj06_Cylinder */
	Obj06_Cylinder();
}

/* spiral pathway from EHZ
 * loc_21512: */
void Obj06_Spiral(void)
{
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	Obj06_Spiral_Character();
	a1 = Sidekick; /* a1=character */
	SETB(d6, B(d6) + 1);
	Obj06_Spiral_Character();
}

/* the '+' in Obj06_Spiral, reached by bsr and by falling through */
static void Obj06_Spiral_Character(void)
{
	if (r8(a0 + status) & (1 << (d6 & 7))) {
		loc_215C0();
		return;
	}
	if (r8(a1 + status) & (1 << status_player_in_air))
		goto return_215BE;
	if (r8(a1 + status) & (1 << status_player_on_object))
		goto loc_21580;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if ((s16)r16(a1 + x_vel) < 0)
		goto loc_21556;
	if ((s16)W(d0) > -0xC0)
		goto return_215BE;
	if ((s16)W(d0) < -0xD0)
		goto return_215BE;
	goto loc_21562;

loc_21556:
	if ((s16)W(d0) < 0xC0)
		goto return_215BE;
	if ((s16)W(d0) > 0xD0)
		goto return_215BE;

loc_21562:
	SETW(d1, r16(a1 + y_pos));
	SETW(d1, W(d1) - r16(a0 + y_pos));
	SETW(d1, W(d1) - 0x10);
	if (W(d1) >= 0x30)
		goto return_215BE;
	if (r8(a1 + obj_control) != 0)
		goto return_215BE;
	RideObject_SetRide();
	return;

loc_21580:
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if ((s16)r16(a1 + x_vel) < 0)
		goto loc_2159C;
	if ((s16)W(d0) > -0xB0)
		goto return_215BE;
	if ((s16)W(d0) < -0xC0)
		goto return_215BE;
	goto loc_215A8;

loc_2159C:
	if ((s16)W(d0) < 0xB0)
		goto return_215BE;
	if ((s16)W(d0) > 0xC0)
		goto return_215BE;

loc_215A8:
	SETW(d1, r16(a1 + y_pos));
	SETW(d1, W(d1) - r16(a0 + y_pos));
	SETW(d1, W(d1) - 0x10);
	if (W(d1) >= 0x30)
		goto return_215BE;
	RideObject_SetRide();

return_215BE:
	return;
}

void loc_215C0(void)
{
	/* mvabs.w inertia(a1),d0 */
	SETW(d0, r16(a1 + inertia));
	if ((s16)W(d0) < 0)
		SETW(d0, -W(d0));
	if (W(d0) < 0x600) {
		Obj06_Spiral_CharacterFallsOff();
		return;
	}
	if (r8(a1 + status) & (1 << status_player_in_air)) {
		Obj06_Spiral_CharacterFallsOff();
		return;
	}
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + 0xD0);
	if ((s16)W(d0) < 0) {
		Obj06_Spiral_CharacterFallsOff();
		return;
	}
	if (W(d0) < 0x1A0) {
		Obj06_Spiral_MoveCharacter();
		return;
	}
	Obj06_Spiral_CharacterFallsOff();
}

/* loc_215EA: */
void Obj06_Spiral_CharacterFallsOff(void)
{
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a0 + status, r8(a0 + status) & ~(1 << (d6 & 7)));
	w8(a1 + flips_remaining, 0);
	w8(a1 + flip_speed, 4);
}

/* loc_21602: */
void Obj06_Spiral_MoveCharacter(void)
{
	if (!(r8(a1 + status) & (1 << status_player_on_object)))
		return; /* return_215BE */
	SETB(d1, r8(Obj06_CosineTable + EXT16(W(d0))));
	SETW(d1, EXT8(B(d1)));
	SETW(d2, r16(a0 + y_pos));
	SETW(d2, W(d2) + W(d1));
	d1 = 0;
	SETB(d1, r8(a1 + y_radius));
	SETW(d1, W(d1) - 0x13);
	SETW(d2, W(d2) - W(d1));
	w16(a1 + y_pos, W(d2));
	SETW(d0, W(d0) >> 3);
	SETW(d0, W(d0) & 0x3F);
	w8(a1 + flip_angle, r8(Obj06_FlipAngleTable + EXT16(W(d0))));
}

/* rotating meshed cage from MTZ
 * loc_21808: */
void Obj06_Cylinder(void)
{
	a1 = MainCharacter; /* a1=character */
	a2 = MTZCylinder_Angle_Sonic;
	d6 = p1_standing_bit;
	Obj06_Cylinder_Character();
	a1 = Sidekick; /* a1=character */
	a2 = MTZCylinder_Angle_Tails;
	SETB(d6, B(d6) + (p2_standing_bit - p1_standing_bit));
	Obj06_Cylinder_Character();
}

/* the '+' in Obj06_Cylinder, reached by bsr and by falling through */
static void Obj06_Cylinder_Character(void)
{
	if (r8(a0 + status) & (1 << (d6 & 7))) {
		loc_2188C();
		return;
	}
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if ((s16)W(d0) < -0xC0)
		return;
	if ((s16)W(d0) >= 0xC0)
		return;
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) + 60);
	SETW(d2, r16(a1 + y_pos));
	SETB(d1, r8(a1 + y_radius));
	SETW(d1, EXT8(B(d1)));
	SETW(d1, W(d1) + W(d2));
	SETW(d1, W(d1) + 4);
	{
		/* sub.w d1,d0 / bhi: no borrow and not zero */
		bool higher = W(d0) > W(d1);
		SETW(d0, W(d0) - W(d1));
		if (higher)
			return;
	}
	if (W(d0) < (u16)-0x10)
		return;
	if (r8(a1 + routine) >= 6)
		return;
	SETW(d2, W(d2) + W(d0));
	SETW(d2, W(d2) + 3);
	w16(a1 + y_pos, W(d2));
	w8(a1 + flip_turned, 1); /* face the other way */
	RideObject_SetRide();
	w16(a1 + anim, (AniIDSonAni_Walk << 8) | (AniIDSonAni_Run << 0));
	w8(a2, 0);
	if (r16(a1 + inertia) != 0)
		return;
	w16(a1 + inertia, 1);
	/* return_2188A: */
}

void loc_2188C(void)
{
	if (r8(a1 + status) & (1 << status_player_in_air))
		goto loc_218C6;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + 0xC0);
	if ((s16)W(d0) < 0)
		goto loc_218A8;
	if (W(d0) < 0x180) {
		loc_218E0();
		return;
	}

loc_218A8:
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a0 + status, r8(a0 + status) & ~(1 << (d6 & 7)));
	w8(a1 + flips_remaining, 0);
	w8(a1 + flip_speed, 4);
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	return;

loc_218C6:
	SETB(d0, r8(a2));
	SETB(d0, B(d0) + 0x20);
	if (B(d0) < 0x40) {
		/* asr y_vel(a1) */
		w16(a1 + y_vel, (u16)((s16)r16(a1 + y_vel) >> 1));
		goto loc_218A8;
	}
	/* + */
	w16(a1 + y_vel, 0);
	goto loc_218A8;
}

void loc_218E0(void)
{
	if (!(r8(a1 + status) & (1 << status_player_on_object)))
		return; /* return_2188A */
	SETB(d0, r8(a2));
	CalcSine(); /* JmpTo6_CalcSine */
	d1 = (u32)((s32)(s16)W(d1) * 0x2800);
	d1 = d1 << 16 | d1 >> 16; /* swap d1 */
	SETW(d2, r16(a0 + y_pos));
	SETW(d2, W(d2) + W(d1));
	d1 = 0;
	SETB(d1, r8(a1 + y_radius));
	SETW(d1, W(d1) - 0x13);
	SETW(d2, W(d2) - W(d1));
	w16(a1 + y_pos, W(d2));
	SETB(d0, r8(a2));
	w8(a1 + flip_angle, B(d0));
	w8(a2, r8(a2) + 4);
	if (r16(a1 + inertia) != 0)
		return; /* return_2191E */
	w16(a1 + inertia, 1);
}

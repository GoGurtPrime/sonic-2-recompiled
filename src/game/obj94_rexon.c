/*
 * Object 94,96 - Rexon (lava snake badnik), from HTZ; Object 97 - Rexon's head.
 * s2.asm: Obj94 (Sprite_37322) .. Obj94_PostCreateHead, Obj97 (Sprite_373D0)
 * .. loc_3758A, Obj94_CreateHead, Obj97_Oscillate .. loc_37668.
 * (Obj96 is Obj94: ObjPtr_Rexon2.)
 */
#include "s2.h"

/* ----------------------------------------------------------------------------
 * Object 94,96 - Rexon (lava snake badnik), from HTZ
 * ----------------------------------------------------------------------------
 * Sprite_37322: */
void Obj94(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj94_Index + EXT16(W(d0))));
	/* off_37330: Obj94_Index */
	switch (W(d0)) {
	case 0x0: Obj94_Init(); break;
	case 0x2: Obj94_WaitForPlayer(); break;
	case 0x4: Obj94_ReadyToCreateHead(); break;
	case 0x6: Obj94_PostCreateHead(); break;
	default:  not_yet_fatal("Obj94: routine outside Obj94_Index");
	}
}

/* loc_37338: */
void Obj94_Init(void)
{
	LoadSubObject();
	w8(a0 + mapping_frame, 2);
	w16(a0 + x_vel, (u16)-0x20);
	w8(a0 + objoff_2A, 0x80);
}

/* loc_37350: */
void Obj94_WaitForPlayer(void)
{
	u16 saved_x;

	Obj_GetOrientationToPlayer();
	SETW(d2, W(d2) + 0x60);
	if (W(d2) < 0x100)
		Obj94_CreateHead();
	/* loc_37362: */
	saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */
	Obj94_CheckTurnAround();
	SETW(d1, 0x1B);
	SETW(d2, 8);
	SETW(d3, 0x11);
	SETW(d4, saved_x); /* move.w (sp)+,d4 */
	SolidObject();
	MarkObjGone();
}

/* loc_37380: */
void Obj94_CheckTurnAround(void)
{
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if ((s8)r8(a0 + objoff_2A) < 0) {
		w8(a0 + objoff_2A, 0x80);
		w16(a0 + x_vel, -r16(a0 + x_vel));
		w8(a0 + render_flags, r8(a0 + render_flags) ^ (1 << render_flags_x_flip));
	}
	/* loc_37396: */
	ObjectMove();
}

/* loc_3739C: */
void Obj94_ReadyToCreateHead(void)
{
	Obj_GetOrientationToPlayer();
	SETW(d2, W(d2) + 0x60);
	if (W(d2) < 0x100)
		Obj94_CreateHead();
	/* loc_373AE: */
	Obj94_SolidCollision();
	MarkObjGone();
}

/* loc_373B6: */
void Obj94_SolidCollision(void)
{
	SETW(d1, 0x1B);
	SETW(d2, 8);
	SETW(d3, 8);
	SETW(d4, r16(a0 + x_pos));
	SolidObject(); /* JmpTo27_SolidObject */
}

/* loc_373CA: */
void Obj94_PostCreateHead(void)
{
	Obj94_SolidCollision();
	MarkObjGone();
}

/* ---------------------------------------------------------------------------
 * Object 97 - Rexon's head, from HTZ
 * ---------------------------------------------------------------------------
 * Sprite_373D0: */
void Obj97(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj97_Index + EXT16(W(d0))));
	/* off_373DE: Obj97_Index */
	switch (W(d0)) {
	case 0x0: Obj97_Init(); break;
	case 0x2: Obj97_InitialWait(); break;
	case 0x4: Obj97_RaiseHead(); break;
	case 0x6: Obj97_Normal(); break;
	case 0x8: Obj97_DeathDrop(); break;
	default:  not_yet_fatal("Obj97: routine outside Obj97_Index");
	}
}

/* loc_373E8: */
void Obj97_Init(void)
{
	LoadSubObject();
	w8(a0 + width_pixels, 16 / 2);
	d0 = 0x28;
	if (!(r8(a0 + render_flags) & (1 << render_flags_x_flip)))
		d0 = (u32)-0x18;
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	w16(a0 + y_pos, r16(a0 + y_pos) + 0x10);
	w8(a0 + objoff_38, 1);
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	a1 = a1 + objoff_2E;
	w8(a0 + collision_flags, col_16x16);
	d0 = 0;
	SETW(d0, r16(a0 + objoff_2E));
	if (W(d0) != 8) {
		w8(a0 + mapping_frame, 1);
		w8(a0 + collision_flags, col_16x16 | col_hurt);
		w16(a0 + objoff_30, r16(a1 + EXT16(W(d0))));
	}
	w16(a0 + objoff_32, r16(a1 + 6));
	SETW(d0, W(d0) >> 1);
	w8(a0 + objoff_2A, r8(byte_3744E + EXT16(W(d0))));
	w8(a0 + objoff_39, B(d0));
}

/* loc_37454: */
void Obj97_InitialWait(void)
{
	/* (gameRevision<2) */
	Obj97_CheckHeadIsAlive();
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if ((s8)r8(a0 + objoff_2A) < 0) {
		Obj97_StartRaise();
		return;
	}
	MarkObjGone();
}

/* loc_37462: */
void Obj97_StartRaise(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + x_vel, (u16)-0x120);
	w16(a0 + y_vel, (u16)-0x200);
	SETW(d0, r16(a0 + objoff_2E));
	SETW(d0, W(d0) - 8);
	SETW(d0, -W(d0));
	SETW(d0, W(d0) >> 1);
	w8(a0 + objoff_2A, r8(byte_3744E + EXT16(W(d0))));
	MarkObjGone();
}

/* loc_37488: */
void Obj97_RaiseHead(void)
{
	/* (gameRevision<2) */
	Obj97_CheckHeadIsAlive();
	d0 = 0x10;
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d0));
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if ((s8)r8(a0 + objoff_2A) < 0) {
		Obj97_StartNormalState();
		return;
	}
	ObjectMove();
	MarkObjGone();
}

/* loc_374A0: */
void Obj97_StartNormalState(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	Obj_MoveStop();
	w8(a0 + objoff_2A, 0x20);
	SETW(d0, r16(a0 + objoff_2E));
	SETW(d0, W(d0) >> 1);
	w8(a0 + objoff_2B, r8(byte_374BE + EXT16(W(d0))));
	MarkObjGone();
}

/* loc_374C2: */
void Obj97_Normal(void)
{
	Obj97_CheckHeadIsAlive();
	if (r16(a0 + objoff_2E) == 8) {
		w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
		if ((s8)r8(a0 + objoff_2A) < 0)
			Obj97_FireProjectile();
	}
	/* loc_374D8: */
	SETB(d0, r8(a0 + objoff_39));
	SETB(d0, B(d0) + 1);
	w8(a0 + objoff_39, B(d0));
	SETB(d0, B(d0) & 3);
	if (B(d0) == 0) {
		loc_3758A();
		Obj97_Oscillate();
	}
	MarkObjGone();
}

/* loc_374F4: */
void Obj97_DeathDrop(void)
{
	SETW(d0, r16(Camera_Max_Y_pos));
	SETW(d0, W(d0) + screen_height);
	if (W(d0) < r16(a0 + y_pos)) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	ObjectMoveAndFall();
	MarkObjGone();
}

/* loc_3750C: */
void Obj97_CheckHeadIsAlive(void)
{
	a1 = EXT16(r16(a0 + objoff_32)); /* a1=object */
	if (r8(a1 + id) == ObjID_RexonHead)
		return;
	w8(a0 + routine, 8);
	SETW(d0, r16(a0 + objoff_2E));
	w16(a0 + x_vel, r16(word_37528 + EXT16(W(d0))));
}

/* loc_37532: */
void Obj97_FireProjectile(void)
{
	w8(a0 + objoff_2A, 0x7F);
	if (!AllocateObjectAfterCurrent())
		return;
	w8(a1 + id, ObjID_Projectile); /* load obj98 */
	w8(a1 + mapping_frame, 3);
	w8(a1 + subtype, 0x10); /* <== Obj94_SubObjData2 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	a2 = ADDR_ObjectMove;
	w32(a1 + objoff_2A, a2);
	d0 = 1;
	d1 = 0x10;
	if (!(r8(a0 + render_flags) & (1 << render_flags_x_flip))) {
		SETW(d0, -W(d0));
		SETW(d1, -W(d1));
	}
	w8(a1 + x_vel, B(d0));
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d1));
	w16(a1 + y_pos, r16(a1 + y_pos) + 4);
	w8(a1 + 1 + y_vel, 0x80);
}

void loc_3758A(void)
{
	bool borrow;

	SETB(d0, r8(a0 + objoff_2B));
	SETB(d1, r8(a0 + objoff_38));
	SETB(d0, B(d0) + B(d1));
	w8(a0 + objoff_2B, B(d0));
	borrow = B(d0) < 0x18;
	SETB(d0, B(d0) - 0x18);
	if (B(d0) != 0 && !borrow) {
		if (B(d0) < 0x10)
			return;
	}
	w8(a0 + objoff_38, -r8(a0 + objoff_38));
}

/* loc_375AC: */
void Obj94_CreateHead(void)
{
	w8(a0 + routine, 6);
	w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_x_flip));
	if (W(d0) != 0)
		w8(a0 + render_flags, r8(a0 + render_flags) | (1 << render_flags_x_flip));
	Obj_MoveStop();
	a2 = a0 + objoff_2C;
	d1 = 0;
	d6 = 4;

	/* loc_375CE: */
	do {
		if (!AllocateObject())
			return;
		w8(a1 + id, ObjID_RexonHead); /* load obj97 */
		w8(a1 + render_flags, r8(a0 + render_flags));
		w8(a1 + subtype, r8(a0 + subtype));
		w16(a1 + objoff_2C, (u16)a0);
		w16(a2, (u16)a1);
		a2 += 2;
		w16(a1 + objoff_2E, W(d1));
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		SETW(d1, W(d1) + 2);
	} while (dbf(&d6));
}

/* off_37652 entries */
void return_3765A(void)
{
}

void loc_3765C(void)
{
	u32 t = d2; /* exg d2,d3 */
	d2 = d3;
	d3 = t;
	SETW(d3, -W(d3));
}

void loc_37662(void)
{
	SETW(d2, -W(d2));
	SETW(d3, -W(d3));
}

void loc_37668(void)
{
	u32 t = d2; /* exg d2,d3 */
	d2 = d3;
	d3 = t;
	SETW(d2, -W(d2));
}

/* loc_37604: */
void Obj97_Oscillate(void)
{
	u16 index;

	SETW(d0, r16(a0 + objoff_30));
	if (W(d0) == 0)
		return;
	a1 = EXT16(W(d0)); /* a1=object */
	a2 = byte_376A8;
	d0 = 0;
	SETB(d0, r8(a0 + objoff_2B));
	SETB(d0, B(d0) & 0x7F);
	SETW(d1, W(d0));
	SETW(d0, W(d0) & 0x1F);
	SETW(d0, W(d0) + W(d0));
	SETB(d2, r8(a2 + EXT16(W(d0))));
	SETW(d2, EXT8(B(d2)));
	SETB(d3, r8(a2 + 1 + EXT16(W(d0))));
	SETW(d3, EXT8(B(d3)));
	SETW(d1, W(d1) >> 4);
	SETW(d1, W(d1) & 6);
	index = W(d1);
	SETW(d1, r16(off_37652 + EXT16(W(d1))));
	switch (index) {
	case 0x0: return_3765A(); break; /*   0 */
	case 0x2: loc_3765C(); break;    /* $20 */
	case 0x4: loc_37662(); break;    /* $40 */
	case 0x6: loc_37668(); break;    /* $60 */
	default:  not_yet_fatal("Obj97_Oscillate: index outside off_37652");
	}
	SETW(d4, r16(a0 + x_pos));
	SETW(d4, W(d4) + W(d2));
	w16(a1 + x_pos, W(d4));
	SETB(d5, r8(a0 + 1 + y_pos));
	SETB(d5, B(d5) + B(d3));
	w8(a1 + 1 + y_pos, B(d5));
}

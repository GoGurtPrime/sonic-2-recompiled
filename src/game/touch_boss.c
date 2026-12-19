/*
 * Collision between the players and objects during boss fights, with the
 * bosses' own hitboxes. s2.asm: Touch_Boss (loc_3F666) .. Touch_Boss_NextObj,
 * BossSpecificCollision (loc_3FA2C), BossCollision_*, Boss_DoCollision,
 * loc_3FC7A.
 */
#include "s2.h"

/* FIX: mcz_boss_laugh - BossCollision_MCZ loses a1 in Boss_DoCollision, so Eggman does not laugh when he hurts Sonic */

/* Touch_ChkValue and Touch_ChkHurt are in touch.c. They are static there;
 * these declarations go once touch.c makes them public (they then come
 * from s2_protos.h). */
void Touch_ChkValue(void);
void Touch_ChkHurt(void);

/* swap */
static u32 SWAP(u32 v)
{
	return v << 16 | v >> 16;
}

/* ===========================================================================
 * loc_3F666: */
void Touch_Boss(void)
{
	bool carry;
	u32 sum;

	a3 = Touch_Sizes;
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, r16(a0 + y_pos));
	SETW(d2, W(d2) - 8);
	d5 = 0;
	SETB(d5, r8(a0 + y_radius));
	SETB(d5, B(d5) - 3);
	SETW(d3, W(d3) - W(d5));
	{
		bool ducking;
		if (fix.touch_duck_check) {
			ducking = r8(a0 + anim) == AniIDSonAni_Duck; /* is Sonic ducking? */
		} else {
			/* This logic only works for Sonic, not Tails. Also, it only applies
			 * to the last frame of his ducking animation. This is a leftover from
			 * Sonic 1, where Sonic's ducking animation only had one frame. */
			ducking = r8(a0 + mapping_frame) == 0x4D; /* is Sonic ducking? */
		}
		if (ducking) {
			SETW(d3, W(d3) + 0xC);
			d5 = 0xA;
		}
	}
/* + */
	SETW(d4, 0x10);
	SETW(d5, W(d5) + W(d5));
	a1 = Dynamic_Object_RAM;
	SETW(d6, (Dynamic_Object_RAM_End - Dynamic_Object_RAM) / object_size - 1);

	/* loc_3F69C: Touch_Boss_Loop: */
	do {
		/* Note that this uses a branch instead of a 'bsr'.
		 * This is because only one object can be collided with in a single frame.
		 * If 'Touch_Boss_CheckCollision' determines that the character isn't colliding with the
		 * object, then it manually branches back to 'Touch_Boss_NextObj' to try the next one. */
		SETB(d0, r8(a1 + collision_flags));
		if (B(d0) == 0)
			goto Touch_Boss_NextObj;

		/* loc_3F6AE: Touch_Boss_CheckCollision: */
		BossSpecificCollision();
		SETW(d0, W(d0) & 0x3F);
		if (W(d0) == 0)
			goto Touch_Boss_NextObj;
		SETW(d0, W(d0) + W(d0));
		a2 = a3 + EXT16(W(d0));

		/* From here to 'Touch_ChkValue', this code is the same as 'Touch_CheckWidth',
		 * only it returns to 'Touch_Boss_NextObj' instead of 'Touch_NextObj'.
		 * This could have been avoided with some clever stack usage. */
		/* Touch_Boss_CheckWidth: */
		d1 = 0;
		SETB(d1, r8(a2));
		a2 += 1;
		SETW(d0, r16(a1 + x_pos));
		SETW(d0, W(d0) - W(d1));
		carry = W(d0) < W(d2);
		SETW(d0, W(d0) - W(d2));
		if (!carry) {
			/* loc_3F6D4: */
			if (W(d0) > W(d4))
				goto Touch_Boss_NextObj;
		} else {
			SETW(d1, W(d1) + W(d1));
			sum = (u32)W(d0) + W(d1);
			SETW(d0, sum);
			if (sum <= 0xFFFF)
				goto Touch_Boss_NextObj;
		}

		/* loc_3F6D8: Touch_Boss_CheckHeight: */
		d1 = 0;
		SETB(d1, r8(a2));
		a2 += 1;
		SETW(d0, r16(a1 + y_pos));
		SETW(d0, W(d0) - W(d1));
		carry = W(d0) < W(d3);
		SETW(d0, W(d0) - W(d3));
		if (!carry) {
			/* loc_3F6EE: */
			if (W(d0) > W(d5))
				goto Touch_Boss_NextObj;
		} else {
			SETW(d1, W(d1) + W(d1));
			sum = (u32)W(d0) + W(d1);
			SETW(d0, sum);
			if (sum <= 0xFFFF)
				goto Touch_Boss_NextObj;
		}
		/* Here ends the duplicate code. */
		Touch_ChkValue();
		return;

	/* loc_3F6A2: */
	Touch_Boss_NextObj:
		a1 += next_object;                         /* a1=object */
	} while (dbf(&d6));

	d0 = 0;
}

/* ===========================================================================
 * loc_3FA2C: */
void BossSpecificCollision(void)
{
	u16 index;

	if (B(d0) != 0xF)
		return;
	d0 = 0;
	SETB(d0, r8(Current_Boss_ID));
	if (B(d0) == 0)
		return;
	SETW(d0, W(d0) - 1);
	SETW(d0, W(d0) + W(d0));
	index = W(d0);
	/* off_3FA48: BossCollision_Index: jump depending on boss ID */
	SETW(d0, r16(BossCollision_Index + EXT16(index)));
	switch (index) {
	case 0x00: BossCollision_EHZ_CPZ(); break;
	case 0x02: BossCollision_EHZ_CPZ(); break;
	case 0x04: BossCollision_HTZ(); break;
	case 0x06: BossCollision_ARZ(); break;
	case 0x08: BossCollision_MCZ(); break;
	case 0x0A: BossCollision_CNZ(); break;
	case 0x0C: BossCollision_MTZ(); break;
	case 0x0E: BossCollision_OOZ(); break;
	case 0x10: return_3FA5E(); break;
	default:   not_yet_fatal("BossSpecificCollision: boss ID outside BossCollision_Index");
	}
}

/* loc_3FA5A: */
void BossCollision_EHZ_CPZ(void)
{
	SETB(d0, r8(a1 + collision_flags));
}

void return_3FA5E(void)
{
}

/* loc_3FA60: */
void BossCollision_HTZ(void)
{
	u16 saved_d7;

	if (r8(Boss_CollisionRoutine) == 0)
		return;
	saved_d7 = W(d7);
	d1 = 0;
	SETB(d1, r8(a1 + objoff_15));
	SETB(d1, B(d1) - 2);
	if ((s8)B(d1) > 7)
		goto loc_3FAA8;
	SETW(d7, W(d1));
	SETW(d7, W(d7) + W(d7));
	SETW(d0, r16(a1 + x_pos));
	if (r8(a1 + render_flags) & (1 << render_flags_x_flip))
		SETW(d0, W(d0) + r16(word_3FAB0 + EXT16(W(d7))));
	else
		/* loc_3FA8E: */
		SETW(d0, W(d0) - r16(word_3FAB0 + EXT16(W(d7))));
/* loc_3FA92: */
	SETB(d1, r8(byte_3FAC0 + EXT16(W(d1))));
	d1 |= 0x40000;
	SETW(d7, r16(a1 + y_pos));
	SETW(d7, W(d7) - 0x1C);
	Boss_DoCollision();

loc_3FAA8:
	SETW(d7, saved_d7);
	SETB(d0, r8(a1 + collision_flags));
}

/* loc_3FAC8: */
void BossCollision_ARZ(void)
{
	u16 saved_d7 = W(d7);

	SETW(d0, r16(a1 + x_pos));
	SETW(d7, r16(a1 + y_pos));
	if (r8(Boss_CollisionRoutine) != 0) {
		SETW(d7, W(d7) + 4);
		SETW(d0, W(d0) - 0x50);
		if (r8(a1 + render_flags) & (1 << render_flags_x_flip))
			SETW(d0, W(d0) + 0xA0);
	/* + */
		d1 = 0x140010;
		Boss_DoCollision();
	}
/* + */
	SETW(d7, saved_d7);
	SETB(d0, r8(a1 + collision_flags));
}

/* loc_3FAFE: */
void BossCollision_MCZ(void)
{
	u16 saved_d7, saved_a1;

	w8(a1 + boss_hurt_sonic, 0);
	if ((s8)r8(Boss_CollisionRoutine) < 1) {
		BossCollision_MCZ2();
		return;
	}
	/* Boss_CollisionRoutine = 1, i.e. diggers pointing to the side */
	/* The below call to 'Boss_DoCollision' clobbers 'a1', so back it up
	 * here. This fixes Eggman not laughing when he hurts Sonic. */
	saved_d7 = W(d7);                                  /* movem.w d7/a1,-(sp) or move.w d7,-(sp) */
	saved_a1 = W(a1);
	SETW(d0, r16(a1 + x_pos));
	SETW(d7, r16(a1 + y_pos));
	SETW(d7, W(d7) + 4);
	SETW(d0, W(d0) - 0x30);
	if (r8(a1 + render_flags) & (1 << render_flags_x_flip)) /* left or right? */
		SETW(d0, W(d0) + 0x60);                    /* x+$30, otherwise x-$30 */
/* + */
	d1 = 0x40004;                                      /* heigth 4, width 4 */
	Boss_DoCollision();
	if (fix.mcz_boss_laugh) {
		/* See the above bugfix. movem.w sign-extends into the registers. */
		d7 = EXT16(saved_d7);
		a1 = EXT16(saved_a1);
	} else {
		SETW(d7, saved_d7);
	}
	SETB(d0, r8(a1 + collision_flags));
	if (r16(a0 + invulnerable_time) == 0x78)
		w8(a1 + boss_hurt_sonic, 0xFF);            /* Sonic has just been hurt flag */
}

/* Boss_CollisionRoutine = 0, i.e. diggers pointing towards top
 * loc_3FB46: */
void BossCollision_MCZ2(void)
{
	u16 saved_d7 = W(d7);

	a5 = 0x14;
	a4 = 0;

	do {
		SETW(d0, r16(a1 + x_pos));
		SETW(d7, r16(a1 + y_pos));
		SETW(d7, W(d7) - 0x20);
		SETW(d0, W(d0) + W(a5));                   /* first check x+$14, second x-$14 */
		d1 = 0x100004;                             /* heigth $10, width 4 */
		Boss_DoCollision();
		a5 = EXT16(-0x14);
		a4 += 1;
	} while (a4 == 1);                                 /* jump back once for second check */
	SETW(d7, saved_d7);
	SETB(d0, r8(a1 + collision_flags));
	if (r16(a0 + invulnerable_time) == 0x78)
		w8(a1 + boss_hurt_sonic, 0xFF);            /* Sonic has just been hurt flag */
}

/* loc_3FB8A: */
void BossCollision_CNZ(void)
{
	u16 saved_d7;

	if (r8(Boss_CollisionRoutine) != 0) {
		saved_d7 = W(d7);
		SETW(d0, r16(a1 + x_pos));
		SETW(d7, r16(a1 + y_pos));
		SETW(d7, W(d7) + 0x28);
		d1 = 0x80010;
		if (r8(Boss_CollisionRoutine) != 1) {
			SETW(d1, 0x20);
			SETW(d7, W(d7) - 8);
			SETW(d0, W(d0) + 4);
		}
	/* + */
		Boss_DoCollision();
		SETW(d7, saved_d7);
	}
/* + */
	SETB(d0, r8(a1 + collision_flags));
}

/* loc_3FBC4: */
void BossCollision_MTZ(void)
{
	SETB(d0, r8(a1 + collision_flags));
}

/* loc_3FBCA: */
void BossCollision_OOZ(void)
{
	u16 saved_d7;

	if ((s8)r8(Boss_CollisionRoutine) < 1) {
		loc_3FC46();
		return;
	}
	if (r8(Boss_CollisionRoutine) == 1) {
		loc_3FC1C();
		return;
	}
	saved_d7 = W(d7);
	SETW(d0, r16(a1 + x_pos));
	SETW(d7, r16(a1 + y_pos));
	d1 = 0;
	SETB(d1, r8(a1 + mainspr_mapframe));
	SETB(d1, B(d1) - 2);
	SETW(d1, W(d1) + W(d1));
	if (r8(a1 + render_flags) & (1 << render_flags_x_flip))
		SETW(d0, W(d0) + r16(word_3FC10 + EXT16(W(d1))));
	else
		/* loc_3FBF6: */
		SETW(d0, W(d0) - r16(word_3FC10 + EXT16(W(d1))));
/* loc_3FBFA: */
	SETW(d7, W(d7) - r16(word_3FC10 + 2 + EXT16(W(d1))));
	d1 = 0x60008;
	Boss_DoCollision();
	SETW(d7, saved_d7);
	SETW(d0, 0);
}

void loc_3FC1C(void)
{
	u16 saved_d7 = W(d7);

	SETW(d0, r16(a1 + x_pos));
	SETW(d7, r16(a1 + y_pos));
	d1 = 0x10;
	if (r8(a1 + render_flags) & (1 << render_flags_x_flip))
		SETW(d1, -W(d1));
/* + */
	SETW(d0, W(d0) - W(d1));
	d1 = 0x8000C;
	loc_3FC7A();
	SETW(d7, saved_d7);
	SETB(d0, 0);
}

void loc_3FC46(void)
{
	SETB(d0, r8(a1 + collision_flags));
}

/* d7 = y_boss, d3 = y_Sonic, d1 (high word) = height
 * d0 = x_boss, d2 = x_Sonic, d1 (low word)  = width
 * loc_3FC4C: */
void Boss_DoCollision(void)
{
	bool carry;
	u32 sum;

	SETW(d0, W(d0) - W(d1));
	carry = W(d0) < W(d2);
	SETW(d0, W(d0) - W(d2));
	if (!carry) {
		/* loc_3FC5A: */
		if (W(d0) > W(d4))
			return;                            /* return_3FC58 */
	} else {
		SETW(d1, W(d1) + W(d1));
		sum = (u32)W(d0) + W(d1);
		SETW(d0, sum);
		if (sum <= 0xFFFF)
			return;                            /* return_3FC58 */
	}
/* loc_3FC5E: */
	d1 = SWAP(d1);
	SETW(d7, W(d7) - W(d1));
	carry = W(d7) < W(d3);
	SETW(d7, W(d7) - W(d3));
	if (!carry) {
		/* loc_3FC70: */
		if (W(d7) > W(d5))
			return;
		Touch_ChkHurt();
		return;
	}
	SETW(d1, W(d1) + W(d1));
	sum = (u32)W(d7) + W(d1);
	SETW(d7, sum);
	if (sum > 0xFFFF) {
		Touch_ChkHurt();
		return;
	}
}

/* Same test as Boss_DoCollision, but bounces the player off instead of
 * hurting him. */
void loc_3FC7A(void)
{
	bool carry;
	u32 sum;

	SETW(d0, W(d0) - W(d1));
	carry = W(d0) < W(d2);
	SETW(d0, W(d0) - W(d2));
	if (!carry) {
		/* loc_3FC88: */
		if (W(d0) > W(d4))
			return;                            /* return_3FC86 */
	} else {
		SETW(d1, W(d1) + W(d1));
		sum = (u32)W(d0) + W(d1);
		SETW(d0, sum);
		if (sum <= 0xFFFF)
			return;                            /* return_3FC86 */
	}
/* loc_3FC8C: */
	d1 = SWAP(d1);
	SETW(d7, W(d7) - W(d1));
	carry = W(d7) < W(d3);
	SETW(d7, W(d7) - W(d3));
	if (!carry) {
		/* loc_3FC9E: */
		if (W(d7) > W(d5))
			return;
	} else {
		SETW(d1, W(d1) + W(d1));
		sum = (u32)W(d7) + W(d1);
		SETW(d7, sum);
		if (sum <= 0xFFFF)
			return;
	}
/* loc_3FCA4: */
	w16(a0 + x_vel, -r16(a0 + x_vel));
	w16(a0 + y_vel, -r16(a0 + y_vel));
}

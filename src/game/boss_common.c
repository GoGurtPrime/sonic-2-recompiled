/*
 * Routines shared by the bosses.
 * s2.asm: Boss_HandleHits, Boss_Defeat, Boss_MoveObject, AnimateBoss,
 * AnimateBoss_Loop (and AnimateBoss_CmdParam), Boss_LoadExplosion.
 *
 * The unlabelled dead code before Boss_HandleHits (";Boss_HoverPos") can
 * never be reached and is not translated.
 */
#include "s2.h"

/* loc_2D57C: */
void Boss_HandleHits(void)
{
	if (r8(a0 + boss_routine) >= 8) /* is boss exploding or retreating? */
		return; /* if yes, branch */
	if (r8(a0 + boss_hitcount2) == 0) { /* has boss run out of hits? */
		Boss_Defeat(); /* if yes, branch */
		return;
	}
	if (r8(a0 + collision_flags) != 0) /* are boss' collisions enabled? */
		return; /* if yes, branch */
	if (r8(a0 + boss_invulnerable_time) == 0) { /* is boss invulnerable? */
		w8(a0 + boss_invulnerable_time, 0x20); /* make boss invulnerable */
		SETW(d0, SndID_BossHit); /* play "boss hit" sound */
		PlaySound();
	}
	/* do palette flashing effect */
	a1 = Normal_palette_line2 + 2;
	d0 = 0; /* 0000 = black */
	if (r16(a1) == 0) /* is current color black? */
		SETW(d0, 0xEEE); /* 0EEE = white */
	w16(a1, W(d0)); /* set color to white or black */
	w8(a0 + boss_invulnerable_time, r8(a0 + boss_invulnerable_time) - 1); /* decrease boss' invulnerable time */
	if (r8(a0 + boss_invulnerable_time) != 0) /* branch, if it hasn't run out */
		return;
	w8(a0 + collision_flags, col_48x48); /* else, restore collisions */
	/* return_2D5C2: */
}

/* loc_2D5C4: */
void Boss_Defeat(void)
{
	d0 = 100;
	AddPoints();
	w16(Boss_Countdown, 0xB3);
	w8(a0 + boss_routine, 8);
	d0 = PLCID_Capsule;
	LoadPLC();
}

/* loc_2D5DE: */
void Boss_MoveObject(void)
{
	d2 = r32(Boss_X_pos);
	d3 = r32(Boss_Y_pos);
	SETW(d0, r16(Boss_X_vel));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 8;
	d2 += d0;
	SETW(d0, r16(Boss_Y_vel));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 8;
	d3 += d0;
	w32(Boss_X_pos, d2);
	w32(Boss_Y_pos, d3);
}

/* a1 = animation script pointer
 * AnimationArray: up to 8 2-byte entries:
 *	4-bit: anim_ID (1)
 *	4-bit: anim_ID (2) - the relevant one
 *	4-bit: anim_frame
 *	4-bit: anim_timer until next anim_frame
 * if anim_ID (1) & (2) are not equal, new animation data is loaded
 *
 * loc_2D604: */
void AnimateBoss(void)
{
	d6 = 0;
	a4 = a1; /* address of animation script */
	a2 = Boss_AnimationArray;
	a3 = a0 + mainspr_mapframe; /* mapframe 1 (main object) */
	if (r8(a3) == 0) {
		a2 += 2;
	} else {
		AnimateBoss_Loop();
	}

	d6 = 0;
	SETB(d6, r8(a0 + mainspr_childsprites)); /* number of child sprites */
	SETW(d6, W(d6) - 1); /* = amount of iterations to run the code from AnimateBoss_Loop */
	if ((s16)W(d6) < 0) /* if was 0, don't run */
		return;
	a3 = a0 + sub2_mapframe; /* mapframe 2 */
	AnimateBoss_Loop();
}

/* loc_2D62A: increases a2 (AnimationArray) by 2 each iteration */
void AnimateBoss_Loop(void)
{
	do {
		a1 = a4;
		d0 = 0;
		d1 = 0;
		d2 = 0;
		d4 = 0;
		SETB(d0, r8(a2));
		a2 += 1;
		SETB(d1, B(d0));
		SETB(d1, B(d1) >> 4); /* anim_ID (1) */
		SETB(d0, B(d0) & 0xF); /* anim_ID (2) */
		SETB(d2, B(d0));
		if (B(d1) != B(d0))
			SETB(d4, 0xFF); /* anim_IDs not equal */
		SETB(d5, B(d0));
		SETB(d5, B(d5) << 4);
		SETB(d5, B(d5) | B(d0)); /* anim_ID (2) in both nybbles */
		SETB(d0, r8(a2));
		a2 += 1;
		SETB(d1, B(d0));
		SETB(d1, B(d1) >> 4); /* anim_frame */
		if (B(d4) != 0) { /* are the anim_IDs equal? */
			d0 = 0;
			d1 = 0; /* reset d0,d1 if anim_IDs not equal */
		}
		SETB(d0, B(d0) & 0xF); /* timer until next anim_frame */
		SETB(d0, B(d0) - 1);
		if ((s8)B(d0) >= 0)
			goto loc_2D67C; /* timer not yet at 0, and anim_IDs are equal */

		SETW(d2, W(d2) + W(d2)); /* anim_ID (2) */
		a1 += EXT16(r16(a1 + EXT16(W(d2)))); /* address of animation data with this ID */
		SETB(d0, r8(a1)); /* animation speed */
		SETB(d2, r8(a1 + 1 + EXT16(W(d1)))); /* mapping_frame of first/next anim_frame */
		if ((s8)B(d2) < 0) {
			/* loc_2D692: AnimateBoss_CmdParam: */
			/* parameter $FF - reset animation to first frame */
			SETB(d2, B(d2) + 1);
			if (B(d2) == 0) {
				SETB(d1, 0);
				SETB(d2, r8(a1 + 1));
				goto loc_2D672;
			}
			/* parameter $FE - increase boss routine */
			SETB(d2, B(d2) + 1);
			if (B(d2) == 0) {
				w8(a0 + angle, r8(a0 + angle) + 2); /* boss routine */
				return;
			}
			/* parameter $FD - change anim_ID to byte after parameter */
			SETB(d2, B(d2) + 1);
			if (B(d2) == 0) {
				SETB(d5, B(d5) & 0xF0); /* keep anim_ID (1) */
				SETB(d5, B(d5) | r8(a1 + 2 + EXT16(W(d1)))); /* set anim_ID (2) */
				goto loc_2D67C;
			}
			/* parameter $FC - jump back to anim_frame d1 */
			SETB(d2, B(d2) + 1);
			if (B(d2) != 0)
				return; /* parameter $80-$FB */
			d3 = 0;
			SETB(d1, r8(a1 + 2 + EXT16(W(d1)))); /* anim_frame */
			SETB(d2, r8(a1 + 1 + EXT16(W(d1)))); /* mapping_frame */
			goto loc_2D672;
		}

	loc_2D672:
		SETB(d2, B(d2) & 0x7F);
		w8(a3, B(d2)); /* store mapping_frame to OST of object */
		SETB(d1, B(d1) + 1); /* anim_frame */

	loc_2D67C:
		SETB(d1, B(d1) << 4);
		SETB(d0, B(d0) | B(d1));
		w8(a2 - 1, B(d0)); /* (2nd byte) anim_frame and anim_timer */
		w8(a2 - 2, B(d5)); /* (1st byte) anim_ID (both nybbles) */
		a3 += 6; /* mapping_frame of next subobject */
	} while (dbf(&d6));
	/* return_2D690: */
}

/* loc_2D6CC: */
void Boss_LoadExplosion(void)
{
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 7);
	if (B(d0) != 0)
		return;
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_BossExplosion); /* load obj58 */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	RandomNumber();
	SETW(d1, W(d0));
	d1 = 0;
	SETB(d1, B(d0));
	SETB(d1, B(d1) >> 2);
	SETW(d1, W(d1) - 0x20);
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d1));
	SETW(d0, W(d0) >> 8);
	SETB(d0, B(d0) >> 2);
	SETW(d0, W(d0) - 0x20);
	w16(a1 + y_pos, r16(a1 + y_pos) + W(d0));
}

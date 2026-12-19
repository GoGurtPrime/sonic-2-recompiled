/*
 * Object A3 - Flasher (firefly/glowbug badnik) from MCZ.
 * s2.asm: ObjA3 (Sprite_3873E) .. loc_3888E.
 */
#include "s2.h"

/* Sprite_3873E: */
void ObjA3(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjA3_Index + EXT16(W(d0))));
	/* off_3874C: ObjA3_Index */
	switch (W(d0)) {
	case 0x0: loc_3875A(); break;
	case 0x2: loc_38766(); break;
	case 0x4: loc_38794(); break;
	case 0x6: loc_38832(); break;
	case 0x8: loc_3885C(); break;
	case 0xA: loc_38880(); break;
	case 0xC: loc_3888E(); break;
	default: not_yet_fatal("ObjA3: routine outside ObjA3_Index");
	}
}

void loc_3875A(void)
{
	LoadSubObject();
	w16(a0 + objoff_2A, 0x40);
}

void loc_38766(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) >= 0) {
		MarkObjGone_P1(); /* JmpTo2_MarkObjGone_P1 */
		return;
	}
	/* loc_38770: */
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + x_vel, (u16)-0x100);
	w16(a0 + y_vel, 0x40);
	w16(a0 + objoff_2E, 2);
	w16(a0 + objoff_2A, 0);
	w16(a0 + objoff_30, 0x80);
	MarkObjGone_P1(); /* JmpTo2_MarkObjGone_P1 */
}

void loc_38794(void)
{
	w16(a0 + objoff_30, r16(a0 + objoff_30) - 1);
	if ((s16)r16(a0 + objoff_30) < 0)
		goto loc_387FC;
	SETW(d0, r16(a0 + objoff_2A));
	if ((s16)W(d0) < 0) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_x_flip));
	w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_x_flip));
	if ((s16)r16(a0 + x_vel) >= 0) {
		w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
		w8(a0 + status, r8(a0 + status) | 1 << status_npc_x_flip);
	}
	/* loc_387C0: */
	SETW(d0, W(d0) + 1);
	w16(a0 + objoff_2A, W(d0));
	SETW(d1, r16(a0 + objoff_2C));
	SETW(d2, r16(word_38810 + EXT16(W(d1))));
	if (W(d0) < W(d2))
		goto loc_387EC;
	SETW(d1, W(d1) + 2);
	w16(a0 + objoff_2C, W(d1));
	a1 = byte_38820 + EXT16(W(d1));
	{
		u8 b = r8(a1);
		a1 += 1;
		if (b != 0)
			w16(a0 + objoff_2E, (u16)-r16(a0 + objoff_2E));
	}
	/* loc_387E4: */
	{
		u8 b = r8(a1);
		a1 += 1;
		if (b != 0)
			w16(a0 + y_vel, (u16)-r16(a0 + y_vel));
	}

loc_387EC:
	SETW(d0, r16(a0 + objoff_2E));
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d0));
	ObjectMove(); /* JmpTo26_ObjectMove */
	MarkObjGone_P1(); /* JmpTo2_MarkObjGone_P1 */
	return;

loc_387FC:
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + objoff_30, 0x80);
	w8(a0 + collision_flags, r8(a0 + collision_flags) | col_hurt);
	MarkObjGone_P1(); /* JmpTo2_MarkObjGone_P1 */
}

void loc_38832(void)
{
	SETB(d2, r8(a0 + routine));
	a1 = Ani_objA3_a;
	AnimateSprite(); /* JmpTo25_AnimateSprite */
	if (B(d2) == r8(a0 + routine)) {
		MarkObjGone_P1(); /* JmpTo2_MarkObjGone_P1 */
		return;
	}
	/* loc_3884A: */
	w32(a0 + mapping_frame, 0); /* Clear mapping_frame, anim_frame, anim, and prev_anim. */
	w16(a0 + anim_frame_duration, 0);
	w8(a0 + mapping_frame, 3);
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_3885C(void)
{
	w16(a0 + objoff_30, r16(a0 + objoff_30) - 1);
	if ((s16)r16(a0 + objoff_30) >= 0) {
		a1 = Ani_objA3_b;
		AnimateSprite(); /* JmpTo25_AnimateSprite */
		MarkObjGone_P1(); /* JmpTo2_MarkObjGone_P1 */
		return;
	}
	/* loc_38870: */
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mapping_frame, 0); /* Clear mapping_frame, anim_frame, anim, and prev_anim. */
	w16(a0 + anim_frame_duration, 0);
	MarkObjGone_P1(); /* JmpTo2_MarkObjGone_P1 */
}

void loc_38880(void)
{
	a1 = Ani_objA3_c;
	AnimateSprite(); /* JmpTo25_AnimateSprite */
	MarkObjGone_P1(); /* JmpTo2_MarkObjGone_P1 */
}

void loc_3888E(void)
{
	w8(a0 + routine, 4);
	w16(a0 + objoff_30, 0x80);
	w8(a0 + collision_flags, r8(a0 + collision_flags) & (0xFF - col_hurt));
	w32(a0 + mapping_frame, 0); /* Clear mapping_frame, anim_frame, anim, and prev_anim. */
	w16(a0 + anim_frame_duration, 0);
	MarkObjGone_P1(); /* JmpTo2_MarkObjGone_P1 */
}

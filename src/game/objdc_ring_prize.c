/*
 * Object DC - Ring prize from Casino Night Zone.
 * s2.asm: ObjDC (Sprite_125E6) .. ObjDC_Delete.
 *
 * casino_prize_x_pos = objoff_30 (X position of the ring with greater precision)
 * casino_prize_y_pos = objoff_34
 * casino_prize_machine_x_pos = objoff_38
 * casino_prize_machine_y_pos = objoff_3A
 * casino_prize_display_delay = objoff_3C
 */
#include "s2.h"

/* Sprite_125E6: */
void ObjDC(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(ObjDC_Index + EXT16(W(d0))));
	/* off_125F4: ObjDC_Index */
	switch (index) {
	case 0: ObjDC_Main(); break;
	case 2: ObjDC_Animate(); break;
	case 4: ObjDC_Delete(); break;
	default: not_yet_fatal("ObjDC: routine outside ObjDC_Index");
	}
}

/* loc_125FA: */
void ObjDC_Main(void)
{
	d1 = 0;
	SETW(d1, r16(a0 + casino_prize_machine_x_pos));
	d1 = d1 << 16 | d1 >> 16;
	d0 = r32(a0 + casino_prize_x_pos);
	d0 -= d1;
	d0 = (u32)((s32)d0 >> 4);
	w32(a0 + casino_prize_x_pos, r32(a0 + casino_prize_x_pos) - d0);
	w16(a0 + x_pos, r16(a0 + casino_prize_x_pos));
	d1 = 0;
	SETW(d1, r16(a0 + casino_prize_machine_y_pos));
	d1 = d1 << 16 | d1 >> 16;
	d0 = r32(a0 + casino_prize_y_pos);
	d0 -= d1;
	d0 = (u32)((s32)d0 >> 4);
	w32(a0 + casino_prize_y_pos, r32(a0 + casino_prize_y_pos) - d0);
	w16(a0 + y_pos, r16(a0 + casino_prize_y_pos));
	a1 = Ani_objDC;
	AnimateSprite();
	w16(a0 + casino_prize_display_delay, r16(a0 + casino_prize_display_delay) - 1);
	if (r16(a0 + casino_prize_display_delay) != 0) {
		DisplaySprite();
		return;
	}
	a1 = r32(a0 + objoff_2A);
	w16(a1, r16(a1) - 1);
	CollectRing();
	w8(a0 + routine, r8(a0 + routine) + 2);
	ObjDC_Animate();
}

/* loc_1264E: */
void ObjDC_Animate(void)
{
	a1 = Ani_Ring;
	AnimateSprite();
	DisplaySprite();
}

/* BranchTo8_DeleteObject */
void ObjDC_Delete(void)
{
	DeleteObject();
}

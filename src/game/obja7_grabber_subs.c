/*
 * Subroutines of the Grabber badnik (object A7), which follow objects A8-AB
 * in s2.asm: loc_390BC, ObjA7_CheckExplode, ObjA7_Poof, loc_39182.
 */
#include "s2.h"

/* bset/bchg #n,offset(aN): byte operations on memory */
static void bset_mem(u32 addr, unsigned n) { w8(addr, (u8)(r8(addr) | (1u << (n & 7)))); }
static void bchg_mem(u32 addr, unsigned n) { w8(addr, (u8)(r8(addr) ^ (1u << (n & 7)))); }
static void bclr_mem(u32 addr, unsigned n) { w8(addr, (u8)(r8(addr) & ~(1u << (n & 7)))); }

/* ---------------------------------------------------------------------------
 * Some subroutine for the Grabber badnik
 * --------------------------------------------------------------------------- */
void loc_390BC(void)
{
	a1 = EXT16(r16(a0 + objoff_34)); /* a1=object */
	SETW(d0, r16(a1));
	if (r8(a0 + objoff_31) == 0) {
		/* loc_390E6: */
		SETB(d0, B(d0) & 0xC);
		if (B(d0) == 0)
			return;
		/* nop */
		w8(a0 + objoff_31, 0xFF);
		w8(a0 + objoff_36, B(d0));
		/* nop */
		return;
	}
	w8(a0 + objoff_37, r8(a0 + objoff_37) - 1);
	if (r8(a0 + objoff_37) == 0) {
		/* loc_390FA: */
		if (r8(a0 + objoff_38) >= 4) {
			w8(a0 + routine_secondary, 0xA);
			w16(a0 + y_vel, 0);
			w8(a0 + collision_flags, 0);
			a2 = EXT16(r16(a0 + objoff_32)); /* a2=object */
			w8(a2 + obj_control, 0);
			bset_mem(a2 + status, status_player_in_air);
			w8(a2 + anim, AniIDSonAni_Walk);
			w16(a0 + objoff_32, 0);
		}
		w8(a0 + objoff_37, 0x20);
		w8(a0 + objoff_31, 0);
		w8(a0 + objoff_38, 0);
		return;
	}
	SETB(d1, r8(a0 + objoff_36));
	SETB(d0, B(d0) & 0xC);
	if (B(d0) == 0)
		return;
	if (B(d0) == B(d1))
		return;
	w8(a0 + objoff_36, B(d0));
	w8(a0 + objoff_38, r8(a0 + objoff_38) + 1);
	/* return_390E4: */
}

/* ---------------------------------------------------------------------------
 * Grabber death check subroutine
 * --------------------------------------------------------------------------- */
/* loc_3913A: */
void ObjA7_CheckExplode(void)
{
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if (r8(a0 + objoff_2A) != 0)
		return;
	w8(a0 + objoff_2A, r8(a0 + objoff_2B));
	w8(a0 + objoff_2B, r8(a0 + objoff_2B) - 1);
	if (r8(a0 + objoff_2B) == 0) {
		ObjA7_Poof();
		return;
	}
	bchg_mem(a0 + art_tile, palette_bit_0);
}

/* loc_39154: */
void ObjA7_Poof(void)
{
	w8(a0 + id, ObjID_Explosion); /* load 0bj27 (transform into explosion) */
	w8(a0 + routine, 2);
	bset_mem(a0 + art_tile, palette_bit_0);
	SETW(d0, r16(a0 + objoff_32));
	if (W(d0) != 0) {
		a2 = EXT16(W(d0)); /* a2=object */
		w8(a2 + obj_control, 0);
		bset_mem(a2 + status, status_player_in_air);
		w8(a0 + collision_flags, col_16x16);
	}
}

/* ---------------------------------------------------------------------------
 * Yet another subroutine for the Grabber badnik
 * --------------------------------------------------------------------------- */
void loc_39182(void)
{
	if (r16(Two_player_mode) != 0) {
		DisplaySprite();
		return;
	}
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= 0x280) {
		DisplaySprite();
		return;
	}
	a3 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0)
		bclr_mem(a3 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0)), 7);
	if (r8(a0 + objoff_30) != 0) {
		a3 = EXT16(r16(a0 + objoff_32));
		w8(a3 + obj_control, 0);
		bset_mem(a3 + status, status_player_in_air);
	}
	d6 = 0;
	SETB(d6, r8(a0 + objoff_2D));
	do {
		a1 = EXT16(r16(a2));
		a2 += 2;
		DeleteObject2();
	} while (dbf(&d6));
	DeleteObject();
}

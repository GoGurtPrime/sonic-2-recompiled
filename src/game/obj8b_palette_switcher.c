/*
 * Object 8B - Cycling palette switcher from Wing Fortress Zone
 * s2.asm: Obj8B (Sprite_21392) .. loc_2146C.
 */
#include "s2.h"

/* Sprite_21392: */
void Obj8B(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj8B_Index + EXT16(W(d0))));
	/* off_213A6: Obj8B_Index */
	switch (W(d0)) {
	case 0: Obj8B_Init(); break;
	case 2: Obj8B_Main(); break;
	default: not_yet_fatal("Obj8B: routine outside Obj8B_Index");
	}
	MarkObjGone3();
}

/* loc_213B2: */
void Obj8B_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj03_MapUnc_1FFB8);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Ring, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 5);
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 3);
	w8(a0 + mapping_frame, B(d0));
	SETW(d0, W(d0) + W(d0));
	w16(a0 + objoff_32, r16(word_213AA + EXT16(W(d0))));
	SETW(d1, r16(a0 + x_pos));
	a1 = MainCharacter; /* a1=character */
	if (W(d1) < r16(a1 + x_pos))
		w8(a0 + objoff_34, 1);
	/* loc_21402: */
	a1 = Sidekick; /* a1=character */
	if (W(d1) < r16(a1 + x_pos))
		w8(a0 + objoff_35, 1);
	Obj8B_Main();
}

/* loc_21412: */
void Obj8B_Main(void)
{
	if (r16(Debug_placement_mode) != 0)
		return;
	SETW(d1, r16(a0 + x_pos));
	a2 = a0 + objoff_34; /* a2=object */
	a1 = MainCharacter; /* a1=character */
	loc_2142A();
	a1 = Sidekick; /* a1=character */
	loc_2142A();
}

void loc_2142A(void)
{
	u8 flag = r8(a2);
	a2 += 1;
	if (flag != 0) {
		loc_2146C();
		return;
	}
	if (W(d1) > r16(a1 + x_pos))
		return;
	w8(a2 - 1, 1);
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, W(d2));
	SETW(d4, r16(a0 + objoff_32));
	SETW(d2, W(d2) - W(d4));
	SETW(d3, W(d3) + W(d4));
	SETW(d4, r16(a1 + y_pos));
	if (W(d4) < W(d2))
		return;
	if (W(d4) >= W(d3))
		return;
	if (!(r8(a0 + render_flags) & (1 << render_flags_x_flip))) {
		w8(WFZ_SCZ_Fire_Toggle, 1);
		return;
	}
	/* + */
	w8(WFZ_SCZ_Fire_Toggle, 0);
	/* return_2146A: */
}

void loc_2146C(void)
{
	if (W(d1) <= r16(a1 + x_pos))
		return;
	w8(a2 - 1, 0);
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, W(d2));
	SETW(d4, r16(a0 + objoff_32));
	SETW(d2, W(d2) - W(d4));
	SETW(d3, W(d3) + W(d4));
	SETW(d4, r16(a1 + y_pos));
	if (W(d4) < W(d2))
		return;
	if (W(d4) >= W(d3))
		return;
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip)) {
		w8(WFZ_SCZ_Fire_Toggle, 1);
		return;
	}
	/* + */
	w8(WFZ_SCZ_Fire_Toggle, 0);
}

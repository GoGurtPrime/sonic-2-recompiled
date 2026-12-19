/*
 * Object 77 - Bridge from MCZ (opened by a vine switch).
 * s2.asm: Obj77 (Sprite_28F88), Obj77_Init, Obj77_Main, Obj77_DropCharacters.
 */
#include "s2.h"

void Obj77_Init(void);
void Obj77_Main(void);
void Obj77_DropCharacters(void);

void Obj77(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj77_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: Obj77_Init(); break;
	case 2: Obj77_Main(); break;
	default: not_yet_fatal("Obj77: routine outside Obj77_Index");
	}
}

/* loc_28F9A: */
void Obj77_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj77_MapUnc_29064);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_MCZGateLog, 3, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | (1 << render_flags_level_fg));
	w8(a0 + width_pixels, 256 / 2);
	Obj77_Main();
}

/* loc_28FBC: */
void Obj77_Main(void)
{
	if (r8(a0 + objoff_34) == 0) {
		a2 = ButtonVine_Trigger;
		d0 = 0;
		SETB(d0, r8(a0 + subtype));
		if (r8(a2 + EXT16(W(d0))) & 1) {
			w8(a0 + objoff_34, 1);
			w8(a0 + anim, r8(a0 + anim) ^ 1);
			if (r8(a0 + render_flags) & (1 << render_flags_on_screen)) {
				SETW(d0, SndID_DoorSlam);
				PlaySound();
			}
		}
	}
	a1 = Ani_obj77;
	AnimateSprite();
	if (r8(a0 + mapping_frame) != 0) {
		Obj77_DropCharacters();
		return;
	}
	SETW(d1, 0x4B);
	SETW(d2, 8);
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	MarkObjGone();
}

/* Check if the characters are standing on it. If a character is standing on the
 * bridge, the "standing on object" flag is cleared so that it falls.
 * loc_2901A: */
void Obj77_DropCharacters(void)
{
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) != 0) {
		SETB(d1, B(d0));
		SETB(d0, B(d0) & p1_standing);
		if (B(d0) != 0) {
			a1 = MainCharacter; /* a1=character */
			w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
		}
		SETB(d1, B(d1) & p2_standing);
		if (B(d1) != 0) {
			a1 = Sidekick; /* a1=character */
			w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
		}
		w8(a0 + status, r8(a0 + status) & (u8)~standing_mask);
	}
	MarkObjGone();
}

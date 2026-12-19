/*
 * Object 68 - Block with a spike that comes out of each side sequentially
 * from MTZ.
 * s2.asm: Obj68 (Sprite_27594) .. Obj68_Spike_Action_End
 * (Obj68_CollisionFlags and the mappings stay in ROM).
 */
#include "s2.h"

void Obj68_Init(void);
void Obj68_Block(void);
void Obj68_Spike(void);
void Obj68_Spike_Up(void);
void Obj68_Spike_Right(void);
void Obj68_Spike_Down(void);
void Obj68_Spike_Left(void);
void Obj68_Spike_Action(void);
void Obj68_Spike_Expanding(void);

/* Sprite_27594: */
void Obj68(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj68_Index + EXT16(W(d0))));
	/* off_275A2: Obj68_Index */
	switch (W(d0)) {
	case 0: Obj68_Init(); break;
	case 2: Obj68_Block(); break;
	case 4: Obj68_Spike(); break;
	default: not_yet_fatal("Obj68: routine outside Obj68_Index");
	}
}

/* loc_275A8: */
void Obj68_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj68_Obj6D_MapUnc_27750);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_MtzSpikeBlock, 3, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 4);
	if (AllocateObjectAfterCurrent()) {
		w8(a1 + id, r8(a0 + id)); /* load obj68 */
		w8(a1 + routine, r8(a1 + routine) + 4);
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + spikearoundblock_initial_x_pos, r16(a1 + x_pos));
		w16(a1 + spikearoundblock_initial_y_pos, r16(a1 + y_pos));
		w32(a1 + mappings, r32(a0 + mappings));
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_MtzSpike, 1, 0));
		w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 32 / 2);
		w8(a1 + priority, 4);
		SETW(d0, r16(Level_frame_counter));
		SETW(d0, W(d0) >> 6);
		SETW(d1, W(d0));
		SETW(d0, W(d0) & 1);
		w16(a1 + spikearoundblock_position, W(d0));
		SETW(d1, W(d1) >> 1);
		SETB(d1, B(d1) + r8(a0 + subtype));
		SETW(d1, W(d1) & 3);
		w8(a1 + routine_secondary, B(d1));
		w8(a1 + mapping_frame, B(d1));
		a2 = Obj68_CollisionFlags;
		w8(a1 + collision_flags, r8(a2 + EXT16(W(d1))));
	}
	w8(a0 + mapping_frame, 4);
	Obj68_Block();
}

/* loc_2764A: */
void Obj68_Block(void)
{
	SETW(d1, 0x1B);
	SETW(d2, 0x10);
	SETW(d3, 0x11);
	SETW(d4, r16(a0 + x_pos));
	SolidObject(); /* JmpTo11_SolidObject */
	MarkObjGone(); /* JmpTo20_MarkObjGone */
}

/* loc_27662: */
void Obj68_Spike(void)
{
	Obj68_Spike_Action();
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d0, W(d0) + W(d0));
	SETW(d1, r16(Obj68_Spike_Directions + EXT16(W(d0))));
	/* off_2767E: Obj68_Spike_Directions */
	switch (W(d0)) {
	case 0: Obj68_Spike_Up(); break;
	case 2: Obj68_Spike_Right(); break;
	case 4: Obj68_Spike_Down(); break;
	case 6: Obj68_Spike_Left(); break;
	default: not_yet_fatal("Obj68: direction outside Obj68_Spike_Directions");
	}
	SETW(d0, r16(a0 + spikearoundblock_initial_x_pos));
	MarkObjGone2(); /* JmpTo2_MarkObjGone2 */
}

/* These routines update the position of the spike.
 * loc_27686: */
void Obj68_Spike_Up(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + spikearoundblock_offset));
	SETW(d0, -W(d0));
	SETW(d0, W(d0) + r16(a0 + spikearoundblock_initial_y_pos));
	w16(a0 + y_pos, W(d0));
}

/* loc_27698: */
void Obj68_Spike_Right(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + spikearoundblock_offset));
	SETW(d0, W(d0) + r16(a0 + spikearoundblock_initial_x_pos));
	w16(a0 + x_pos, W(d0));
}

/* loc_276A8: */
void Obj68_Spike_Down(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + spikearoundblock_offset));
	SETW(d0, W(d0) + r16(a0 + spikearoundblock_initial_y_pos));
	w16(a0 + y_pos, W(d0));
}

/* loc_276B8: */
void Obj68_Spike_Left(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + spikearoundblock_offset));
	SETW(d0, -W(d0));
	SETW(d0, W(d0) + r16(a0 + spikearoundblock_initial_x_pos));
	w16(a0 + x_pos, W(d0));
}

/* loc_276CA: */
void Obj68_Spike_Action(void)
{
	if (r16(a0 + spikearoundblock_waiting) != 0) {
		SETB(d0, r8(Level_frame_counter + 1));
		SETB(d0, B(d0) & 0x3F);
		if (B(d0) != 0)
			return;
		w16(a0 + spikearoundblock_waiting, 0);
		if (r8(a0 + render_flags) & (1 << render_flags_on_screen)) { /* is the spike on the screen? */
			SETW(d0, SndID_SpikesMove);
			PlaySound();
		}
	}
	if (r16(a0 + spikearoundblock_position) == 0) {
		Obj68_Spike_Expanding();
		return;
	}
	/* Obj68_Spike_Retracting: */
	{
		bool borrow = r16(a0 + spikearoundblock_offset) < 0x800;
		w16(a0 + spikearoundblock_offset, r16(a0 + spikearoundblock_offset) - 0x800); /* retract the spike */
		if (!borrow)
			return;
	}
	w16(a0 + spikearoundblock_offset, 0);
	w16(a0 + spikearoundblock_position, 0);
	w16(a0 + spikearoundblock_waiting, 1);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 1);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) & 3);
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	w8(a0 + mapping_frame, B(d0));
	w8(a0 + collision_flags, r8(Obj68_CollisionFlags + EXT16(W(d0))));
}

/* loc_2772A: */
void Obj68_Spike_Expanding(void)
{
	w16(a0 + spikearoundblock_offset, r16(a0 + spikearoundblock_offset) + 0x800); /* expand the spike */
	if (r16(a0 + spikearoundblock_offset) < 0x2000) /* did it reach full expansion? */
		return; /* if not, return */
	w16(a0 + spikearoundblock_offset, 0x2000);
	w16(a0 + spikearoundblock_position, 1);
	w16(a0 + spikearoundblock_waiting, 1);
/* Obj68_Spike_Action_End: */
}

/*
 * Object 5D - CPZ boss, with all its sub-objects.
 * s2.asm: Obj5D (Sprite_2D734) .. Obj5D_Smoke_Puff.
 *
 * Obj5D_timer2 = objoff_2A, Obj5D_pipe_segments = objoff_2C,
 * Obj5D_status = objoff_2D, Obj5D_status2 = Obj5D_x_vel = objoff_2E,
 * Obj5D_x_pos_next = Obj5D_timer = objoff_30, Obj5D_y_offset = objoff_31,
 * Obj5D_timer3 = objoff_32, Obj5D_parent = objoff_34,
 * Obj5D_y_pos_next = objoff_38,
 * Obj5D_defeat_timer = Obj5D_flag = Obj5D_timer4 = objoff_3C,
 * Obj5D_invulnerable_time = objoff_3E, Obj5D_hover_counter = objoff_3F
 */
#include "s2.h"

/* FIX: cpz_boss_pump_display - The pump does not display itself on the frame the boss is defeated, so the top piece vanishes for a frame */
/* FIX: cpz_boss_extra_pipe_segment - Extending the pipe allocates one object too many, leaving a half-initialised object in memory */
/* FIX: cpz_boss_pipe_retract_loop - Retracting the pipe clobbers d7 (RunObjects' counter) and its search loop never advances */
/* FIX: cpz_boss_pipe_segment_frame - A pipe segment that falls off before it ever animated shows the wrong sprite frame */
/* FIX: cpz_boss_gunk_hitbox - The Mega Mack blob's hitbox is so badly aligned that the player can avoid it by ducking */
/* FIX: cpz_boss_smoke_trail - The retreating boss never leaves its trail of smoke */

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

static bool btst8(u32 addr, int bit) { return (r8(addr) >> bit) & 1; }
static bool bset8(u32 addr, int bit)
{
	u8 v = r8(addr);
	w8(addr, (u8)(v | (1 << bit)));
	return (v >> bit) & 1;
}
static bool bclr8(u32 addr, int bit)
{
	u8 v = r8(addr);
	w8(addr, (u8)(v & ~(1 << bit)));
	return (v >> bit) & 1;
}

/* asr.w #n,d0 */
static void asr_w_d0(int n)
{
	SETW(d0, (u16)((s16)W(d0) >> n));
}

/* Sprite_2D734: */
void Obj5D(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj5D_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: Obj5D_Init(); break;
	case 0x02: Obj5D_Main(); break;
	case 0x04: Obj5D_Pipe(); break;
	case 0x06: Obj5D_Pipe_Pump(); break;
	case 0x08: Obj5D_Pipe_Retract(); break;
	case 0x0A: Obj5D_Dripper(); break;
	case 0x0C: Obj5D_Gunk(); break;
	case 0x0E: Obj5D_PipeSegment(); break;
	case 0x10: Obj5D_Container(); break;
	case 0x12: Obj5D_Pump(); break;
	case 0x14: Obj5D_FallingParts(); break;
	case 0x16: Obj5D_Robotnik(); break;
	case 0x18: Obj5D_Flame(); break;
	case 0x1A: Obj5D_Smoke_Puff(); break;
	default:   not_yet_fatal("Obj5D: routine outside Obj5D_Index");
	}
}

/* loc_2D75E: */
void Obj5D_Init(void)
{
	/* main vehicle */
	w32(a0 + mappings, Obj5D_MapUnc_2ED8C);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Eggpod_3, 1, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 64 / 2);
	w16(a0 + x_pos, 0x2B80);
	w16(a0 + y_pos, 0x4B0);
	w8(a0 + priority, 3);
	w8(a0 + collision_flags, col_48x48);
	w8(a0 + collision_property, 8);
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj5D_Main */
	w16(a0 + Obj5D_x_pos_next, r16(a0 + x_pos));
	w16(a0 + Obj5D_y_pos_next, r16(a0 + y_pos));
	bclr8(a0 + Obj5D_status, 3);
	Adjust2PArtPointer();

	/* Robotnik sitting in his eggmobile */
	if (!AllocateObjectAfterCurrent())
		goto loc_2D8AC;
	w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
	w32(a1 + Obj5D_parent, a0);
	w32(a0 + Obj5D_parent, a1);
	w32(a1 + mappings, Obj5D_MapUnc_2ED8C);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Eggpod_3, 0, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + width_pixels, 64 / 2);
	w8(a1 + priority, 3);
	w32(a1 + x_pos, r32(a0 + x_pos));
	w32(a1 + y_pos, r32(a0 + y_pos));
	w8(a1 + routine, 0x16); /* => Obj5D_Robotnik */
	w8(a1 + anim, 1);
	w8(a1 + render_flags, r8(a0 + render_flags));
	Adjust2PArtPointer2();
	if ((s8)r8(a0 + subtype) < 0)
		goto loc_2D8AC;

	/* eggmobile's exhaust flame */
	if (!AllocateObjectAfterCurrent())
		goto loc_2D8AC;
	w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
	w32(a1 + Obj5D_parent, a0);
	w32(a1 + mappings, Obj5D_MapUnc_2EE88);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_EggpodJets_1, 0, 0));
	Adjust2PArtPointer2();
	w8(a0 + anim_frame_duration, 1);
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + width_pixels, 64 / 2);
	w8(a1 + priority, 3);
	w32(a1 + x_pos, r32(a0 + x_pos));
	w32(a1 + y_pos, r32(a0 + y_pos));
	w8(a1 + routine, 0x18); /* => Obj5D_Flame */
	w8(a1 + render_flags, r8(a0 + render_flags));

	/* large pump mechanism on top of eggmobile */
	if (!AllocateObjectAfterCurrent())
		goto loc_2D8AC;
	w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
	w32(a1 + Obj5D_parent, a0);
	w32(a1 + mappings, Obj5D_MapUnc_2EADC);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBoss, 1, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + width_pixels, 64 / 2);
	w8(a1 + priority, 2);
	w32(a1 + x_pos, r32(a0 + x_pos));
	w32(a1 + y_pos, r32(a0 + y_pos));
	w8(a1 + routine, 0x12); /* => Obj5D_Pump */

loc_2D8AC:
	/* glass container that dumps mega mack on player */
	if (!AllocateObjectAfterCurrent())
		goto loc_2D908;
	w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
	w32(a1 + Obj5D_parent, a0);
	w32(a1 + mappings, Obj5D_MapUnc_2EADC);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBoss, 1, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + width_pixels, 64 / 2);
	w8(a1 + priority, 4);
	w32(a1 + x_pos, r32(a0 + x_pos));
	w32(a1 + y_pos, r32(a0 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) - 0x38);
	w16(a1 + x_pos, r16(a1 + x_pos) - 0x10);
	w16(a1 + Obj5D_x_vel, (u16)-0x10);
	w8(a1 + routine, r8(a1 + routine) + 0x10); /* => Obj5D_Container */
	w8(a1 + anim, 6);

loc_2D908:
	/* pipe used to suck mega mack from tube below */
	if (!AllocateObjectAfterCurrent())
		return;
	w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
	w32(a1 + Obj5D_parent, a0);
	w32(a1 + mappings, Obj5D_MapUnc_2EADC);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBoss, 1, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + width_pixels, 64 / 2);
	w8(a1 + priority, 4);
	w32(a1 + x_pos, r32(a0 + x_pos));
	w32(a1 + y_pos, r32(a0 + y_pos));
	w8(a1 + routine, 4); /* => Obj5D_Pipe */
	/* return_2D94C: */
}

void Obj5D_Main(void)
{
	Obj5D_LookAtChar();
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(Obj5D_Main_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj5D_Main_Descend(); break;
	case 0x2: Obj5D_Main_MoveTowardTarget(); break;
	case 0x4: Obj5D_Main_Wait(); break;
	case 0x6: Obj5D_Main_FollowPlayer(); break;
	case 0x8: Obj5D_Main_Explode(); break;
	case 0xA: Obj5D_Main_StopExploding(); break;
	case 0xC:
		if (Obj5D_Main_Retreat())
			return; /* Obj5D_Main_Delete popped our return address */
		break;
	default:  not_yet_fatal("Obj5D: routine outside Obj5D_Main_Index");
	}
	a1 = Ani_obj5D_b;
	AnimateSprite();
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & (1 << status_npc_x_flip | 1 << status_npc_y_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d0));
	DisplaySprite();
}

/* Makes the boss look in Sonic's direction under certain circumstances. */
void Obj5D_LookAtChar(void)
{
	s32 diff;

	if ((s8)r8(a0 + routine_secondary) >= 8)
		return;
	SETW(d0, r16(MainCharacter + x_pos));
	diff = (s32)(s16)W(d0) - (s16)r16(a0 + x_pos);
	SETW(d0, (u16)diff);
	if (diff > 0) {
		bset8(a0 + status, status_npc_x_flip);
		return;
	}
	bclr8(a0 + status, status_npc_x_flip);
}

/* Obj5D_Main_8: */
void Obj5D_Main_Explode(void)
{
	w16(a0 + Obj5D_defeat_timer, r16(a0 + Obj5D_defeat_timer) - 1);
	if ((s16)r16(a0 + Obj5D_defeat_timer) >= 0) {
		Obj5D_Main_CreateExplosion();
		return;
	}
	bset8(a0 + status, status_npc_x_flip);
	bclr8(a0 + status, status_npc_no_balancing);
	w16(a0 + x_vel, 0);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj5D_Main_StopExploding */
	w16(a0 + Obj5D_defeat_timer, (u16)-0x26);
}

/* Obj5D_Main_A: */
void Obj5D_Main_StopExploding(void)
{
	u16 t = (u16)(r16(a0 + Obj5D_defeat_timer) + 1);
	w16(a0 + Obj5D_defeat_timer, t);
	if (t == 0) {
		/* Stop falling */
		w16(a0 + y_vel, 0);
	} else if ((s16)t < 0) {
		/* Fall slightly */
		w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
	} else if (t < 0x30) {
		/* Rise slightly */
		w16(a0 + y_vel, r16(a0 + y_vel) - 8);
	} else if (t == 0x30) {
		/* Stop rising */
		w16(a0 + y_vel, 0);
		PlayLevelMusic();
		LoadPLC_AnimalExplosion();
	} else if (r16(a0 + Obj5D_defeat_timer) >= 0x38) {
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj5D_Main_Retreat */
	}
	/* Obj5D_Main_A_End: */
	Obj5D_Main_Move();
	Obj5D_Main_Pos_and_Collision();
}

/* Obj5D_Main_C: returns true when the boss deleted itself (and popped the
 * return address of Obj5D_Main's call). */
bool Obj5D_Main_Retreat(void)
{
	bset8(a0 + Obj5D_status2, 6);
	w16(a0 + x_vel, 0x400);
	w16(a0 + y_vel, (u16)-0x40);
	if (r16(Camera_Max_X_pos) < 0x2C30) {
		w16(Camera_Max_X_pos, r16(Camera_Max_X_pos) + 2);
	} else {
		if (!btst8(a0 + render_flags, render_flags_on_screen))
			return Obj5D_Main_Delete();
	}
	/* Obj5D_Main_C_End: */
	Obj5D_Main_Move();
	Obj5D_Main_Pos_and_Collision();
	return false;
}

/* Always returns true: the original pops its caller's return address. */
bool Obj5D_Main_Delete(void)
{
	/* addq.l #4,sp */
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	DeleteObject2();
	DeleteObject();
	return true;
}

/* Obj5D_Main_0: */
void Obj5D_Main_Descend(void)
{
	/* Strangely, there is code here for Eggman to descend into the arena
	 * just like he does in Green Hill Zone in Sonic 1. Because Eggman
	 * spawns off-screen, the player never gets to see him do this.
	 * The reason for this is that this entire function is copied from
	 * Green Hill Zone's boss (see `BGHZ_ShipStart` in the Sonic 1
	 * disassembly). */
	w16(a0 + y_vel, 0x100);
	Obj5D_Main_Move();
	if (r16(a0 + Obj5D_y_pos_next) == 0x4C0) {
		w16(a0 + y_vel, 0);
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj5D_Main_MoveTowardTarget */
	}
	Obj5D_Main_Pos_and_Collision();
}

void Obj5D_Main_Pos_and_Collision(void)
{
	/* do hovering motion using sine wave */
	SETB(d0, r8(a0 + Obj5D_hover_counter));
	CalcSine();
	SETW(d0, (u16)((s16)W(d0) >> 6));
	SETW(d0, W(d0) + r16(a0 + Obj5D_y_pos_next)); /* get y position for next frame, add sine value */
	w16(a0 + y_pos, W(d0)); /* set y and x positions */
	w16(a0 + x_pos, r16(a0 + Obj5D_x_pos_next));
	w8(a0 + Obj5D_hover_counter, r8(a0 + Obj5D_hover_counter) + 2);

	if (r8(a0 + routine_secondary) >= 8) /* exploding or retreating? */
		return;
	if (btst8(a0 + status, status_npc_no_balancing)) {
		Obj5D_Defeated(); /* branch, if boss is defeated */
		return;
	}
	if (r8(a0 + collision_flags) != 0)
		return; /* branch, if collisions are not turned off */

	/* if collisions are turned off, it means the boss was hit */
	if (r8(a0 + Obj5D_invulnerable_time) == 0) {
		w8(a0 + Obj5D_invulnerable_time, 32);
		SETW(d0, SndID_BossHit);
		PlaySound();
	}
	/* Make the boss sprite flash by alternating the black
	 * colour in palette line 3 between black and white. */
	a1 = Normal_palette_line2 + 2;
	d0 = 0; /* color black */
	if (r16(a1) == 0) /* test palette entry */
		SETW(d0, 0xEEE); /* color white */
	w16(a1, W(d0)); /* set color for flashing effect */

	w8(a0 + Obj5D_invulnerable_time, r8(a0 + Obj5D_invulnerable_time) - 1);
	if (r8(a0 + Obj5D_invulnerable_time) != 0)
		return;
	w8(a0 + collision_flags, col_48x48); /* restore collisions */
	bclr8(a0 + Obj5D_status, 1);
	/* return_2DAE8: */
}

/* called when status bit 7 is set (check Touch_Enemy_Part2) */
void Obj5D_Defeated(void)
{
	d0 = 100;
	AddPoints();
	w8(a0 + routine_secondary, 8); /* => Obj5D_Main_Explode */
	w16(a0 + Obj5D_defeat_timer, 60 * 3 - 1);
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	w8(a1 + anim, 4);
	d0 = PLCID_Capsule;
	LoadPLC();
}

void Obj5D_Main_Move(void)
{
	d2 = r32(a0 + Obj5D_x_pos_next);
	d3 = r32(a0 + Obj5D_y_pos_next);
	SETW(d0, r16(a0 + x_vel));
	d0 = EXT16(W(d0));
	d0 <<= 8;
	d2 += d0;
	SETW(d0, r16(a0 + y_vel));
	d0 = EXT16(W(d0));
	d0 <<= 8;
	d3 += d0;
	w32(a0 + Obj5D_x_pos_next, d2);
	w32(a0 + Obj5D_y_pos_next, d3);
}

/* Creates an explosion every 8 frames at a random position relative to boss. */
void Obj5D_Main_CreateExplosion(void)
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

/* Creates an explosion. */
void Obj5D_Main_Explode2(void)
{
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_BossExplosion); /* load obj58 */
	/* This code suggests that the intended effect is for each piece of
	 * the boss to explode before falling off. However, this does not work
	 * as the `x_pos` and `y_pos` values do not match the actual physical
	 * locations of the pieces. In fact, most pieces' X and Y positions are
	 * in the middle of the Eggmobile, completely ruining the effect. */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
}

/* Obj5D_Main_2: */
void Obj5D_Main_MoveTowardTarget(void)
{
	if (!btst8(a0 + Obj5D_status, 3)) /* is boss on the left side of the arena? */
		SETW(d0, 0x2B30); /* right side of arena */
	else
		SETW(d0, 0x2A50); /* left side of arena */
	SETW(d1, W(d0));
	SETW(d0, W(d0) - r16(a0 + Obj5D_x_pos_next));
	if ((s16)W(d0) < 0)
		SETW(d0, (u16)-W(d0)); /* get absolute value */
	if ((s16)W(d0) <= 3) {
		Obj5D_Main_2_Stop(); /* branch, if boss is within 3 pixels to his target */
		return;
	}
	if ((s16)W(d1) > (s16)r16(a0 + Obj5D_x_pos_next))
		w16(a0 + x_vel, 0x300); /* Obj5D_Main_2_MoveRight: */
	else
		w16(a0 + x_vel, (u16)-0x300); /* Obj5D_Main_2_MoveLeft: */
	/* Obj5D_Main_2_End: */
	Obj5D_Main_Move();
	Obj5D_Main_Pos_and_Collision();
}

void Obj5D_Main_2_Stop(void)
{
	/* Once again, there's some strange code that changes Eggman's
	 * behaviour if he's above or below his target. Because Eggman is
	 * always at the expected Y position, this behaviour is never seen
	 * in-game. */
	if (r16(a0 + Obj5D_y_pos_next) != 0x4C0) {
		Obj5D_Main_Pos_and_Collision();
		return;
	}
	w16(a0 + x_vel, 0);
	w16(a0 + y_vel, 0); /* Halt Eggman's vertical movement... not that he had any to begin with. */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj5D_Main_Wait */
	w8(a0 + Obj5D_status, r8(a0 + Obj5D_status) ^ (1 << 3)); /* indicate boss is now at the other side */
	bset8(a0 + Obj5D_status2, 0); /* action 0 */
	Obj5D_Main_Pos_and_Collision();
}

/* when status2 bit 0 set, wait for something */
void Obj5D_Main_Wait(void)
{
	if (!btst8(a0 + Obj5D_status2, 0)) /* action 0? */
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj5D_Main_FollowPlayer */
	Obj5D_Main_Pos_and_Collision();
}

/* Obj5D_Main_6: */
void Obj5D_Main_FollowPlayer(void)
{
	SETW(d0, r16(MainCharacter + x_pos));
	SETW(d0, W(d0) + 76); /* Keep a distance of 76 pixels when following the player. */
	if ((s16)W(d0) > (s16)r16(a0 + Obj5D_x_pos_next)) {
		/* Obj5D_Main_6_MoveRight: */
		w32(a0 + Obj5D_x_pos_next, r32(a0 + Obj5D_x_pos_next) + 0x10000); /* move right one pixel */
		/* stop at right boundary */
		if ((s16)r16(a0 + Obj5D_x_pos_next) >= 0x2B70)
			w16(a0 + Obj5D_x_pos_next, 0x2B70);
		Obj5D_Main_Pos_and_Collision();
		return;
	}
	if (W(d0) == r16(a0 + Obj5D_x_pos_next)) {
		Obj5D_Main_Pos_and_Collision();
		return;
	}
	/* Obj5D_Main_6_MoveLeft: */
	w32(a0 + Obj5D_x_pos_next, r32(a0 + Obj5D_x_pos_next) - 0x10000); /* move left one pixel */
	/* stop at left boundary */
	if ((s16)r16(a0 + Obj5D_x_pos_next) <= 0x2A28)
		w16(a0 + Obj5D_x_pos_next, 0x2A28);
	Obj5D_Main_Pos_and_Collision();
}

void Obj5D_FallingParts(void)
{
	if (r8(a0 + Obj5D_timer) != 0xF9) { /* -7 */
		u8 before = r8(a0 + Obj5D_timer);
		w8(a0 + Obj5D_timer, (u8)(before - 1));
		if ((s8)before > 1) { /* bgt */
			DisplaySprite();
			return;
		}
		Obj5D_Main_Explode2();
		w8(a0 + Obj5D_timer, 0xF9); /* -7 */
		w16(a0 + Obj5D_timer2, 0x1E);
	}
	w16(a0 + Obj5D_timer2, r16(a0 + Obj5D_timer2) - 1);
	if ((s16)r16(a0 + Obj5D_timer2) >= 0) {
		DisplaySprite();
		return;
	}
	SETW(d0, r16(a0 + x_vel));
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	d3 = r32(a0 + y_pos);
	SETW(d0, r16(a0 + y_vel));
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x38);
	d0 = EXT16(W(d0));
	d0 <<= 8;
	d3 += d0;
	w32(a0 + y_pos, d3);
	if (d3 >= 0x5800000) {
		DeleteObject();
		return;
	}
	MarkObjGone();
}

void Obj5D_Pump(void)
{
	if (btst8(a0 + status, status_npc_no_balancing))
		goto bossDefeated;

	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	w32(a0 + x_pos, r32(a1 + x_pos));
	w32(a0 + y_pos, r32(a1 + y_pos));
	w8(a0 + render_flags, r8(a1 + render_flags));
	w8(a0 + status, r8(a1 + status));
	a1 = Ani_Obj5D_Dripper;
	AnimateSprite();
	DisplaySprite();
	return;

bossDefeated:
	/* Split this object into three pieces which each separately fall
	 * apart from the boss. */
	d3 = 0x22; /* Start with sprite $22 */
	w8(a0 + Obj5D_timer, 0x78);
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w8(a0 + mapping_frame, B(d3));
	w8(a0 + routine, 0x14); /* => Obj5D_FallingParts */
	RandomNumber();
	asr_w_d0(8);
	asr_w_d0(6);
	w16(a0 + x_vel, W(d0));
	w16(a0 + y_vel, (u16)-0x380);

	d2 = 2 - 1; /* Create two more objects */
	SETW(d3, W(d3) + 1);

	do {
		if (!AllocateObject()) {
			DeleteObject();
			return;
		}
		w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
		w32(a1 + mappings, Obj5D_MapUnc_2EADC);
		w8(a1 + mapping_frame, B(d3));
		w8(a1 + routine, 0x14); /* => Obj5D_FallingParts */
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBoss, 1, 0));
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 64 / 2);
		w8(a1 + priority, 2);
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w8(a1 + status, r8(a0 + status));
		w8(a1 + render_flags, r8(a0 + render_flags));
		RandomNumber();
		asr_w_d0(8);
		asr_w_d0(6);
		w16(a1 + x_vel, W(d0));
		w16(a1 + y_vel, (u16)-0x380);
		SWAP(d0);
		SETB(d0, B(d0) + 0x1E);
		SETW(d0, W(d0) & 0x7F);
		w8(a1 + Obj5D_timer, B(d0));
		SETW(d3, W(d3) + 1); /* Next sprite */
	} while (dbf(&d2));
	if (fix.cpz_boss_pump_display) {
		DisplaySprite();
	} else {
		/* This function fails to display the current object, causing the top
		 * piece of the Chemical Plant Zone boss to disappear for one frame when
		 * the boss is defeated. */
	}
}

/* Object to control the pipe's actions before pumping starts. */
void Obj5D_Pipe(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(Obj5D_Pipe_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj5D_Pipe_Wait(); break;
	case 0x2: Obj5D_Pipe_Extend(); break;
	default:  not_yet_fatal("Obj5D: routine outside Obj5D_Pipe_Index");
	}
}

/* wait for main vehicle's action 0 */
void Obj5D_Pipe_Wait(void)
{
	/* Bit 0 of `Obj5D_status2` is set when the boss has reached its
	 * destination and is ready to begin filling its tank. */
	a1 = r32(a0 + Obj5D_parent); /* parent = main vehicle ; a1=object */
	if (!btst8(a1 + Obj5D_status2, 0)) /* parent's action 0? */
		return; /* else, do nothing */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w16(a0 + y_pos, r16(a0 + y_pos) + 0x18);
	if (fix.cpz_boss_extra_pipe_segment)
		w16(a0 + Obj5D_pipe_segments, 0xC - 1);
	else
		w16(a0 + Obj5D_pipe_segments, 0xC); /* See the below bugfix. */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj5D_Pipe_Extend */
	a1 = a0;
	Obj5D_Pipe_Extend_Part2(); /* skip initial loading setup */
}

/* load pipe segments, first object controls rest of pipe
 * objects not loaded in a loop => one segment loaded per frame
 * pipe extends gradually */
void Obj5D_Pipe_Extend(void)
{
	/* This code allocates one more object than necessary, leaving a
	 * partially initialised object in memory. */
	if (fix.cpz_boss_extra_pipe_segment) {
		u16 before = r16(a0 + Obj5D_pipe_segments);
		w16(a0 + Obj5D_pipe_segments, (u16)(before - 1)); /* is pipe fully extended? */
		if ((s16)before < 1) {
			Obj5D_Pipe_Extend_End(); /* if yes, branch */
			return;
		}
	}
	if (!AllocateObjectAfterCurrent())
		return;
	w32(a1 + Obj5D_parent, a0);
	Obj5D_Pipe_Extend_Part2();
}

/* Obj5D_Pipe_2_Load_Part2: */
void Obj5D_Pipe_Extend_Part2(void)
{
	if (!fix.cpz_boss_extra_pipe_segment) {
		u16 before = r16(a0 + Obj5D_pipe_segments);
		w16(a0 + Obj5D_pipe_segments, (u16)(before - 1)); /* is pipe fully extended? */
		if ((s16)before < 1) {
			Obj5D_Pipe_Extend_End(); /* if yes, branch */
			return;
		}
	}

	w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
	w32(a1 + mappings, Obj5D_MapUnc_2EADC);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBoss, 1, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + width_pixels, 64 / 2);
	w8(a1 + priority, 5);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));

	/* calculate y position for current pipe segment */
	SETW(d0, r16(a0 + Obj5D_pipe_segments));
	SETW(d0, W(d0) - (0xC - 1)); /* $B = maximum number of pipe segments -1, result is always negative or zero */
	SETW(d0, (u16)-W(d0)); /* positive value needed */
	SETW(d0, W(d0) << 3); /* multiply with 8 */
	w16(a1 + Obj5D_y_pos_next, W(d0));
	w16(a1 + y_pos, r16(a1 + y_pos) + W(d0));
	w8(a1 + anim, 1);
	if (r8(a1 + routine_secondary) == 2) {
		Obj5D_PipeSegment(); /* only true for the first object */
		return;
	}
	w8(a1 + routine, 0xE); /* => Obj5D_PipeSegment */
	Obj5D_PipeSegment();
}

/* once all pipe segments have been loaded, switch to pumping routine */
void Obj5D_Pipe_Extend_End(void)
{
	w8(a0 + routine_secondary, 0); /* => Obj5D_Pipe_Pump_0 */
	w8(a0 + routine, 6); /* => Obj5D_Pipe_Pump */
	Obj5D_PipeSegment();
}

/* Object to control the pipe's actions while pumping. */
void Obj5D_Pipe_Pump(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(Obj5D_Pipe_Pump_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj5D_Pipe_Pump_0(); break;
	case 0x2: Obj5D_Pipe_Pump_2(); break;
	case 0x4: Obj5D_Pipe_Pump_4(); break;
	default:  not_yet_fatal("Obj5D: routine outside Obj5D_Pipe_Pump_Index");
	}
}

/* prepares for pumping animation */
void Obj5D_Pipe_Pump_0(void)
{
	if (!AllocateObjectAfterCurrent()) {
		Obj5D_PipeSegment();
		return;
	}
	w8(a0 + routine, 0xE); /* => Obj5D_PipeSegment ; temporarily turn control object into a pipe segment */
	w8(a1 + routine, 6); /* => Obj5D_Pipe_Pump */
	w8(a1 + routine_secondary, 2); /* => Obj5D_Pipe_Pump_2 */
	w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
	w32(a1 + mappings, Obj5D_MapUnc_2EADC);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBoss, 1, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + width_pixels, 64 / 2);
	w8(a1 + priority, 4);
	w8(a1 + Obj5D_timer3, 2);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));

	/* starting position for pumping animation */
	SETW(d0, 0xB * 8);
	w8(a1 + Obj5D_y_offset, B(d0));
	w16(a1 + y_pos, r16(a1 + y_pos) + W(d0));
	w8(a1 + anim, 2);
	w32(a1 + Obj5D_parent, a0); /* address of control object */
	w8(a1 + Obj5D_timer, 0x12);

	if (AllocateObjectAfterCurrent()) {
		w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
		w8(a1 + routine, 0xA); /* => Obj5D_Dripper */
		w32(a1 + Obj5D_parent, r32(a0 + Obj5D_parent));
	}
	/* BranchTo_Obj5D_PipeSegment: */
	Obj5D_PipeSegment();
}

/* do pumping animation */
void Obj5D_Pipe_Pump_2(void)
{
	a1 = r32(a0 + Obj5D_parent); /* parent = pipe segment (control object) ; a1=object */
	a2 = r32(a1 + Obj5D_parent); /* parent = main vehicle ; a2=object */
	if (btst8(a2 + status, status_npc_no_balancing)) { /* has boss been defeated? */
		DeleteObject(); /* if yes, branch */
		return;
	}
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));

	w8(a0 + Obj5D_timer, r8(a0 + Obj5D_timer) - 1); /* animation timer */
	if (r8(a0 + Obj5D_timer) == 0) {
		u8 before, after;
		/* when timer reaches zero */
		w8(a0 + Obj5D_timer, 0x12); /* reset animation timer */
		before = r8(a0 + Obj5D_y_offset);
		after = (u8)(before - 8);
		w8(a0 + Obj5D_y_offset, after); /* move one segment up */
		if (!((s8)before > 8)) { /* bgt */
			if ((s8)after < 0) {
				/* pumping sequence is over when y offset becomes negative */
				w8(a0 + Obj5D_timer, 6);
				w8(a0 + routine_secondary, 4); /* => Obj5D_Pipe_Pump_4 */
				return;
			}
			/* one final delay when last segment is reached */
			w8(a0 + anim, 3);
			w8(a0 + Obj5D_timer, 0xC);
		}
	}
	/* Obj5D_Pipe_Pump_2_End: */
	/* set y position based on y offset */
	d0 = 0;
	SETB(d0, r8(a0 + Obj5D_y_offset));
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
	a1 = Ani_Obj5D_Dripper;
	AnimateSprite();
	DisplaySprite();
}

void Obj5D_Pipe_Pump_4(void)
{
	w8(a0 + Obj5D_timer, r8(a0 + Obj5D_timer) - 1); /* wait a few frames */
	if (r8(a0 + Obj5D_timer) != 0)
		return;
	w8(a0 + Obj5D_timer3, r8(a0 + Obj5D_timer3) - 1);
	if (r8(a0 + Obj5D_timer3) != 0) {
		w8(a0 + anim, 2);
		w8(a0 + Obj5D_timer, 0x12);
		w8(a0 + routine_secondary, 2); /* => Obj5D_Pipe_Pump_2 */
		w8(a0 + Obj5D_y_offset, 0xB * 8);
	}
	/* set control object's routine */
	a1 = r32(a0 + Obj5D_parent); /* parent = pipe segment (control object) ; a1=object */
	w8(a1 + routine, 8); /* => Obj5D_Pipe_Retract */
	w8(a1 + Obj5D_y_offset, 0xB * 8);
	DeleteObject();
}

/* Object to control the pipe's actions after pumping is finished. */
void Obj5D_Pipe_Retract(void)
{
	if (r8(a0 + Obj5D_flag) != 0) { /* is flag set? */
		/* loc_2DFEE: */
		a1 = a0;
		goto loc_2DFF0;
	}

	d0 = 0;
	SETB(d0, r8(a0 + Obj5D_y_offset));
	SETW(d0, W(d0) + r16(a0 + y_pos)); /* get y pos of current pipe segment */
	/* This checks the entirety of the 'normal' object pool, even
	 * though it only really has to search the dynamic object pool. */
	a1 = Object_RAM; /* a1=object */
	d1 = (Object_RAM_End - Object_RAM) / object_size - 1;

Obj5D_Pipe_Retract_Loop:
	if (r16(a1 + y_pos) == W(d0)) /* compare object's y position with current y offset */
		goto Obj5D_Pipe_Retract_ChkID; /* if they match, branch */
	a1 += next_object; /* a1=object */
	if (dbf(&d1)) /* continue as long as there are object slots left */
		goto Obj5D_Pipe_Retract_Loop;
	Obj5D_PipeSegment();
	return;

Obj5D_Pipe_Retract_ChkID:
	if (fix.cpz_boss_pipe_retract_loop) {
		if (r8(a1 + id) == ObjID_CPZBoss)
			goto loc_2DFF0;
		/* There is no code to advance to the next object here.
		 * This causes the loop to get stuck repeatedly checking the same
		 * object until 'd1' reaches 0. If the boss's hovering motion is
		 * disabled, then it's actually possible to get the boss's
		 * pipe stuck because of this bug by positioning Sonic or Tails at the
		 * same Y-coordinate as a pipe segment. Even if the boss's hovering
		 * motion isn't disabled, this bug can still cause the pipe's updating
		 * to be delayed by a frame. */
		a1 += next_object;
	} else {
		/* 'd7' should not be used here. This causes the 'RunObjects' routine
		 * to either run too few objects or too many objects, causing all
		 * sorts of errors. */
		d7 = 0;
		SETB(d7, ObjID_CPZBoss);
		if (r8(a1 + id) == B(d7)) /* is object a subtype of the CPZ Boss? */
			goto loc_2DFF0; /* if yes, branch */
	}
	if (dbf(&d1))
		goto Obj5D_Pipe_Retract_Loop;
	Obj5D_PipeSegment();
	return;

loc_2DFF0:
	bset8(a1 + status, status_npc_no_balancing); /* mark segment for deletion */
	w8(a0 + Obj5D_y_offset, r8(a0 + Obj5D_y_offset) - 8); /* position of next segment up */
	if (r8(a0 + Obj5D_y_offset) == 0) {
		/* loc_2DFD8: */
		w8(a0 + Obj5D_flag, 0xFF);
	}
	Obj5D_PipeSegment();
}

void Obj5D_PipeSegment(void)
{
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	a2 = r32(a1 + Obj5D_parent); /* a2=object */
	if (btst8(a2 + status, status_npc_no_balancing)) { /* has boss been defeated? */
		Obj5D_PipeSegment_End(); /* if yes, branch */
		return;
	}

	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	if (r8(a0 + routine_secondary) == 4)
		w16(a0 + y_pos, r16(a0 + y_pos) + 0x18);
	if (btst8(a0 + status, status_npc_no_balancing)) { /* is object marked for deletion? */
		DeleteObject(); /* BranchTo_JmpTo51_DeleteObject */
		return;
	}
	SETW(d0, r16(a0 + Obj5D_y_pos_next));
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
	a1 = Ani_Obj5D_Dripper;
	AnimateSprite();
	DisplaySprite();
}

void Obj5D_PipeSegment_End(void)
{
	w8(a0 + routine, 0x14); /* => Obj5D_FallingParts */
	RandomNumber();
	asr_w_d0(8);
	asr_w_d0(6);
	w16(a0 + x_vel, W(d0));
	w16(a0 + y_vel, (u16)-0x380);
	SWAP(d0);
	SETB(d0, B(d0) + 0x1E);
	SETW(d0, W(d0) & 0x7F);
	w8(a0 + Obj5D_timer, B(d0));
	if (fix.cpz_boss_pipe_segment_frame) {
		a1 = Ani_Obj5D_Dripper;
		AnimateSprite();
		DisplaySprite();
	} else {
		/* If the Chemical Plant Zone boss is defeated while its pipe is
		 * extending, then an incorrect sprite will appear at the boss's rear
		 * as it explodes.
		 * Pipe segments are supposed to use sprite frame 1, but the
		 * AnimateSprite function must be called for that to happen. When the
		 * boss is defeated, the segment will switch from calling
		 * Obj5D_PipeSegment to Obj5D_PipeSegment_End, which does not call
		 * AnimateSprite.
		 * This means that if the boss were to be defeated right as a pipe
		 * segment spawns, then it will never call AnimateSprite, causing it to
		 * display sprite frame 0 instead of 1. */
		DisplaySprite();
	}
}

void Obj5D_Dripper(void)
{
	if (btst8(a0 + status, status_npc_no_balancing)) {
		DeleteObject();
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(Obj5D_Dripper_States + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj5D_Dripper_0(); break;
	case 0x2: Obj5D_Dripper_2(); break;
	case 0x4: Obj5D_Dripper_4(); break;
	default:  not_yet_fatal("Obj5D: routine outside Obj5D_Dripper_States");
	}
}

void Obj5D_Dripper_0(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj5D_Dripper_2 */
	w8(a0 + id, ObjID_CPZBoss); /* load 0bj5D */
	w32(a0 + mappings, Obj5D_MapUnc_2EADC);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBoss, 3, 0));
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 64 / 2);
	w8(a0 + priority, 4);
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w8(a0 + Obj5D_timer, 0xF);
	w8(a0 + anim, 4);
	Obj5D_Dripper_2();
}

void Obj5D_Dripper_2(void)
{
	w8(a0 + Obj5D_timer, r8(a0 + Obj5D_timer) - 1);
	if (r8(a0 + Obj5D_timer) == 0) {
		w8(a0 + anim, 5);
		w8(a0 + Obj5D_timer, 4);
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
		w16(a0 + y_pos, r16(a0 + y_pos) - 0x24);
		w16(a0 + x_pos, r16(a0 + x_pos) - 2);
		return;
	}
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w8(a0 + status, r8(a1 + status));
	w8(a0 + render_flags, r8(a1 + render_flags));
	a1 = Ani_Obj5D_Dripper;
	AnimateSprite();
	DisplaySprite();
}

void Obj5D_Dripper_4(void)
{
	w8(a0 + Obj5D_timer, r8(a0 + Obj5D_timer) - 1);
	if (r8(a0 + Obj5D_timer) == 0) {
		w8(a0 + routine_secondary, 0);
		a1 = r32(a0 + Obj5D_parent); /* a1=object */
		bset8(a1 + Obj5D_status2, 1);
		w8(a0 + Obj5D_timer4, r8(a0 + Obj5D_timer4) + 1);
		if ((s8)r8(a0 + Obj5D_timer4) >= 0xC)
			DeleteObject();
		return;
	}
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w16(a0 + y_pos, r16(a0 + y_pos) - 0x24);
	w16(a0 + x_pos, r16(a0 + x_pos) - 2);
	if (btst8(a0 + render_flags, render_flags_x_flip))
		w16(a0 + x_pos, r16(a0 + x_pos) + 4);
	a1 = Ani_Obj5D_Dripper;
	AnimateSprite();
	DisplaySprite();
}

void Obj5D_Container(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(Obj5D_Container_States + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj5D_Container_Init(); break;
	case 0x2: Obj5D_Container_Main(); break;
	case 0x4: Obj5D_Container_Floor(); break;
	case 0x6: Obj5D_Container_Extend(); break;
	case 0x8: Obj5D_Container_Floor2(); break;
	case 0xA: Obj5D_Container_FallOff(); break;
	default:  not_yet_fatal("Obj5D: routine outside Obj5D_Container_States");
	}
}

void Obj5D_Container_Init(void)
{
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	if (!btst8(a1 + Obj5D_status2, 7)) {
		bset8(a1 + Obj5D_status2, 7);
		if (AllocateObjectAfterCurrent()) {
			w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
			w32(a1 + Obj5D_parent, a0);
			w32(a1 + mappings, Obj5D_MapUnc_2EADC);
			w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBoss, 1, 0));
			w8(a1 + render_flags, 1 << render_flags_level_fg);
			w8(a1 + width_pixels, 64 / 2);
			w8(a1 + priority, 4);
			w32(a1 + x_pos, r32(a0 + x_pos));
			w32(a1 + y_pos, r32(a0 + y_pos));
			w8(a1 + routine, 0x10);
			w8(a1 + routine_secondary, 4); /* => Obj5D_Container_Floor */
			w8(a1 + anim, 9);
		}
	}
	if (AllocateObjectAfterCurrent()) {
		w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
		w32(a1 + Obj5D_parent, a0);
		w32(a1 + mappings, Obj5D_MapUnc_2EADC);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBoss, 3, 0));
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 64 / 2);
		w8(a1 + priority, 4);
		w32(a1 + x_pos, r32(a0 + x_pos));
		w32(a1 + y_pos, r32(a0 + y_pos));
		w8(a1 + routine, r8(a1 + routine) + 0x10);
		w8(a1 + routine_secondary, 6); /* => Obj5D_Container_Extend */
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj5D_Container_Main */
	Obj5D_Container_Main();
}

void Obj5D_Container_Main(void)
{
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w16(a0 + y_pos, r16(a0 + y_pos) - 0x38);
	if (btst8(a0 + status, status_npc_no_balancing)) {
		/* loc_2E2E0: */
		w8(a0 + routine_secondary, 0xA);
		goto loc_2E2AC;
	}
	if (btst8(a1 + Obj5D_status2, 2)) {
		loc_2E4CE();
		loc_2E3F2();
		goto loc_2E2AC;
	}
	if (!btst8(a1 + Obj5D_status2, 5))
		goto loc_2E2AC;
	w16(a0 + Obj5D_timer2, r16(a0 + Obj5D_timer2) - 1);
	if (r16(a0 + Obj5D_timer2) != 0)
		goto loc_2E2AC;
	bclr8(a1 + Obj5D_status2, 5);
	bset8(a1 + Obj5D_status2, 3);
	bset8(a1 + Obj5D_status2, 4);

loc_2E2AC:
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	w8(a0 + status, r8(a1 + status));
	w8(a0 + render_flags, r8(a1 + render_flags));
	SETW(d0, r16(a0 + Obj5D_x_vel));
	if (btst8(a0 + render_flags, render_flags_x_flip))
		SETW(d0, (u16)-W(d0));
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	a1 = Ani_Obj5D_Dripper;
	AnimateSprite();
	DisplaySprite();
}

void Obj5D_Container_FallOff(void)
{
	u32 saved_d7 = d7; /* move.l d7,-(sp) */
	s32 sum;

	w8(a0 + Obj5D_timer, 0x1E);
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w16(a0 + y_pos, r16(a0 + y_pos) - 0x38);
	SETW(d0, r16(a0 + Obj5D_x_vel));
	if (btst8(a0 + render_flags, render_flags_x_flip))
		SETW(d0, (u16)-W(d0));
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	w8(a0 + mapping_frame, 0x20);
	w8(a0 + routine, 0x14); /* => Obj5D_FallingParts */
	RandomNumber();
	asr_w_d0(8);
	asr_w_d0(6);
	w16(a0 + x_vel, W(d0));
	w16(a0 + y_vel, (u16)-0x380);
	d7 = 0;
	SETW(d0, r16(a0 + Obj5D_x_vel));
	/* addi.w #$18,d0 / bge: N xor V is the sign of the exact sum */
	sum = (s32)(s16)W(d0) + 0x18;
	SETW(d0, (u16)sum);
	if (sum >= 0)
		goto loc_2E356;
	sum = (s32)(s16)W(d0) + 0x18;
	SETW(d0, (u16)sum);
	if (sum >= 0)
		goto loc_2E354;
	sum = (s32)(s16)W(d0) + 0x18;
	SETW(d0, (u16)sum);
	if (sum >= 0)
		goto loc_2E352;
	SETW(d7, W(d7) + 1);
loc_2E352:
	SETW(d7, W(d7) + 1);
loc_2E354:
	SETW(d7, W(d7) + 1);
loc_2E356:
	SETW(d7, W(d7) - 1);
	if ((s16)W(d7) < 0)
		goto loc_2E3E6;

	do {
		/* loc_2E35C: */
		if (!AllocateObject()) {
			/* The original jumps to DeleteObject with d7 still on the stack,
			 * so DeleteObject's rts "returns" to the saved d7 (a crash).
			 * Here d7 is restored and the routine just returns. */
			d7 = saved_d7;
			DeleteObject();
			return;
		}
		w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
		w32(a1 + mappings, Obj5D_MapUnc_2EADC);
		w8(a1 + mapping_frame, 0x21);
		w8(a1 + routine, 0x14); /* => Obj5D_FallingParts */
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBoss, 1, 0));
		w8(a1 + render_flags, r8(a0 + render_flags));
		w8(a1 + width_pixels, 64 / 2);
		w8(a1 + priority, 2);
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + y_pos, r16(a1 + y_pos) + 8);
		SETW(d2, W(d7));
		SETW(d2, W(d2) + W(d2));
		SETW(d3, r16(word_2E3EC + EXT16(W(d2))));
		if (btst8(a0 + render_flags, render_flags_x_flip))
			SETW(d3, (u16)-W(d3));
		w16(a1 + x_pos, r16(a1 + x_pos) + W(d3));
		RandomNumber();
		asr_w_d0(8);
		asr_w_d0(6);
		w16(a1 + x_vel, W(d0));
		w16(a1 + y_vel, (u16)-0x380);
		SWAP(d0);
		SETB(d0, B(d0) + 0x1E);
		SETW(d0, W(d0) & 0x7F);
		w8(a1 + Obj5D_timer, B(d0));
	} while (dbf(&d7));

loc_2E3E6:
	d7 = saved_d7; /* move.l (sp)+,d7 */
	DisplaySprite();
}

void loc_2E3F2(void)
{
	s32 diff;

	if (btst8(a1 + Obj5D_status2, 3))
		return;
	if (btst8(a1 + Obj5D_status2, 4))
		return;
	if (!((s16)r16(a0 + Obj5D_x_vel) < -0x14)) {
		if (!btst8(a1 + Obj5D_status, 1))
			return;
		bclr8(a1 + Obj5D_status, 1);
		bset8(a1 + Obj5D_status, 2);
		goto loc_2E464;
	}
	if ((s16)r16(a0 + Obj5D_x_vel) >= -0x40)
		return;
	SETW(d1, r16(MainCharacter + x_pos));
	SETW(d1, W(d1) - 8);
	if (btst8(a0 + render_flags, render_flags_x_flip)) {
		SETW(d1, W(d1) + r16(a0 + Obj5D_x_vel));
		diff = (s32)(s16)W(d1) - (s16)r16(a0 + x_pos);
		SETW(d1, (u16)diff);
		if (diff > 0)
			return;
		if ((s16)W(d1) >= -0x18)
			goto loc_2E464;
		return;
	}
	SETW(d1, W(d1) - r16(a0 + Obj5D_x_vel));
	diff = (s32)(s16)W(d1) - (s16)r16(a0 + x_pos);
	SETW(d1, (u16)diff);
	if (diff < 0)
		return;
	if ((s16)W(d1) > 0x18)
		return;

loc_2E464:
	bset8(a1 + Obj5D_status2, 5);
	bclr8(a1 + Obj5D_status2, 2);
	w16(a0 + Obj5D_timer2, 0x12);
	if (!AllocateObjectAfterCurrent())
		return;
	w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
	w32(a1 + Obj5D_parent, a0);
	w8(a1 + routine, 0x10); /* => Obj5D_Container */
	w8(a1 + routine_secondary, 8); /* => Obj5D_Container_Floor2 */
	w32(a1 + mappings, Obj5D_MapUnc_2EADC);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBoss, 1, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + width_pixels, 64 / 2);
	w8(a1 + priority, 5);
	w32(a1 + x_pos, r32(a0 + x_pos));
	w32(a1 + y_pos, r32(a0 + y_pos));
	w8(a1 + anim, 0xB);
	w16(a1 + Obj5D_timer2, 0x24);
	/* return_2E4CC: */
}

void loc_2E4CE(void)
{
	d0 = 1;
	if (!btst8(a1 + Obj5D_status2, 4))
		d0 = 0xFFFFFFFF; /* moveq #-1,d0 */
	if (r16(a0 + Obj5D_x_vel) != (u16)-0x10) {
		loc_2E552();
		return;
	}
	if (!bclr8(a1 + Obj5D_status2, 4)) {
		loc_2E552();
		return;
	}
	bclr8(a1 + Obj5D_status2, 2);
	w8(a0 + routine_secondary, 0);
	a2 = a1;
	if (!AllocateObjectAfterCurrent())
		return;
	w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
	w32(a1 + Obj5D_parent, r32(a0 + Obj5D_parent));
	w32(a1 + mappings, Obj5D_MapUnc_2EADC);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBoss, 1, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + width_pixels, 64 / 2);
	w8(a1 + priority, 4);
	w32(a1 + x_pos, r32(a0 + x_pos));
	w32(a1 + y_pos, r32(a0 + y_pos));
	w8(a1 + routine, 4); /* => Obj5D_Pipe */
	w8(a0 + routine_secondary, 0);
	/* (some mysterious dead code follows in the original)
	 * return_2E550: */
}

void loc_2E552(void)
{
	SETW(d1, r16(a0 + Obj5D_x_vel));
	if ((s16)W(d1) >= -0x28) {
		/* loc_2E59C: */
		w8(a0 + anim, 6);
		goto loc_2E578;
	}
	if ((s16)W(d1) >= -0x40) {
		/* loc_2E594: */
		w8(a0 + anim, 7);
		goto loc_2E578;
	}
	w8(a0 + anim, 8);
	if ((s16)W(d1) < -0x58) {
		/* loc_2E57E: */
		w16(a0 + Obj5D_x_vel, (u16)-0x58);
		if (btst8(a0 + render_flags, render_flags_x_flip))
			w16(a0 + Obj5D_x_vel, 0x58);
		goto loc_2E578;
	}
	if ((s16)W(d1) > -0x58)
		goto loc_2E578;
	if (!btst8(a1 + Obj5D_status2, 4))
		return; /* return_2E57C */

loc_2E578:
	w16(a0 + Obj5D_x_vel, r16(a0 + Obj5D_x_vel) + W(d0));
}

void Obj5D_Container_Extend(void)
{
	if (btst8(a0 + status, status_npc_no_balancing)) {
		DeleteObject();
		return;
	}
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	d0 = r32(a1 + Obj5D_parent);
	if (d0 == 0) {
		DeleteObject();
		return;
	}
	a1 = d0; /* a1=object */
	if (bclr8(a1 + Obj5D_status2, 3)) {
		w8(a0 + routine, 0xC);
		w8(a0 + routine_secondary, 0);
		w8(a0 + collision_flags, col_12x12 | col_hurt);
		Obj5D_Container_Floor_End();
		return;
	}
	if (!bclr8(a1 + Obj5D_status2, 1)) {
		if (r8(a0 + anim) != 0)
			Obj5D_Container_Floor_End();
		return;
	}
	if (r8(a0 + anim) == 0)
		w8(a0 + anim, 0xB);
	w8(a0 + anim, r8(a0 + anim) + 1);
	if ((s8)r8(a0 + anim) < 0x17) {
		Obj5D_Container_Floor_End();
		return;
	}
	bclr8(a1 + Obj5D_status2, 0);
	bset8(a1 + Obj5D_status2, 2);
	Obj5D_Container_Floor_End();
}

void Obj5D_Container_Floor(void)
{
	if (btst8(a0 + status, status_npc_no_balancing)) {
		DeleteObject();
		return;
	}
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	a1 = r32(a1 + Obj5D_parent);
	if (btst8(a1 + Obj5D_status2, 5)) {
		if (r8(a0 + anim) == 9)
			w8(a0 + anim, 0xA);
	}
	Obj5D_Container_Floor_End();
}

void Obj5D_Container_Floor_End(void)
{
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w8(a0 + render_flags, r8(a1 + render_flags));
	w8(a0 + status, r8(a1 + status));
	a1 = Ani_Obj5D_Dripper;
	AnimateSprite();
	DisplaySprite();
}

void Obj5D_Container_Floor2(void)
{
	if (btst8(a0 + status, status_npc_no_balancing)) {
		DeleteObject();
		return;
	}
	w16(a0 + Obj5D_timer2, r16(a0 + Obj5D_timer2) - 1);
	if (r16(a0 + Obj5D_timer2) == 0) {
		DeleteObject();
		return;
	}
	Obj5D_Container_Floor_End();
}

void Obj5D_Gunk(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(Obj5D_Gunk_States + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj5D_Gunk_Init(); break;
	case 0x2: Obj5D_Gunk_Main(); break;
	case 0x4: Obj5D_Gunk_Droplets(); break;
	case 0x6: Obj5D_Gunk_6(); break;
	case 0x8: Obj5D_Gunk_8(); break;
	default:  not_yet_fatal("Obj5D: routine outside Obj5D_Gunk_States");
	}
}

void Obj5D_Gunk_Init(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj5D_Gunk_Main */
	if (fix.cpz_boss_gunk_hitbox) {
		w8(a0 + y_radius, 44 / 2);
	} else {
		/* The hitbox for this object is a mess, allowing the player to avoid
		 * damage by simply ducking. Ideally, it would be realigned with the
		 * sprite, but this will have to do for now.
		 * Funnily enough, the Official Players Guide brings this up on page 90. */
		w8(a0 + y_radius, 64 / 2);
	}
	w8(a0 + anim, 0x19);
	w16(a0 + y_vel, 0);
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	a1 = r32(a1 + Obj5D_parent);
	if (btst8(a1 + Obj5D_status, 2)) {
		bclr8(a1 + Obj5D_status, 2);
		w8(a0 + routine_secondary, 6); /* => Obj5D_Gunk_6 */
		w16(a0 + Obj5D_timer2, 9);
	}
	Obj5D_Gunk_Main();
}

void Obj5D_Gunk_Main(void)
{
	ObjectMoveAndFall();
	ObjCheckFloorDist();
	if ((s16)W(d1) < 0) {
		/* hit the floor */
		w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
		a1 = r32(a0 + Obj5D_parent); /* a1=object */
		a1 = r32(a1 + Obj5D_parent);
		bset8(a1 + Obj5D_status2, 2);
		bset8(a1 + Obj5D_status2, 4);
		w8(a1 + routine_secondary, 2);
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj5D_Gunk_Droplets */
		w8(a0 + subtype, 0);
		SETW(d0, SndID_MegaMackDrop);
		PlaySound();
		DisplaySprite();
		return;
	}
	if ((s16)r16(a0 + y_pos) >= 0x518) {
		Obj5D_Gunk_OffScreen(); /* branch, if fallen off screen */
		return;
	}
	a1 = Ani_Obj5D_Dripper;
	AnimateSprite();
	DisplaySprite();
}

void Obj5D_Gunk_OffScreen(void)
{
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	a1 = r32(a1 + Obj5D_parent);
	bset8(a1 + Obj5D_status2, 2);
	bset8(a1 + Obj5D_status2, 4);
	w8(a1 + routine_secondary, 2);
	DeleteObject();
}

void Obj5D_Gunk_6(void)
{
	w16(a0 + Obj5D_timer2, r16(a0 + Obj5D_timer2) - 1);
	if ((s16)r16(a0 + Obj5D_timer2) >= 0) {
		ObjectMove();
		a1 = Ani_Obj5D_Dripper;
		AnimateSprite();
		DisplaySprite();
		return;
	}
	w8(a0 + priority, 2);
	w8(a0 + mapping_frame, 0x25);
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	a1 = r32(a1 + Obj5D_parent); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj5D_Gunk_8 */
	w8(a0 + anim_frame_duration, 8);
	Obj5D_Gunk_8();
}

void Obj5D_Gunk_8(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) < 0) {
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
		w8(a0 + anim_frame_duration, 8);
		if ((s8)r8(a0 + mapping_frame) > 0x27) {
			Obj5D_Gunk_OffScreen();
			return;
		}
		if (r8(a0 + mapping_frame) == 0x27)
			w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) + 0xC);
	}
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	a1 = r32(a1 + Obj5D_parent); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	DisplaySprite();
}

void Obj5D_Gunk_Droplets(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	if (B(d0) != 0) {
		Obj5D_Gunk_Droplets_Move();
		return;
	}
	w16(a0 + y_pos, r16(a0 + y_pos) + 0x18);
	w16(a0 + x_pos, r16(a0 + x_pos) + 0xC);
	if (btst8(a0 + render_flags, render_flags_x_flip))
		w16(a0 + x_pos, r16(a0 + x_pos) - 0x18);
	w8(a0 + y_radius, 8 / 2);
	w8(a0 + x_radius, 8 / 2);
	w8(a0 + subtype, r8(a0 + subtype) + 1);
	w8(a0 + mapping_frame, 9);
	SETW(d0, r16(a0 + y_vel));
	SETW(d0, W(d0) >> 1);
	SETW(d0, (u16)-W(d0));
	w16(a0 + y_vel, W(d0));
	RandomNumber();
	asr_w_d0(6);
	if ((s16)W(d0) >= 0)
		SETW(d0, W(d0) + 0x200);
	SETW(d0, W(d0) - 0x100);
	w16(a0 + x_vel, W(d0));
	w8(a0 + collision_flags, col_none);
	d3 = 3;

	do {
		/* Obj5D_Gunk_Droplets_Loop: */
		if (!AllocateObjectAfterCurrent())
			break;
		w8(a1 + id, ObjID_CPZBoss); /* load obj5D */
		w32(a1 + Obj5D_parent, a0);
		w32(a1 + mappings, Obj5D_MapUnc_2EADC);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_CPZBoss, 3, 0));
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 64 / 2);
		w8(a1 + priority, 2);
		w32(a1 + x_pos, r32(a0 + x_pos));
		w32(a1 + y_pos, r32(a0 + y_pos));
		w8(a1 + y_radius, 8 / 2);
		w8(a1 + x_radius, 8 / 2);
		w8(a1 + mapping_frame, 9);
		w8(a1 + routine, 0xC);
		w8(a1 + routine_secondary, 4);
		w8(a1 + subtype, 1);
		w16(a1 + y_vel, r16(a0 + y_vel));
		w8(a1 + collision_flags, r8(a0 + collision_flags));
		RandomNumber();
		asr_w_d0(6);
		if ((s16)W(d0) >= 0)
			SETW(d0, W(d0) + 0x80);
		SETW(d0, W(d0) - 0x80);
		w16(a1 + x_vel, W(d0));
		SWAP(d0);
		SETW(d0, W(d0) & 0x3FF);
		w16(a1 + y_vel, r16(a1 + y_vel) - W(d0));
	} while (dbf(&d3));

	/* BranchTo_JmpTo34_DisplaySprite: */
	DisplaySprite();
}

void Obj5D_Gunk_Droplets_Move(void)
{
	ObjectMoveAndFall();
	ObjCheckFloorDist();
	if ((s16)W(d1) < 0) {
		DeleteObject();
		return;
	}
	MarkObjGone();
	/* (a bit of unused/dead code follows in the original) */
}

void Obj5D_Robotnik(void)
{
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	w32(a0 + x_pos, r32(a1 + x_pos));
	w32(a0 + y_pos, r32(a1 + y_pos));
	w8(a0 + status, r8(a1 + status));
	w8(a0 + render_flags, r8(a1 + render_flags));
	SETB(d0, r8(a1 + Obj5D_invulnerable_time));
	if (B(d0) == 0x1F)
		w8(a0 + anim, 2);
	if (r8(MainCharacter + routine) == 4 || r8(Sidekick + routine) == 4)
		w8(a0 + anim, 3);
	/* Obj5D_Robotnik_End: */
	a1 = Ani_obj5D_b;
	AnimateSprite();
	DisplaySprite();
}

void Obj5D_Flame(void)
{
	if (btst8(a0 + status, status_npc_no_balancing))
		goto loc_2E9A8;
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	w32(a0 + x_pos, r32(a1 + x_pos));
	w32(a0 + y_pos, r32(a1 + y_pos));
	w8(a0 + status, r8(a1 + status));
	w8(a0 + render_flags, r8(a1 + render_flags));
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) < 0) {
		w8(a0 + anim_frame_duration, 1);
		SETB(d0, r8(a0 + Obj5D_timer2));
		SETB(d0, B(d0) + 1);
		if (!((s8)B(d0) <= 2))
			d0 = 0;
		w8(a0 + mapping_frame, r8(Obj5D_Flame_Frames + EXT16(W(d0))));
		w8(a0 + Obj5D_timer2, B(d0));
	}
	/* loc_2E996: */
	if (r8(a0 + mapping_frame) != 0xFF) {
		DisplaySprite();
		return;
	}
	w8(a0 + mapping_frame, 0);
	return;

loc_2E9A8:
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	if (!btst8(a1 + Obj5D_status2, 6))
		return;
	if (fix.cpz_boss_smoke_trail) {
		w8(a0 + routine, r8(a0 + routine) + 2);
	} else {
		/* Eggman is supposed to start leaving a trail of smoke here, but
		 * this code is incorrect which prevents it from appearing.
		 * This should be 'routine' instead of 'routine_secondary'... */
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	}
	w32(a0 + mappings, Obj5D_MapUnc_2EEA0);
	if (fix.cpz_boss_smoke_trail) {
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_BossSmoke_1, 1, 0));
	} else {
		/* ...and this should be 'make_art_tile(ArtTile_ArtNem_BossSmoke_1,1,0)' instead. */
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_EggpodJets_1, 0, 0));
	}
	Adjust2PArtPointer();
	w8(a0 + mapping_frame, 0);
	w8(a0 + anim_frame_duration, 5);
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w16(a0 + y_pos, r16(a0 + y_pos) + 4);
	w16(a0 + x_pos, r16(a0 + x_pos) - 0x28);
}

/* Obj5D_1A: */
void Obj5D_Smoke_Puff(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0) {
		DisplaySprite(); /* BranchTo2_JmpTo34_DisplaySprite */
		return;
	}
	w8(a0 + anim_frame_duration, 5);
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
	if (r8(a0 + mapping_frame) != 4) {
		DisplaySprite();
		return;
	}
	w8(a0 + mapping_frame, 0);
	a1 = r32(a0 + Obj5D_parent); /* a1=object */
	SETB(d0, r8(a1 + id));
	if (B(d0) == 0) {
		DeleteObject(); /* branch, if parent object is gone */
		return;
	}
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w16(a0 + y_pos, r16(a0 + y_pos) + 4);
	w16(a0 + x_pos, r16(a0 + x_pos) - 0x28);
	DisplaySprite();
}

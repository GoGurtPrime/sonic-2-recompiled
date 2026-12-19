/*
 * Object C1 - Breakable plating from WFZ
 * (and what Sonic hangs onto on the back of Robotnik's getaway ship).
 * s2.asm: ObjC1 (Sprite_3C0AC) .. loc_3C1F4 / loc_3C26C.
 *
 * plating_time    = objoff_30 ; time between grabbing the plating & breaking
 * plating_grabbed = objoff_32 ; flag set when Sonic/Tails grab the plating
 * plating_unk     = objoff_3F ; seems to be used to determine how long some
 *                               plates hold on for after Sonic/Tails lets go
 */
#include "s2.h"

static bool btst_m(u32 addr, unsigned bit) { return (r8(addr) >> bit) & 1; }
static bool bset_m(u32 addr, unsigned bit) { u8 v = r8(addr); w8(addr, (u8)(v | (1u << bit))); return (v >> bit) & 1; }

/* Sprite_3C0AC: */
void ObjC1(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjC1_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC1_Init(); break;
	case 2: ObjC1_Main(); break;
	case 4: ObjC1_FallOff(); break;
	default: not_yet_fatal("ObjC1: routine outside ObjC1_Index");
	}
}

/* loc_3C0C0: */
void ObjC1_Init(void)
{
	SETW(d0, 0x44 << 1);
	LoadSubObject_Part2();

	/* This object can be configured, but this goes unused in practice since
	 * all of them are set to break after 2 seconds. */
	d0 = 0;                                 /* clear d0 for mulu */
	SETB(d0, r8(a0 + subtype));             /* get subtype of plating */
	d0 = (u32)W(d0) * 60;                   /* multiply by 60 frames (1 second) */
	w16(a0 + plating_time, W(d0));          /* set breakage time */
	ObjC1_Main();
}

void ObjC1_Main(void)
{
	if (r8(a0 + plating_grabbed) == 0) {    /* has plating already been grabbed? */
		ObjC1_Grab();                   /* if not, branch */
		return;
	}

	if (r16(a0 + plating_time) != 0) {      /* has plating already broken? */
		w16(a0 + plating_time, r16(a0 + plating_time) - 1); /* decrement time until break */
		if (r16(a0 + plating_time) == 0) {
			ObjC1_Release();        /* force Sonic to let go of pole */
			return;
		}
	}

	/* .checkMoveUp: */
	a1 = MainCharacter;                     /* load player object */
	SETW(d0, r16(a0 + y_pos));              /* get plating's Y-position */
	SETW(d0, W(d0) - 24);                   /* allow moving up to 24px up from center */
	if (r8(Ctrl_1_Held) & (1 << button_up)) { /* is Up being held? */
		w16(a1 + y_pos, r16(a1 + y_pos) - 1); /* move player up at 1px/frame */
		if (!(W(d0) < r16(a1 + y_pos))) /* has player hit top end of the plating? */
			w16(a1 + y_pos, W(d0)); /* forces player to not exceed top end of plating */
	}

	/* .checkMoveDown: */
	SETW(d0, W(d0) + 24 + 24);              /* allow moving up to 24px down from center (and undo above subtraction) */
	if (r8(Ctrl_1_Held) & (1 << button_down)) { /* is Down being held? */
		w16(a1 + y_pos, r16(a1 + y_pos) + 1); /* move player down at 1px/frame */
		if (!(W(d0) >= r16(a1 + y_pos))) /* has player hit bottom end of plating? */
			w16(a1 + y_pos, W(d0)); /* force player to not exceed bottom end of plating */
	}

	/* .checkLetGo: */
	SETB(d0, r8(Ctrl_1_Press_Logical));    /* get current button presses for player */
	SETW(d0, W(d0) & (button_B_mask | button_C_mask | button_A_mask)); /* was A/B/C be pressed? */
	if (W(d0) == 0) {
		MarkObjGone();                  /* BranchTo16_JmpTo39_MarkObjGone */
		return;
	}
	ObjC1_Release();
}

/* loc_3C12E: */
void ObjC1_Release(void)
{
	w8(a0 + collision_flags, 0);            /* clear TouchResponse touched flag */
	w8(MainCharacter + obj_control, 0);     /* clear control override flag */
	w8(WindTunnel_holding_flag, 0);         /* re-enable wind tunnels */
	w8(a0 + plating_grabbed, 0);            /* clear plating-grabbed flag */
	ObjC1_BeginBreakup();                   /* begin breaking animation */
}

/* loc_3C140: */
void ObjC1_Grab(void)
{
	if (r8(a0 + collision_property) == 0) { /* has player touched the plating? (set from TouchResponse) */
		MarkObjGone();
		return;
	}

	a1 = MainCharacter;                     /* load player object */
	SETW(d0, r16(a0 + x_pos));              /* get plating's X-position */
	SETW(d0, W(d0) - 20);                   /* check 20px to the left of the plating */
	if (W(d0) >= r16(a1 + x_pos)) {         /* is player in range of plating? */
		MarkObjGone();
		return;
	}
	w8(a0 + collision_property, 0);         /* clear grab flag from TouchResponse */
	if (r8(a1 + routine) >= 4) {            /* is player hurt, dying, etc? */
		MarkObjGone();
		return;
	}

	w16(a1 + x_vel, 0);                     /* stop player moving horizontally */
	w16(a1 + y_vel, 0);                     /* stop player moving vertically */
	SETW(d0, r16(a0 + x_pos));              /* get plating's X-position */
	SETW(d0, W(d0) - 20);                   /* align player 20px to the left of the pole */
	w16(a1 + x_pos, W(d0));                 /* set player's aligned X-position */
	bset_m(a1 + status, status_player_x_flip); /* clear player's X-flip flag */
	w8(a1 + anim, AniIDSonAni_Hang);        /* set player's animation to "hanging" ($11) */
	w8(MainCharacter + obj_control, 1);     /* set player control override flag */
	w8(WindTunnel_holding_flag, 1);         /* disable wind tunnel */
	w8(a0 + plating_grabbed, 1);            /* begin break timerset flag that plating has been grabbed */

	/* BranchTo16_JmpTo39_MarkObjGone */
	MarkObjGone();
}

/* loc_3C19A: */
void ObjC1_BeginBreakup(void)
{
	a4 = ObjC1_Positions;                   /* get positions for plating */
	a2 = ObjC1_BreakTimes;                  /* get time until the plating breaks */
	loc_3C1F4();
	ObjC1_FallOff();
}

/* ObjC1_Breakup: */
void ObjC1_FallOff(void)
{
	if (r8(a0 + plating_unk) != 0) {
		w8(a0 + plating_unk, r8(a0 + plating_unk) - 1);
	} else {
		ObjectMove();
		w16(a0 + y_vel, r16(a0 + y_vel) + 8);
		a1 = Ani_objC1;
		AnimateSprite();
	}
	if (!btst_m(a0 + render_flags, render_flags_on_screen)) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

void loc_3C1F4(void)
{
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, r16(a0 + y_pos));
	SETB(d4, r8(a0 + priority));
	SETB(d4, B(d4) - 1);
	d1 = 3;
	a1 = a0;
	goto loc_3C20E;

loc_3C208:
	if (!AllocateObjectAfterCurrent())
		goto loc_3C26C;

loc_3C20E:
	w8(a1 + routine, 4);
	w8(a1 + id, r8(a0 + id)); /* load obj */
	w32(a1 + mappings, r32(a0 + mappings));
	w16(a1 + art_tile, r16(a0 + art_tile));
	w8(a1 + render_flags, 1 << render_flags_on_screen | 1 << render_flags_level_fg);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	SETW(d0, r16(a4));
	a4 += 2;
	SETW(d0, W(d0) + W(d2));
	w16(a1 + x_pos, W(d0));
	SETW(d0, r16(a4));
	a4 += 2;
	SETW(d0, W(d0) + W(d3));
	w16(a1 + y_pos, W(d0));
	w8(a1 + priority, B(d4));
	w8(a1 + width_pixels, 32 / 2);
	w8(a1 + mapping_frame, 1);
	w16(a1 + x_vel, -0x400);
	w16(a1 + y_vel, 0);
	w8(a1 + plating_unk, r8(a2));
	a2 += 1;
	if (dbf(&d1))
		goto loc_3C208;

loc_3C26C:
	SETW(d0, SndID_SlowSmash);
	PlaySound();
}

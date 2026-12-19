/*
 * Object 91 - Chop Chop (piranha/shark badnik) from ARZ.
 * s2.asm: Obj91 (Sprite_36DAC) .. Obj91_PlayerInRange.
 *
 * Obj91_move_timer = objoff_2A ; time to wait before turning around
 * Obj91_bubble_timer = objoff_2C ; time to wait before producing a bubble
 */
#include "s2.h"

/* Sprite_36DAC: */
void Obj91(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj91_Index + EXT16(W(d0))));
	/* off_36DBA: Obj91_Index */
	switch (W(d0)) {
	case 0x0: Obj91_Init(); break;    /* Initialize object variables */
	case 0x2: Obj91_Main(); break;    /* Moving back and forth until Sonic or Tails approach */
	case 0x4: Obj91_Waiting(); break; /* Stopped, opening and closing mouth */
	case 0x6: Obj91_Charge(); break;  /* Charging at Sonic or Tails */
	default:  not_yet_fatal("Obj91: routine outside Obj91_Index");
	}
}

/* loc_36DC2: */
void Obj91_Init(void)
{
	LoadSubObject();
	w16(a0 + Obj91_move_timer, 0x200);
	w16(a0 + Obj91_bubble_timer, 0x50);
	d0 = 0x40; /* enemy speed */
	if (!(r8(a0 + status) & (1 << status_npc_x_flip))) /* is enemy facing left? */
		SETW(d0, -W(d0)); /* else reverse movement direction */
	w16(a0 + x_vel, W(d0)); /* set speed */
}

/* loc_36DE4: */
void Obj91_Main(void)
{
	/* (a byte subtract on the high byte of the word set in Obj91_Init) */
	w8(a0 + Obj91_bubble_timer, r8(a0 + Obj91_bubble_timer) - 1);
	if (r8(a0 + Obj91_bubble_timer) == 0) /* branch, if timer isn't done counting down */
		Obj91_MakeBubble();
	w16(a0 + Obj91_move_timer, r16(a0 + Obj91_move_timer) - 1);
	if ((s16)r16(a0 + Obj91_move_timer) < 0) { /* branch, if timer isn't done counting down */
		w16(a0 + Obj91_move_timer, 0x200); /* else, reset timer... */
		w8(a0 + status, r8(a0 + status) ^ (1 << status_npc_x_flip)); /* ...change direction... */
		w8(a0 + render_flags, r8(a0 + render_flags) ^ (1 << render_flags_x_flip));
		w16(a0 + x_vel, -r16(a0 + x_vel)); /* ...and reverse movement */
	}
	ObjectMove();
	Obj_GetOrientationToPlayer();
	SETW(d4, W(d2));
	SETW(d5, W(d3));
	if (Obj91_TestCharacterPos()) { /* are Sonic or Tails close enough to attack? */
		Obj91_PrepareCharge(); /* if yes, prepare to charge at them */
		return;
	}
	MarkObjGone();
}

/* loc_36E20 */
void Obj91_PrepareCharge(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj91_Waiting */
	w8(a0 + Obj91_move_timer, 0x10); /* time to wait before charging at the player */
	w16(a0 + x_vel, 0); /* stop movement */
	MarkObjGone();
}

/* loc_36E32: */
void Obj91_Waiting(void)
{
	w8(a0 + Obj91_move_timer, r8(a0 + Obj91_move_timer) - 1);
	if ((s8)r8(a0 + Obj91_move_timer) < 0) { /* branch, if wait time is over */
		Obj91_MoveTowardsPlayer();
		return;
	}
	Obj91_Animate();
}

/* loc_36E3C: */
void Obj91_MoveTowardsPlayer(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj91_Charge */
	Obj_GetOrientationToPlayer();
	SETW(d0, W(d0) >> 1); /* set speed based on closest character */
	w8(a0 + x_vel, r8(Obj91_HorizontalSpeeds + EXT16(W(d0)))); /* horizontal */
	SETW(d3, W(d3) + 0x10);
	if (W(d3) >= 0x20) { /* is closest character withing $10 pixels above or $F pixels below? */
		SETW(d1, W(d1) >> 1); /* set speed based on closest character */
		w8(a0 + 1 + y_vel, r8(Obj91_VerticalSpeeds + EXT16(W(d1)))); /* vertical */
	}
	Obj91_Animate();
}

/* loc_36E66: */
void Obj91_Charge(void)
{
	ObjectMove();
	Obj91_Animate();
}

/* loc_36E6A: */
void Obj91_Animate(void)
{
	a1 = Ani_obj91;
	AnimateSprite();
	MarkObjGone();
}

/* loc_36E78: */
void Obj91_MakeBubble(void)
{
	w16(a0 + Obj91_bubble_timer, 0x50); /* reset timer */
	if (!AllocateObject())
		return; /* return_36EB0 */
	w8(a1 + id, ObjID_SmallBubbles); /* load obj */
	w8(a1 + subtype, 6); /* <== Obj90_SubObjData2 */
	w16(a1 + x_pos, r16(a0 + x_pos)); /* align objects horizontally */
	d0 = 0x14; /* load x-offset */
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip)) /* is object facing left? */
		SETW(d0, -W(d0)); /* else mirror offset */
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0)); /* add horizontal offset */
	w16(a1 + y_pos, r16(a0 + y_pos)); /* align objects vertically */
	w16(a1 + y_pos, r16(a1 + y_pos) + 6); /* move object 6 pixels down */
}

/* loc_36EB2: returns d2 != 0 (the caller tests it with bne) */
bool Obj91_TestCharacterPos(void)
{
	SETW(d3, W(d3) + 0x20);
	if (W(d3) >= 0x40) /* is character too low? */
		goto Obj91_DoNotCharge;
	if ((s16)W(d2) < 0) { /* is character to the left? */
		/* Obj91_TestPosLeft: */
		if ((s16)r16(a0 + x_vel) < 0) /* is object moving right, towards character? */
			goto Obj91_DoNotCharge;
		SETW(d2, -W(d2)); /* get absolute value */
	} else {
		if ((s16)r16(a0 + x_vel) >= 0) /* is object moving left, towards character? */
			goto Obj91_DoNotCharge;
	}
	/* Obj91_TestHorizontalDist: */
	if (W(d2) < 0x20) /* is distance less than $20? */
		goto Obj91_DoNotCharge;
	if (W(d2) < 0xA0) { /* is distance less than $A0? */
		/* Obj91_PlayerInRange: */
		d2 = 1; /* -> charge at player */
		return true;
	}

Obj91_DoNotCharge:
	d2 = 0; /* -> don't charge at player */
	return false;
}

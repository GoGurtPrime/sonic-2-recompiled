/*
 * Object 9D - Coconuts (monkey badnik) from EHZ.
 * s2.asm: Obj9D (Sprite_37BFA) .. Obj9D_CreateCoconut (return_37D74).
 *
 * Obj9D_timer = objoff_2A (byte)
 * Obj9D_climb_table_index = objoff_2C (word)
 * Obj9D_attack_timer = objoff_2E (byte), time player needs to spend close
 * to object before it attacks
 */
#include "s2.h"

/* Sprite_37BFA: */
void Obj9D(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj9D_Index + EXT16(W(d0))));
	/* off_37C08: Obj9D_Index */
	switch (W(d0)) {
	case 0: Obj9D_Init(); break;
	case 2: Obj9D_Idle(); break;
	case 4: Obj9D_Climbing(); break;
	case 6: Obj9D_Throwing(); break;
	default: not_yet_fatal("Obj9D: routine outside Obj9D_Index");
	}
}

/* loc_37C10: */
void Obj9D_Init(void)
{
	LoadSubObject();
	w8(a0 + Obj9D_timer, 0x10);
}

/* loc_37C1C: Obj9D_Main: */
void Obj9D_Idle(void)
{
	Obj_GetOrientationToPlayer();
	w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_x_flip)); /* face right */
	w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_x_flip));
	if (W(d0) != 0) { /* is player to object's left? */
		w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip); /* face left */
		w8(a0 + status, r8(a0 + status) | 1 << status_npc_x_flip);
	}
	/* + */
	SETW(d2, W(d2) + 0x60);
	if (W(d2) < 0xC0) { /* branch, if distance to player is greater than 60 in either direction */
		if (r8(a0 + Obj9D_attack_timer) == 0) { /* wait for a bit before attacking */
			Obj9D_StartThrowing(); /* branch, when done waiting */
			return;
		}
		w8(a0 + Obj9D_attack_timer, r8(a0 + Obj9D_attack_timer) - 1);
	}
	/* + */
	w8(a0 + Obj9D_timer, r8(a0 + Obj9D_timer) - 1); /* wait for a bit... */
	if ((s8)r8(a0 + Obj9D_timer) < 0) {
		Obj9D_StartClimbing(); /* branch, when done waiting */
		return;
	}
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void Obj9D_StartClimbing(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj9D_Climbing */
	Obj9D_SetClimbingDirection();
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

/* loc_37C66: */
void Obj9D_StartThrowing(void)
{
	w8(a0 + routine, 6); /* => Obj9D_Throwing */
	w8(a0 + mapping_frame, 1); /* display first throwing frame */
	w8(a0 + Obj9D_timer, 8); /* set time to display frame */
	w8(a0 + Obj9D_attack_timer, 0x20); /* reset timer */
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

/* loc_37C82: */
void Obj9D_SetClimbingDirection(void)
{
	SETW(d0, r16(a0 + Obj9D_climb_table_index));
	if (W(d0) >= 0xC) /* branch, if index is less than $C */
		d0 = 0; /* otherwise, reset to 0 */
	/* + */
	a1 = Obj9D_ClimbData + EXT16(W(d0));
	SETW(d0, W(d0) + 2);
	w16(a0 + Obj9D_climb_table_index, W(d0));
	w8(a0 + y_vel, r8(a1)); /* climbing speed */
	a1 += 1;
	w8(a0 + Obj9D_timer, r8(a1)); /* time to spend moving at this speed */
	a1 += 1;
}

/* loc_37CAE: Obj09_Climbing: */
void Obj9D_Climbing(void)
{
	w8(a0 + Obj9D_timer, r8(a0 + Obj9D_timer) - 1);
	if (r8(a0 + Obj9D_timer) == 0) {
		Obj9D_StopClimbing(); /* branch, if done moving */
		return;
	}
	ObjectMove(); /* JmpTo26_ObjectMove: else, keep moving */
	a1 = Ani_obj09;
	AnimateSprite(); /* JmpTo25_AnimateSprite */
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

/* loc_37CC6: */
void Obj9D_StopClimbing(void)
{
	w8(a0 + routine, r8(a0 + routine) - 2); /* => Obj9D_Idle */
	w8(a0 + Obj9D_timer, 0x10); /* time to remain idle */
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

/* loc_37CD4: Obj09_Throwing: */
void Obj9D_Throwing(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(Obj9D_ThrowingStates + EXT16(W(d0))));
	/* off_37CE6: Obj9D_ThrowingStates */
	switch (W(d0)) {
	case 0: Obj9D_ThrowingHandRaised(); break;
	case 2: Obj9D_ThrowingHandLowered(); break;
	default: not_yet_fatal("Obj9D_Throwing: routine_secondary outside Obj9D_ThrowingStates");
	}
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

/* loc_37CEA: */
void Obj9D_ThrowingHandRaised(void)
{
	w8(a0 + Obj9D_timer, r8(a0 + Obj9D_timer) - 1); /* wait for a bit... */
	if ((s8)r8(a0 + Obj9D_timer) >= 0)
		return;
	/* + */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* => Obj9D_ThrowingHandLowered */
	w8(a0 + Obj9D_timer, 8);
	w8(a0 + mapping_frame, 2); /* display second throwing frame */
	Obj9D_CreateCoconut();
}

/* loc_37D06: */
void Obj9D_ThrowingHandLowered(void)
{
	w8(a0 + Obj9D_timer, r8(a0 + Obj9D_timer) - 1); /* wait for a bit... */
	if ((s8)r8(a0 + Obj9D_timer) >= 0)
		return;
	/* + */
	w8(a0 + routine_secondary, 0); /* reset routine counter for next time */
	w8(a0 + routine, 4); /* => Obj9D_Climbing */
	w8(a0 + Obj9D_timer, 8); /* this gets overwrittten by the next subroutine... */
	Obj9D_SetClimbingDirection();
}

/* loc_37D22: */
void Obj9D_CreateCoconut(void)
{
	if (!AllocateObject()) /* JmpTo19_AllocateObject */
		return; /* branch, if no free slots */
	w8(a1 + id, ObjID_Projectile); /* load obj98 */
	w8(a1 + mapping_frame, 3);
	w8(a1 + subtype, 0x20); /* <== Obj9D_SubObjData2 */
	w16(a1 + x_pos, r16(a0 + x_pos)); /* align with parent object */
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) + (u16)-0xD); /* offset slightly upward */
	d0 = 0; /* use rightfacing data */
	if (!(r8(a0 + render_flags) & (1 << render_flags_x_flip))) /* is object facing left? */
		d0 = 4; /* use leftfacing data */
	/* + */
	a2 = Obj9D_ThrowData + EXT16(W(d0));
	SETW(d0, r16(a2));
	a2 += 2;
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d0)); /* offset slightly left or right depending on object's direction */
	w16(a1 + x_vel, r16(a2)); /* set projectile speed */
	a2 += 2;
	w16(a1 + y_vel, (u16)-0x100);
	a2 = ADDR_Obj98_CoconutFall; /* set the routine used to move the projectile */
	w32(a1 + objoff_2A, a2);
	/* return_37D74: */
}

/*
 * Shared helpers of the later badniks (Obj8C and up).
 * s2.asm: Obj_GetOrientationToPlayer, Obj_CapSpeed, Obj_MoveStop,
 * Obj_AlignChildXY, loc_36776, Obj_DeleteBehindScreen, InheritParentXYFlip,
 * LoadChildObject, Obj_CreateProjectiles, AnimateSprite_Checked (AnimChk_*),
 * Obj_DeleteOffScreen. (LoadSubObject and SubObjData_Index: objects.c / ROM.)
 */
#include "s2.h"

/* ---------------------------------------------------------------------------
 * Get Orientation To Player
 * Returns the horizontal and vertical distances of the closest player object.
 *
 * input variables:
 *  a0 = object
 *
 * returns:
 *  a1 = address of closest player character
 *  d0 = 0 if player is left from object, 2 if right
 *  d1 = 0 if player is above object, 2 if below
 *  d2 = closest character's horizontal distance to object
 *  d3 = closest character's vertical distance to object
 *
 * writes:
 *  d0, d1, d2, d3, d4, d5
 *  a1
 *  a2 = sidekick
 * ---------------------------------------------------------------------------
 * loc_366D6: */
void Obj_GetOrientationToPlayer(void)
{
	bool borrow;

	d0 = 0;
	d1 = 0;
	a1 = MainCharacter; /* a1=character */
	SETW(d2, r16(a0 + x_pos));
	SETW(d2, W(d2) - r16(a1 + x_pos));
	SETW(d4, W(d2)); /* absolute horizontal distance to main character */
	if ((s16)W(d4) < 0)
		SETW(d4, -W(d4));
	a2 = Sidekick; /* a2=character */
	SETW(d3, r16(a0 + x_pos));
	SETW(d3, W(d3) - r16(a2 + x_pos));
	SETW(d5, W(d3)); /* absolute horizontal distance to sidekick */
	if ((s16)W(d5) < 0)
		SETW(d5, -W(d5));
	if (W(d4) > W(d5)) { /* get shorter distance; branch, if main character is closer */
		/* if sidekick is closer */
		a1 = a2;
		SETW(d2, W(d3));
	}
	if ((s16)W(d2) < 0) /* is player to enemy's left? */
		SETW(d0, W(d0) + 2);
	SETW(d3, r16(a0 + y_pos));
	borrow = W(d3) < r16(a1 + y_pos);
	SETW(d3, W(d3) - r16(a1 + y_pos)); /* vertical distance to closest character */
	if (borrow) /* branch, if enemy is under */
		SETW(d1, W(d1) + 2);
}

/* ---------------------------------------------------------------------------
 * Cap Object Speed
 * Prevents an object from going over a specified speed value.
 *
 * input variables:
 *  d0 = max x velocity
 *  d1 = max y velocity
 *
 *  a0 = object
 *
 * writes:
 *  d0, d1, d2, d3
 * ---------------------------------------------------------------------------
 * loc_3671A: */
void Obj_CapSpeed(void)
{
	SETW(d2, r16(a0 + x_vel));
	if ((s16)W(d2) < 0) {
		/* going left */
		SETW(d0, -W(d0)); /* set opposite direction */
		if (W(d2) < W(d0)) /* is object's current x velocity lower than max? */
			SETW(d2, W(d0)); /* else, cap speed */
	} else {
		/* going right */
		if (W(d2) > W(d0)) /* is object's current x velocity lower than max? */
			SETW(d2, W(d0)); /* else, cap speed */
	}
	SETW(d3, r16(a0 + y_vel));
	if ((s16)W(d3) < 0) {
		/* going up */
		SETW(d1, -W(d1)); /* set opposite direction */
		if (W(d3) < W(d1)) /* is object's current y velocity lower than max? */
			SETW(d3, W(d1)); /* else, cap speed */
	} else {
		/* going down */
		if (W(d3) > W(d1)) /* is object's current y velocity lower than max? */
			SETW(d3, W(d1)); /* else, cap speed */
	}
	/* update speed */
	w16(a0 + x_vel, W(d2));
	w16(a0 + y_vel, W(d3));
}

/* ---------------------------------------------------------------------------
 * Movement Stop
 * Stops an object's movement.
 * ---------------------------------------------------------------------------
 * loc_36754: */
void Obj_MoveStop(void)
{
	d0 = 0;
	w16(a0 + x_vel, W(d0));
	w16(a0 + y_vel, W(d0));
}

/* ---------------------------------------------------------------------------
 * Align Child XY
 * Moves a referenced object to the position of the current object with
 * variable x and y offset.
 *
 * input variables:
 *  d0 = x offset
 *  d1 = y offset
 *
 *  a0 = parent object
 *  a1 = child object
 *
 * writes:
 *  d2 = new x position
 *  d3 = new y position
 * ---------------------------------------------------------------------------
 * loc_36760: */
void Obj_AlignChildXY(void)
{
	SETW(d2, r16(a0 + x_pos));
	SETW(d2, W(d2) + W(d0));
	w16(a1 + x_pos, W(d2));
	SETW(d3, r16(a0 + y_pos));
	SETW(d3, W(d3) + W(d1));
	w16(a1 + y_pos, W(d3));
}

void loc_36776(void)
{
	SETW(d0, r16(Tornado_Velocity_X));
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	SETW(d0, r16(Tornado_Velocity_Y));
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
}

/* ---------------------------------------------------------------------------
 * Delete If Behind Screen
 * deletes an object if it scrolls off the left side of the screen
 * ---------------------------------------------------------------------------
 * loc_36788: */
void Obj_DeleteBehindScreen(void)
{
	if (r16(Two_player_mode) != 0) {
		DisplaySprite();
		return;
	}
	/* when not in two player mode */
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if ((s16)W(d0) < 0) {
		DeleteObject(); /* JmpTo64_DeleteObject */
		return;
	}
	DisplaySprite();
}

/* loc_367AA: */
void InheritParentXYFlip(void)
{
	SETB(d0, r8(a0 + render_flags));
	SETB(d0, B(d0) & (u8)~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	SETB(d2, r8(a0 + status));
	SETB(d2, B(d2) & (u8)~(1 << status_npc_x_flip | 1 << status_npc_y_flip));
	SETB(d1, r8(a1 + render_flags));
	SETB(d1, B(d1) & (1 << render_flags_x_flip | 1 << render_flags_y_flip));
	SETB(d0, B(d0) | B(d1));
	SETB(d2, B(d2) | B(d1));
	w8(a0 + render_flags, B(d0));
	w8(a0 + status, B(d2));
}

/* loc_367D0: */
void LoadChildObject(void)
{
	if (!AllocateObjectAfterCurrent())
		return;
	SETW(d0, r16(a2));
	a2 += 2;
	w16(a0 + EXT16(W(d0)), (u16)a1); /* store pointer to child in parent's SST */
	w8(a1 + id, r8(a2)); /* load obj */
	a2 += 1;
	w8(a1 + subtype, r8(a2));
	a2 += 1;
	w16(a1 + objoff_2C, (u16)a0); /* store pointer to parent in child's SST */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
}

/* (unused/dead code follows LoadChildObject in s2.asm, unlabelled and
 * unreachable: not translated.) */

/* ---------------------------------------------------------------------------
 * Create Projectiles
 * Creates a specified number of generic moving projectiles.
 *
 * input variables:
 *  d2 = subtype, used for object initialization (refer to LoadSubObject)
 *  d6 = number of projectiles to create -1
 *
 *  a2 = projectile stat list
 *   format:
 *   dc.b x_offset, y_offset, x_vel, y_vel, mapping_frame, render_flags
 *
 * writes:
 *  d0
 *  d1 = index in list
 *  d6 = num objects
 *
 *  a1 = address of new projectile
 *  a3 = movement type (ObjectMove)
 * ---------------------------------------------------------------------------
 * loc_3681A: */
void Obj_CreateProjectiles(void)
{
	d1 = 0;
	/* loop creates d6+1 projectiles */
	do {
		if (!AllocateObjectAfterCurrent())
			return; /* return_3686E */
		w8(a1 + id, ObjID_Projectile); /* load obj98 */
		w8(a1 + subtype, B(d2)); /* used for object initialization */
		w16(a1 + x_pos, r16(a0 + x_pos)); /* align objects */
		w16(a1 + y_pos, r16(a0 + y_pos));
		a3 = ADDR_ObjectMove; /* set movement type */
		w32(a1 + objoff_2A, a3);
		a3 = a2 + EXT16(W(d1)); /* get address in list */
		SETB(d0, r8(a3)); /* get x offset */
		a3 += 1;
		SETW(d0, EXT8(B(d0)));
		w16(a1 + x_pos, r16(a1 + x_pos) + W(d0));
		SETB(d0, r8(a3)); /* get y offset */
		a3 += 1;
		SETW(d0, EXT8(B(d0)));
		w16(a1 + y_pos, r16(a1 + y_pos) + W(d0));
		w8(a1 + x_vel, r8(a3)); /* set movement values */
		a3 += 1;
		w8(a1 + y_vel, r8(a3));
		a3 += 1;
		w8(a1 + mapping_frame, r8(a3)); /* set map frame */
		a3 += 1;
		w8(a1 + render_flags, r8(a3)); /* set render flags */
		a3 += 1;
		SETW(d1, W(d1) + 6);
	} while (dbf(&d6));
	/* return_3686E: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to animate a sprite using an animation script
 * Works like AnimateSprite, except for:
 * * this function does not change render flags to match orientation given by
 *   the status byte;
 * * the function returns 0 on d0 if it changed the mapping frame, or 1 if an
 *   end-of-animation flag was found ($FC to $FF);
 * * it is only used by Mecha Sonic;
 * * some of the end-of-animation flags work differently.
 *
 * Returns the Z flag inverted, as callers test it with bne: true when d0 is
 * not zero.
 * ---------------------------------------------------------------------------
 * loc_368A8: AnimChk_Next + AnimChk_Wait */
static void AnimChk_Next(void)
{
	w8(a0 + mapping_frame, B(d0)); /* load sprite number */
	w8(a0 + anim_frame, r8(a0 + anim_frame) + 1); /* next frame number */
	/* AnimChk_Wait: */
	d0 = 0; /* Return 0 */
}

/* loc_36870: */
bool AnimateSprite_Checked(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + anim)); /* move animation number to d0 */
	if (B(d0) != r8(a0 + prev_anim)) { /* is animation set to change? */
		w8(a0 + prev_anim, B(d0)); /* set previous animation to current animation */
		w8(a0 + anim_frame, 0); /* reset animation */
		w8(a0 + anim_frame_duration, 0); /* reset frame duration */
	}
	/* AnimChk_Run: */
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1); /* subtract 1 from frame duration */
	if ((s8)r8(a0 + anim_frame_duration) >= 0) { /* if time remains, branch */
		/* AnimChk_Wait: */
		d0 = 0; /* Return 0 */
		return false;
	}
	SETW(d0, W(d0) + W(d0));
	a1 += EXT16(r16(a1 + EXT16(W(d0)))); /* calculate address of appropriate animation script */
	w8(a0 + anim_frame_duration, r8(a1)); /* load frame duration */
	d1 = 0;
	SETB(d1, r8(a0 + anim_frame)); /* load current frame number */
	SETB(d0, r8(a1 + 1 + EXT16(W(d1)))); /* read sprite number from script */
	if ((s8)B(d0) >= 0) {
		/* AnimChk_Next: */
		AnimChk_Next();
		return false;
	}
	/* if animation is complete, branch */
	/* AnimChk_End_FF: */
	SETB(d0, B(d0) + 1); /* is the end flag = $FF? */
	if (B(d0) == 0) {
		w8(a0 + anim_frame, 0); /* restart the animation */
		SETB(d0, r8(a1 + 1)); /* read sprite number */
		AnimChk_Next();
		d0 = 1; /* Return 1 */
		return true;
	}
	/* AnimChk_End_FE: */
	SETB(d0, B(d0) + 1); /* is the end flag = $FE? */
	if (B(d0) == 0) {
		w8(a0 + routine, r8(a0 + routine) + 2); /* jump to next routine */
		w8(a0 + anim_frame_duration, 0);
		w8(a0 + anim_frame, r8(a0 + anim_frame) + 1);
		d0 = 1; /* Return 1 */
		return true;
	}
	/* AnimChk_End_FD: */
	SETB(d0, B(d0) + 1); /* is the end flag = $FD? */
	if (B(d0) == 0) {
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* jump to next routine */
		d0 = 1; /* Return 1 */
		return true;
	}
	/* AnimChk_End_FC: */
	SETB(d0, B(d0) + 1); /* is the end flag = $FC? */
	if (B(d0) == 0) {
		w8(a0 + anim_frame_duration, 1); /* Force frame duration to 1 */
		d0 = 1; /* Return 1 */
		return true;
	}
	/* AnimChk_End: the addq.b left d0 non-zero, so Z is clear */
	return true;
}

/* ---------------------------------------------------------------------------
 * Delete If Off-Screen
 * deletes an object if it is too far away from the screen
 * ---------------------------------------------------------------------------
 * loc_368F8: */
void Obj_DeleteOffScreen(void)
{
	if (r16(Two_player_mode) != 0) {
		DisplaySprite();
		return;
	}
	/* when not in two player mode */
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo64_DeleteObject */
		return;
	}
	DisplaySprite();
}

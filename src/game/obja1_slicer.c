/*
 * Object A1 - Slicer (praying mantis dude) and Object A2 - Slicer's pincers,
 * from MTZ.
 * s2.asm: ObjA1 (Sprite_383B4) .. ObjA1_LoadPincers (return_385BA).
 */
#include "s2.h"

/* Sprite_383B4: */
void ObjA1(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjA1_Index + EXT16(W(d0))));
	/* off_383C2: ObjA1_Index */
	switch (W(d0)) {
	case 0: ObjA1_Init(); break;
	case 2: ObjA1_Main(); break;
	case 4: loc_38466(); break;
	case 6: loc_38482(); break;
	case 8: BranchTo5_JmpTo39_MarkObjGone(); break;
	default: not_yet_fatal("ObjA1: routine outside ObjA1_Index");
	}
}

/* loc_383CC: */
void ObjA1_Init(void)
{
	LoadSubObject();
	SETW(d0, (u16)-0x40);
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
		SETW(d0, -W(d0));
	/* loc_383DE: */
	w16(a0 + x_vel, W(d0));
	w8(a0 + y_radius, 32 / 2);
	w8(a0 + x_radius, 32 / 2);
}

void ObjA1_Main(void)
{
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen)))
		goto loc_3841C;
	Obj_GetOrientationToPlayer();
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
		SETW(d0, W(d0) - 2);
	/* loc_38404: */
	if (W(d0) != 0)
		goto loc_3841C;
	SETW(d2, W(d2) + 0x80);
	if (W(d2) >= 0x100)
		goto loc_3841C;
	SETW(d3, W(d3) + 0x40);
	if (W(d3) < 0x80) {
		loc_38452();
		return;
	}

loc_3841C:
	ObjectMove(); /* JmpTo26_ObjectMove */
	ObjCheckFloorDist();
	if ((s16)W(d1) < -8)
		goto loc_38444;
	if ((s16)W(d1) >= 0xC)
		goto loc_38444;
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	a1 = Ani_objA1;
	AnimateSprite(); /* JmpTo25_AnimateSprite */
	MarkObjGone(); /* JmpTo39_MarkObjGone */
	return;

loc_38444:
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + objoff_2A, 0x3B);
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_38452(void)
{
	w8(a0 + routine, r8(a0 + routine) + 4);
	w8(a0 + mapping_frame, 3);
	w8(a0 + objoff_2A, 8);
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_38466(void)
{
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if ((s8)r8(a0 + objoff_2A) >= 0) {
		MarkObjGone(); /* JmpTo39_MarkObjGone */
		return;
	}
	/* loc_38470: */
	w8(a0 + routine, r8(a0 + routine) - 2);
	w16(a0 + x_vel, (u16)-r16(a0 + x_vel));
	w8(a0 + status, r8(a0 + status) ^ 1 << status_npc_x_flip);
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_38482(void)
{
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if ((s8)r8(a0 + objoff_2A) >= 0) {
		MarkObjGone(); /* JmpTo39_MarkObjGone */
		return;
	}
	/* loc_3848C: */
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + mapping_frame, 4);
	ObjA1_LoadPincers();
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void BranchTo5_JmpTo39_MarkObjGone(void)
{
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

/* ----------------------------------------------------------------------------
 * Object A2 - Slicer's pincers from MTZ
 * ----------------------------------------------------------------------------
 * Sprite_384A2: */
void ObjA2(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjA2_Index + EXT16(W(d0))));
	/* off_384B0: ObjA2_Index */
	switch (W(d0)) {
	case 0: ObjA2_Init(); break;
	case 2: ObjA2_Main(); break;
	case 4: ObjA2_Main2(); break;
	default: not_yet_fatal("ObjA2: routine outside ObjA2_Index");
	}
}

/* loc_384B6: */
void ObjA2_Init(void)
{
	LoadSubObject();
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

/* The only entry of off_384F6 (an anonymous label in s2.asm). */
static void ObjA2_Chase(void)
{
	Obj_GetOrientationToPlayer();
	SETW(d2, r16(ObjA2_acceleration + EXT16(W(d0))));
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d2));
	SETW(d2, r16(ObjA2_acceleration + EXT16(W(d1))));
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d2));
	SETW(d0, 0x200);
	SETW(d1, W(d0));
	Obj_CapSpeed();
}

void ObjA2_Main(void)
{
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		loc_3851A();
		return;
	}
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (r8(a1 + id) != ObjID_Slicer) {
		loc_3851A();
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_384F6 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjA2_Chase(); break;
	default: not_yet_fatal("ObjA2_Main: routine_secondary outside off_384F6");
	}
	ObjectMove(); /* JmpTo26_ObjectMove */
	a1 = Ani_objA2;
	AnimateSprite(); /* JmpTo25_AnimateSprite */
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void loc_3851A(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + objoff_2A, 0x60);
	ObjA2_Main2();
}

void ObjA2_Main2(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		DeleteObject(); /* JmpTo65_DeleteObject */
		return;
	}
	ObjectMoveAndFall(); /* JmpTo8_ObjectMoveAndFall */
	a1 = Ani_objA2;
	AnimateSprite(); /* JmpTo25_AnimateSprite */
	MarkObjGone(); /* JmpTo39_MarkObjGone */
}

void ObjA1_LoadPincers(void)
{
	a2 = a0 + objoff_3C; /* a2=object */
	d1 = 0;
	d6 = 1;

	do {
		/* loc_38546: */
		if (!AllocateObjectAfterCurrent()) /* JmpTo25_AllocateObjectAfterCurrent */
			return; /* return_385BA */
		w8(a1 + id, ObjID_SlicerPincers); /* load objA2 */
		w8(a1 + subtype, 0x2A); /* <== ObjA2_SubObjData */
		w8(a1 + render_flags, r8(a0 + render_flags));
		w8(a1 + mapping_frame, 5);
		w8(a1 + priority, 4);
		w16(a1 + objoff_2A, 0x78);
		w16(a1 + objoff_2C, (u16)a0);
		w16(a2, (u16)a1);
		a2 += 2;
		SETW(d0, (u16)-0x200);
		if (r8(a1 + render_flags) & (1 << render_flags_x_flip)) {
			SETW(d0, -W(d0));
			w8(a1 + status, r8(a1 + status) | 1 << status_npc_x_flip);
		}
		/* loc_3858A: */
		w16(a1 + x_vel, W(d0));
		a3 = ObjA1_Pincer_Offsets + EXT16(W(d1));
		SETB(d0, r8(a3));
		a3 += 1;
		SETW(d0, EXT8(B(d0)));
		if (r8(a1 + render_flags) & (1 << render_flags_x_flip))
			SETW(d0, -W(d0));
		/* loc_385A0: */
		SETW(d0, W(d0) + r16(a0 + x_pos));
		w16(a1 + x_pos, W(d0));
		SETB(d0, r8(a3));
		a3 += 1;
		SETW(d0, EXT8(B(d0)));
		SETW(d0, W(d0) + r16(a0 + y_pos));
		w16(a1 + y_pos, W(d0));
		SETW(d1, W(d1) + 2);
	} while (dbf(&d6));
	/* return_385BA: */
}

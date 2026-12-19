/*
 * Subroutine to play music after a countdown (when Sonic leaves the water).
 * s2.asm: ResumeMusic (loc_1D81E).
 */
#include "s2.h"

/* loc_1D81E: */
void ResumeMusic(void)
{
	if (r8(a1 + air_left) > 12)
		goto ResumeMusic_Done; /* branch if countdown hasn't started yet */

	if (a1 != MainCharacter)
		goto ResumeMusic_Done; /* branch if it isn't player 1 */

	SETW(d0, r16(Level_Music)); /* prepare to play current level's music */

	if (r8(a1 + status_secondary) & (1 << status_secondary_invincible)) /* branch if Sonic is not invincible */
		SETW(d0, MusID_Invincible); /* prepare to play invincibility music */
	if (r8(Super_Sonic_flag) != 0)  /* branch if it isn't Super Sonic */
		SETW(d0, MusID_SuperSonic); /* prepare to play Super Sonic music */
	if (r8(Current_Boss_ID) != 0)   /* branch if not in a boss fight */
		SETW(d0, MusID_Boss);       /* prepare to play boss music */
	PlayMusic();
/* return_1D858: */
ResumeMusic_Done:
	w8(a1 + air_left, 30); /* reset air to full */
}

/*
 * Test options that are not part of the original game. They act on the
 * game's RAM between frames, from sys_end_frame.
 */
#include "s2.h"

int dev_zone_override = -1;
/* --start X:Y is applied in LevelSizeLoad, where the level reads its start
 * position, so the camera starts there too. */
int dev_start_x = -1, dev_start_y = -1;

void dev_apply_overrides(void)
{
	/* --zone: while a level is setting itself up, keep replacing the zone
	 * and act it is loading. */
	if (dev_zone_override >= 0 && (r8(Game_Mode) & 0x7F) == GameModeID_Level
	    && r8(Level_started_flag) == 0)
		w16(Current_ZoneAndAct, dev_zone_override);
}

/*
 * The 68000 side of sound: queueing music and sound effects for the driver.
 * s2.asm: PlayMusic .. PlaySoundLocal, SoundDriverLoad.
 */
#include "s2.h"
#include "../core/sound_chip.h"

/* JumpTo load the sound driver
 * sub_130A: JmpTo_SoundDriverLoad -> SoundDriverLoad
 *
 * The original decompresses the Z80 sound driver into Z80 RAM and starts
 * the Z80. The driver itself has not been translated yet; a stand-in
 * accepts requests so the queueing below behaves normally. */
void SoundDriverLoad(void)
{
	sound_driver_reset();
}

/* Despite the name, this can actually be used for playing sounds.
 * The original source code called this 'bgmset'.
 * sub_135E: */
void PlayMusic(void)
{
	if (r8(Sound_Queue + SoundQueue_Music0) == 0) {
		w8(Sound_Queue + SoundQueue_Music0, B(d0));
		return;
	}
	w8(Sound_Queue + SoundQueue_Music1, B(d0));
}

/* Despite the name, this can actually be used for playing music.
 * The original source code called this 'sfxset'.
 * sub_1370 */
void PlaySound(void)
{
	/* Curiously, none of these functions write to 'Sound_Queue.Queue2'... */
	w8(Sound_Queue + SoundQueue_SFX0, B(d0));
}

/* Despite the name, this can actually be used for playing music.
 * Unfortunately, the original name for this is not known.
 * sub_1376: PlaySoundStereo: */
void PlaySound2(void)
{
	w8(Sound_Queue + SoundQueue_SFX1, B(d0));
}

/* Play a sound if the source is on-screen.
 * sub_137C: */
void PlaySoundLocal(void)
{
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen)))
		return;
	w8(Sound_Queue + SoundQueue_SFX0, B(d0));
}

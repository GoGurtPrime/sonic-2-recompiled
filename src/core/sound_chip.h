/*
 * The sound hardware as the translated sound driver sees it, and as the
 * platform layer plays it. The driver (sound_driver.c) writes registers; the
 * chip code (sound_chip.c) turns them into samples.
 */
#ifndef SOUND_CHIP_H
#define SOUND_CHIP_H

#include "mem.h"

#define SOUND_RATE 48000 /* output samples per second, stereo, signed 16-bit */

/* ---- implemented by sound_chip.c ---- */
void sound_chip_reset(void);
/* YM2612: part 0 = registers written through $4000/$4001, part 1 = $4002/$4003. */
void ym2612_write(int part, u8 reg, u8 value);
/* SN76489 PSG: one byte as written to $7F11. */
void psg_write(u8 value);
/* The DAC (YM2612 channel 6 with register $2B bit 7 set): the driver gives
 * the 8-bit unsigned sample that is currently on register $2A, and how many
 * output samples it stays there. sound_driver.c calls this from its sample
 * source below, not directly. */
/* Mixes `count` stereo frames (2*count values) at SOUND_RATE into out. It
 * calls sound_driver_dac_sample() once per output frame for the DAC level. */
void sound_chip_render(s16 *out, int count);

/* ---- implemented by sound_driver.c ---- */
void sound_driver_reset(void);        /* at power-on and when the game reloads the driver */
void sound_driver_frame(void);        /* once per video frame: the Z80's vertical interrupt */
/* The value the driver's PCM loop has on the DAC at this moment (0x80 =
 * silence), advancing its playback position by one output sample at
 * SOUND_RATE. Returns -1 when the DAC is switched off (FM channel 6 plays). */
int sound_driver_dac_sample(void);
void sound_driver_trace(bool on);     /* --trace-sound: print each request */

#endif

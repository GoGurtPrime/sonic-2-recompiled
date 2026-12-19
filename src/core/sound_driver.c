/*
 * The Z80 sound driver (SMPS Z80), translated from s2.sounddriver.asm.
 *
 * The original runs on the console's second processor. Its program is stored
 * compressed in the ROM; the 68000 unpacks it into Z80 RAM (SoundDriverLoad)
 * and from then on only talks to it through a few bytes of that RAM (zAbsVar).
 *
 * Here the driver's program is C, but everything it keeps in memory is still
 * in the z80ram image at the original addresses: its variables and tracks,
 * the songs it decompresses to zMusicData, and its own tables (frequencies,
 * envelopes, playlists), which are read from the unpacked driver image and
 * are not copied into this file. Music, sound effects and samples are read
 * from the ROM through the same bank window ($8000-$FFFF) as the original.
 *
 * Two things work differently from the Z80:
 *  - The main program of the driver is a loop that feeds samples to the DAC,
 *    timed by counting cycles, and the vertical interrupt (zVInt) does all the
 *    rest. Here zVInt is sound_driver_frame(), and the sample loop is
 *    sound_driver_dac_sample(), which the mixer calls once for each output
 *    sample; the loop's cycle counts become a sample rate.
 *  - The driver modifies its own instructions to index tables and to keep
 *    values. The values that last (the DAC sample's address, length and
 *    delay) are still written into the instruction bytes; the short-lived
 *    ones are C locals.
 *
 * The disassembly's FixDriverBugs switch covers several unrelated bugs; each
 * is its own run-time flag here:
 *
 * FIX: snd_first_note_delay - Sound driver: the first note of a new song can be delayed by a frame
 * FIX: snd_song_cuts_sfx - Sound driver: starting a song cuts off the sound effects that are playing
 * FIX: snd_psg_envelope_hold - Sound driver: a PSG volume envelope that ends stops all volume changes, breaking fades
 * FIX: snd_fade_ignores_envelopes - Sound driver: fading in or out ignores PSG volume envelopes
 * FIX: snd_extra_life_priority - Sound driver: after the 1-up jingle, quieter sound effects are blocked until a louder one plays
 * FIX: snd_sega_panning - Sound driver: the SEGA chant can play on one speaker only
 * FIX: snd_override_panning - Sound driver: a panning change during a sound effect is lost when the effect ends
 * FIX: snd_fm_volume_overflow - Sound driver: very quiet FM volumes wrap around to loud
 * FIX: snd_queue2_dropped - Sound driver: starting a song drops the third sound queue slot
 * FIX: snd_extra_life_noise - Sound driver: after the 1-up jingle the noise channel's setting is not restored
 * FIX: snd_flag_ed_skips_byte - Sound driver: the unused coordination flag $ED skips the byte after it
 */
#include <stdio.h>
#include <string.h>

#include "platform.h"
#include "s2_symbols.h"
#include "sound_chip.h"

/* ---------------------------------------------------------------------------
 * Z80 memory
 * --------------------------------------------------------------------------- */

#define ZR(addr) z80ram[(addr) & 0x1FFF]

/* zTrack fields of the track that ix points to, and zVar fields of zAbsVar */
#define TRK(field) ZR(rIX + zTrack_##field)
#define TRKAT(base, field) ZR((base) + zTrack_##field)
#define VAR(field) ZR(zAbsVar + zVar_##field)

static u16 rIX; /* the Z80's ix: the track being updated */
static u16 rHL; /* the Z80's hl while a track's data is being read */

/* The 68000 address that the ROM window at $8000 currently shows. */
static u32 rom_bank;
#define bankswitch(addr68k) (rom_bank = (addr68k) & 0xFF8000)

static u8 bank_read(u32 bank, u16 addr)
{
	if (addr >= 0x8000)
		return rom[(bank + (addr & 0x7FFF)) & (ROM_SIZE - 1)];
	if (addr < 0x4000)
		return z80ram[addr & 0x1FFF];
	return 0xFF;
}

static u8 zread(u16 addr)
{
	return bank_read(rom_bank, addr);
}

static u16 zread16(u16 addr)
{
	return zread(addr) | (zread(addr + 1) << 8);
}

static void zwrite16(u16 addr, u16 value)
{
	ZR(addr) = (u8)value;
	ZR(addr + 1) = value >> 8;
}

/* The driver indexes most of its tables by changing the low byte of an
 * address inside an instruction, so the index wraps within 256 bytes. */
static u16 table_entry(u16 table, u8 index)
{
	return (table & 0xFF00) | (u8)((table & 0xFF) + index);
}

static bool trace_requests;
static bool running;      /* the driver has been loaded and started */

/* What the driver's sample loop holds in registers, see sound_driver_dac_sample. */
static struct {
	u16 hl;       /* address of the next byte of the sample */
	u16 de;       /* bytes left */
	u8 delay;     /* 'c': the djnz count between samples */
	u8 value;     /* shadow 'a': the running value of the delta decoding */
	bool low;     /* the low nibble of (hl) comes next */
	u32 clock;    /* Z80 cycles not yet used, scaled by SOUND_RATE */
} dac;

/* zPlaySegaSound's own sample loop, which runs inside the interrupt. */
static struct {
	bool active;
	u16 hl;
	u16 de;       /* pairs of bytes left */
	bool second;  /* the second byte of a pair comes next */
	u32 cycles;   /* Z80 cycles for each sample */
	u32 clock;
} sega;

static u8 dac_level = 0x80; /* the last value written to YM2612 register $2A */
static bool dac_on;         /* register $2B bit 7 */

static void zVInt_AfterPlaySound(void);
static void zUpdateDAC(void);
static void zUpdateMusic(void);
static void TempoWait(void);
static void zDACUpdateTrack(void);
static void zFMUpdateTrack(void);
static void zPSGUpdateTrack(void);
static void zFMUpdateFreq(u16 freq);
static void zPSGUpdateFreq(u16 freq);
static void zPSGDoVolFX(void);
static void zPSGUpdateVol(u8 volume);
static void zPSGNoteOff(void);
static void zPSGSilenceAll(void);
static void zPauseMusic(u8 flag);
static void zResumeTrack(u8 count);
static void zCycleQueue(void);
static void zPlaySoundByIndex(u8 index);
static void zPlaySegaSound(void);
static void zPlayMusic(u8 index);
static void zPlaySound_CheckRing(u8 index);
static void zStopSoundEffects(void);
static void zFadeOutMusic(void);
static void zUpdateFadeout(void);
static void zFMSilenceAll(void);
static void zStopSoundAndMusic(void);
static void zClearTrackPlaybackMem(void);
static void zInitMusicPlayback(void);
static void zSpeedUpMusic(void);
static void zSlowDownMusic(void);
static void zUpdateFadeIn(void);
static void zFMNoteOn(void);
static void zFMNoteOff(void);
static void zBankSwitchToMusic(void);
static bool zCoordFlag(u8 flag);
static void cfSetVoiceCont(u8 voice);
static void zSetVoiceMusic(u8 voice);
static void zSetVoice(u8 voice, u16 table);
static void zSetFMTLs(u8 reg, u8 volume, u8 mask, u16 levels);
static void zSetChanVol(void);
static u16 zSetModulation(u16 setting);
static void zSaxmanDec(u16 source);

/* ---------------------------------------------------------------------------
 * zFMBusyWait is not needed: the chip here is never busy.
 * --------------------------------------------------------------------------- */

/* zsub_18
 * Write reg/data pair to part I; 'a' is register, 'c' is data */
static void zWriteFMI(u8 reg, u8 data)
{
	if (reg == 0x2B)
		dac_on = (data & 0x80) != 0;
	else if (reg == 0x2A)
		dac_level = data;
	ym2612_write(0, reg, data);
}

/* zsub_28
 * Write reg/data pair to part II; 'a' is register, 'c' is data */
static void zWriteFMII(u8 reg, u8 data)
{
	ym2612_write(1, reg, data);
}

/* zsub_10 */
static void zWriteFMIorII(u8 reg, u8 data)
{
	if (TRK(VoiceControl) & 4)
		zWriteFMII(reg, data);
	else
		zWriteFMI(reg, data);
}

/* ---------------------------------------------------------------------------
 * This is called every VBLANK (38h is the interrupt entry point,
 * and VBLANK is the only one Z80 is hooked up to.)
 * --------------------------------------------------------------------------- */

/* cfFadeInToPrevious throws away three return addresses so that the rest of
 * the music and sound effect update is skipped and zVInt goes on at
 * zUpdateDAC. Here it sets this, and its callers return when they see it. */
static bool skip_to_UpdateDAC;

static void zVInt(void)
{
	u8 play;

	skip_to_UpdateDAC = false;
	zBankSwitchToMusic(); /* Bank switch to the music */
	ZR(zDoSFXFlag) = 0;   /* Not updating SFX (updating music) */
	rIX = zAbsVar;        /* ix points to zComRange */
	if (VAR(StopMusic) != 0) { /* Get pause/unpause flag */
		zPauseMusic(VAR(StopMusic));
		zUpdateDAC(); /* Now update the DAC */
		return;
	}

	/* zloc_51: zUpdateEverything: */
	if (VAR(FadeOutCounter) != 0) /* Are we fading out? */
		zUpdateFadeout();         /* If so, update that */

	if (VAR(FadeInFlag) != 0)     /* Are we fading in? */
		zUpdateFadeIn();          /* If so, update that */

	/* The check of Queue2 was missing in Sonic 1's driver, breaking the
	 * third queue slot. */
	if ((VAR(Queue0) | VAR(Queue1) | VAR(Queue2)) != 0)
		zCycleQueue(); /* If any of those are non-zero, cycle queue */

	/* Apparently if this is 80h, it does not play anything new,
	 * otherwise it cues up the next play (flag from 68K for new item) */
	play = VAR(QueueToPlay);
	if (play != 0x80) {
		if (trace_requests)
			printf("sound: play $%02X\n", play);
		zPlaySoundByIndex(play); /* If not 80h, we need to play something new! */
	}

	/* The SEGA sound is played by a loop inside this interrupt. The rest
	 * of the interrupt follows when the sample has ended (see
	 * sound_driver_dac_sample). */
	if (sega.active)
		return;
	zVInt_AfterPlaySound();
}

static void zVInt_AfterPlaySound(void)
{
	u8 count;

	skip_to_UpdateDAC = false;

	/* Spindash update */
	if (ZR(zSpindashPlayingCounter) != 0) /* If the spindash counter is already 0, jump */
		ZR(zSpindashPlayingCounter)--;    /* Decrease the spindash sound playing counter */

	/* .pal_timer:
	 * If the system is PAL, then this performs some timing adjustments
	 * (i.e. you need to update 1.2x as much to keep up the same rate) */
	if ((VAR(IsPalFlag) & ZR(zPalModeByte)) != 0) {
		if (--ZR(zPALUpdTick) == 0) {
			ZR(zPALUpdTick) = 5; /* Every 6 frames (0-5) you need to "double update" to sort of keep up */
			zUpdateMusic();
			if (skip_to_UpdateDAC)
				goto update_dac;
		}
	}

	/* .not_pal: */
	zUpdateMusic();
	if (skip_to_UpdateDAC)
		goto update_dac;

	/* Now all of the SFX tracks are updated in a similar manner to "zUpdateMusic"... */
	bankswitch(SoundIndex); /* Bank switch to sound effects */

	ZR(zDoSFXFlag) = 0x80; /* Set zDoSFXFlag = 80h (updating sound effects) */

	if (fix.snd_first_note_delay) {
		/* A bugfix in zUpdateMusic prevents it from returning ix set to a
		 * convenient value, so set it explicitly here */
		rIX = zTracksSFXStart - zTrack_len;
	}

	/* FM SFX channels */
	for (count = SFX_FM_TRACK_COUNT; count != 0; count--) { /* Only 3 FM channels for SFX (FM3, FM4, FM5) */
		rIX += zTrack_len;                 /* Next track */
		if (TRK(PlaybackControl) & 0x80)   /* Is it playing? */
			zFMUpdateTrack();              /* If it is, go update it */
	}

	/* PSG SFX channels */
	for (count = SFX_PSG_TRACK_COUNT; count != 0; count--) { /* All PSG channels available */
		rIX += zTrack_len;                 /* Next track */
		if (TRK(PlaybackControl) & 0x80)   /* Is it playing? */
			zPSGUpdateTrack();             /* If it is, go update it */
	}

update_dac:
	zUpdateDAC();
}

/* Now we update the DAC... this only does anything if there's a new DAC
 * sound to be played.  This is called after updating the DAC track.
 * Otherwise it just mucks with the timing loop, forcing an update. */
static void zUpdateDAC(void)
{
	u8 index;

	bankswitch(SndDAC_Start); /* Bankswitch to the DAC data */

	index = ZR(zCurDAC);      /* Get currently playing DAC sound */
	if (!(index & 0x80)) {
		/* Otherwise the sample loop goes on, with b=1 (initial feed to the
		 * DAC "djnz" loops, i.e. UPDATE RIGHT AWAY). That only shortens one
		 * wait, which is not modelled here. */
		return;
	}

	/* .dacqueued:
	 * If you get here, it's time to start a new DAC sound... */
	dac.value = 0x80;      /* ex af,af' with a = 80h */
	index -= 0x81;         /* Subtract 81h (first DAC index is 81h) */
	ZR(zCurDAC) = index;   /* Store that as current DAC sound */
	/* The following two instructions are dangerous: they discard the upper
	 * two bits of zCurDAC, meaning you can only have 40h DAC samples. */
	index += index;
	index += index;        /* a *= 4 (each DAC entry is a pointer and length, 2+2) */
	index += zDACPtrTbl & 0xFF; /* Get low byte into table -> 'a' */
	ZR(zDACStartAddress + 1) = index; /* Store into the instruction after zDACStartAddress (self-modifying code) */
	index += zDACLenTbl - zDACPtrTbl; /* How to offset to length versus pointer */
	ZR(zDACStoreLength + 2) = index;  /* Store into the instruction after zDACStoreLength (self-modifying code) */

	/* The interrupt returns to zWriteToDAC, through these instructions:
	 * zloc_104: zDACStartAddress: ld hl,(zDACPtrTbl)
	 * zloc_107: zDACStoreLength:  ld de,(zDACLenTbl)
	 * zloc_10B: zDACStoreDelay:   ld bc,100h */
	dac.hl = zread16(ZR(zDACStartAddress + 1) | (ZR(zDACStartAddress + 2) << 8));
	dac.de = zread16(ZR(zDACStoreLength + 2) | (ZR(zDACStoreLength + 3) << 8));
	dac.delay = ZR(zDACStoreDelay + 1); /* c="data rate delay" for this DAC sample */
	dac.low = false;
	dac.clock = 0;
}

/* ---------------------------------------------------------------------------
 * Updates all tracks; queues notes and durations!
 * zsub_110
 * --------------------------------------------------------------------------- */
static void zUpdateMusic(void)
{
	u8 count;

	if (!fix.snd_first_note_delay) {
		/* Calling this function here is bad, because it can cause the
		 * first note of a newly-started song to be delayed for a frame.
		 * The vanilla driver resorts to a workaround to prevent such a
		 * delay from having side-effects, but it's better to just fix
		 * the problem directly, and move this call to the proper place. */
		TempoWait();
	}

	/* DAC updates */
	VAR(DACUpdating) = 0xFF;             /* Store FFh to DACUpdating */
	rIX = zTracksSongStart;              /* Point "ix" to zTracksSongStart */
	if (TRK(PlaybackControl) & 0x80) {   /* Is bit 7 (80h) set on playback control byte? (means "is playing") */
		zDACUpdateTrack();               /* If so, zDACUpdateTrack */
		if (skip_to_UpdateDAC)
			return;
	}
	VAR(DACUpdating) = 0;                /* Store 0 to DACUpdating */

	for (count = MUSIC_FM_TRACK_COUNT; count != 0; count--) { /* Loop 6 times (FM)... */
		rIX += zTrack_len;               /* Go to next track */
		if (TRK(PlaybackControl) & 0x80) /* Is bit 7 (80h) set on playback control byte? (means "is playing") */
			zFMUpdateTrack();            /* If so... */
	}

	for (count = MUSIC_PSG_TRACK_COUNT; count != 0; count--) { /* Loop 3 times (PSG)... */
		rIX += zTrack_len;               /* Go to next track */
		if (TRK(PlaybackControl) & 0x80) /* Is this track playing? */
			zPSGUpdateTrack();           /* If so... */
	}

	if (fix.snd_first_note_delay)
		TempoWait(); /* the fixed driver falls through to TempoWait */
}

/* zsub_14C */
static void TempoWait(void)
{
	/* Tempo works as divisions of the 60Hz clock (there is a fix supplied for
	 * PAL that "kind of" keeps it on track.)  Every time the internal music clock
	 * overflows, it will update.  So a tempo of 80h will update every other
	 * frame, or 30 times a second. */
	unsigned sum;
	u16 timeout;
	u8 count;

	rIX = zAbsVar;                              /* ix points to zComRange */
	sum = VAR(CurrentTempo) + VAR(TempoTimeout); /* Adds previous value to tempo value */
	VAR(TempoTimeout) = (u8)sum;                /* Store this as new */
	if (sum > 0xFF)
		return; /* If addition overflowed (answer greater than FFh), return */

	/* So if adding tempo value did NOT overflow, then we add 1 to all durations */
	timeout = zTracksSongStart + zTrack_DurationTimeout; /* Start at first track's delay counter (counting up to delay) */
	for (count = MUSIC_TRACK_COUNT; count != 0; count--) { /* Loop for all tracks */
		ZR(timeout)++;         /* Increasing delay tick counter to target */
		timeout += zTrack_len; /* Next track... */
	}
}

/* ---------------------------------------------------------------------------
 * zloc_167: zStartDAC: the driver's entry point and main program.
 * --------------------------------------------------------------------------- */
static void zStartDAC(void)
{
	zClearTrackPlaybackMem();
	/* ld iy,zDACDecodeTbl; ld de,0: no sample is playing.
	 * zWaitLoop then waits for 'de' (length of DAC sample) to be non-zero. */
	memset(&dac, 0, sizeof dac);
	dac.value = 0x80;
}

/*
 * zWaitLoop / zWriteToDAC, the driver's main loop.
 *
 * 'hl' is the pointer to the sample, 'de' is the length of the sample, and
 * 'iy' points to the translation table. Each byte of the sample holds two
 * 4-bit indexes into zDACDecodeTbl (deltas.bin); the entry is added to a
 * running value (shadow register 'a', 80h at the start of a sample) and the
 * result is written to the DAC.
 *
 * The loop takes 295 cycles for two samples when its delay 'c' is 1, and
 * each "djnz $" adds 13 cycles for every further count.
 */
static void zWriteToDAC(void)
{
	u8 byte = bank_read(SndDAC_Start & 0xFF8000, dac.hl); /* Get next DAC byte */

	if (!dac.low) {
		/* UPPER 4-bit offset into zDACDecodeTbl */
		dac.value += ZR(zDACDecodeTbl + (byte >> 4));
		dac_level = dac.value; /* Write this byte to the DAC */
		dac.low = true;
	} else {
		dac.hl++; /* Next byte in DAC stream... */
		dac.de--; /* One less byte */
		/* LOWER 4-bit offset into zDACDecodeTbl */
		dac.value += ZR(zDACDecodeTbl + (byte & 0x0F));
		dac_level = dac.value; /* Write this byte to the DAC */
		dac.low = false;
		/* Back to the wait loop; if there's more DAC to write, we come back down again! */
	}
}

static void zPlaySegaSound_Stop(void);

/* Output samples asked for since the last frame. With no sound output (no
 * audio device, no --wav) nobody asks, and the SEGA chant, which holds the
 * driver until it ends, is then played out silently, a frame at a time. */
static u32 samples_since_frame;

/* zPlaySegaSound's .loop for one output sample's worth of Z80 time: two
 * bytes of plain 8-bit PCM for each count of 'de'. Between the two it looks
 * at the request byte, and stops if the 68000 has asked for something. */
static void zPlaySegaSound_Run(void)
{
	sega.clock += Z80_Clock;
	while (sega.active && sega.clock >= sega.cycles * SOUND_RATE) {
		sega.clock -= sega.cycles * SOUND_RATE;
		if (!sega.second) {
			dac_level = bank_read(Snd_Sega & 0xFF8000, sega.hl++); /* Get next PCM byte; send to DAC */
			sega.second = true;
		} else if (VAR(QueueToPlay) != 0x80) { /* Is it 80h? */
			zPlaySegaSound_Stop();             /* If not, stop Sega PCM */
		} else {
			dac_level = bank_read(Snd_Sega & 0xFF8000, sega.hl++); /* Get next PCM byte; send to DAC */
			sega.second = false;
			if (--sega.de == 0) /* 2 less bytes to play */
				zPlaySegaSound_Stop();
		}
	}
}

int sound_driver_dac_sample(void)
{
	if (!running)
		return -1;
	samples_since_frame++;

	if (sega.active) {
		zPlaySegaSound_Run();
		return dac_on ? dac_level : -1;
	}

	if (dac.de != 0) {
		/* Z80 cycles for two samples (one byte), see zWriteToDAC: 295 when
		 * the delay is 1, and each "djnz $" takes 13 cycles for every
		 * further count (b = 0 counts 256 times). */
		u32 pair = 295 + 26 * ((dac.delay ? dac.delay : 256) - 1);
		dac.clock += Z80_Clock * 2;
		while (dac.de != 0 && dac.clock >= pair * SOUND_RATE) {
			dac.clock -= pair * SOUND_RATE;
			zWriteToDAC();
		}
	}
	return dac_on ? dac_level : -1;
}

/* ---------------------------------------------------------------------------
 * The following two tables (in the driver image) are used for when an SFX
 * terminates its track to properly restore the music track it temporarily
 * took over.  Note that an important rule here is that no SFX may use
 * DAC, FM Channel 1, FM Channel 2, or FM Channel 6, period.
 * zbyte_1C3: zMusicTrackOffs, zbyte_1D3: zSFXTrackOffs
 * --------------------------------------------------------------------------- */
static u16 music_track_for(u8 index)
{
	u16 entry = table_entry(zMusicTrackOffs, index);
	return ZR(entry) | (ZR(entry + 1) << 8);
}

/* zSetDuration: zsub_2A9 */
static void zSetDuration(u8 duration)
{
	/* Divisor; causes multiplication of duration for every number higher than 1 */
	u8 divider = TRK(TempoDivider);
	u8 result = (u8)(duration * (divider ? divider : 256));
	TRK(SavedDuration) = result;   /* Store new duration into ticker goal of this track (this is reused if a note follows a note without a new duration) */
	TRK(DurationTimeout) = result; /* Sets it on ticker (counts to zero) */
}

static void zDACUpdateTrack(void)
{
	u8 value;
	u16 entry;

	if (--TRK(DurationTimeout) != 0)
		return;
	rHL = TRK(DataPointerLow) | (TRK(DataPointerHigh) << 8);

	/* .sampleloop: */
	for (;;) {
		value = zread(rHL++);  /* Get next byte from DAC Track */
		if (value < 0xE0)      /* Check if is coordination flag */
			break;             /* Not coord flag?  Skip ahead */
		if (zCoordFlag(value)) /* Handle coordination flag */
			return;
	}

	/* .notcoord: */
	if (value & 0x80) {
		TRK(SavedDAC) = value; /* This is a note; store it here */
		value = zread(rHL);    /* Get next byte... */
		if (value & 0x80) {
			/* Note followed by a note... apparently recycles the previous duration */
			TRK(DurationTimeout) = TRK(SavedDuration); /* Use it again */
			goto zDACAfterDur_;
		}
		/* zloc_20D: .repeatduration: */
		rHL++; /* Goes to next byte (after duration byte) */
	}
	/* zloc_20E: .gotduration: */
	zSetDuration(value);

zDACAfterDur_: /* zloc_211 */
	TRK(DataPointerLow) = (u8)rHL; /* Stores "hl" to the DAC track pointer memory */
	TRK(DataPointerHigh) = rHL >> 8;
	if (TRK(PlaybackControl) & 4)  /* Is SFX overriding this track? */
		return;                    /* If so, we're done */
	value = TRK(SavedDAC);         /* Check next note to play */
	if (value == 0x80)             /* Is it a rest? */
		return;                    /* If so, quit */
	value -= 0x81;                 /* Otherwise, transform note into an index... (we're selecting which drum to play!) */
	value += value;                /* Multiply by 2... */

	/* zloc_22A: zDACDataStore: Load appropriate drum info -> bc */
	entry = table_entry(zDACMasterPlaylist, value);
	ZR(zCurDAC) = ZR(entry);                /* Store current DAC sound to play */
	ZR(zDACStoreDelay + 1) = ZR(entry + 1); /* Data rate delay: store into the instruction after zDACStoreDelay (self-modifying code) */
}

/* ---------------------------------------------------------------------------
 * Parts of a track update that do not always return to their caller
 * --------------------------------------------------------------------------- */

/* zsub_2E3. Applies "note fill" (time until cut-off).
 * Returns true if the note fill expired: the original then does not return
 * to the track update. */
static bool zNoteFillUpdate(void)
{
	if (TRK(NoteFillTimeout) == 0)   /* Get current note fill value */
		return false;                /* If zero, return! */
	if (--TRK(NoteFillTimeout) != 0) /* Decrement note fill */
		return false;                /* If not zero, return */
	TRK(PlaybackControl) |= 2;       /* Set bit 1 (track is at rest) */
	if (TRK(VoiceControl) & 0x80)    /* Is this a PSG track? */
		zPSGNoteOff();
	else
		zFMNoteOff();
	return true;
}

/* zsub_2FB. Update modulation. Returns true, with the frequency to set in
 * *freq, only when the modulation changed it: otherwise the original does
 * not return to the track update. */
static bool zDoModulation(u16 *freq)
{
	u16 setting, value;

	if (TRK(PlaybackControl) & 2)    /* Is "track in rest"? */
		return false;                /* If so, quit */
	if (!(TRK(PlaybackControl) & 8)) /* Is modulation on? */
		return false;                /* If not, quit */
	if (TRK(ModulationWait) != 0) {  /* 'ww' period of time before modulation starts */
		TRK(ModulationWait)--;       /* Otherwise, decrement timer */
		return false;
	}

	/* .waitdone: */
	if (--TRK(ModulationSpeed) != 0) /* Decrement modulation speed counter */
		return false;                /* Return if not yet zero */
	setting = TRK(ModulationPtrLow) | (TRK(ModulationPtrHigh) << 8); /* 'hl' points to modulation setting */
	setting++;                               /* skip passed 'ww' period of time */
	TRK(ModulationSpeed) = zread(setting);   /* Restore speed counter */
	if (TRK(ModulationSteps) == 0) {         /* Get number of steps in modulation */
		/* If steps have reached zero... */
		setting++;                           /* passed mod speed */
		setting++;                           /* passed mod change per mod step */
		TRK(ModulationSteps) = zread(setting); /* restore modulation steps */
		TRK(ModulationDelta) = (u8)-TRK(ModulationDelta); /* flip it negative */
		return false;
	}

	/* .calcfreq: */
	TRK(ModulationSteps)--; /* Decrement the step */
	value = TRK(ModulationValLow) | (TRK(ModulationValHigh) << 8); /* Get 16-bit modulation value */
	value += (u16)(s8)TRK(ModulationDelta); /* Add to current modulation value */
	TRK(ModulationValLow) = (u8)value;
	TRK(ModulationValHigh) = value >> 8;    /* Store new 16-bit modulation value */
	*freq = value + (TRK(FreqLow) | (TRK(FreqHigh) << 8)); /* Add modulation value */
	return true;
}

/* zloc_2BA
 * Common finish-up routine used by FM or PSG */
static void zFinishTrackUpdate(void)
{
	TRK(DataPointerLow) = (u8)rHL; /* Stores "hl" to the track pointer memory */
	TRK(DataPointerHigh) = rHL >> 8;
	TRK(DurationTimeout) = TRK(SavedDuration); /* Last set duration ... put into ticker */
	if (TRK(PlaybackControl) & 0x10) /* Is bit 4 (10h) "do not attack next note" set on playback? */
		return;                      /* If so, quit */
	TRK(NoteFillTimeout) = TRK(NoteFillMaster); /* Reset 0Fh "note fill" value to master */
	TRK(VolFlutter) = 0;             /* Reset PSG flutter byte */
	if (!(TRK(PlaybackControl) & 8)) /* is modulation turned on? */
		return;                      /* if not, quit */
	/* Otherwise, get address of modulation setting ... and go do it! */
	zSetModulation(TRK(ModulationPtrLow) | (TRK(ModulationPtrHigh) << 8));
}

/* ---------------------------------------------------------------------------
 * FM tracks
 * --------------------------------------------------------------------------- */

/* zloc_29D */
static void zFMDoRest(void)
{
	TRK(PlaybackControl) |= 2; /* Set bit 1 (track is at rest) */
	TRK(FreqLow) = 0;          /* Zero out FM Frequency */
	TRK(FreqHigh) = 0;         /* Zero out FM Frequency */
}

/* zloc_285 zGetFrequency
 * 'a' holds a note to get frequency for */
static void zFMSetFreq(u8 note)
{
	u16 entry;

	note -= 0x80;
	if (note == 0) {
		zFMDoRest(); /* If this is a rest, jump to zFMDoRest */
		return;
	}
	note += TRK(Transpose); /* Add current channel transpose (coord flag E9) */
	note += note;           /* Offset into Frequency table... */
	/* zloc_292: .storefreq: Stores frequency into "de" */
	entry = table_entry(zFrequencies, note);
	TRK(FreqLow) = ZR(entry);      /* Frequency low byte   -> trackPtr + 0Dh */
	TRK(FreqHigh) = ZR(entry + 1); /* Frequency high byte  -> trackPtr + 0Eh */
}

/* zsub_258. Handle coordination flags, get next note and duration.
 * Returns true if the track stopped (the update is abandoned). */
static bool zFMDoNext(void)
{
	u8 value;

	rHL = TRK(DataPointerLow) | (TRK(DataPointerHigh) << 8); /* Load track position */
	TRK(PlaybackControl) &= ~2; /* Clear bit 1 (02h) "track is rest" from track */

	/* .noteloop: */
	for (;;) {
		value = zread(rHL++);  /* Increment track to next byte */
		if (value < 0xE0)      /* Is it a control byte / "coordination flag"? */
			break;             /* If not, jump over */
		if (zCoordFlag(value)) /* Handle coordination flag */
			return true;
	}

	/* .gotnote: */
	zFMNoteOff();                  /* Send key off */
	if (value & 0x80) {            /* Test 'a' for 80h not set, which is a note duration */
		zFMSetFreq(value);         /* Otherwise, this is a note; call zFMSetFreq */
		value = zread(rHL);        /* Get next byte */
		if (value & 0x80) {        /* Test 'a' for 80h set, which is a note */
			zFinishTrackUpdate();  /* If this is a note, jump to zFinishTrackUpdate */
			return false;
		}
		rHL++;                     /* Otherwise, go to next byte; a duration */
	}
	/* .gotduration: */
	zSetDuration(value);
	zFinishTrackUpdate(); /* Either way, jumping to zFinishTrackUpdate... */
	return false;
}

/* zloc_4C5 */
static void zSetRest(void)
{
	TRK(PlaybackControl) |= 2; /* Set "track at rest" bit */
}

/* zloc_3E5. Prepares to play next note */
static void zFMPrepareNote(void)
{
	u16 freq;

	if (TRK(PlaybackControl) & 2) /* Is track in rest? */
		return;                   /* If so, quit */
	freq = TRK(FreqLow) | (TRK(FreqHigh) << 8); /* Get frequency */
	if (freq == 0) {
		zSetRest(); /* If de == 0, go to zSetRest */
		return;
	}
	zFMUpdateFreq(freq);
}

/* zloc_3F5 */
static void zFMUpdateFreq(u16 freq)
{
	u8 reg;

	if (TRK(PlaybackControl) & 4) /* Is SFX overriding this track? */
		return;                   /* If so, quit! */
	freq += (u16)(s8)TRK(Detune); /* Alter frequency just a tad */
	reg = (TRK(VoiceControl) & 3) + 0xA4; /* Strip to only channel assignment; change to proper register */
	zWriteFMIorII(reg, freq >> 8);        /* Upper part of frequency: write it! */
	reg -= 4;                             /* A0h+ register */
	zWriteFMIorII(reg, (u8)freq);         /* lower part of frequency: write it! */
}

/* zsub_237 */
static void zFMUpdateTrack(void)
{
	u16 freq;

	if (--TRK(DurationTimeout) == 0) { /* Decrement duration */
		TRK(PlaybackControl) &= ~0x10; /* When duration over, clear "do not attack" bit 4 (0x10) of track's play control */
		if (zFMDoNext())               /* Handle coordination flags, get next note and duration */
			return;
		zFMPrepareNote();              /* Prepares to play next note */
		zFMNoteOn();                   /* Actually key it (if allowed) */
		if (!zDoModulation(&freq))     /* Update modulation (if modulation doesn't change, we do not return here) */
			return;
		zFMUpdateFreq(freq);           /* Applies frequency update from modulation */
		return;
	}

	/* .notegoing: */
	if (zNoteFillUpdate())             /* Applies "note fill" (time until cut-off); NOTE: Will not return here if "note fill" expires */
		return;
	if (!zDoModulation(&freq))         /* Update modulation (if modulation doesn't change, we do not return here) */
		return;
	zFMUpdateFreq(freq);               /* Applies frequency update from modulation */
}

/* ---------------------------------------------------------------------------
 * PSG tracks
 * --------------------------------------------------------------------------- */

/* zloc_460 */
static void zPSGSetFreq(u8 note)
{
	u16 entry;

	if (note < 0x81) {
		/* .restpsg:
		 * If you get here, we're doing a PSG rest */
		TRK(PlaybackControl) |= 2; /* Set "track in rest" bit */
		TRK(FreqLow) = 0xFF;       /* Frequency low byte = FFh */
		TRK(FreqHigh) = 0xFF;      /* Frequency hight byte = FFh */
		zPSGNoteOff();             /* Send PSG Note Off */
		return;
	}
	note -= 0x81;           /* a = a-$81 (zero-based index from lowest note) */
	note += TRK(Transpose); /* Add current channel transpose (coord flag E9) */
	note += note;           /* Multiply note value by 2 */
	/* zloc_46D: .storefreq: Gets appropriate frequency setting -> 'de' */
	entry = table_entry(zPSGFrequencies, note);
	TRK(FreqLow) = ZR(entry);      /* Frequency low byte   -> trackPtr + 0Dh */
	TRK(FreqHigh) = ZR(entry + 1); /* Frequency high byte  -> trackPtr + 0Eh */
}

/* zsub_438. Returns true if the track stopped. */
static bool zPSGDoNext(void)
{
	u8 value;

	rHL = TRK(DataPointerLow) | (TRK(DataPointerHigh) << 8); /* Load track position */
	TRK(PlaybackControl) &= ~2; /* Clear bit 1 (02h) "track is rest" from track */

	/* .noteloop: */
	for (;;) {
		value = zread(rHL++);  /* Increment track to next byte */
		if (value < 0xE0)      /* Is it a control byte / "coordination flag"? */
			break;             /* If not, jump over */
		if (zCoordFlag(value)) /* Handle coordination flag */
			return true;
	}

	/* .gotnote: */
	if (value & 0x80) {            /* Test 'a' for 80h not set, which is a note duration */
		zPSGSetFreq(value);        /* Get frequency for this note */
		value = zread(rHL);        /* Get next byte */
		if (value & 0x80) {        /* Test 'a' for 80h set, which is a note */
			zFinishTrackUpdate();  /* If this is a note, jump to zFinishTrackUpdate */
			return false;
		}
		rHL++;                     /* Otherwise, go to next byte; a duration */
	}
	/* .gotduration: */
	zSetDuration(value);
	zFinishTrackUpdate(); /* Either way, jumping to zFinishTrackUpdate... */
	return false;
}

/* zsub_487 */
static void zPSGDoNoteOn(void)
{
	if (TRK(FreqHigh) & 0x80) { /* If track is at rest (frequency was set to FFh)... */
		zSetRest();             /* jump to zSetRest */
		return;
	}
	zPSGUpdateFreq(TRK(FreqLow) | (TRK(FreqHigh) << 8));
}

/* zloc_493 */
static void zPSGUpdateFreq(u16 freq)
{
	u8 channel;

	if (TRK(PlaybackControl) & 6) /* If either bit 1 ("track in rest") and 2 ("SFX overriding this track"), quit! */
		return;
	freq += (u16)(s8)TRK(Detune); /* Alter frequency just a tad */
	/* This picks out the reg to write to the PSG */
	channel = TRK(VoiceControl);  /* Get "voice control" byte... */
	if (channel == 0xE0)          /* Is it E0h? */
		channel = 0xC0;           /* a = C0h instead of E0h */
	/* .notnoise: */
	psg_write((freq & 0x0F) | channel); /* first PSG reg write only applies d0-d3 of freq */
	psg_write((freq >> 4) & 0x3F);      /* Write other frequency byte to PSG! (PSG d4-d9) */
}

/* zsub_4CA */
static void zPSGUpdateVolFX(void)
{
	if (TRK(VoiceIndex) == 0) /* Get current PSG tone */
		return;               /* If it is zero, return! */
	zPSGDoVolFX();            /* Otherwise, fall into zPSGDoVolFX... */
}

/* zsub_4CF
 * This applies PSG volume as well as its special volume-based effects that
 * the disassembly calls "flutter" */
static void zPSGDoVolFX(void)
{
	u8 volume, tone, value;
	u16 envelope;

	for (;;) {
		volume = TRK(Volume);   /* Channel volume -> 'b' */
		tone = TRK(VoiceIndex); /* Current PSG tone -> 'a' */
		if (tone == 0)
			break;              /* If tone is zero, jump to zPSGUpdateVol */
		/* hl points to PSG envelope table */
		envelope = zPSG_EnvTbl + (u8)((tone - 1) * 2);
		envelope = ZR(envelope) | (ZR(envelope + 1) << 8);
		envelope += TRK(VolFlutter); /* Apply PSG flutter (provides dynamic volume for special effects) */
		value = zread(envelope);     /* Get byte from this location */
		TRK(VolFlutter)++;           /* Increment PSG flutter value */
		if (value == 0x80) {         /* Check if it's 80h (terminator to the "flutter" list) */
			/* zloc_522: zVolEnvHold:
			 * This just decrements the flutter to keep it in place; no more
			 * volume changes in this list */
			if (fix.snd_psg_envelope_hold) {
				TRK(VolFlutter)--;
				TRK(VolFlutter)--; /* Put index back (before final volume value) */
				continue;          /* Loop back and update volume */
			}
			/* DANGER! This effectively halts all future volume updates, breaking fades. */
			TRK(VolFlutter)--;     /* Put index back (before flag 80h) */
			return;                /* Return and don't update volume on this frame (!!!) */
		}
		/* .gotflutter: */
		volume += value;             /* Apply this "flutter" to channel volume */
		break;
	}
	zPSGUpdateVol(volume);
}

/* zloc_4F9 */
static void zPSGUpdateVol(u8 volume)
{
	if (TRK(PlaybackControl) & 6) /* Checks bits 1 ("track at rest") and 2 ("SFX overriding this track") */
		return;                   /* If either bit is set, quit! */
	if (TRK(PlaybackControl) & 0x10) { /* Is "do not attack next note" set? */
		/* zloc_515: zPSGCheckNoteFill:
		 * If you get here, then "do not attack next note" was set... */
		if (TRK(NoteFillMaster) != 0 /* If it's zero, then just process normally */
		    && TRK(NoteFillTimeout) == 0) /* If it's not zero, then just process normally */
			return;
	}

	/* zloc_505: zPSGSendVol: */
	if (volume >= 0x10) /* Did the level get pushed below silence level? (i.e. a > 0Fh) */
		volume = 0x0F;  /* If so, fix it! */
	/* Apply channel info (which PSG to set!). Bit 4 marks it as an
	 * attenuation level assignment (along with channel info just above) */
	psg_write(volume | TRK(VoiceControl) | 0x10); /* Write to PSG!! */
}

/* zsub_526 */
static void zPSGNoteOff(void)
{
	u8 value;

	if (TRK(PlaybackControl) & 4) /* Is "SFX override" bit set? */
		return;                   /* If so, quit! */
	/* Get "voice control" byte (loads upper bits which specify attenuation setting) */
	value = TRK(VoiceControl) | 0x1F; /* Attenuation Off */
	psg_write(value);
	if (fix.snd_song_cuts_sfx) {
		/* Without zInitMusicPlayback forcefully muting all channels, there's the
		 * risk of music accidentally playing noise because it can't detect if
		 * the PSG4/noise channel needs muting, on track initialisation.
		 * This bug can be heard be playing the End of Level music in CNZ, whose
		 * music uses the noise channel. S&K's driver contains a fix just like this. */
		if (value == 0xDF)   /* Are we stopping PSG3? */
			psg_write(0xFF); /* If so, stop noise channel while we're at it */
	}
}

/* zsub_414 */
static void zPSGUpdateTrack(void)
{
	u16 freq;

	if (--TRK(DurationTimeout) == 0) { /* decrement current duration timeout.. */
		TRK(PlaybackControl) &= ~0x10; /* Reset "do not attack next note" bit */
		if (zPSGDoNext())              /* Handle coordination flags, get next note and duration */
			return;
		zPSGDoNoteOn();                /* Actually key it (if allowed) */
		zPSGDoVolFX();                 /* This applies PSG volume as well as its special volume-based effects */
		if (!zDoModulation(&freq))     /* Update modulation (if modulation doesn't change, we do not return here) */
			return;
		zPSGUpdateFreq(freq);
		return;
	}

	/* .notegoing: */
	if (zNoteFillUpdate())             /* Applies "note fill" (time until cut-off); NOTE: Will not return here if "note fill" expires */
		return;
	zPSGUpdateVolFX();                 /* Update volume effects */
	if (!zDoModulation(&freq))         /* Update modulation (if modulation doesn't change, we do not return here) */
		return;
	zPSGUpdateFreq(freq);
}

/* zloc_5F4 */
static void zPSGSilenceAll(void)
{
	psg_write(0x9F); /* Stop channel 0 */
	psg_write(0xBF); /* Stop channel 1 */
	psg_write(0xDF); /* Stop channel 2 */
	psg_write(0xFF); /* Stop noise channel */
}

/* ---------------------------------------------------------------------------
 * Pausing
 * --------------------------------------------------------------------------- */

/* zsub_600 */
static void zPauseMusic(u8 flag)
{
	u16 saved_ix;

	if (!(flag & 0x80)) { /* If we are to unpause music, jump */
		if (ZR(zPaused) != 0) /* Are we paused already? */
			return;           /* If so, return */
		ZR(zPaused) = 0xFF;   /* Set paused flag */
		zFMSilenceAll();
		zPSGSilenceAll();
		return;
	}

	/* .unpause: */
	saved_ix = rIX;           /* Save ix (nothing uses this, beyond this point...) */
	VAR(StopMusic) = 0;       /* (ix+zVar.StopMusic): Clear pause/unpause flag */
	ZR(zPaused) = 0;          /* Clear paused flag */
	rIX = zSongDACFMStart;    /* ix = pointer to track RAM */
	zResumeTrack(MUSIC_DAC_FM_TRACK_COUNT); /* 1 DAC + 6 FM */

	bankswitch(SoundIndex);   /* Now for SFX */

	ZR(zDoSFXFlag) = 0xFF;    /* Set flag to say we are updating SFX */
	rIX = zSFX_FMStart;       /* ix = pointer to SFX track RAM */
	zResumeTrack(SFX_FM_TRACK_COUNT); /* 3 FM */
	/* None of this is necessary... */
	ZR(zDoSFXFlag) = 0;       /* Clear SFX updating flag */
	zBankSwitchToMusic();     /* Back to music (Pointless: music isn't updated until the next frame) */
	rIX = saved_ix;           /* Restore ix (nothing uses this, beyond this point...) */
}

/* zsub_64D */
static void zResumeTrack(u8 count)
{
	for (; count != 0; count--) {
		if ((TRK(PlaybackControl) & 0x80)     /* Is track playing? */
		    && !(TRK(PlaybackControl) & 4)) { /* Is SFX overriding track? */
			/* cfSetVoiceCont already does this:
			 * AMS/FMS/panning flags to the AMS/FMS/panning register */
			zWriteFMIorII((TRK(VoiceControl) & 3) + 0xB4, TRK(AMSFMSPan));
			cfSetVoiceCont(TRK(VoiceIndex)); /* Current track FM instrument */
		}
		/* .nexttrack: */
		rIX += zTrack_len; /* Advance to next track */
	}
}

/* ---------------------------------------------------------------------------
 * Sound requests
 * --------------------------------------------------------------------------- */

/* zsub_674 */
static void zCycleQueue(void)
{
	u16 slot;
	u8 prio, sound, new_prio, count;

	if (VAR(QueueToPlay) != 0x80) /* Check if a sound request was made zComRange+08h */
		return;                   /* If not, return */
	slot = zAbsVar + zVar_Queue0; /* Get address of next sound */
	prio = VAR(SFXPriorityVal); /* Get current SFX priority */

	for (count = 3; count != 0; count--) { /* 3, for Queue0, Queue1, and Queue2 */
		/* zInputLoop: */
		sound = ZR(slot);   /* Get sound to play */
		ZR(slot) = 0;       /* Clear it back to zero (we got it) */
		slot++;             /* hl = pointer to next queue item */
		if (sound < MusID__First) /* Is it before first music? */
			continue;             /* zQueueNext */
		if (sound >= CmdID__First || sound < SndID__First) {
			/* a special command, or music */
			VAR(QueueToPlay) = sound; /* zQueueItem: Put it as the next item to play */
			return;
		}
		new_prio = ZR(zSFXPriority + (u8)(sound - SndID__First)); /* Get SFX priority */
		if (new_prio >= prio) { /* Is the new SFX of a higher priority? */
			prio = new_prio;    /* Save new priority */
			VAR(QueueToPlay) = sound;   /* Queue the new SFX */
		}
		/* .nextinput: */
		if (prio & 0x80)            /* Is it negative (jumping sound)? */
			return;                     /* Return if so */
		VAR(SFXPriorityVal) = prio; /* Store the new priority */
		return;
	}
}

/* zsub_6B2 */
static void zPlaySoundByIndex(u8 index)
{
	if (index == 0) {              /* is it sound 00? */
		zClearTrackPlaybackMem();  /* if yes, jump to RESET EVERYTHING!! */
		return;
	}
	if (!(index & 0x80))
		return; /* return if it was (invalidates 00h-7Fh; maybe we don't want that someday?) */

	VAR(QueueToPlay) = 0x80;       /* Rewrite zComRange+8 flag so we know nothing new is coming in */
	if (index < MusID__End) {      /* is it music (less than index 20)? */
		zPlayMusic(index);         /* if yes, play it */
		return;
	}
	if (index < SndID__First)      /* is it not a sound effect? */
		return;
	if (index < SndID__End) {      /* is it a sound effect (less than index 71)? */
		zPlaySound_CheckRing(index); /* if yes, play it */
		return;
	}
	if (index < CmdID__First)      /* is it after the last regular sound but before the first special sound command? */
		return;
	if (index >= MusID_Pause)      /* is it sound 7E or 7F (pause all or resume all) */
		return;                    /* if yes, return (those get handled elsewhere) */
	/* Otherwise, this is a special command to the music engine...
	 * zloc_6D5: .commandjump: */
	switch (index - CmdID__First) {
	case 0: zStopSoundEffects(); break;  /* CmdPtr_StopSFX: sound test index 78 */
	case 1: zFadeOutMusic(); break;      /* CmdPtr_FadeOut: 79 */
	case 2: zPlaySegaSound(); break;     /* CmdPtr_SegaSound: 7A */
	case 3: zSpeedUpMusic(); break;      /* CmdPtr_SpeedUp: 7B */
	case 4: zSlowDownMusic(); break;     /* CmdPtr_SlowDown: 7C */
	case 5: zStopSoundAndMusic(); break; /* CmdPtr_Stop: 7D */
	}
}

/* zloc_6EF */
static void zPlaySegaSound(void)
{
	if (fix.snd_sega_panning) {
		/* reset panning (don't want Sega sound playing on only one speaker) */
		zWriteFMII(0xB6, 0xC0); /* default Panning / AMS / FMS settings (only stereo L/R enabled) */
	}

	zWriteFMI(0x2B, 0x80);      /* Command to enable DAC */

	bankswitch(Snd_Sega);       /* We want the Sega sound */

	sega.hl = 0x8000 + (Snd_Sega & 0x7FFF); /* zmake68kPtr(Snd_Sega) */
	sega.de = Snd_Sega_size / 2;
	/* ld a,2Ah; ld (zYM2612_A0),a: DAC data register.
	 * The loop writes a byte every 76 cycles plus 13 for each further
	 * count of its "djnz $" (.loop_counter, read from the driver's code). */
	sega.cycles = 76 + 13 * (ZR(zPlaySegaSound_loop + 7) - 1);
	sega.second = false;
	sega.clock = 0;
	sega.active = true; /* the loop runs as sound is played, see zPlaySegaSound_Run */
}

/* zPlaySegaSound's .stop, and the rest of the interrupt that called it */
static void zPlaySegaSound_Stop(void)
{
	sega.active = false;
	zBankSwitchToMusic();
	zWriteFMI(0x2B, VAR(DACEnabled)); /* DAC enable/disable register: DAC status */
	zVInt_AfterPlaySound();
}

/* zloc_73D */
static void zPlayMusic(u8 index)
{
	u16 track, song, header, voices;
	u8 count, metadata, divider, value, i;
	bool uncompressed;

	if (!fix.snd_song_cuts_sfx) {
		/* This is a workaround for a bug, where playing a new song will
		 * distort any SFX that were already playing */
		zStopSoundEffects(); /* Stop all sounds before starting BGM */
	}
	ZR(zCurSong) = index;          /* Get current BGM */
	if (index != MusID_ExtraLife)  /* If NOT 1-up sound... */
		goto bgmnot1up;            /* ...skip over the following code */
	/* The following code disables all sound (technically for duration of 1-up) */
	if (ZR(zAbsVar + zVar_1upPlaying) != 0) /* Check if 1-up sound is already playing */
		goto zBGMLoad;             /* If it is, then just reload it! Otherwise, the track would play over and over again... */
	track = zTracksSongStart;      /* Starting at beginning of all tracks... */
	for (count = MUSIC_TRACK_COUNT; count != 0; count--) { /* All 10 (DAC, 6FM, 3PSG) tracks */
		TRKAT(track, PlaybackControl) &= ~4; /* Clear "SFX is overriding" bit (no SFX are allowed!) */
		track += zTrack_len;
	}
	track = zTracksSFXStart;       /* points to start of SFX track memory */
	for (count = SFX_TRACK_COUNT; count != 0; count--) { /* 6 SFX tracks total (3FM, 3PSG) */
		TRKAT(track, PlaybackControl) &= ~0x80; /* Clear "is playing" bit!  (No SFX allowed!) */
		track += zTrack_len;
	}

	if (fix.snd_extra_life_priority) {
		/* This was in Sonic 1's driver, but this driver foolishly removed it. */
		VAR(SFXPriorityVal) = 0; /* Clears SFX priority */
	}

	/* This performs a "massive" backup of all of the current track positions
	 * for restoration after 1-up BGM completes */
	memmove(&ZR(zTracksSaveStart), &ZR(zAbsVar), zTracksSaveEnd - zTracksSaveStart);

	ZR(zAbsVar + zVar_1upPlaying) = 0x80; /* Set 1-up song playing flag */

	if (!fix.snd_extra_life_priority) {
		/* This is done in the wrong place: it should have been done before
		 * the variables are backed-up. Because of this, SFXPriorityVal will
		 * be set back to a non-zero value when the 1-up jingle is over,
		 * preventing lower-priority sounds from being able to play until a
		 * high-priority sound is played. */
		VAR(SFXPriorityVal) = 0; /* Clears SFX priority */
	}
	goto zBGMLoad; /* Now load 1-up BGM */

bgmnot1up: /* zloc_784 */
	ZR(zAbsVar + zVar_1upPlaying) = 0; /* clear 1-up is playing flag (it isn't) */
	VAR(FadeInCounter) = 0;   /* clear fade-in frame count */
	VAR(FadeOutCounter) = 0;  /* clear fade-out frame count */

zBGMLoad: /* zloc_78E */
	zInitMusicPlayback();
	index = ZR(zCurSong) - MusID__First; /* Make it a zero-based entry ... */
	VAR(TempoTurbo) = ZR(zSpedUpTempoTable + index); /* provides an alternate tempo for speed up mode */
	metadata = ZR(zMasterPlaylist + index); /* Get "fixed" index */
	VAR(MusicBankNumber) = metadata & 0x80; /* Store this (use to enable alternate bank) */
	/* FFh if bit 6 of the entry is clear (allow PAL double-update), zero
	 * otherwise (do not allow PAL double-update) */
	VAR(IsPalFlag) = (metadata & 0x40) ? 0 : 0xFF;
	/* bit 5 set: uncompressed song */
	uncompressed = (metadata & 0x20) != 0;
	header = zROMWindow + (metadata & 0x1F) * 2; /* offset into music table */
	zBankSwitchToMusic();          /* Bank switch to start of music in ROM! */
	song = zread16(header);        /* Getting offset within bank to music -> de */

	/* If we bypass the Saxman decompressor, the Z80 engine starts
	 * with the assumption that we're already decompressed with 'de' pointing
	 * at the decompressed data (which just so happens to be the ROM window) */
	if (!uncompressed) {
		/* This begins a call to the Saxman decompressor: */
		zSaxmanDec(song);
		song = zMusicData; /* Saxman compressed songs start at zMusicData (1380h) */
	}

	/* .nodecomp:
	 * Begin common track init code (the song's header is at 'ix') */
	voices = zread16(song);              /* Get voice table pointer */
	zwrite16(zAbsVar + zVar_VoiceTblPtr, voices); /* Set master copy of this value in local memory */
	value = zread(song + 5);             /* Get main tempo value */
	VAR(TempoMod) = value;               /* Store it at (zComRange+12h) */
	if (VAR(SpeedUpFlag) != 0)           /* Get found speed shoe flag (zComRange+14h) (preloaded before this) */
		value = VAR(TempoTurbo);         /* Put the corresponding speed shoe tempo for song */
	/* .nospeedshoes: */
	VAR(CurrentTempo) = value;           /* Current tempo for TempoWait */
	VAR(TempoTimeout) = value;           /* Tempo accumulator for TempoWait */
	ZR(zPALUpdTick) = 5;                 /* reset PAL update tick to 5 (update immediately) */
	header = song + 6;                   /* +06h (to DAC pointer) */
	count = zread(song + 2);             /* Get number of FM+DAC channels this BGM has */
	if (count != 0) {                    /* If zero, then don't init any */
		u16 init = zFMDACInitBytes;
		track = zTracksSongStart;        /* 'iy' points to start of track memory */
		divider = zread(song + 4);       /* Get tempo divider -> 'c' */

		do { /* .bgm_fmloadloop: */
			/* Enabling the 'track at rest' bit was a workaround for a bug
			 * that is no longer necessary (see zUpdateMusic) */
			TRKAT(track, PlaybackControl) = fix.snd_first_note_delay ? 0x80 : 0x82;
			if (!fix.snd_song_cuts_sfx) {
				/* The bugfix in zInitMusicPlayback does this, already */
				TRKAT(track, VoiceControl) = ZR(init++); /* Store this byte to "voice control" byte */
			}
			TRKAT(track, TempoDivider) = divider;         /* Store timing divisor from header for this track */
			TRKAT(track, StackPointer) = zTrack_GoSubStack; /* set "gosub" (coord flag F8h) stack init value */
			TRKAT(track, AMSFMSPan) = 0xC0;               /* default Panning / AMS / FMS settings (only stereo L/R enabled) */
			TRKAT(track, DurationTimeout) = 1;            /* set current duration timeout to 1 (should expire next update, play first note, etc.) */
			/* copy track address, default key offset, default volume */
			for (i = 0; i < 4; i++)
				ZR(track + zTrack_DataPointerLow + i) = zread(header++);
			track += zTrack_len; /* offset to next track! */
		} while (--count != 0);

		/* End of FM+DAC track init loop */
		if (zread(song + 2) == 7) {  /* Does it equal 7?  (6 FM channels) */
			value = 0;               /* Clear 'a' */
			divider = 0;             /* c = 0 */
		} else {
			/* .silencefm6:
			 * Silence FM Channel 6 specifically if it's not in use */
			/* A later call to zFMNoteOff does this, already */
			zWriteFMI(0x28, 6);      /* Key on/off FM register: FM channel 6, all operators off */
			if (!fix.snd_song_cuts_sfx) {
				/* The added zFMSilenceChannel does this, already.
				 * Set all TL values to silence! */
				u8 reg = 0x42;       /* Starting at FM Channel 6 Operator 1 Total Level register */
				for (i = 4; i != 0; i--) { /* Write to all four FM Channel 6 operators */
					zWriteFMII(reg, 0xFF); /* Silence value */
					reg += 4;        /* Next operator */
				}
			}

			/* Panning isn't normally set until zSetVoice.
			 * This is a problem for the DAC track since it never uses zSetVoice
			 * (or at least it shouldn't), so we reset the panning here. */
			zWriteFMII(0xB6, 0xC0);  /* default Panning / AMS / FMS settings (only stereo L/R enabled) */
			value = 0x80;            /* FM Channel 6 is NOT in use (will enable DAC) */
			divider = value;         /* Set this as value to be used in FM register write coming up... */
		}

		/* zloc_87E: .writesilence: */
		VAR(DACEnabled) = value;     /* Note whether FM Channel 6 is in use (enables DAC if not) */
		zWriteFMI(0x2B, divider);    /* Set DAC Enable appropriately */
	}

	/* End of DAC/FM init, begin PSG init
	 * zloc_884: zInitBGMPSG: */
	count = zread(song + 3);             /* Get number of PSG tracks */
	if (count != 0) {                    /* If zero, skip this part! */
		u16 init = zPSGInitBytes;
		track = zSongPSG1;               /* 'iy' points to start of PSG track memory (7 prior tracks were DAC and 6 FM) */
		divider = zread(song + 4);       /* Get tempo divider -> 'c' */

		do { /* .bgm_psgloadloop: */
			TRKAT(track, PlaybackControl) = fix.snd_first_note_delay ? 0x80 : 0x82;
			if (!fix.snd_song_cuts_sfx)
				TRKAT(track, VoiceControl) = ZR(init++); /* Store this byte to "voice control" byte */
			TRKAT(track, TempoDivider) = divider;         /* Store timing divisor from header for this track */
			TRKAT(track, StackPointer) = zTrack_GoSubStack; /* "gosub" stack init value */
			TRKAT(track, DurationTimeout) = 1;            /* set current duration timeout to 1 */
			/* copy track address, default key offset, default volume */
			for (i = 0; i < 4; i++)
				ZR(track + zTrack_DataPointerLow + i) = zread(header++);
			header++;                                     /* Get default PSG tone */
			TRKAT(track, VoiceIndex) = zread(header++);   /* This byte is usually the same as the prior, unused */
			track += zTrack_len;                          /* offset to next track! */
		} while (--count != 0);
	}

	/* End of PSG tracks init, begin SFX tracks init
	 * zloc_8D0: zInitSFX: */
	rIX = zTracksSFXStart; /* 'ix' points to start of SFX track memory */
	for (count = SFX_TRACK_COUNT; count != 0; count--) { /* 6 SFX tracks total (3FM, 3PSG) */
		/* zloc_8D9: zInitSFXLoop: */
		if (TRK(PlaybackControl) & 0x80) { /* Is this track currently playing? */
			u8 channel = TRK(VoiceControl); /* Get "voice control" byte... */
			if (channel & 0x80)             /* If this is a PSG track */
				channel = (channel >> 4) & 0x0F; /* for PSG, just shift it down by 4 and we have its index! */
			else
				channel = (u8)((channel - 2) * 2); /* ... multiply by 2 (preparing to index starting from FM 3 only) */
			/* zloc_8F6: .trackstore: address of corresponding MUSIC track
			 * (the track that this SFX track would normally play over) */
			track = music_track_for(channel);
			if (fix.snd_song_cuts_sfx)
				ZR(track) |= 4;  /* Set the "SFX override" bit */
			else
				ZR(track) &= ~4; /* Clear the "SFX override" bit (Why??? According to S1's driver, this should be a 'set') */
		}
		/* zloc_8FB: zSFXFinishSetup: */
		rIX += zTrack_len; /* Next track.. */
	}
	/* End of SFX tracks init... */

	rIX = zSongFMStart; /* 'ix' points to first FM music track */
	for (count = MUSIC_FM_TRACK_COUNT; count != 0; count--) { /* For all 6 of those... */
		/* .fmnoteoffloop: */
		if (fix.snd_song_cuts_sfx) {
			/* zFMNoteOff isn't enough to silence the entire channel:
			 * For added measure, we set Total Level and Release Rate, too. */
			if (!(TRK(PlaybackControl) & 4)) { /* Is bit 2 (SFX overriding) set? */
				/* zFMSilenceChannel: zSetMaxRelRate: */
				u8 reg = (TRK(VoiceControl) & 3) + 0x80; /* Add register 80, set D1L to minimum and RR to maximum... */
				for (i = 4; i != 0; i--) {              /* ... for all operators on this track's channel */
					zWriteFMIorII(reg, 0xFF);
					reg += 4;
				}
				reg = (TRK(VoiceControl) & 3) + 0x40;   /* Set total level... */
				for (i = 4; i != 0; i--) {
					zWriteFMIorII(reg, 0x7F);           /* ... to minimum envelope amplitude... */
					reg += 4;
				}
				zFMNoteOff();
			}
		} else {
			zFMNoteOff(); /* Send Key Off */
		}
		rIX += zTrack_len; /* Next track */
	}

	for (count = MUSIC_PSG_TRACK_COUNT; count != 0; count--) { /* For all 3 PSG tracks... */
		/* .psgnoteoffloop: */
		zPSGNoteOff();     /* Send Note Off */
		rIX += zTrack_len; /* Next track */
	}
}

/* zloc_975 */
static void zPlaySound(u8 sound)
{
	u16 pointer, entry, voices, track, music;
	u8 divider, channels, is_psg, channel;

	bankswitch(SoundIndex); /* Switch to SFX banks */

	/* 'hl' points to beginning of SFX bank in ROM window; now hl points
	 * to a pointer in the SoundIndex list */
	entry = 0x8000 + (SoundIndex & 0x7FFF) + (u8)((sound - SndID__First) * 2);
	pointer = zread16(entry);  /* now hl points to a sound's data */
	voices = zread16(pointer); /* 'de' points to custom voice table (if any; otherwise is 0000h) */
	pointer += 2;
	divider = zread(pointer++);  /* Timing divisor -> 'c' */
	channels = zread(pointer++); /* Total channels used -> 'b' */

	do { /* zloc_99F: .sfx_loadloop: */
		is_psg = 0;          /* (will end up being NO CUSTOM VOICE TABLE!) */
		entry = pointer;     /* Save current position within sound */

		/* Track sound def (if 80h set, it's PSG, otherwise it's FM) -- note
		 * this also tells what channel it's on (80, A0, C0 for PSG, FM
		 * channel assignments otherwise) */
		channel = zread(pointer + 1);
		if (channel & 0x80) {
			/* .sfxinitpsg: This is a PSG track! */
			is_psg = channel;
			if (channel == 0xC0) {          /* Is this PSG3? */
				psg_write(channel | 0x1F);  /* Set silence on PSG! */
				psg_write((channel | 0x1F) ^ 0x20);
			}
			/* .getindex: */
			channel = (channel >> 4) & 0x0F; /* For PSG, just shift it down by 4 and we have its index! */
		} else {
			channel = (u8)((channel - 2) * 2); /* Subtract 2 from this value; multiply it by 2 */
		}

		/* zloc_9CA: .sfxinitfm: zloc_9CF: .bgm_to_override: */
		music = music_track_for(channel); /* 'hl' is now start of corresponding music track */
		ZR(music) |= 4;                   /* Set "SFX is overriding this track!" bit */
		/* zloc_9D9: .bgm_to_sfx: */
		track = table_entry(zSFXTrackOffs, channel);
		rIX = ZR(track) | (ZR(track + 1) << 8); /* 'ix' is now start of corresponding SFX track */

		/* Now we're going to clear this SFX track... */
		memset(&ZR(rIX), 0, zTrack_len);
		pointer = entry;
		TRK(PlaybackControl) = zread(pointer++); /* write playback control byte */
		TRK(VoiceControl) = zread(pointer++);    /* write voice control byte (sets whether is PSG or what) */
		TRK(TempoDivider) = divider;             /* Set timing divisor of SFX track */
		TRK(DurationTimeout) = 1;                /* Current duration timeout to 1 (will expire immediately and thus update) */
		TRK(StackPointer) = zTrack_GoSubStack;   /* Reset track "gosub" stack */
		TRK(DataPointerLow) = zread(pointer++);  /* track position low byte */
		TRK(DataPointerHigh) = zread(pointer++); /* track position high byte */
		TRK(Transpose) = zread(pointer++);       /* key offset */

		/* If spindash active, the following block updates its frequency specially: */
		if (ZR(zSpindashActiveFlag) != 0)        /* If spindash not last sound played, skip this */
			TRK(Transpose) += ZR(zSpindashExtraFrequencyIndex); /* Add spindash key offset! */

		/* .notspindash: */
		TRK(Volume) = zread(pointer++);          /* channel volume */

		/* zloc_A1D: .is_psg: */
		if (is_psg == 0) {
			/* Do some more FM-related initialisation */
			TRK(AMSFMSPan) = 0xC0; /* Default panning / AMS / FMS settings (just L/R Stereo enabled) */
			/* zloc_A26: .voiceptr: custom voice table address (possibly still 0000h) */
			TRK(VoicePtrLow) = (u8)voices;
			TRK(VoicePtrHigh) = voices >> 8;
		}
		/* .sfxpsginitdone: */
	} while (--channels != 0); /* If more to go, loop! */

	zBankSwitchToMusic(); /* Otherwise, prepare to do music... */
}

/* zloc_920 */
static void zPlaySound_CheckRing(u8 sound)
{
	u8 value;

	if ((ZR(zAbsVar + zVar_1upPlaying) | VAR(FadeInFlag)) != 0) {
		/* If either is set, SFX cannot be played!!
		 * zloc_KillSFXPrio: zKillSFXPrio: */
		VAR(SFXPriorityVal) = 0; /* Reset SFX priority */
		return;
	}
	ZR(zSpindashActiveFlag) = 0;     /* Clear spindash sound flag */
	if (sound == SndID_Ring) {       /* is this the ring sound? */
		/* This is the ring sound... */
		value = ZR(zRingSpeaker);    /* 0 plays left, FFh plays right */
		if (value == 0)
			sound = SndID_RingLeft;  /* do something different (probably speaker change)... */
		/* .ringchange: */
		ZR(zRingSpeaker) = ~value;   /* Store new ring speaker value (other side) */
		zPlaySound(sound);           /* now play the play the ring sound */
		return;
	}

	/* zloc_942: zPlaySound_CheckGloop: */
	if (sound == SndID_Gloop) {      /* Is this the bloop/gloop noise? */
		value = ~ZR(zGloopFlag);
		ZR(zGloopFlag) = value;
		if (value == 0)
			return;                  /* Sometimes don't play it */
		zPlaySound(sound);           /* Now play the gloop sound */
		return;
	}

	/* zloc_953: zPlaySound_CheckSpindash: */
	if (sound == SndID_SpindashRev) { /* is this the spindash rev sound playing? */
		if (ZR(zSpindashPlayingCounter) != 0)
			value = ZR(zSpindashExtraFrequencyIndex); /* if the spindash sound is already playing */
		else
			value = 0xFF;            /* reset the extra frequency (becomes 0 on the next line) */
		/* .incfreq: */
		value++;                     /* increase the frequency */
		if (value < 0x0C)
			ZR(zSpindashExtraFrequencyIndex) = value;
		/* .maxfreq: */
		ZR(zSpindashPlayingCounter) = 0x3C;
		ZR(zSpindashActiveFlag) = 0xFF;
	}

	zPlaySound(sound);
}

/* zsub_A3C */
static void zStopSoundEffects(void)
{
	u8 count, channel;
	u16 saved_ix;

	VAR(SFXPriorityVal) = 0; /* Reset SFX priority */
	rIX = zTracksSFXStart;   /* 'ix' points to start of SFX track memory */
	for (count = SFX_TRACK_COUNT; count != 0; count--) { /* All 6 SFX tracks... */
		/* zloc_A46: .trackloop: */
		if (!(TRK(PlaybackControl) & 0x80)) /* Check if this track was playing */
			goto nexttrack;
		TRK(PlaybackControl) &= ~0x80;      /* You're not playing anymore! */
		TRK(PlaybackControl) &= ~0x10;      /* Not not attacking, either */
		channel = TRK(VoiceControl);        /* Get "voice control" byte */
		saved_ix = rIX;
		if (channel & 0x80) {
			/* zloc_A89: .trackpsg: */
			zPSGNoteOff();                  /* PSG Note off */
			/* 'ix' points to corresponding Music PSG track */
			rIX = music_track_for((channel >> 4) & 0x0F);
			TRK(PlaybackControl) &= ~4;     /* Tell this track it is is no longer overridden by SFX! */
			TRK(PlaybackControl) |= 2;      /* Set track to rest */
			if (TRK(VoiceControl) == 0xE0)  /* Is this a PSG 3 noise (not tone) track? */
				psg_write(TRK(PSGNoise));   /* Write it to PSG */
		} else {
			zFMNoteOff();                   /* FM key off */
			/* Determine proper corresponding music track (starting on
			 * FM3, so subtract 2 from channel assignment) */
			rIX = music_track_for((u8)((channel - 2) * 2));
			if (TRK(PlaybackControl) & 4) { /* Was this music track is overridden by an SFX track? */
				TRK(PlaybackControl) &= ~4; /* Otherwise, tell it is is no longer! */
				TRK(PlaybackControl) |= 2;  /* Set track to rest */
				zSetVoiceMusic(TRK(VoiceIndex)); /* Reset FM voice */
			}
		}
		rIX = saved_ix;
nexttrack:  /* zloc_AB6: */
		rIX += zTrack_len; /* Got to next track */
	}
}

/* zloc_ABF */
static void zFadeOutMusic(void)
{
	VAR(FadeOutDelay) = 3;              /* Set delay ticker to 3 */
	VAR(FadeOutCounter) = 0x28;         /* Set total frames to decrease volume over */
	ZR(zSongDAC_PlaybackControl) = 0;   /* Stop DAC track (can't fade it) */
	VAR(SpeedUpFlag) = 0;               /* No speed shoe tempo? */
}

/* zsub_AD1 */
static void zUpdateFadeout(void)
{
	u16 saved_ix;
	u8 count;

	if (VAR(FadeOutDelay) != 0) {   /* Get current tick count before next volume decrease */
		VAR(FadeOutDelay)--;        /* Just decrement it */
		return;
	}

	/* .continuefade: */
	if (--VAR(FadeOutCounter) == 0) { /* Otherwise, decrement fadeout! */
		zClearTrackPlaybackMem();     /* If it hits zero, clear everything! */
		return;
	}
	VAR(FadeOutDelay) = 3;          /* Otherwise, reload tick count with 3 */
	saved_ix = rIX;
	rIX = zSongFMStart;             /* 'ix' points to first FM music track */
	for (count = MUSIC_FM_TRACK_COUNT; count != 0; count--) { /* 6 FM tracks to follow... */
		/* zloc_AED: .fmloop: */
		if (TRK(PlaybackControl) & 0x80) {     /* Is this track playing? */
			if (++TRK(Volume) & 0x80)          /* Increment channel volume (remember -- higher is quieter!) */
				TRK(PlaybackControl) &= ~0x80; /* Otherwise, stop playing this track */
			else
				zSetChanVol();                 /* We need to update volume */
		}
		/* zloc_B04: .nextfm: */
		rIX += zTrack_len;
	}

	for (count = MUSIC_PSG_TRACK_COUNT; count != 0; count--) { /* 3 PSG tracks to follow... */
		/* zloc_B0D: .psgloop: */
		if (TRK(PlaybackControl) & 0x80) {     /* Is this track playing? */
			TRK(Volume)++;                     /* increment channel volume (remember -- higher is quieter!) */
			if (TRK(Volume) > 0x10) {          /* Don't let volume go over 0Fh on PSG tracks! */
				TRK(PlaybackControl) &= ~0x80; /* Otherwise, stop playing this track */
			} else if (fix.snd_fade_ignores_envelopes) {
				if (TRK(VoiceIndex) == 0)      /* Is this track using volume envelope 0 (no envelope)? */
					zPSGUpdateVol(TRK(Volume)); /* If so, update volume (this code is only run on envelope 1+, so we need to do it here for envelope 0) */
			} else {
				/* DANGER! This code ignores volume envelopes, breaking fade on envelope-using tracks.
				 * (It's also a part of the envelope-processing code, so calling it here is redundant)
				 * This is only useful for envelope 0 (no envelope). */
				zPSGUpdateVol(TRK(Volume)); /* Update volume (ignores current envelope!!!) */
			}
		}
		/* zloc_B2C: .nextpsg: */
		rIX += zTrack_len;
	}
	rIX = saved_ix;
}

/* zsub_B36 */
static void zFMSilenceAll(void)
{
	u8 count, reg;

	for (count = 3; count != 0; count--) { /* Three key on/off per part */
		zWriteFMI(0x28, count - 1);         /* Write key off for part I */
		zWriteFMI(0x28, (count - 1) | 4);   /* Set part II select; write key off for part II */
	}

	reg = 0x30;                            /* Starting at FM register 30h... */
	for (count = 0x60; count != 0; count--) { /* ...up to register 90h */
		zWriteFMI(reg, 0xFF);              /* ...on part I */
		zWriteFMII(reg, 0xFF);             /* ...and part II */
		reg++;                             /* Next register! */
	}
}

/* zloc_B4E */
static void zStopSoundAndMusic(void)
{
	VAR(StopMusic) = 0;
	zClearTrackPlaybackMem();
}

/* zsub_B52 */
static void zClearTrackPlaybackMem(void)
{
	/* This totally wipes out the track memory and resets playback hardware */
	zWriteFMI(0x2B, 0x80);   /* DAC Enable register: Enable DAC */
	VAR(DACEnabled) = 0x80;  /* Store that to DAC Enabled byte */
	zWriteFMI(0x27, 0);      /* Channel 3 special settings: All clear */
	/* This performs a full clear across all track/playback memory */
	memset(&ZR(zAbsVar), 0, zTracksSFXEnd - zAbsVar); /* 695 bytes of clearing! */
	VAR(QueueToPlay) = 0x80; /* Nothing is queued */
	zFMSilenceAll();         /* Silence FM */
	zPSGSilenceAll();        /* Silence PSG */
}

/* zsub_B78 */
static void zInitMusicPlayback(void)
{
	/* This function saves some of the queue/flag items and
	 * otherwise resets all music-related playback memory and
	 * silences the hardware.  Used prior to playing a new song.
	 * Very similar to zClearTrackPlaybackMem except that it is
	 * specific to the music tracks... */
	u8 prio = VAR(SFXPriorityVal);
	u8 extra_life = ZR(zAbsVar + zVar_1upPlaying); /* 1-up playing flag */
	u8 speed_up = VAR(SpeedUpFlag);   /* Speed shoe flag */
	u8 fade_in = VAR(FadeInCounter);  /* Fade in frames */
	u8 queue0 = VAR(Queue0);
	u8 queue1 = VAR(Queue1);
	u8 queue2 = VAR(Queue2);
	u8 count;

	/* The following clears all playback memory and non-SFX tracks */
	memset(&ZR(zAbsVar), 0, zTracksSongEnd - zAbsVar);
	/* Restore those queue/flags: */
	VAR(Queue0) = queue0;
	VAR(Queue1) = queue1;
	if (fix.snd_queue2_dropped) {
		/* Queue2 isn't backed up! This was a bug in Sonic 1's driver as well. */
		VAR(Queue2) = queue2;
	}
	VAR(SpeedUpFlag) = speed_up;
	VAR(FadeInCounter) = fade_in;
	VAR(SFXPriorityVal) = prio;
	ZR(zAbsVar + zVar_1upPlaying) = extra_life;
	VAR(QueueToPlay) = 0x80;

	if (fix.snd_song_cuts_sfx) {
		/* If a music file's header doesn't define each and every channel, they
		 * won't be silenced by zSFXFinishSetup, because their tracks aren't properly
		 * initialised. This can cause hanging notes. So, we'll set them up
		 * properly here. (zFMDACInitBytes continues into zPSGInitBytes.) */
		for (count = 0; count < MUSIC_TRACK_COUNT; count++) /* Loop for all channels */
			ZR(zTracksSongStart + count * zTrack_len + zTrack_VoiceControl) = ZR(zFMDACInitBytes + count);
		return;
	}
	/* This silences all channels, even those being used by SFX!
	 * zSFXFinishSetup does the same thing, only better (it doesn't affect SFX channels) */
	zFMSilenceAll();
	zPSGSilenceAll();
}

/* zloc_BBE
 * increases the tempo of the music */
static void zSpeedUpMusic(void)
{
	if (ZR(zAbsVar + zVar_1upPlaying) == 0) {
		/* zSetTempo: */
		VAR(CurrentTempo) = VAR(TempoTurbo); /* Store new tempo value */
		VAR(SpeedUpFlag) = 0x80;
	} else {
		/* zloc_BE0: zSetTempo_1up: */
		ZR(zSaveVar_CurrentTempo) = VAR(TempoTurbo);
		ZR(zSaveVar_SpeedUpFlag) = 0x80;
	}
}

/* zloc_BCB
 * returns the music tempo to normal */
static void zSlowDownMusic(void)
{
	if (ZR(zAbsVar + zVar_1upPlaying) == 0) {
		VAR(CurrentTempo) = VAR(TempoMod); /* Store new tempo value */
		VAR(SpeedUpFlag) = 0;
	} else {
		ZR(zSaveVar_CurrentTempo) = VAR(TempoMod);
		ZR(zSaveVar_SpeedUpFlag) = 0;
	}
}

/* zsub_BE8 */
static void zUpdateFadeIn(void)
{
	u16 saved_ix;
	u8 count;

	if (VAR(FadeInDelay) != 0) {   /* Get current tick count before next volume increase */
		VAR(FadeInDelay)--;        /* Just decrement it */
		return;
	}

	/* .continuefade: */
	if (VAR(FadeInCounter) == 0) {         /* Get current fade out frame count */
		ZR(zSongDAC_PlaybackControl) &= 0xFB; /* Clear "SFX is overriding" bit */
		VAR(FadeInFlag) = 0;               /* Done fading-in, SFX can play now */
		return;
	}

	/* .fadenotdone: */
	VAR(FadeInCounter)--;          /* Otherwise, we decrement fadein! */
	VAR(FadeInDelay) = 2;          /* Otherwise, reload tick count with 2 (little faster than fadeout) */
	saved_ix = rIX;
	rIX = zSongFMStart;            /* 'ix' points to first FM music track */
	for (count = MUSIC_FM_TRACK_COUNT; count != 0; count--) { /* 6 FM tracks to follow... */
		if (TRK(PlaybackControl) & 0x80) { /* Is this track playing? */
			TRK(Volume)--;         /* Decrement channel volume (remember -- lower is louder!) */
			zSetChanVol();         /* We need to update volume */
		}
		rIX += zTrack_len;
	}

	for (count = MUSIC_PSG_TRACK_COUNT; count != 0; count--) { /* 3 PSG tracks to follow... */
		if (TRK(PlaybackControl) & 0x80) { /* Is this track playing? */
			TRK(Volume)--;         /* Decrement channel volume (remember -- lower is louder!) */
			if (fix.snd_fade_ignores_envelopes) {
				if (TRK(VoiceIndex) == 0) /* Is this track using volume envelope 0 (no envelope)? */
					zPSGUpdateVol(TRK(Volume));
			} else {
				/* DANGER! This code ignores volume envelopes, breaking fade on envelope-using tracks. */
				zPSGUpdateVol(TRK(Volume)); /* Update volume (ignores current envelope!!!) */
			}
		}
		rIX += zTrack_len;
	}
	rIX = saved_ix;
}

/* zsub_C46 */
static void zFMNoteOn(void)
{
	if (TRK(PlaybackControl) & 6) /* If either bit 1 ("track in rest") and 2 ("SFX overriding this track"), quit! */
		return;
	zWriteFMI(0x28, TRK(VoiceControl) | 0xF0); /* KEY ON: Turn on ALL operators */
}

/* zsub_C56 */
static void zFMNoteOff(void)
{
	if (TRK(PlaybackControl) & 0x14) /* Are bits 4 (no attack) or 2 (SFX overriding) set? */
		return;                      /* If they are, return */
	/* Format of key on/off:
	 * 4321 .ccc
	 * Where 4321 are the bits for which operator,
	 * and ccc is which channel (0-2 for channels 1-3, 4-6 for channels 4-6 WATCH BIT GAP)
	 * (note this particular register is ALWAYS sent to part I) */
	zWriteFMI(0x28, TRK(VoiceControl));
}

/* zsub_C63:
 * Performs a bank switch to where the music for the current track is at
 * (there are two possible bank locations for music) */
static void zBankSwitchToMusic(void)
{
	if (VAR(MusicBankNumber) == 0)
		bankswitch(MusicPoint1);
	else
		bankswitch(MusicPoint2); /* zSwitchToBank2: */
}

/* ---------------------------------------------------------------------------
 * Voices and volume
 * --------------------------------------------------------------------------- */

/* zloc_EBB
 * Sets up modulation for this track; expects 'hl' to point to modulation
 * configuration info... Returns 'hl' after it. */
static u16 zSetModulation(u16 setting)
{
	TRK(ModulationWait) = zread(setting++);  /* Wait for ww period of time before modulation starts */
	TRK(ModulationSpeed) = zread(setting++); /* Modulation Speed */
	TRK(ModulationDelta) = zread(setting++); /* Modulation change per Mod. Step */
	TRK(ModulationSteps) = zread(setting++) >> 1; /* divide number of steps by 2 */
	if (TRK(PlaybackControl) & 0x10)         /* Is bit 4 "do not attack next note" (10h) set? */
		return setting;                      /* If so, quit! */
	TRK(ModulationValLow) = 0;               /* Clear modulation value low byte */
	TRK(ModulationValHigh) = 0;              /* Clear modulation value high byte */
	return setting;
}

/* zsub_E12 */
static void cfSetVoiceCont(u8 voice)
{
	if (ZR(zDoSFXFlag) == 0) { /* 0 = updating music, anything else means updating SFX (use custom voice table) */
		zSetVoiceMusic(voice);
		return;
	}
	zSetVoice(voice, TRK(VoicePtrLow) | (TRK(VoicePtrHigh) << 8)); /* custom voice table */
}

/* zsub_E21 */
static void zSetVoiceMusic(u8 voice)
{
	/* Set 'hl' to normal voice table pointer */
	zSetVoice(voice, ZR(zAbsVar + zVar_VoiceTblPtr) | (ZR(zAbsVar + zVar_VoiceTblPtr + 1) << 8));
}

/* zloc_E24
 * This does the actual setting of the FM registers for the specific voice
 * 'a' is the voice index to set
 * 'hl' is set to the address of the voice table pointer (can be substituted, probably mainly for SFX) */
static void zSetVoice(u8 voice, u16 table)
{
	u16 data;
	u8 feedback, reg, tl_reg, mask, count;

	/* The following is a crazy block designed to 'multiply' our target voice
	 * value by 25... Where a single voice is 25 bytes long. (The doubling is
	 * done in 8 bits, so voices from 80h on wrap.) */
	data = table + (u16)((u8)(voice * 2) * 12) + voice;

	/* Sets up a value for future total level setting... */
	feedback = zread(data++);            /* Get feedback/algorithm */
	reg = (TRK(VoiceControl) & 3) + 0xB0; /* appropriate feedback/algorithm register */
	zWriteFMIorII(reg, feedback);        /* Write new value to appropriate part */

	/* detune/coarse freq, all channels */
	reg -= 0x80;                         /* Detune/coarse frequency of operator 1 register */
	for (count = 4; count != 0; count--) { /* Do next 4 bytes (operator 1, 2, 3, and 4) */
		zWriteFMIorII(reg, zread(data++)); /* Write this detune/coarse freq */
		reg += 4;                        /* Next detune/coarse freq register */
	}

	tl_reg = reg;  /* Saving 'a' for much later... will be restored when time to "Total Level" */

	/* other regs up to just before "total level", all channels */
	reg += 0x10;   /* We're at 40h+, now at 50h+ (RS/AR of operator 1 register) */
	for (count = 0x10; count != 0; count--) { /* Perform 16 writes (basically goes through RS/AR, AM/D1R, D2R, D1L) */
		zWriteFMIorII(reg, zread(data++));
		reg += 4;  /* Next register */
	}

	/* Now going to set "stereo output control and LFO sensitivity" */
	reg += 0x24;   /* Sets to reg B4h+ (stereo output control and LFO sensitivity) */
	zWriteFMIorII(reg, TRK(AMSFMSPan)); /* Panning / AMS / FMS settings from track */
	TRK(TLPtrLow) = (u8)data;           /* Save current position (TL bytes begin) */
	TRK(TLPtrHigh) = data >> 8;         /* ...for updating volume correctly later later */

	/* zloc_E65: .a_backup: Only keeping the "algorithm" part of it */
	mask = ZR(table_entry(zVolTLMaskTbl, feedback & 7)); /* Get this zVolTLMaskTbl value by algorithm */
	TRK(VolTLMask) = mask;
	zSetFMTLs(tl_reg, TRK(Volume), mask, data);
}

/* zSetFMTLs:
 * Set "total levels" (general volume control) */
static void zSetFMTLs(u8 reg, u8 volume, u8 mask, u16 levels)
{
	u8 count, level;

	for (count = 4; count != 0; count--) { /* Loop 4 times (for each total level register on this channel) */
		level = zread(levels++);   /* Get next TL byte -> c */
		if (mask & 1) {
			/* Otherwise, apply channel volume to TL here
			 * It's not appropriate to alter ALL TL values, only
			 * the ones which are "slots" (output operators) */
			if (fix.snd_fm_volume_overflow) {
				/* Prevent attenuation overflow (volume underflow) */
				unsigned sum = volume + (level | 0x80);
				level = sum > 0xFF ? 0xFF : (u8)sum;
			} else {
				level += volume;   /* Add it to the TL value */
			}
		}
		mask >>= 1;                /* zVolTLMaskTbl value is rotated right */
		/* .write: */
		zWriteFMIorII(reg, level); /* Write TL value */
		reg += 4;                  /* Next TL reg... */
	}
}

/* zsub_E8A */
static void zSetChanVol(void)
{
	if (TRK(VoiceControl) & 0x80)   /* Is this a PSG track? */
		return;                     /* If so, quit! */
	if (TRK(PlaybackControl) & 4)   /* If playback control byte "SFX is overriding this track" bit set... */
		return;                     /* ...then quit! */
	if (TRK(Volume) & 0x80)         /* If bit 7 (80h) is set... */
		return;                     /* ...then quit! */
	/* zVolTLMaskTbl value from last voice setting (marks which specific TL
	 * operators need updating); where TL bytes begin (set during last voice setting) */
	zSetFMTLs((TRK(VoiceControl) & 3) + 0x40, TRK(Volume), TRK(VolTLMask),
	          TRK(TLPtrLow) | (TRK(TLPtrHigh) << 8));
}

/* ---------------------------------------------------------------------------
 * Coordination flags
 * --------------------------------------------------------------------------- */

/* zloc_D35
 * Fade-in to previous song (needed on DAC channel, Sonic 1 & 2) */
static void cfFadeInToPrevious(void)
{
	u8 fade, count;

	/* This performs a "massive" restoration of all of the current
	 * track positions as they were prior to 1-up BGM */
	memmove(&ZR(zAbsVar), &ZR(zTracksSaveStart), zTracksSaveEnd - zTracksSaveStart);

	zBankSwitchToMusic();
	ZR(zSongDAC_PlaybackControl) |= 4; /* Set "SFX is overriding" on it (not normal, but will work for this purpose) */
	fade = 0x28 - VAR(FadeInCounter);  /* a = 28h - c (don't overlap fade-ins?) */
	rIX = zSongFMStart;                /* 'ix' points to first FM music track */
	for (count = MUSIC_FM_TRACK_COUNT; count != 0; count--) { /* 6 FM tracks to follow... */
		if (TRK(PlaybackControl) & 0x80) {   /* Is this track playing? */
			TRK(PlaybackControl) |= 2;       /* Mark track at rest */
			TRK(Volume) += fade;             /* Apply current fade value */
			/* This bit is always cleared (see zPlayMusic) */
			if (!(TRK(PlaybackControl) & 4)) /* Is track being overridden by SFX? */
				zSetVoiceMusic(TRK(VoiceIndex)); /* Update voice (and set volume) */
		}
		rIX += zTrack_len;
	}

	for (count = MUSIC_PSG_TRACK_COUNT; count != 0; count--) { /* 3 PSG tracks to follow... */
		if (TRK(PlaybackControl) & 0x80) { /* Is this track playing? */
			TRK(PlaybackControl) |= 2;     /* Set track at rest */
			zPSGNoteOff();                 /* Shut off PSG */
			TRK(Volume) += fade;           /* Apply current fade value */
			if (fix.snd_extra_life_noise) {
				/* Restore PSG noise type */
				if (TRK(VoiceControl) == 0xE0)  /* Is this the noise channel? */
					psg_write(TRK(PSGNoise));   /* Restore Noise setting */
			}
		}
		rIX += zTrack_len;
	}

	VAR(FadeInFlag) = 0x80;            /* Stop any SFX during fade-in */
	VAR(FadeInCounter) = 0x28;         /* Fade in for 28h frames */
	ZR(zAbsVar + zVar_1upPlaying) = 0; /* Set to zero; 1-up ain't playin' no more */
	zWriteFMI(0x2B, VAR(DACEnabled));  /* Tell hardware his DAC ain't enabled yet either */
	/* pop bc x3: These screw with the return address to make sure DAC
	 * doesn't run any further; but we update DAC regardless */
	skip_to_UpdateDAC = true;
}

/* zloc_EE4
 * (via Saxman's doc): stop the track. Always ends the track update. */
static void cfStopTrack(void)
{
	u8 channel;
	u16 saved_ix;

	TRK(PlaybackControl) &= ~0x80; /* currently playing (not anymore) */
	TRK(PlaybackControl) &= ~0x10; /* do not attack */
	if (TRK(VoiceControl) & 0x80) {
		zPSGNoteOff();             /* zStopPSGTrack: */
	} else {
		if (VAR(DACUpdating) & 0x80) /* Is DAC updating?  (FF if so) */
			return;                /* If DAC is updating, go here (we're in a DAC track): zDACStopTrack */
		zFMNoteOff();              /* Otherwise, stop this FM track */
	}

	/* zStoppedChannel: General stop track continues here... */
	if (!(ZR(zDoSFXFlag) & 0x80))  /* Check if we're an SFX track */
		return;                    /* if not, jump: zStopMusicTrack */
	VAR(SFXPriorityVal) = 0;       /* Reset SFX priority */
	channel = TRK(VoiceControl);   /* Load "voice control" byte */
	saved_ix = rIX;
	if (!(channel & 0x80)) {
		/* This is an FM SFX track that's trying to stop.
		 * zloc_F1D: .fmtrackoffs: 'ix' points to corresponding Music FM track */
		rIX = music_track_for((u8)((channel - 2) * 2));
		if (TRK(PlaybackControl) & 4) { /* If "SFX is overriding this track" is not set, skip (nothing to restore) */
			zBankSwitchToMusic();       /* Bank switch back to music track */
			TRK(PlaybackControl) &= ~4; /* Clear SFX is overriding this track from playback control */
			TRK(PlaybackControl) |= 2;  /* Set track as resting bit */
			zSetVoiceMusic(TRK(VoiceIndex)); /* And set it! (takes care of volume too) */
			bankswitch(SoundIndex);
		}
		/* zNoVoiceUpdate: */
		rIX = saved_ix;
		return;
	}

	/* zStopPSGSFXTrack:
	 * zloc_F5A: .psgtrackoffs: 'ix' points to corresponding Music PSG track */
	rIX = music_track_for((channel >> 4) & 0x0F);
	TRK(PlaybackControl) &= ~4;    /* Clear SFX is overriding this track from playback control */
	TRK(PlaybackControl) |= 2;     /* Set track as resting bit */
	if (TRK(VoiceControl) == 0xE0) /* Is this a PSG 3 noise (not tone) track? */
		psg_write(TRK(PSGNoise));  /* Write it to PSG */
	rIX = saved_ix;
}

/* zloc_C89
 * Handles the coordination flag `flag`; 'hl' (rHL) points after it. Returns
 * true when the original throws away its return addresses, so that the
 * track update does not go on. */
static bool zCoordFlag(u8 flag)
{
	u8 value = zread(rHL++); /* the flag's first parameter (or the next byte) */
	u16 address;

	/* zloc_C92: coordflagLookup: This is the lookup for Coordination flag routines */
	switch (flag) {
	case 0xE0: /* zloc_CFC: cfPanningAMSFMS
	            * Panning, AMS, FMS: Bit 7 - Left channel status, Bit 6 - Right
	            * channel Status, Bit 5-3 - AMS, Bit 2 - 0, Bit 1-0 - FMS.
	            * Note that the AMS and FMS bits are saved; this command was only
	            * meant to change the panning of a given channel. */
		if (TRK(VoiceControl) & 0x80) /* Is this a PSG track? */
			break;                    /* If so, quit! */
		if (!fix.snd_override_panning) {
			/* This check is in the wrong place.
			 * If this flag is triggered by a music track while it's being overridden
			 * by an SFX, it will use the old panning when the SFX ends.
			 * This is because zTrack.AMSFMSPan doesn't get updated. */
			if (TRK(PlaybackControl) & 4) /* If "SFX overriding" bit set... */
				break;
		}
		TRK(AMSFMSPan) = (TRK(AMSFMSPan) & 0x37) | value; /* retains AMS and FMS bits; OR'd with new settings */
		if (fix.snd_override_panning) {
			/* The check should only stop hardware access, like this. */
			if (TRK(PlaybackControl) & 4)
				break;
		}
		/* Add register B4, stereo output control and LFO sensitivity */
		zWriteFMIorII((TRK(VoiceControl) & 3) + 0xB4, TRK(AMSFMSPan));
		break;

	case 0xE1: /* zloc_D1A: cfDetune
	            * More or less a pitch bend; this is applied to the frequency as a signed value */
		TRK(Detune) = value;
		break;

	case 0xE2: /* zloc_D1E: cfSetCommunication
	            * Set otherwise unused communication byte to parameter */
		VAR(Communication) = value;
		break;

	case 0xE3: /* zloc_D22: cfJumpReturn: Return (Sonic 1 & 2) */
		address = rIX + TRK(StackPointer);     /* latest item on "gosub" stack */
		rHL = ZR(address) | (ZR(address + 1) << 8); /* hl = address from "gosub" stack */
		TRK(StackPointer) += 2;                /* add 2 to "gosub" stack offset (pop) */
		break;

	case 0xE4: /* cfFadeInToPrevious */
		rHL--; /* (this one takes no parameter, but does not return to the track) */
		cfFadeInToPrevious();
		return true;

	case 0xE5: /* zloc_DB7: cfSetTempoDivider: Change tempo divider to xx */
		TRK(TempoDivider) = value; /* Set tempo divider on this track only */
		break;

	case 0xE6: /* zloc_DBB: cfChangeFMVolume: Change channel volume BY xx; xx is signed */
		TRK(Volume) += value; /* Add to current volume */
		zSetChanVol();        /* Immediately set this new volume */
		break;

	case 0xE7: /* zloc_DC4: cfPreventAttack: prevent next note from attacking */
		TRK(PlaybackControl) |= 0x10; /* do not attack next note */
		rHL--;                        /* Takes no argument, so just put it back */
		break;

	case 0xE8: /* zloc_DCA: cfNoteFill: set note fill amount to xx */
		TRK(NoteFillTimeout) = value; /* Note fill value (modifiable) */
		TRK(NoteFillMaster) = value;  /* Note fill value (master copy, rewrites +0Fh when necessary) */
		break;

	case 0xE9: /* zloc_DD1: cfChangeTransposition: add xx to channel key */
		TRK(Transpose) += value;
		break;

	case 0xEA: /* zloc_DD8: cfSetTempo: set music tempo to xx */
		VAR(CurrentTempo) = value;
		break;

	case 0xEB: { /* zloc_DDC: cfSetTempoMod: Change tempo modifier to xx for ALL channels */
		u16 track = zTracksSongStart;
		u8 count;
		for (count = MUSIC_TRACK_COUNT; count != 0; count--) { /* All 10 tracks */
			/* Sets the timing divisor for ALL tracks; this can result in total half-speed, quarter-speed, etc. */
			TRKAT(track, TempoDivider) = value;
			track += zTrack_len;
		}
		break;
	}

	case 0xEC: /* zloc_DF9: cfChangePSGVolume
	            * Alters a channel's volume by xx. This is only meant to be used by PSG channels. */
		TRK(Volume) += value;
		break;

	case 0xED: /* zlocret_E00: cfClearPush
	            * Unused command EDh. This used to be Sonic 1's cfClearPush. The whole Push SFX feature
	            * was retained when the driver was ported to Z80, but eventually removed in Beta 5.
	            * This broken code is all that's left of it. */
		if (!fix.snd_flag_ed_skips_byte)
			break; /* Dangerous!  It doesn't put back the byte read, meaning one gets skipped! */
		/* fall through */
	case 0xEE: /* zloc_E01: cfStopSpecialFM4
	            * Unused command EEh. This used to be Sonic 1's cfStopSpecialFM4.
	            * But the Special SFX function hasn't been ported... */
		rHL--; /* Put back byte; does nothing */
		break;

	case 0xEF: /* zloc_E03: cfSetVoice: set voice selection to xx */
		TRK(VoiceIndex) = value;      /* Set current voice */
		if (TRK(PlaybackControl) & 4) /* If "SFX is overriding this track" bit set... */
			break;                    /* ...return! */
		cfSetVoiceCont(value);        /* Set the new voice! */
		break;

	case 0xF0: /* zloc_EB0: cfModulation
	            * F0wwxxyyzz - modulation: ww - Wait for this period of time before modulation starts,
	            * xx - Modulation speed, yy - Modulation change per mod. step,
	            * zz - Number of steps in modulation */
		TRK(PlaybackControl) |= 8;    /* modulation on */
		rHL--;                        /* Move 'hl' back one... */
		TRK(ModulationPtrLow) = (u8)rHL; /* Back up modulation setting address */
		TRK(ModulationPtrHigh) = rHL >> 8;
		rHL = zSetModulation(rHL);
		break;

	case 0xF1: /* zloc_EDE: cfEnableModulation: Turn on modulation */
		rHL--;
		TRK(PlaybackControl) |= 8;    /* modulation on */
		break;

	case 0xF2: /* cfStopTrack */
		rHL--;
		cfStopTrack();
		return true;

	case 0xF3: /* zloc_F78: cfSetPSGNoise: Change current PSG noise to xx (For noise channel, E0-E7) */
		TRK(VoiceControl) = 0xE0;     /* This is a PSG noise track now! */
		TRK(PSGNoise) = value;        /* Save PSG noise setting for restoration if SFX overrides it */
		if (TRK(PlaybackControl) & 4) /* If SFX is currently overriding it, don't actually set it! */
			break;
		psg_write(value);             /* Otherwise, please do */
		break;

	case 0xF4: /* zloc_F88: cfDisableModulation: Turn off modulation */
		rHL--;                        /* No parameters used, must back up a byte */
		TRK(PlaybackControl) &= ~8;   /* Clear "modulation on" bit setting */
		break;

	case 0xF5: /* zloc_F8E: cfSetPSGTone: Change current PSG tone to xx */
		TRK(VoiceIndex) = value;
		break;

	case 0xF6: /* zloc_F92: cfJumpTo: jump to position yyyy */
		rHL = value | (zread(rHL) << 8);
		break;

	case 0xF7: { /* zloc_F95: cfRepeatAtPos: $F7xxyyzzzz - repeat section of music
	              * xx - loop index, yy - number of times to repeat (including the
	              * initial encounter), zzzz - position to loop back to */
		u8 repeats = zread(rHL++);    /* Get next byte (number of repeats) -> 'c' */
		u16 counter = rIX + (u8)(value + zTrack_LoopCounters); /* track memory offset for this loop */
		if (ZR(counter) == 0)         /* If not zero, then skip next step (i.e. we're currently looping) */
			ZR(counter) = repeats;    /* Otherwise, set it to the new number of repeats */
		/* .loopexists: */
		if (--ZR(counter) == 0) {     /* One less loop */
			/* .noloop: If you get here, the loop terminated; just bypass the loop jump address */
			rHL += 2;
			break;
		}
		rHL = zread(rHL) | (zread(rHL + 1) << 8); /* jump address */
		/* Note then that this loop command only works AFTER the section you mean to loop */
		break;
	}

	case 0xF8: { /* zloc_FB3: cfJumpToGosub
	              * jump to position yyyy (keep previous position in memory for returning) */
		u8 high;
		TRK(StackPointer) -= 2;       /* Move back by two (we need to store a new return address) */
		high = zread(rHL++);          /* Get high byte of jump position -> 'b' */
		address = rIX + TRK(StackPointer); /* hl = ix + stack_offset */
		ZR(address) = (u8)rHL;        /* Store current address low byte (just after jump) into stack */
		ZR(address + 1) = rHL >> 8;   /* Store current address high byte (just after jump) into stack */
		rHL = value | (high << 8);    /* current location is where you wanted to jump to */
		break;
	}

	case 0xF9: /* zloc_FCC: cfOpF9
	            * Leftover from Sonic 1: was used in Spring Yard Zone's music. */
		zWriteFMI(0x88, 0x0F);        /* D1L/RR of Operator 3: (max RR, 1TL) */
		zWriteFMI(0x8C, 0x0F);        /* D1L/RR of Operator 4 */
		rHL--;                        /* Doesn't take an arg, so put back one byte */
		break;

	default:
		/* FAh-FFh: the original jumps past the end of its table. */
		not_yet("sound driver: coordination flag $FA-$FF");
		break;
	}
	return false;
}

/* ---------------------------------------------------------------------------
 * zsub_1271: zSaxmanDec
 * Decompresses the song at 'hl' (in the music bank) to zMusicData.
 * --------------------------------------------------------------------------- */
static u16 sax_source;    /* zGetNextByte's self-modified address */
static u16 sax_remaining; /* zDecEndOrGetByte's self-modified count */

/* zsub_12E8: This is an ugly countdown to zero implemented in repeatedly
 * modifying code!! It starts at the full length of the song +1 (so it can
 * decrement) and waits until 'hl' decrements to zero. Returns -1 when the
 * song has ended (the original then exits the decompressor). */
static int zDecEndOrGetByte(void)
{
	if (--sax_remaining == 0)
		return -1;              /* zDecEnd: */
	return zread(sax_source++); /* zGetNextByte: */
}

static void zSaxmanDec(u16 source)
{
	u8 descriptor = 0, mask = 0; /* shadow 'c' and 'b' */
	u16 relative = 0;            /* shadow 'de': relative pointer only, does not point to output Z80_RAM */
	u16 out = zMusicData;
	u16 size = zread(source) | (zread(source + 1) << 8); /* bc = (hl) i.e. "size of song" */
	int byte, high;

	sax_source = source + 2;
	sax_remaining = size + 1;    /* set to length of song, +1 */

	for (;;) {
		/* zloc_1288: zSaxmanReadLoop: */
		descriptor >>= 1;        /* c >> 1 (active control byte) */
		mask >>= 1;              /* b >> 1 (just a mask that lets us know when we need to reload) */
		if (!(mask & 1)) {       /* if it's set, we still have bits left in 'c', so continue */
			/* If you get here, we're out of bits in 'c'! */
			if ((byte = zDecEndOrGetByte()) < 0)
				return;
			descriptor = byte;
			mask = 0xFF;         /* b = FFh (8 new bits in 'c') */
		}
		/* .skip_fetching_descriptor: */
		if (descriptor & 1) {
			/* If you get here, there's a non-compressed byte */
			if ((byte = zDecEndOrGetByte()) < 0)
				return;
			ZR(out++) = byte;    /* store it directly to the target memory address */
			relative++;          /* Also increase shadow-side 'de' */
			continue;
		}

		/* .is_dictionary_reference: */
		{
			u16 ofs, previous;
			u8 count;
			if ((byte = zDecEndOrGetByte()) < 0)  /* low byte of target address */
				return;
			if ((high = zDecEndOrGetByte()) < 0)  /* high byte of target address + count */
				return;
			count = (high & 0x0F) + 3;            /* minimum 3 bytes are to be read in this mode */
			ofs = ((((high >> 4) & 0x0F) << 8) | byte) + 0x12; /* bc += 12h */
			ofs &= 0x0FFF;
			previous = relative;                  /* relative pointer, prior to all bytes read */
			relative += count;                    /* effectively, de += a */
			if (previous < ofs) {              /* hl -= bc; if result positive, jump ahead */
				/* .fill_zero_loop: fill in zeroes that many times */
				for (; count != 0; count--)
					ZR(out++) = 0;
				continue;
			}
			/* .is_not_zero_fill: point at beginning of decompression point,
			 * move ahead however many bytes */
			ofs += zMusicData;
			for (; count != 0; count--)           /* ldir */
				ZR(out++) = ZR(ofs++);
		}
	}
}

/* ---------------------------------------------------------------------------
 * The interface (sound_chip.h)
 * --------------------------------------------------------------------------- */

/*
 * s2.asm: SoundDriverLoad and DecompressSoundDriver (68000 code), then the
 * Z80's entry point. The driver's program and tables are unpacked into Z80
 * RAM exactly as the original does it, because the translated driver still
 * reads its tables (and the instruction bytes it modifies) from there.
 */
void sound_driver_reset(void)
{
	u32 source = Snd_Driver;  /* a6 */
	/* d7: patched (by build.lua) after compression since the exact size
	 * can't be known beforehand */
	u16 remaining = (rom[movewZ80CompSize + 2] << 8) | rom[movewZ80CompSize + 3];
	u16 descriptor = 0;       /* d6 */
	u16 out = 0;              /* a5 */
	u16 done = 0;             /* d5: number of bytes decompressed so far */

/* SaxDec_GetByte: exits the decompressor when the count runs out */
#define SAXDEC_GETBYTE(dest) do { \
		(dest) = rom[source++ & (ROM_SIZE - 1)]; \
		if (--remaining == 0) \
			goto done_decompressing; \
	} while (0)

	for (;;) {
		u8 byte;
		/* loc_EC062: SaxDec_Loop: */
		descriptor >>= 1;              /* Next descriptor bit */
		if (!(descriptor & 0x100)) {   /* Check if we've run out of bits */
			SAXDEC_GETBYTE(byte);
			descriptor = byte | 0xFF00; /* These set bits will disappear from the high byte as the register is shifted */
		}
		if (descriptor & 1) {
			/* SaxDec_ReadUncompressed: */
			SAXDEC_GETBYTE(byte);
			z80ram[out++ & 0x1FFF] = byte;
			done++;
			continue;
		}

		/* loc_EC086: SaxDec_ReadCompressed: */
		{
			u8 low, high;
			u16 ofs, length; /* d4, d3+1 */
			SAXDEC_GETBYTE(low);
			SAXDEC_GETBYTE(high);
			length = (high & 0x0F) + 3;
			ofs = ((low + ((high & 0xF0) << 4)) + 0x12) & 0x0FFF; /* offset into the current $1000-byte window */
			ofs += done & 0xF000;
			done += length;
			if ((u16)(done - length) < ofs) {
				if (ofs < 0x1000) {
					/* SaxDec_IsSequenceOfZeroes: */
					for (; length != 0; length--)
						z80ram[out++ & 0x1FFF] = 0;
					continue;
				}
				ofs -= 0x1000;
			}
			/* loc_EC0CC: SaxDec_IsDictionaryReference: */
			for (; length != 0; length--)
				z80ram[out++ & 0x1FFF] = z80ram[ofs++ & 0x1FFF];
		}
	}
done_decompressing:
#undef SAXDEC_GETBYTE

	/* check video mode; set if PAL */
	z80ram[zPalModeByte] = (hw_version & 0x40) ? 0xFF : 0;

	/* The Z80 starts: zEntryPoint: di; ld sp,zStack; jp zStartDAC */
	rIX = 0;
	rHL = 0;
	rom_bank = 0;
	memset(&sega, 0, sizeof sega);
	dac_on = false;
	dac_level = 0x80;
	running = true;
	zStartDAC();
}

/* The Z80's vertical interrupt, once a frame. */
void sound_driver_frame(void)
{
	u32 seen = samples_since_frame;

	samples_since_frame = 0;
	if (!running)
		return;
	if (sega.active) {
		/* The driver is inside zPlaySegaSound, which keeps interrupts
		 * disabled: this frame's interrupt is lost. */
		if (seen == 0) {
			for (u32 i = 0; i < SOUND_RATE / 60 && sega.active; i++)
				zPlaySegaSound_Run();
		}
		return;
	}
	zVInt();
}

void sound_driver_trace(bool on)
{
	trace_requests = on;
}

/*
 * The Mega Drive's two sound chips: the YM2612 FM synthesiser and the
 * SN76489 PSG (the copy inside the VDP), mixed to stereo at SOUND_RATE.
 *
 * This is not translated from the disassembly: on the console these are
 * hardware. It is written for this port from the chips' documented
 * behaviour. Both chips run at their own sample rates and the result is
 * averaged down to the output rate.
 *
 * YM2612: six channels of four operators. Each operator is a sine wave
 * whose phase can be pushed around by other operators (that is the "FM"),
 * with its own envelope. The chip produces one sample of every channel
 * each 144 master clock cycles (about 53267 Hz).
 */
#include <math.h>
#include <string.h>

#include "sound_chip.h"

#define MASTER_CLOCK 7670453.0           /* NTSC 68000/YM2612 clock */
#define FM_RATE      (MASTER_CLOCK / 144.0)
#define PSG_CLOCK    3579545.0
#define PSG_RATE     (PSG_CLOCK / 16.0)

/* ===========================================================================
 * YM2612
 * =========================================================================== */

/* Operators are stored in register order. The chip's registers list the
 * operators of a channel as 1, 3, 2, 4. */
enum { OP1 = 0, OP3 = 1, OP2 = 2, OP4 = 3 };

enum { EG_ATTACK, EG_DECAY, EG_SUSTAIN, EG_RELEASE };

#define ATT_MAX 0x3FF /* envelope attenuation is 10 bits; this is silence */

struct Operator {
	/* registers */
	u8 detune;        /* 3 bits */
	u8 multiple;      /* 4 bits */
	u8 total_level;   /* 7 bits */
	u8 key_scale;     /* 2 bits */
	u8 attack_rate;   /* 5 bits */
	u8 am_enable;
	u8 decay_rate;    /* 5 bits */
	u8 sustain_rate;  /* 5 bits */
	u8 sustain_level; /* 4 bits */
	u8 release_rate;  /* 4 bits */
	u8 ssg;           /* 4 bits: SSG-EG */
	/* state */
	u32 phase;        /* 20 bits; the top 10 index the sine */
	int attenuation;  /* 0 (loud) .. ATT_MAX */
	u8 state;
	u8 key;
	u8 ssg_inverted;  /* SSG-EG: the envelope is currently upside down */
};

struct Channel {
	struct Operator op[4];
	u16 fnum;         /* 11 bits */
	u8 block;         /* 3 bits */
	u8 fnum_latch;    /* written to $A4, taken when $A0 is written */
	u8 algorithm;
	u8 feedback;
	u8 pan_left, pan_right;
	u8 ams, pms;
	int op1_out[2];   /* operator 1's last two outputs, for feedback */
	int mem;          /* the one-sample delay inside some algorithms */
};

static struct {
	struct Channel channel[6];
	/* channel 3's separate frequencies for operators 1-3 in special mode,
	 * indexed as the registers are: $A8/$A9/$AA */
	u16 ch3_fnum[3];
	u8 ch3_block[3];
	u8 ch3_latch[3];
	u8 ch3_mode;      /* register $27 bits 6-7 */
	u8 lfo_enable, lfo_frequency;
	u8 lfo_counter;   /* 7 bits */
	u16 lfo_divider;
	u16 eg_counter;   /* 12 bits, never 0 */
	u8 eg_divider;    /* the envelopes advance every third sample */
	u8 dac_enable;    /* register $2B bit 7 */
	u8 dac_data;      /* register $2A */
} ym;

static u16 logsin_table[256]; /* -log2(sin) of a quarter wave, 4.8 fixed point */
static u16 exp_table[256];    /* 2^-x for the fraction of the above */
static bool tables_ready;

/* Detune: a small amount added to or taken from the phase step, depending
 * on the key code (the octave and the top of the frequency number). */
static const u8 detune_table[4][32] = {
	{ 0 },
	{ 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2,
	  2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8, 8, 8, 8 },
	{ 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5,
	  5, 6, 6, 7, 8, 8, 9, 10, 11, 12, 13, 14, 16, 16, 16, 16 },
	{ 2, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7,
	  8, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 20, 22, 22, 22, 22 },
};

/* How much the envelope moves at each of its 8 sub-steps, for every rate. */
static const u8 eg_increment[19][8] = {
	{ 0, 1, 0, 1, 0, 1, 0, 1 }, { 0, 1, 0, 1, 1, 1, 0, 1 },
	{ 0, 1, 1, 1, 0, 1, 1, 1 }, { 0, 1, 1, 1, 1, 1, 1, 1 },
	{ 1, 1, 1, 1, 1, 1, 1, 1 }, { 1, 1, 1, 2, 1, 1, 1, 2 },
	{ 1, 2, 1, 2, 1, 2, 1, 2 }, { 1, 2, 2, 2, 1, 2, 2, 2 },
	{ 2, 2, 2, 2, 2, 2, 2, 2 }, { 2, 2, 2, 4, 2, 2, 2, 4 },
	{ 2, 4, 2, 4, 2, 4, 2, 4 }, { 2, 4, 4, 4, 2, 4, 4, 4 },
	{ 4, 4, 4, 4, 4, 4, 4, 4 }, { 4, 4, 4, 8, 4, 4, 4, 8 },
	{ 4, 8, 4, 8, 4, 8, 4, 8 }, { 4, 8, 8, 8, 4, 8, 8, 8 },
	{ 8, 8, 8, 8, 8, 8, 8, 8 }, { 16, 16, 16, 16, 16, 16, 16, 16 },
	{ 0, 0, 0, 0, 0, 0, 0, 0 },
};

/* Samples per step of the LFO's 128-step cycle, for each LFO frequency. */
static const u8 lfo_period[8] = { 108, 77, 71, 67, 62, 44, 8, 5 };
static const u8 lfo_am_shift[4] = { 8, 3, 1, 0 };

/* Vibrato: which bits of the frequency number are added to it, by depth
 * (PMS) and by position in the quarter cycle. 7 means "nothing". */
static const u8 lfo_pm_shift1[8][8] = {
	{ 7, 7, 7, 7, 7, 7, 7, 7 }, { 7, 7, 7, 7, 7, 7, 7, 7 },
	{ 7, 7, 7, 7, 7, 7, 1, 1 }, { 7, 7, 7, 7, 1, 1, 1, 1 },
	{ 7, 7, 7, 1, 1, 1, 1, 0 }, { 7, 7, 1, 1, 0, 0, 0, 0 },
	{ 7, 7, 1, 1, 0, 0, 0, 0 }, { 7, 7, 1, 1, 0, 0, 0, 0 },
};
static const u8 lfo_pm_shift2[8][8] = {
	{ 7, 7, 7, 7, 7, 7, 7, 7 }, { 7, 7, 7, 7, 2, 2, 2, 2 },
	{ 7, 7, 7, 2, 2, 2, 7, 7 }, { 7, 7, 2, 2, 7, 7, 2, 2 },
	{ 7, 7, 2, 7, 7, 7, 2, 7 }, { 7, 7, 7, 2, 7, 7, 2, 1 },
	{ 7, 7, 7, 2, 7, 7, 2, 1 }, { 7, 7, 7, 2, 7, 7, 2, 1 },
};

static void build_tables(void)
{
	const double pi = 3.14159265358979323846;
	for (int i = 0; i < 256; i++) {
		logsin_table[i] = (u16)floor(-log(sin((2 * i + 1) * pi / 1024.0)) / log(2.0) * 256.0 + 0.5);
		exp_table[i] = (u16)((((int)floor((pow(2.0, (255 - i) / 256.0) - 1.0) * 1024.0 + 0.5)) | 0x400) << 2);
	}
	tables_ready = true;
}

/* ---- frequency ---------------------------------------------------------- */

/* The key code: the octave and two bits derived from the frequency number.
 * It scales detune and envelope rates. */
static int key_code(int fnum, int block)
{
	int f11 = (fnum >> 10) & 1, f10 = (fnum >> 9) & 1, f9 = (fnum >> 8) & 1, f8 = (fnum >> 7) & 1;
	int n3 = (f11 & (f10 | f9 | f8)) | ((f11 ^ 1) & f10 & f9 & f8);
	return (block << 2) | (f11 << 1) | n3;
}

/* The frequency number and octave an operator plays at. */
static void operator_pitch(int channel_number, int slot, int *fnum, int *block)
{
	const struct Channel *channel = &ym.channel[channel_number];
	if (channel_number == 2 && (ym.ch3_mode & 0xC0) && slot != OP4) {
		/* $A9 belongs to operator 1, $AA to operator 2, $A8 to operator 3 */
		int index = slot == OP1 ? 1 : slot == OP2 ? 2 : 0;
		*fnum = ym.ch3_fnum[index];
		*block = ym.ch3_block[index];
	} else {
		*fnum = channel->fnum;
		*block = channel->block;
	}
}

static u32 phase_step(const struct Channel *channel, const struct Operator *op, int fnum, int block)
{
	int kc = key_code(fnum, block);
	u32 f = (u32)fnum << 1; /* 12 bits, so vibrato has half steps */

	if (channel->pms) {
		int lfo = ym.lfo_counter >> 2; /* 5 bits */
		int quarter = lfo & 0x0F;
		if (quarter & 0x08)
			quarter ^= 0x0F;
		u32 top = f >> 5; /* the top 7 bits of the frequency number */
		u32 change = (top >> lfo_pm_shift1[channel->pms][quarter])
		           + (top >> lfo_pm_shift2[channel->pms][quarter]);
		if (channel->pms > 5)
			change <<= channel->pms - 5;
		change >>= 2;
		if (lfo & 0x10)
			f -= change;
		else
			f += change;
		f &= 0xFFF;
	}

	u32 step = (f << block) >> 2;
	u32 detune = detune_table[op->detune & 3][kc];
	if (op->detune & 4)
		step -= detune;
	else
		step += detune;
	step &= 0x1FFFF;
	if (op->multiple)
		step *= op->multiple;
	else
		step >>= 1;
	return step & 0xFFFFF;
}

/* ---- envelopes ---------------------------------------------------------- */

static int sustain_attenuation(const struct Operator *op)
{
	return op->sustain_level == 15 ? 0x3E0 : op->sustain_level << 5;
}

/* The rate (0-63) an envelope phase runs at: the register value, sped up
 * for high notes according to the key scale setting. */
static int scaled_rate(const struct Operator *op, int rate, int kc)
{
	if (rate == 0)
		return 0;
	rate = rate * 2 + (kc >> (3 - op->key_scale));
	return rate > 63 ? 63 : rate;
}

static int operator_key_code(int channel_number, int slot)
{
	int fnum, block;
	operator_pitch(channel_number, slot, &fnum, &block);
	return key_code(fnum, block);
}

static void start_attack(struct Operator *op, int kc)
{
	if (scaled_rate(op, op->attack_rate, kc) >= 62) {
		/* the two fastest attacks are instant */
		op->attenuation = 0;
		op->state = sustain_attenuation(op) == 0 ? EG_SUSTAIN : EG_DECAY;
	} else {
		op->state = EG_ATTACK;
	}
}

static void key_on(int channel_number, int slot)
{
	struct Operator *op = &ym.channel[channel_number].op[slot];
	if (op->key)
		return;
	op->key = 1;
	op->phase = 0;
	op->ssg_inverted = 0;
	start_attack(op, operator_key_code(channel_number, slot));
}

static void key_off(int channel_number, int slot)
{
	struct Operator *op = &ym.channel[channel_number].op[slot];
	if (!op->key)
		return;
	op->key = 0;
	if (op->ssg & 0x08) {
		/* SSG-EG: the release starts from the level that was being heard */
		if (op->ssg_inverted ^ ((op->ssg >> 2) & 1))
			op->attenuation = (0x200 - op->attenuation) & ATT_MAX;
		if (op->attenuation >= 0x200)
			op->attenuation = ATT_MAX;
		op->ssg_inverted = 0;
	}
	op->state = EG_RELEASE;
}

/* SSG-EG turns the envelope into a repeating or mirrored shape. It is
 * checked on every sample; the envelope proper runs every third. */
static void ssg_update(struct Operator *op, int kc)
{
	if (!(op->ssg & 0x08) || op->attenuation < 0x200 || op->state == EG_RELEASE)
		return;
	if (op->ssg & 0x01) {
		/* hold at the end */
		if (op->ssg & 0x02)
			op->ssg_inverted = 1;
		if (op->state != EG_ATTACK && !(op->ssg_inverted ^ ((op->ssg >> 2) & 1)))
			op->attenuation = ATT_MAX;
	} else {
		/* repeat */
		if (op->ssg & 0x02)
			op->ssg_inverted ^= 1;
		else
			op->phase = 0;
		if (op->state != EG_ATTACK)
			start_attack(op, kc);
	}
}

static void envelope_step(struct Operator *op, int kc)
{
	int rate;
	switch (op->state) {
	case EG_ATTACK:  rate = scaled_rate(op, op->attack_rate, kc); break;
	case EG_DECAY:   rate = scaled_rate(op, op->decay_rate, kc); break;
	case EG_SUSTAIN: rate = scaled_rate(op, op->sustain_rate, kc); break;
	default:         rate = scaled_rate(op, op->release_rate * 2 + 1, kc); break;
	}

	/* Slow rates only move on some counts of the global counter. */
	int shift = rate < 48 ? 11 - (rate >> 2) : 0;
	if (ym.eg_counter & ((1 << shift) - 1))
		return;
	int row;
	if (rate < 2)        row = 18;
	else if (rate < 48)  row = rate & 3;
	else if (rate < 60)  row = 4 + (rate - 48);
	else                 row = 16;
	int increment = eg_increment[row][(ym.eg_counter >> shift) & 7];

	bool ssg = (op->ssg & 0x08) != 0;
	switch (op->state) {
	case EG_ATTACK:
		if (rate < 62)
			op->attenuation += (~op->attenuation * increment) >> 4;
		if (op->attenuation <= 0) {
			op->attenuation = 0;
			op->state = sustain_attenuation(op) == 0 ? EG_SUSTAIN : EG_DECAY;
		}
		break;
	case EG_DECAY:
		if (ssg) {
			if (op->attenuation < 0x200)
				op->attenuation += 4 * increment;
		} else {
			op->attenuation += increment;
		}
		if (op->attenuation >= sustain_attenuation(op))
			op->state = EG_SUSTAIN;
		break;
	case EG_SUSTAIN:
		if (ssg) {
			if (op->attenuation < 0x200)
				op->attenuation += 4 * increment;
		} else {
			op->attenuation += increment;
		}
		break;
	default:
		if (ssg) {
			if (op->attenuation < 0x200)
				op->attenuation += 4 * increment;
			if (op->attenuation >= 0x200)
				op->attenuation = ATT_MAX;
		} else {
			op->attenuation += increment;
		}
		break;
	}
	if (op->attenuation > ATT_MAX)
		op->attenuation = ATT_MAX;
}

/* The attenuation that reaches the operator's output: envelope, total
 * level and tremolo together. */
static int output_attenuation(const struct Channel *channel, const struct Operator *op, int lfo_am)
{
	int level = op->attenuation;
	if ((op->ssg & 0x08) && op->state != EG_RELEASE && (op->ssg_inverted ^ ((op->ssg >> 2) & 1)))
		level = (0x200 - level) & ATT_MAX;
	level += op->total_level << 3;
	if (op->am_enable)
		level += lfo_am >> lfo_am_shift[channel->ams];
	return level > ATT_MAX ? ATT_MAX : level;
}

/* ---- one sample --------------------------------------------------------- */

/* One operator's output (14 bits, signed) for a 10-bit phase and an
 * attenuation. Everything is done in logarithms, as in the chip. */
static int operator_output(u32 phase, int attenuation)
{
	u32 index = phase & 0xFF;
	if (phase & 0x100)
		index ^= 0xFF;
	u32 level = logsin_table[index] + ((u32)attenuation << 2);
	u32 shift = level >> 8;
	int out = shift < 14 ? exp_table[level & 0xFF] >> shift : 0;
	return (phase & 0x200) ? -out : out;
}

static int channel_sample(int channel_number, int lfo_am)
{
	struct Channel *channel = &ym.channel[channel_number];
	int att[4];
	u32 phase[4];

	for (int slot = 0; slot < 4; slot++) {
		struct Operator *op = &channel->op[slot];
		int fnum, block;
		operator_pitch(channel_number, slot, &fnum, &block);
		att[slot] = output_attenuation(channel, op, lfo_am);
		phase[slot] = op->phase >> 10;
		op->phase = (op->phase + phase_step(channel, op, fnum, block)) & 0xFFFFF;
	}

	/* Operator 1 modulates itself with the average of its last two
	 * outputs, and what the others hear from it is one sample old. */
	int feedback = channel->op1_out[0] + channel->op1_out[1];
	int op1 = channel->op1_out[1];
	channel->op1_out[0] = channel->op1_out[1];
	channel->op1_out[1] = operator_output(
		phase[OP1] + (channel->feedback ? (u32)(feedback >> (10 - channel->feedback)) : 0), att[OP1]);

	/* The chip works the operators out in the order 1, 3, 2, 4. Where
	 * operator 3 listens to operator 2 (or to both 1 and 2), it hears the
	 * previous sample: that is `mem`. */
	int delayed = channel->mem;
	int op2, op3, op4, out;
#define OP(slot, modulation) operator_output(phase[slot] + (u32)((modulation) >> 1), att[slot])
	switch (channel->algorithm) {
	case 0: /* 1 -> 2 -> 3 -> 4 */
		op3 = OP(OP3, delayed);
		op2 = OP(OP2, op1);
		op4 = OP(OP4, op3);
		channel->mem = op2;
		out = op4;
		break;
	case 1: /* (1 + 2) -> 3 -> 4 */
		op3 = OP(OP3, delayed);
		op2 = OP(OP2, 0);
		op4 = OP(OP4, op3);
		channel->mem = op1 + op2;
		out = op4;
		break;
	case 2: /* (1 + (2 -> 3)) -> 4 */
		op3 = OP(OP3, delayed);
		op2 = OP(OP2, 0);
		op4 = OP(OP4, op1 + op3);
		channel->mem = op2;
		out = op4;
		break;
	case 3: /* ((1 -> 2) + 3) -> 4 */
		op3 = OP(OP3, 0);
		op2 = OP(OP2, op1);
		op4 = OP(OP4, op3 + delayed);
		channel->mem = op2;
		out = op4;
		break;
	case 4: /* (1 -> 2) + (3 -> 4) */
		op3 = OP(OP3, 0);
		op2 = OP(OP2, op1);
		op4 = OP(OP4, op3);
		out = op2 + op4;
		break;
	case 5: /* 1 -> each of 2, 3, 4 */
		op3 = OP(OP3, delayed);
		op2 = OP(OP2, op1);
		op4 = OP(OP4, op1);
		channel->mem = op1;
		out = op2 + op3 + op4;
		break;
	case 6: /* (1 -> 2) + 3 + 4 */
		op3 = OP(OP3, 0);
		op2 = OP(OP2, op1);
		op4 = OP(OP4, 0);
		out = op2 + op3 + op4;
		break;
	default: /* 1 + 2 + 3 + 4 */
		op3 = OP(OP3, 0);
		op2 = OP(OP2, 0);
		op4 = OP(OP4, 0);
		out = op1 + op2 + op3 + op4;
		break;
	}
#undef OP
	if (out > 8191)
		out = 8191;
	if (out < -8192)
		out = -8192;
	return out;
}

/* One sample of the whole chip. dac is the level on the DAC (0-255), or -1
 * when channel 6 plays FM. */
static void ym2612_sample(int dac, int *left, int *right)
{
	/* LFO */
	if (ym.lfo_enable) {
		if (++ym.lfo_divider >= lfo_period[ym.lfo_frequency]) {
			ym.lfo_divider = 0;
			ym.lfo_counter = (ym.lfo_counter + 1) & 0x7F;
		}
	} else {
		ym.lfo_divider = 0;
		ym.lfo_counter = 0;
	}
	int lfo_am = (ym.lfo_counter & 0x40) ? (ym.lfo_counter & 0x3F) << 1
	                                     : (ym.lfo_counter ^ 0x3F) << 1;

	/* envelopes */
	bool eg_tick = false;
	if (++ym.eg_divider >= 3) {
		ym.eg_divider = 0;
		if (++ym.eg_counter >= 4096)
			ym.eg_counter = 1;
		eg_tick = true;
	}
	for (int c = 0; c < 6; c++) {
		for (int slot = 0; slot < 4; slot++) {
			struct Operator *op = &ym.channel[c].op[slot];
			int kc = operator_key_code(c, slot);
			ssg_update(op, kc);
			if (eg_tick)
				envelope_step(op, kc);
		}
	}

	int l = 0, r = 0;
	for (int c = 0; c < 6; c++) {
		const struct Channel *channel = &ym.channel[c];
		int out = channel_sample(c, lfo_am);
		if (c == 5 && dac >= 0)
			out = (dac - 0x80) << 6;
		if (channel->pan_left)
			l += out;
		if (channel->pan_right)
			r += out;
	}
	*left = l;
	*right = r;
}

/* ---- registers ---------------------------------------------------------- */

void ym2612_write(int part, u8 reg, u8 value)
{
	if (reg < 0x30) {
		if (part != 0)
			return;
		switch (reg) {
		case 0x22:
			ym.lfo_enable = (value >> 3) & 1;
			ym.lfo_frequency = value & 7;
			break;
		case 0x27:
			/* Only the channel 3 mode matters here: nothing in this port
			 * reads the chip's timers. */
			ym.ch3_mode = value;
			break;
		case 0x28: {
			int c = value & 3;
			if (c == 3)
				break;
			if (value & 4)
				c += 3;
			static const u8 slot_of_bit[4] = { OP1, OP2, OP3, OP4 };
			for (int bit = 0; bit < 4; bit++) {
				if (value & (0x10 << bit))
					key_on(c, slot_of_bit[bit]);
				else
					key_off(c, slot_of_bit[bit]);
			}
			break;
		}
		case 0x2A:
			ym.dac_data = value;
			break;
		case 0x2B:
			ym.dac_enable = value >> 7;
			break;
		}
		return;
	}

	int c = reg & 3;
	if (c == 3)
		return;
	struct Channel *channel = &ym.channel[c + (part ? 3 : 0)];

	if (reg < 0xA0) {
		struct Operator *op = &channel->op[(reg >> 2) & 3];
		switch (reg & 0xF0) {
		case 0x30:
			op->detune = (value >> 4) & 7;
			op->multiple = value & 0x0F;
			break;
		case 0x40:
			op->total_level = value & 0x7F;
			break;
		case 0x50:
			op->key_scale = value >> 6;
			op->attack_rate = value & 0x1F;
			break;
		case 0x60:
			op->am_enable = value >> 7;
			op->decay_rate = value & 0x1F;
			break;
		case 0x70:
			op->sustain_rate = value & 0x1F;
			break;
		case 0x80:
			op->sustain_level = value >> 4;
			op->release_rate = value & 0x0F;
			break;
		case 0x90:
			op->ssg = value & 0x0F;
			break;
		}
		return;
	}

	switch (reg & 0xFC) {
	case 0xA0:
		channel->fnum = (u16)(((channel->fnum_latch & 7) << 8) | value);
		channel->block = (channel->fnum_latch >> 3) & 7;
		break;
	case 0xA4:
		channel->fnum_latch = value;
		break;
	case 0xA8:
		if (part == 0) {
			ym.ch3_fnum[c] = (u16)(((ym.ch3_latch[c] & 7) << 8) | value);
			ym.ch3_block[c] = (ym.ch3_latch[c] >> 3) & 7;
		}
		break;
	case 0xAC:
		if (part == 0)
			ym.ch3_latch[c] = value;
		break;
	case 0xB0:
		channel->feedback = (value >> 3) & 7;
		channel->algorithm = value & 7;
		break;
	case 0xB4:
		channel->pan_left = value >> 7;
		channel->pan_right = (value >> 6) & 1;
		channel->ams = (value >> 4) & 3;
		channel->pms = value & 7;
		break;
	}
}

/* ===========================================================================
 * SN76489 PSG
 *
 * Three square waves and a noise channel. Each has a 4-bit volume in 2 dB
 * steps. The counters tick once every 16 clock cycles.
 * =========================================================================== */

static struct {
	u16 period[4];   /* tone periods (10 bits); [3] is the noise control */
	u8 volume[4];    /* 0 = loudest, 15 = off */
	u16 counter[4];
	u8 output[4];    /* the tones' current level, the noise's clock level */
	u16 lfsr;
	u8 latch;        /* which register data bytes go to: channel*2 + volume */
} psg;

static int psg_volume_table[16];

void psg_write(u8 value)
{
	if (value & 0x80) {
		psg.latch = (value >> 4) & 7;
		int channel = psg.latch >> 1;
		if (psg.latch & 1) {
			psg.volume[channel] = value & 0x0F;
		} else if (channel == 3) {
			psg.period[3] = value & 7;
			psg.lfsr = 0x8000;
		} else {
			psg.period[channel] = (psg.period[channel] & 0x3F0) | (value & 0x0F);
		}
	} else {
		int channel = psg.latch >> 1;
		if (psg.latch & 1) {
			psg.volume[channel] = value & 0x0F;
		} else if (channel == 3) {
			psg.period[3] = value & 7;
			psg.lfsr = 0x8000;
		} else {
			psg.period[channel] = (u16)((psg.period[channel] & 0x00F) | ((value & 0x3F) << 4));
		}
	}
}

/* One tick (16 clocks) of the PSG; returns the mixed level. */
static int psg_tick(void)
{
	int out = 0;
	for (int c = 0; c < 3; c++) {
		if (psg.counter[c] > 0)
			psg.counter[c]--;
		if (psg.counter[c] == 0) {
			psg.counter[c] = psg.period[c];
			/* a period of 0 or 1 is too fast to hear: the output stays high */
			psg.output[c] = psg.period[c] <= 1 ? 1 : !psg.output[c];
		}
		out += psg.output[c] ? psg_volume_table[psg.volume[c]] : -psg_volume_table[psg.volume[c]];
	}

	if (psg.counter[3] > 0)
		psg.counter[3]--;
	if (psg.counter[3] == 0) {
		int rate = psg.period[3] & 3;
		psg.counter[3] = rate == 3 ? psg.period[2] : (u16)(0x10 << rate);
		if (psg.counter[3] == 0)
			psg.counter[3] = 1;
		psg.output[3] = !psg.output[3];
		if (psg.output[3]) {
			/* white noise taps bits 0 and 3; "periodic" noise only bit 0 */
			int bit = (psg.period[3] & 4) ? ((psg.lfsr ^ (psg.lfsr >> 3)) & 1) : (psg.lfsr & 1);
			psg.lfsr = (u16)((psg.lfsr >> 1) | (bit << 15));
		}
	}
	out += (psg.lfsr & 1) ? psg_volume_table[psg.volume[3]] : -psg_volume_table[psg.volume[3]];
	return out;
}

/* ===========================================================================
 * Mixing
 * =========================================================================== */

/* Loudness: an FM channel at full level is +-8191 here and is halved for
 * the output, which leaves room for all six. A PSG channel at full volume
 * is about half as loud as that, roughly the balance of a Mega Drive. */
#define FM_GAIN        0.5
#define PSG_FULL_LEVEL 2100

static struct {
	double fm_left, fm_right; /* the FM sample being consumed */
	double fm_remaining;      /* how much of it is left, 0..1 */
	double psg_level;
	double psg_remaining;
	double dc_in[2], dc_out[2]; /* removes any constant offset, as the console's output stage does */
} mix;

void sound_chip_reset(void)
{
	if (!tables_ready)
		build_tables();
	for (int i = 0; i < 15; i++)
		psg_volume_table[i] = (int)(PSG_FULL_LEVEL * pow(10.0, -0.1 * i) + 0.5);
	psg_volume_table[15] = 0;

	memset(&ym, 0, sizeof ym);
	ym.eg_counter = 1;
	for (int c = 0; c < 6; c++) {
		ym.channel[c].pan_left = ym.channel[c].pan_right = 1;
		for (int slot = 0; slot < 4; slot++) {
			ym.channel[c].op[slot].attenuation = ATT_MAX;
			ym.channel[c].op[slot].state = EG_RELEASE;
		}
	}

	memset(&psg, 0, sizeof psg);
	for (int c = 0; c < 4; c++)
		psg.volume[c] = 15;
	psg.lfsr = 0x8000;

	memset(&mix, 0, sizeof mix);
}

void sound_chip_render(s16 *out, int count)
{
	const double fm_per_output = FM_RATE / SOUND_RATE;
	const double psg_per_output = PSG_RATE / SOUND_RATE;

	if (!tables_ready)
		sound_chip_reset();

	for (int i = 0; i < count; i++) {
		int dac = sound_driver_dac_sample();

		/* Average the chips' samples that fall inside this output sample. */
		double left = 0, right = 0, need = fm_per_output;
		while (need > 0) {
			if (mix.fm_remaining <= 0) {
				int l, r;
				ym2612_sample(dac, &l, &r);
				mix.fm_left = l;
				mix.fm_right = r;
				mix.fm_remaining = 1.0;
			}
			double take = mix.fm_remaining < need ? mix.fm_remaining : need;
			left += mix.fm_left * take;
			right += mix.fm_right * take;
			mix.fm_remaining -= take;
			need -= take;
		}
		left = left / fm_per_output * FM_GAIN;
		right = right / fm_per_output * FM_GAIN;

		double tone = 0;
		need = psg_per_output;
		while (need > 0) {
			if (mix.psg_remaining <= 0) {
				mix.psg_level = psg_tick();
				mix.psg_remaining = 1.0;
			}
			double take = mix.psg_remaining < need ? mix.psg_remaining : need;
			tone += mix.psg_level * take;
			mix.psg_remaining -= take;
			need -= take;
		}
		tone /= psg_per_output;

		double sample[2] = { left + tone, right + tone };
		for (int side = 0; side < 2; side++) {
			double filtered = sample[side] - mix.dc_in[side] + 0.9995 * mix.dc_out[side];
			mix.dc_in[side] = sample[side];
			mix.dc_out[side] = filtered;
			if (filtered > 32767)
				filtered = 32767;
			if (filtered < -32768)
				filtered = -32768;
			out[2 * i + side] = (s16)filtered;
		}
	}
}

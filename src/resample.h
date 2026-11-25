/* SPDX-License-Identifier: BSD-3-Clause */
/* Linear-interpolation resampling of 16-bit PCM, for a card that can't play any of the rates the
   Opus decoder gives (48, 24, 16, 12 or 8 kHz), as the Sound Blaster 16 can't go above 44.1. */
#ifndef OPUS4DOS_RESAMPLE_H
#define OPUS4DOS_RESAMPLE_H

#include <stdint.h>

#define RESAMPLE_MAX_PERIOD 1024

/* The next output frame is at input frame ipos (frame 0 being last[], the previous call's last)
   plus a fraction: rem / period of a frame when the ratio repeats within RESAMPLE_MAX_PERIOD
   output frames (48 kHz to 44.1 or 22.05 does, every 147), with weight[rem] its 15-bit weight;
   otherwise frac / 2^32. Either way exact to within a part in 2^32, with no 64-bit arithmetic
   per sample, which a 386 or 486 does slowly. */
typedef struct {
    unsigned long  ipos;
    unsigned long  rem, period, step_rem;   /* a short period: rem / period, stepping by step_rem */
    uint32_t       frac, step_frac;         /* otherwise: frac / 2^32, stepping by step_frac */
    unsigned long  step_int;                /* whole input frames per output frame */
    unsigned short weight[RESAMPLE_MAX_PERIOD];
    short          last[2];
    int            channels;
} resampler;

void resample_init(resampler *r, long in_rate, long out_rate, int channels);

/* Resamples n frames of in into out, which has room for n * out_rate / in_rate + 2 frames;
   returns the frames written. */
long resample(resampler *r, const short *in, long n, short *out);

#endif

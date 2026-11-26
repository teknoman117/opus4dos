/* SPDX-License-Identifier: BSD-3-Clause */
#include "resample.h"

static unsigned long
gcd(unsigned long a, unsigned long b)
{
    while (b) {
        unsigned long t = a % b;
        a = b;
        b = t;
    }
    return a;
}

void
resample_init(resampler *r, long in_rate, long out_rate, int channels)
{
    unsigned long g = gcd((unsigned long) in_rate, (unsigned long) out_rate), k;

    r->channels = channels;
    r->last[0] = r->last[1] = 0;
    r->ipos = 1; /* the first output frame is the first input frame */
    r->rem = r->frac = 0;
    r->step_int = (unsigned long) in_rate / (unsigned long) out_rate;
    r->period = (unsigned long) out_rate / g;
    if (r->period <= RESAMPLE_MAX_PERIOD) {
        /* in / out = step_int + step_rem / period, exactly. */
        r->step_rem = ((unsigned long) in_rate / g) % r->period;
        for (k = 0; k < r->period; k++)
            r->weight[k] = (unsigned short) ((k << 15) / r->period);
    } else {
        r->period = 0;
        r->step_frac = (uint32_t) ((((unsigned long long) in_rate % (unsigned long) out_rate) << 32) /
                                        (unsigned long) out_rate);
    }
}

/* One output frame from input frames a and b (a's the earlier), weight f of b in 15 bits. */
#define LERP(a, b, f) ((short) ((a) + ((((long) (b) - (a)) * (f)) >> 15)))

long
resample(resampler *r, const short *in, long n, short *out)
{
    unsigned long i = r->ipos, rem = r->rem;
    uint32_t      frac = r->frac, step_frac = r->step_frac;
    unsigned long step_int = r->step_int, step_rem = r->step_rem, period = r->period;
    long          produced = 0;
    int           ch = r->channels, c;

    if (n <= 0)
        return 0;
    /* Frames between last[] and in[0], with the weight of in[0] f. */
    while (i == 0) {
        long f = period ? r->weight[rem] : (long) (frac >> 17);
        for (c = 0; c < ch; c++)
            *out++ = LERP(r->last[c], in[c], f);
        produced++;
        i = step_int;
        if (period) {
            rem += step_rem;
            if (rem >= period) {
                rem -= period;
                i++;
            }
        } else {
            uint32_t nf = frac + step_frac;
            i += (nf < frac);
            frac = nf;
        }
    }
    /* The rest, between in[i - 1] and in[i]. */
    if (period && (ch == 2)) {
        const unsigned short *weight = r->weight;
        while (i < (unsigned long) n) {
            const short *b = in + 2 * i;
            long         f = weight[rem];
            out[0] = LERP(b[-2], b[0], f);
            out[1] = LERP(b[-1], b[1], f);
            out += 2;
            produced++;
            i += step_int;
            rem += step_rem;
            if (rem >= period) {
                rem -= period;
                i++;
            }
        }
    } else if (period && (ch == 1)) {
        const unsigned short *weight = r->weight;
        while (i < (unsigned long) n) {
            const short *b = in + i;
            *out++ = LERP(b[-1], b[0], weight[rem]);
            produced++;
            i += step_int;
            rem += step_rem;
            if (rem >= period) {
                rem -= period;
                i++;
            }
        }
    } else {
        while (i < (unsigned long) n) {
            const short *b = in + ch * i;
            long         f = period ? r->weight[rem] : (long) (frac >> 17);
            for (c = 0; c < ch; c++)
                *out++ = LERP(b[c - ch], b[c], f);
            produced++;
            i += step_int;
            if (period) {
                rem += step_rem;
                if (rem >= period) {
                    rem -= period;
                    i++;
                }
            } else {
                uint32_t nf = frac + step_frac;
                i += (nf < frac);
                frac = nf;
            }
        }
    }
    for (c = 0; c < ch; c++)
        r->last[c] = in[(n - 1) * ch + c];
    r->ipos = i - (unsigned long) n;
    r->rem = rem;
    r->frac = frac;
    return produced;
}

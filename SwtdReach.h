/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SWTD AUDIO) */
/* How far a filter envelope reaches. In many synths the CUTOFF knob covers ten octaves and the envelope only five to eight:
 * from a closed filter it never got to the top. This lets the upper half of the ENV AMOUNT knob reach further and leaves
 * the lower half exactly as it was (its automation too):
 *
 *     octaves(a) = lin * a + quad * a|a|          the synth's own law, a: the knob, -1..1
 *                + more * ((|a| - 0.5) * 2)^2     only past half way, with a's sign
 *
 * A sound saved before keeps its sweep: swtd_reach_upgrade() gives the knob position that reaches as far as the old one did.
 * Projects and preset files: SwtdReachXml.h. A synth keeps its numbers in dsp/EnvReach.h; units are the synth's own
 * (octaves or semitones).
 *
 * SWTD_REACH_OLD defined: as before, nothing added and nothing converted (the MPC plugins: the MPC saves their knobs
 * without a version, so an old project could not be told from a new one). Plain C, header only. */
#ifndef SWTD_REACH_H
#define SWTD_REACH_H
#include <math.h>

typedef struct {
    float zero, span;        /* the knob's value for no envelope, and from there to its end */
    float step;              /* its smallest step (0: continuous) */
    float lin, quad;         /* the old law's reach at the knob's end */
    float more;              /* what the end reaches beyond that */
} swtd_reach_t;

static inline float swtd_reach_at(const swtd_reach_t *r, float v)
{
    float a = (v - r->zero) / r->span;
    return a < -1.0f ? -1.0f : a > 1.0f ? 1.0f : a;
}

/* what to add to the old law's reach at the knob's value v */
static inline float swtd_reach_more(const swtd_reach_t *r, float v)
{
#ifdef SWTD_REACH_OLD
    (void)r; (void)v;
    return 0.0f;
#else
    float a = swtd_reach_at(r, v), t = (fabsf(a) - 0.5f) * 2.0f;
    if (t <= 0.0f) return 0.0f;
    return (a < 0.0f ? -r->more : r->more) * t * t;
#endif
}

static inline float swtd_reach_old(const swtd_reach_t *r, float v)
{
    float a = swtd_reach_at(r, v);
    return r->lin * a + r->quad * a * fabsf(a);
}

/* a knob saved under the old law: the position that reaches as far now */
static inline float swtd_reach_upgrade(const swtd_reach_t *r, float v)
{
    if (swtd_reach_more(r, v) == 0.0f) return v;
    float want = fabsf(swtd_reach_old(r, v)), side = v < r->zero ? -r->span : r->span;
    float lo = 0.5f, hi = fabsf(swtd_reach_at(r, v));
    for (int i = 0; i < 30; i++) {
        float m = 0.5f * (lo + hi), x = r->zero + side * m;
        if (fabsf(swtd_reach_old(r, x) + swtd_reach_more(r, x)) < want) lo = m; else hi = m;
    }
    float x = r->zero + side * hi;
    if (r->step > 0.0f) x = r->zero + floorf((x - r->zero) / r->step + 0.5f) * r->step;
    return x;
}
#endif

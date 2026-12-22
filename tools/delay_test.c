/* SPDX-License-Identifier: MPL-2.0
 * swtd_delay.h: TIME thrown, swept, jerked: no chirp; and after a jump in silence (another program) a note's echo is in
 * tune. cc -O2 tools/delay_test.c -o /tmp/t -lm && /tmp/t */
#include <stdio.h>
#include "../swtd_delay.h"
#define SR 48000
int main(void)
{
    int bad = 0;
    for (int m = 0; m < 5; m++) {
        swtd_delay_t d;
        double hp[6] = {0}, px[6] = {0}, ph = 0;
        float hi = 0;
        swtd_delay_init(&d, SR, 2.8f);
        for (int i = 0; i < SR * 6; i++) {
            const float t = i < SR ? 0.4f : m == 0 ? ((i / 12000) & 1 ? 0.04f : 1.6f) : m == 1 ? (i < 2 * SR ? 0.04f : 1.6f) : m == 2 ? 0.82f + 0.78f * sinf(i * 0.0008f)
                          : m == 3 ? 1.6f - 1.56f * (i - SR) / (5.0f * SR) : 0.4f + 0.05f * sinf((i - SR) * 0.0004f);
            swtd_delay_cfg_t c = {t, 0.75f, 0.4f, SWTD_DL_STEREO, 0, 6500};
            float l, r;
            ph += 110.0 / SR;
            ph -= (int)ph;
            const float x = 0.5f * sinf(6.2831853f * (float)ph);
            swtd_delay_tick(&d, &c, x, x, &l, &r);
            double v = l;
            for (int k = 0; k < 6; k++) { const double y = 0.7 * (hp[k] + v - px[k]); px[k] = v; hp[k] = y; v = y; }
            if (fabs(v) > hi) hi = (float)fabs(v);
        }
        printf("move %d: over 5 kHz %.1f dB\n", m, 20 * log10(hi + 1e-9));
        if (hi > 0.006f) { printf("FAIL: chirps\n"); bad = 1; }
        swtd_delay_free(&d);
    }
    for (int m = 0; m < 4; m++) {   /* the note right after the jump: its first echo against the same in a delay that was there already */
        const float from[4] = {0.04f, 1.6f, 0.3f, 0.3f}, to[4] = {1.6f, 0.2f, 0.75f, 0.45f};
        swtd_delay_t d, e;
        double err = 0, sum = 0;
        swtd_delay_init(&d, SR, 2.8f);
        swtd_delay_init(&e, SR, 2.8f);
        for (int i = 0; i < SR * 4; i++) {
            swtd_delay_cfg_t c = {i < SR ? from[m] : to[m], 1.0f, 0.3f, SWTD_DL_STEREO, 0, 0}, c2 = {to[m], 1.0f, 0.3f, SWTD_DL_STEREO, 0, 0};
            const float x = i > SR && i < SR + 9600 ? 0.5f * sinf(6.2831853f * 220.0f * (i - SR) / SR) : 0.0f;
            float l, r, l2, r2;
            swtd_delay_tick(&d, &c, x, x, &l, &r);
            swtd_delay_tick(&e, &c2, x, x, &l2, &r2);
            err += (l - l2) * (l - l2);
            sum += l2 * l2;
        }
        printf("jump %.2f to %.2f s: the echo %.0f dB off\n", from[m], to[m], 10 * log10(err / sum + 1e-12));
        if (err > 0.01 * sum) { printf("FAIL: bent\n"); bad = 1; }
        swtd_delay_free(&d);
        swtd_delay_free(&e);
    }
    return bad;
}

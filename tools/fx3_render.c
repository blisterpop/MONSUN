/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 blisterpop (SPIRALED) */
/* SPIRALED – renders FX3 (FREEZE, the frozen delays' pitch, DRFT) to 32-bit float stereo WAVs.
 *   fx3_render OUT TYPE SECS MIX [T:what:value ...]
 * TYPE 0 DELAY, 1 PING PONG, 2 LARGE REV, 3 SOFT REV. At T seconds: on:NOTE, off:NOTE, frz:0/1, pit:N (the frozen loop, half semitones), pN:V (parameter N),
 * lfoN:V (M1's RATE, WNDR if N is 5), drft:V (M1's level to DRFT, 0..127, 64 = none), dry:0 (the voice off).
 * cc -O2 -Idsp dsp/spiral_core.c tools/fx3_render.c -lm -o fx3_render */
#include "spiral_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define BLOCK 128
static int16_t DL[MN_DLY_FRAMES], DR[MN_DLY_FRAMES];
static float CHO[MN_CHO_FRAMES], REV[MN_REV_FLOATS];
static mn_engine E;
static mn_patch P;

int main(int c, char **v)
{
    int type = atoi(v[2]), n = atoi(v[3]) * SR, at = 0, k, i, done[64] = {0};
    FILE *f = fopen(v[1], "wb");
    uint32_t h[11] = {0x46464952u, 36u + (uint32_t)n * 8u, 0x45564157u, 0x20746D66u, 16u, 0x00020003u, SR, SR * 8, 0x00200008u, 0x61746164u, (uint32_t)n * 8u};
    if (!f)
        return 1;
    fwrite(h, 4, 11, f);
    mn_patch_init(&P);
    P.p[P_X1MIX] = P.p[P_X2MIX] = 0;
    P.p[P_X3TYPE] = (uint8_t)mn_list_value(P_X3TYPE, type);
    P.p[P_X3MIX] = (uint8_t)atoi(v[4]);
    mn_init(&E, SR, &P);
    mn_fx_memory(&E, DL, DR, CHO, REV);
    for (; at < n; at += BLOCK) {
        float l[BLOCK], r[BLOCK], o[2 * BLOCK];
        int m = n - at < BLOCK ? n - at : BLOCK;
        for (k = 5; k < c && k < 69; k++) {
            char w[16];
            float t;
            int val, id;
            if (done[k - 5] || sscanf(v[k], "%f:%15[^:]:%d", &t, w, &val) != 3 || (float)at / SR < t)
                continue;
            done[k - 5] = 1;
            if (!strcmp(w, "on")) mn_note_on(&E, val, 100);
            else if (!strcmp(w, "off")) mn_note_off(&E, val);
            else if (!strcmp(w, "frz")) mn_freeze(&E, val); else if (!strcmp(w, "pit")) E.fx.fz_st[0] = E.fx.fz_st[1] = val;
#ifndef MAIN
            else if (!strcmp(w, "drft")) P.lvl[0][D_DRFT] = (uint8_t)val;
#endif
            else if (sscanf(w, "lfo%d", &id) == 1) {
                P.p[P_MOD(0) + MO_LWAVE] = (uint8_t)mn_list_value(P_MOD(0) + MO_LWAVE, id);
                P.p[P_MOD(0) + MO_LRATE] = (uint8_t)val;
            } else if (sscanf(w, "p%d", &id) == 1 && id >= 0 && id < MN_NP) P.p[id] = (uint8_t)val;
            mn_changed(&E);
        }
        mn_render(&E, l, r, m);
        for (i = 0; i < m; i++) {
            o[2 * i] = l[i];
            o[2 * i + 1] = r[i];
        }
        fwrite(o, 8, (size_t)m, f);
    }
    fclose(f);
    return 0;
}

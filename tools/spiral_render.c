/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 blisterpop (SPIRAL) */
/* SPIRAL – renders the Spiral-A clip (Spiral-A.als, 61 BPM, two passes of 16 beats) through the sound core, to compare
 * with the Max device's reference render (spiral_v04_ref.py). Two files:
 *   spiral_open.wav  the ladder wide open, no filter EG, Max-like envelope (A 91 ms, R 40 ms, full sustain), no FX
 *   spiral_init.wav  the INIT sound as it is (MONSUN's filter and envelopes on the Spiral voice)
 * and (SPIRALED phase 3) the same clip through each filter, resonant, with the filter EG, no FX:
 *   filter_ladder.wav, filter_ms20.wav, filter_svf.wav (MORPH at BP), filter_diode.wav,
 *   filter_ms20_scream.wav (MS-20 with its high pass at 230 Hz, HP RES and RESONANCE at the top, BITE 50 %)
 * cc -O2 -Idsp dsp/spiral_core.c tools/spiral_render.c -lm -o spiral_render && ./spiral_render out/ */
#include "spiral_core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define SR 44100
#define BLOCK 128

static void w32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
static void w16(FILE *f, uint16_t v) { fwrite(&v, 2, 1, f); }

static void write_wav(const char *path, const float *d, int frames)
{
    FILE *f = fopen(path, "wb");
    int i, n = frames * 2;
    if (!f) {
        perror(path);
        return;
    }
    fwrite("RIFF", 1, 4, f); w32(f, 36u + (uint32_t)n * 2u); fwrite("WAVEfmt ", 1, 8, f);
    w32(f, 16); w16(f, 1); w16(f, 2); w32(f, SR); w32(f, SR * 4); w16(f, 4); w16(f, 16);
    fwrite("data", 1, 4, f); w32(f, (uint32_t)n * 2u);
    for (i = 0; i < n; i++) {
        float c = d[i] < -1.f ? -1.f : d[i] > 1.f ? 1.f : d[i];
        int16_t s = (int16_t)(c * 32767.f);
        fwrite(&s, 2, 1, f);
    }
    fclose(f);
}

/* the clip: start beat, length, note */
static const float CLIP[7][3] = {{0, 1, 66}, {2, 1, 69}, {3, 1, 65}, {6, 0.5f, 68}, {8, 1, 69}, {12.75f, 0.25f, 64},
                                 {14.75f, 0.25f, 70}};

static int16_t DL[MN_DLY_FRAMES], DR[MN_DLY_FRAMES];
static float CHO[MN_CHO_FRAMES], REV[MN_REV_FLOATS];
static mn_engine E;
static mn_patch P;

static void render(const char *path, int open, int ft)
{
    const double spb = 60.0 / 61.0, pre = 0.5;
    int frames = (int)((2 * 16 * spb + pre + 1.5) * SR), i, ev;
    float *buf = malloc(sizeof(float) * 2 * (size_t)frames);
    double t_on[14], t_off[14];
    int note[14], on_done[14] = {0}, off_done[14] = {0};
    for (ev = 0; ev < 14; ev++) {
        const float *c = CLIP[ev % 7];
        t_on[ev] = ((ev / 7) * 16 + c[0]) * spb + pre;
        t_off[ev] = t_on[ev] + c[1] * spb;
        note[ev] = (int)c[2];
    }
    mn_patch_init(&P);
    if (open) {
        P.p[P_CUTOFF] = 127;
        P.p[P_RESON] = 0;
        P.p[P_EGLVL] = 64;          /* no filter EG */
        P.p[P_TRACK] = 0;
        P.p[P_VELCUT] = 0;
        P.p[P_VELVCA] = 0;
        P.p[P_AA] = 62;             /* ~91 ms */
        P.p[P_AS] = 127;
        P.p[P_AR] = 43;             /* ~40 ms */
    }
    if (ft >= 0) {                 /* SPIRALED: the filter demos */
        P.p[P_FTYPE] = (uint8_t)mn_list_value(P_FTYPE, ft % MN_NFT);
        P.p[P_CUTOFF] = 62;          /* ~600 Hz */
        P.p[P_RESON] = 95;
        P.p[P_EGLVL] = 104;
        P.p[P_FD] = 62;
        P.p[P_FS] = 30;
        P.p[P_FMORPH] = 64;          /* SVF: BP */
        if (ft == MN_NFT) {          /* MS-20 scream */
            P.p[P_RESON] = 127;
            P.p[P_HPCUT] = 45;
            P.p[P_HPRES] = 127;
            P.p[P_FBITE] = 64;
        }
    }
    mn_init(&E, SR, &P);
    mn_fx_memory(&E, DL, DR, CHO, REV);
    for (i = 0; i < frames; i += BLOCK) {
        float l[BLOCK], r[BLOCK];
        double t = (double)i / SR;
        int j;
        for (ev = 0; ev < 14; ev++) {
            if (!off_done[ev] && on_done[ev] && t >= t_off[ev]) {
                mn_note_off(&E, note[ev]);
                off_done[ev] = 1;
            }
            if (!on_done[ev] && t >= t_on[ev]) {
                mn_note_on(&E, note[ev], 100);
                on_done[ev] = 1;
            }
        }
        mn_render(&E, l, r, BLOCK);
        for (j = 0; j < BLOCK && i + j < frames; j++) {
            buf[2 * (i + j)] = isfinite(l[j]) ? l[j] : 0.f;
            buf[2 * (i + j) + 1] = isfinite(r[j]) ? r[j] : 0.f;
        }
    }
    write_wav(path, buf, frames);
    free(buf);
}

int main(int argc, char **argv)
{
    char path[512];
    const char *dir = argc > 1 ? argv[1] : ".";
    snprintf(path, sizeof path, "%s/spiral_open.wav", dir);
    render(path, 1, -1);
    snprintf(path, sizeof path, "%s/spiral_init.wav", dir);
    render(path, 0, -1);
    {
        static const char *const F[5] = {"ladder", "ms20", "svf", "diode", "ms20_scream"};
        int i;
        for (i = 0; i < 5; i++) {
            snprintf(path, sizeof path, "%s/filter_%s.wav", dir, F[i]);
            render(path, 0, i);
        }
    }
    return 0;
}

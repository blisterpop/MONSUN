/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 blisterpop (SPIRALED) */
/* SPIRALED phase 3b – renders the new modulator features on one held note (12 s, INIT sound, no FX), M1 on CUTOFF:
 *   mod_wndr.wav    M1 LFO WNDR at ~0.45 Hz
 *   mod_tri.wav     M1 LFO TRI at ~0.45 Hz (to compare)
 *   mod_jitt.wav    the same TRI, JITT 60 %
 *   mod_smth.wav    M1 LFO SQUARE at ~0.45 Hz, SMTH 60 %
 *   mod_cross.wav   M1 TRI on CUTOFF, its RATE moved by M2 (a slow TRI on M1 RATE), its LVL by M3 (WNDR on M1 LVL)
 * (phase 3c) notes every 1.5 s, held 0.8 s:
 *   mod_eg1_wav.wav EG1 (FILT) also on WAV (BLEND), M1 off
 *   mod_eg2_m1rt.wav EG2 (AMP) on M1 RATE: M1's TRI on CUTOFF speeds up with each note and slows as it fades
 * and mods.csv: M1..M3's outputs every 10 ms for each file (to draw them).
 * cc -O2 -Idsp dsp/spiral_core.c tools/mod_render.c -lm -o mod_render && ./mod_render out/ */
#include "spiral_core.h"
#include <stdio.h>
#include <string.h>

#define SR 44100
#define BLOCK 147                        /* 10 ms = 3 blocks */
#define SECS 12

static int16_t DL[MN_DLY_FRAMES], DR[MN_DLY_FRAMES];
static float CHO[MN_CHO_FRAMES], REV[MN_REV_FLOATS];
static mn_engine E;
static mn_patch P;
static float BUF[SR * SECS * 2];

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

static void lfo(int m, int wave, int rate)
{
    P.p[P_MOD(m) + MO_MODE] = (uint8_t)mn_list_value(P_MOD(m) + MO_MODE, MODE_LFO);
    P.p[P_MOD(m) + MO_LWAVE] = (uint8_t)mn_list_value(P_MOD(m) + MO_LWAVE, wave);
    P.p[P_MOD(m) + MO_LRATE] = (uint8_t)rate;
}

static void render(const char *dir, const char *name, int kind, FILE *csv)
{
    char path[512];
    int i, k, frames = SR * SECS;
    mn_patch_init(&P);
    P.p[P_CUTOFF] = 60;
    P.p[P_RESON] = 70;
    P.p[P_EGLVL] = 64;                   /* no filter EG: only M1 moves the filter */
    P.p[P_AS] = 127;
    P.p[P_X1MIX] = P.p[P_X2MIX] = P.p[P_X3MIX] = 0;
    lfo(0, kind == 0 ? LW_WNDR : kind == 3 ? LW_SQR : LW_TRI, 50);   /* ~0.45 Hz */
    P.lvl[0][D_CUT] = kind == 5 ? 64 : 110;
    if (kind == 5) {                     /* EG1 on WAV, its usual cutoff sweep too */
        P.p[P_EGLVL] = 100;
        P.p[P_FD] = 80;
        P.lvl[MN_SRC_EG1][D_WAVE] = 127;
    }
    if (kind == 6) {                     /* EG2 on M1 RATE */
        P.p[P_AR] = 90;
        P.lvl[MN_SRC_EG1 + 1][D_M1R] = 120;
    }
    if (kind == 2)
        P.p[P_M1JS] = 26;                /* JITT 60 % */
    if (kind == 3)
        P.p[P_M1JS] = 102;               /* SMTH 60 % */
    if (kind == 4) {
        lfo(1, LW_TRI, 20);              /* ~0.07 Hz on M1 RATE */
        P.lvl[1][D_M1R] = 110;
        lfo(2, LW_WNDR, 35);             /* ~0.17 Hz on M1 LVL */
        P.lvl[2][D_M1L] = 120;
    }
    mn_init(&E, SR, &P);
    mn_fx_memory(&E, DL, DR, CHO, REV);
    if (kind < 5)
        mn_note_on(&E, 45, 100);
    for (i = 0, k = 0; i < frames; i += BLOCK, k++) {
        float l[BLOCK], r[BLOCK];
        int j, n = frames - i < BLOCK ? frames - i : BLOCK;
        if (kind >= 5 && i % (SR * 3 / 2) < BLOCK)
            mn_note_on(&E, 45 + (i / (SR * 3 / 2)) % 3 * 5, 100);
        if (kind >= 5 && (i - SR * 4 / 5) % (SR * 3 / 2) < BLOCK && i >= SR * 4 / 5)
            mn_all_off(&E);
        mn_render(&E, l, r, n);
        for (j = 0; j < n; j++) {
            BUF[(i + j) * 2] = l[j];
            BUF[(i + j) * 2 + 1] = r[j];
        }
        if (csv && k % 3 == 0)
            fprintf(csv, "%s,%.2f,%.4f,%.4f,%.4f\n", name, (float)i / SR, mn_mod_out(&E, 0), mn_mod_out(&E, 1),
                    mn_mod_out(&E, 2));
    }
    snprintf(path, sizeof path, "%s/mod_%s.wav", dir, name);
    write_wav(path, BUF, frames);
    printf("%s\n", path);
}

int main(int argc, char **argv)
{
    static const char *const N[7] = {"wndr", "tri", "jitt", "smth", "cross", "eg1_wav", "eg2_m1rt"};
    const char *dir = argc > 1 ? argv[1] : ".";
    char path[512];
    FILE *csv;
    int i;
    snprintf(path, sizeof path, "%s/mods.csv", dir);
    csv = fopen(path, "w");
    if (csv)
        fprintf(csv, "file,t,m1,m2,m3\n");
    for (i = 0; i < 7; i++)
        render(dir, N[i], i, csv);
    if (csv)
        fclose(csv);
    return 0;
}

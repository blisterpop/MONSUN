/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MONSUN) */
/* SPIRAL – Noten, der Takt (intern oder MIDI-Clock) und die Schnittstelle. Teil von spiral_core.c
 * (SPIRAL: MONSUN's 32-step note sequencer is removed; the tempo stays for the synced modulators and the delay) */

void mn_init(mn_engine *e, float sr, mn_patch *pt)
{
    int i;
    char *z = (char *)e;
    for (i = 0; i < (int)sizeof *e; i++)
        z[i] = 0;
    e->sr = sr;
    e->pt = pt;
    e->note = -1;
    e->rs = 0x6C8E9CF5u;
    e->nz_rs = 0x1F123BB5u;              /* SPIRALED: NOISE's, and JITT's for each EG (MONSUN's rs stays as it was) */
    e->fe.rs = 0x3C6EF372u;
    e->ae.rs = 0xA54FF53Au;
    e->bend_range = 2.0f;
    e->pitch = e->pitch_to = 48.0f;
    e->sp_p3 = 0.5f;                     /* SPIRAL: saw 3 half a cycle on (the Max device's 445 Hz start) */
    for (i = 0; i < 3; i++)
        e->mod[i].rs = 0x2545F491u * (uint32_t)(i + 1) + 12345u;
    e->u_ftype = -1;                     /* SPIRALED: the first voice_update clears the filter it picks */
    e->dirty = 1;
}

void mn_changed(mn_engine *e) { e->dirty = 1; }

/* ---- die Ereignisse: aus der Hauptschleife in den Ring, im Audio-Teil ausgeführt ---- */
static void ev_push(mn_engine *e, int type, int a, int b)
{
    uint32_t w = e->ev_w;
    if (w - e->ev_r >= MN_NEV)
        return;                          /* voll: verworfen */
    e->ev[w % MN_NEV].type = (uint8_t)type;
    e->ev[w % MN_NEV].a = (uint8_t)a;
    e->ev[w % MN_NEV].b = (uint8_t)b;
    e->ev_w = w + 1;
}
void mn_note_on(mn_engine *e, int note, int vel) { ev_push(e, MEV_ON, note & 127, vel < 1 ? 1 : vel & 127); }
void mn_note_off(mn_engine *e, int note) { ev_push(e, MEV_OFF, note & 127, 0); }
void mn_all_off(mn_engine *e) { ev_push(e, MEV_ALLOFF, 0, 0); }
void mn_midi_clock(mn_engine *e) { ev_push(e, MEV_CLOCK, 0, 0); }
void mn_freeze(mn_engine *e, int on) { e->freeze = on ? 1 : 0; }
void mn_hold(mn_engine *e, int on) { ev_push(e, MEV_HOLD, on ? 1 : 0, 0); }
void mn_bend(mn_engine *e, int v14) { ev_push(e, MEV_BEND, v14 & 127, (v14 >> 7) & 127); }

/* ---- Takt ---- */
float mn_bpm(const mn_engine *e)
{
    if (e->ext && e->ext_bpm > 0.0f)
        return e->ext_bpm;
    return (float)(e->pt->bpm < 30 ? 30 : e->pt->bpm > 300 ? 300 : e->pt->bpm);
}

/* ---- die Tasten: ein Stapel, die letzte gedrückte klingt (wie am Typhon) ---- */
static void stack_remove(mn_engine *e, int note)
{
    int i, j = 0;
    for (i = 0; i < e->nheld; i++)
        if (e->held[i] != note)
            e->held[j++] = e->held[i];
    e->nheld = j;
}
static void stack_push(mn_engine *e, int note)
{
    int i;
    stack_remove(e, note);
    if (e->nheld >= 12) {                /* voll: die älteste fällt raus */
        for (i = 1; i < 12; i++)
            e->held[i - 1] = e->held[i];
        e->nheld = 11;
    }
    e->held[e->nheld++] = (uint8_t)note;
}

/* SPIRALED: HOLD (latch). down[] = the keys really down. With HOLD on, letting go changes nothing (the note keeps
 * sounding); the first key after all were let go starts afresh (the latched notes are dropped). */
static void down_set(mn_engine *e, int note, int on)
{
    int i, j = 0;
    for (i = 0; i < e->ndown; i++)
        if (e->down[i] != note)
            e->down[j++] = e->down[i];
    e->ndown = j;
    if (on && e->ndown < 12)
        e->down[e->ndown++] = (uint8_t)note;
}
static int is_down(const mn_engine *e, int note)
{
    int i;
    for (i = 0; i < e->ndown; i++)
        if (e->down[i] == note)
            return 1;
    return 0;
}

static void key_on(mn_engine *e, int note, int vel)
{
    if (e->hold && e->ndown == 0)
        e->nheld = 0;                    /* SPIRALED: HOLD: a new phrase, the latched notes go */
    down_set(e, note, 1);
    stack_push(e, note);
    voice_on(e, note, (float)vel * (1.0f / 127.0f), 0);
    mods_step_restart(e);                /* die Step-Modulatoren beginnen mit jeder Note von vorn */
}

static void key_off(mn_engine *e, int note)
{
    int was;
    down_set(e, note, 0);
    if (e->hold)
        return;                          /* SPIRALED: HOLD: it keeps sounding */
    was = e->nheld;
    stack_remove(e, note);
    if (was == e->nheld)
        return;                          /* war keine gespielte */
    if (e->nheld > 0) {
        int top = e->held[e->nheld - 1];
        if (top != e->note)
            voice_on(e, top, e->vel, 0);  /* zurück zur vorigen Taste */
        return;
    }
    voice_off(e);
}

/* SPIRALED: HOLD off: the latched notes that aren't really down are let go */
static void hold_set(mn_engine *e, int on)
{
    int i, j = 0, top;
    e->hold = on;
    if (on || e->nheld == 0)
        return;
    top = e->held[e->nheld - 1];
    for (i = 0; i < e->nheld; i++)
        if (is_down(e, e->held[i]))
            e->held[j++] = e->held[i];
    e->nheld = j;
    if (j == 0)
        voice_off(e);
    else if (e->held[j - 1] != top)
        voice_on(e, e->held[j - 1], e->vel, 0);
}

/* 24 Pulse pro Viertel: das Tempo gemessen */
static void clock_tick(mn_engine *e)
{
    if (e->last_clock) {
        uint32_t d = e->counter - e->last_clock;
        if (d > 0u && (float)d < e->sr) {
            float b = e->sr * 60.0f / ((float)d * 24.0f);
            if (b >= 20.0f && b <= 400.0f)
                e->ext_bpm = e->ext_bpm <= 0.0f ? b : e->ext_bpm * 0.9f + b * 0.1f;
        }
    }
    e->last_clock = e->counter ? e->counter : 1u;
    e->ext = 1;
}

static void events(mn_engine *e)
{
    while (e->ev_r != e->ev_w) {
        const mn_ev *v = &e->ev[e->ev_r % MN_NEV];
        switch (v->type) {
        case MEV_ON: key_on(e, v->a, v->b); break;
        case MEV_OFF: key_off(e, v->a); break;
        case MEV_ALLOFF:
            e->nheld = 0;
            e->ndown = 0;
            voice_off(e);
            break;
        case MEV_CLOCK: clock_tick(e); break;
        case MEV_HOLD: hold_set(e, v->a); break;
        case MEV_BEND: e->bend = (float)(((int)v->b << 7 | v->a) - 8192) / 8192.0f * e->bend_range; break;
        default: break;
        }
        e->ev_r++;
    }
}

void mn_render(mn_engine *e, float *l, float *r, int n)
{
    float *out = e->mono;
    int done = 0;
    if (n > 256)
        n = 256;
    events(e);
    if (e->dirty)
        voice_update(e);
    if (e->ext && (float)(e->counter - e->last_clock) > e->sr * 0.5f)
        e->ext = 0;                      /* eine halbe Sekunde ohne Clock: wieder das eigene Tempo */
    while (done < n) {
        int chunk = n - done;
        voice_render(e, out + done, chunk);
        done += chunk;
    }
    fx_render(e, out, l, r, n);
    e->counter += (uint32_t)n;
}

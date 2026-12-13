# SPIRALED

A monophonic synth firmware for the M-VAVE FM-1 by **blisterpop** (Jimmy Lem). Its voice is Jimmy's **Spiral**, a Max
for Live synth from February 2025; around it, the filter, envelopes, modulators, effects and screens of
[MONSUN](https://github.com/swtdr34mz-afk/MONSUN) by swtdr34mz, which this is a fork of. Built on
[fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp).

Unofficial, and a work in progress: no sequencer, no drum machine, made to be played from the keys or driven over MIDI.

## The voice

Spiral, as in the Max device (v0.4): three raw saws at the note (no band-limiting, the grit is wanted), one of them
multiplied by a **logarithmic spiral**, cos(2πx)·e^(2x) (one coordinate of a spiral whose radius grows about 7.4 times
per turn), and the result run through a biquad filter whose own
coefficients are driven by audio. Then a hard clip, and from there into MONSUN's ladder.

| Knob | What it does |
| --- | --- |
| **BLEND** | The plain saw against the saw times the spiral |
| **JUICE** | An offset into the filter and how hard saw 2 drives it (0 .. 5) |
| **SPIN** | The spiral's speed, 0 .. 1000 Hz |
| **WARP** | The sine that sets the filter's first coefficient, 0 .. 100 Hz (its phase pushed by saw 2) |

The idea came from the logarithmic and Archimedean spirals on a "Mathematical Curves" page in one of the Wooden Books
compendiums, which Jimmy was reading while building the Max device in February 2025.

The defaults are the knobs in Jimmy's `Spiral-A` Live set (59 %, 2.9, 685 Hz, 71 Hz). **VCO LVL** sets how hard the
clipped Spiral drives the filter.

The filter is MONSUN's 24 dB **ladder low-pass** (after Antti Huovilainen), four saturating stages at twice the sample
rate; it self-oscillates and tracks the keys. Two ADSRs, for the filter and the amp; **FILTER TIME** and **AMP TIME**
scale a whole envelope, up to 10 times slower or 6 times faster. Glide (always, or AUTO: only legato), legato, VCF FFM,
velocity to cutoff and level.

If the FM-1 runs short of time (the load over 88 % for a second), it drops the filter's oversampling by itself and
shows **ECO**.

## The modulators

Three, M1 to M3: each has one source, and its own level to each of 13 destinations at once (CV, CV1, CV2, WAV, CUT,
VCA, FX1, FFM, FX2, FX3, RES, EGL, HPF). WAV moves BLEND. Pitch levels are fine around zero and reach ±24 semitones.

| Mode | K2 | K3 | K4 |
| --- | --- | --- | --- |
| LFO | RATE | WAVE: TRI, SQUARE, PULSE 25, TRAPEZ, CHAOS SAW | FADE (+ in, - out, far left: one cycle) |
| ENV | A | D/R | S |
| RANDOM | RATE | LAG | PROB |
| STEP | # (1..16 steps) | STEP | ->LVL |

Their second page: **DEST** (choose a destination), **LVL** (its level), **SYNC** (FREE, KEY, BPM, BPM KEY), and in
STEP mode **RATE**. With SYNC on FREE, the rates run 0.02 .. 50 Hz; on BPM, they are note lengths from **16 BARS** to
**1/128**. The step modulator starts over with each note you play.

## Tempo

From incoming **MIDI clock** whenever it arrives (half a second without it, and the tempo is its own again), otherwise
**TEMPO** on the GLOBAL page, saved with each preset. It sets the synced modulators and the delay. MIDI START / STOP do
nothing: there is nothing to start.

## The effects

A 2-pole **high-pass** (HP CUT on the filter page), then

- **FX1** HARD CLIP, FOLDBACK, S-CURVE, TRI CLIP, SHRED, BIT CRUSH: GAIN, LVL, MIX (for the crusher: RATE, BITS)
- **FX2** CHORUS, ENSEMBLE, FLANGER: DEPTH, SPD, MIX; WIDTH and FEED on FX MORE
- **FX3** DELAY (left and right times), PING PONG, LARGE REV, SOFT REV (PRE, SIZE): MIX; FEED and DAMP (- low-pass,
  + high-pass) on FX MORE. Delay times are free or in tempo (DLY SYNC: 1/2 .. 1/128), up to 1 s.

## Pages

| Button | Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- | --- |
| HOME | **PANEL** | BLEND | JUICE | SPIN | WARP |
| HOME again | **PANEL 2** | FILTER TIME | AMP TIME | VCO LVL | |
| SEL | **FILTER** | CUTOFF | RESON | EG LEVEL | HP CUT |
| ENV | **FILTER EG** (ENV again: **AMP EG**) | ATTACK | DECAY | SUSTAIN | RELEASE |
| LFO | **M1**, **M1 DEST**, **M2**, **M2 DEST**, **M3**, **M3 DEST** | MODE / DEST | (by mode) / LVL | (by mode) / SYNC | (by mode) / RATE (STEP) |
| EDIT | **SET** | GLIDE | VCO LVL | VCF TRACK | VCF FFM |
| EDIT again | **SET 2** | VCA LVL | LEGATO | GLIDE MODE | HP RES |
| FX | **FX1**, **FX2**, **FX3**, **FX MORE** | TYPE | | | MIX |
| GLO | **GLOBAL** | TEMPO | VEL>CUT | VEL>VCA | DLY SYNC |
| GLO again | **SETTINGS** | BEND (semitones) | MIDI CH | VELOCITY (on / fixed) | |

## Controls

| Control | What it does |
| --- | --- |
| SELECT | CUTOFF, on every page |
| PRESET | The 16 preset slots (loads at once; changes not saved are left behind) |
| SAVE | Save: PRESET picks the slot, SAVE again saves (any other button cancels) |
| REC | Held 1 s: the factory preset |
| OCT- / OCT+ | The keys' octave |
| ALGORITHM, SEQ, PLAY, ARP | Free (MONSUN's STORM, sequencer, GROOVE and HOLD are gone) |

The sound you are working on saves itself once no note is sounding; the slots only with SAVE. The 16 factory presets
are still MONSUN's (MONSUN, DARKSUB, ACIDRN, ...), played through Spiral; SPIRALED's own come later.

## MIDI CC

Every knob on the pages below from MIDI CC (any channel, or the one set on SETTINGS), MONSUN's scheme: each page's
K1-K4 in the pages' order from CC 20, going on at CC 102 after the eleventh page; 0..127 spread over the knob's range.

| page | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| PANEL | 20 | 21 | 22 | 23 |
| FILTER | 24 | 25 | 26 | 27 |
| FILTER EG | 28 | 29 | 30 | 31 |
| AMP EG | 32 | 33 | 34 | 35 |
| M1 | 36 | 37 | 38 | 39 |
| M2 | 40 | 41 | 42 | 43 |
| M3 | 44 | 45 | 46 | 47 |
| SET | 48 | 49 | 50 | 51 |
| SET 2 | 52 | 53 | 54 | 55 |
| FX1 DIST | 56 | 57 | 58 | 59 |
| FX2 ENHANCE | 60 | 61 | 62 | 63 |
| FX3 REFLECT | 102 | 103 | 104 | 105 |
| FX MORE | 106 | 107 | 108 | 109 |
| PANEL 2 | 110 | 111 | 112 | |

**PROGRAM CHANGE** 0..15 picks the slot. The pages that only pick (M DEST, GLOBAL, SETTINGS) are left out, so SYNC and
the STEP RATE have no CC.

## The sound core

`dsp/` is plain C with no tie to the FM-1. To hear it on a computer:

    cc -O2 -Idsp dsp/spiral_core.c tools/render_demo.c -lm -o render_demo && ./render_demo .
    cc -O2 -Idsp dsp/spiral_core.c tools/spiral_render.c -lm -o spiral_render && ./spiral_render .

`render_demo` plays every preset; `spiral_render` plays the `Spiral-A` clip for comparison with the Max device;
`tools/knobcheck.c` turns every parameter from one end to the other and measures what changes.

## Building

    git clone --recursive https://github.com/blisterpop/Spiraled
    X0X_FONTSET=terminus python3 fm1-base/tools/build.py . --host
    build/host/spiraled_host tests/basic.txt build/host

GitHub Actions builds the installable `.fwsc` (spiraled-firmware) and the `.rfm1` for the players (spiraled-rfm1) on every
pull request and push to main (Actions tab > the run > Artifacts). Releases only come from a `v*` tag pushed by hand.
Firmware identity: `FM-1_315` (dev builds `FM-1_31500`).

## Licence

MPL-2.0. MONSUN © 2026 swtdr34mz; the Spiral voice and the SPIRALED changes © 2026 blisterpop. See
[CREDITS.md](CREDITS.md). Unofficial: not made by or connected with M-VAVE or Dreadbox.

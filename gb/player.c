#pragma bank 12
/* The music player and the sound effects (in the bank of the music, music.c). common.c has the entry points that map this bank:
   snd_tick runs once per frame.
   Voices: 0 melody (square 2), 1 harmony (square 1, silent while an effect uses that channel), 2 bass (wave), 3 drums (noise). */
#include <gb/gb.h>
#include <gb/hardware.h>
#include "common.h"

#define END 0xFF
#define HOLD 0x7E                          /* no new note: the one before rings on */
#define NV 4
/* periods from C3 up; the wave channel sounds an octave lower with the same number */
static const uint16_t period[48] = {1046,1102,1155,1205,1253,1297,1339,1379,1417,1452,1486,1517,1547,1575,1602,1627,1650,1673,1694,1714,1732,1750,1767,1783,1797,1812,1825,1837,1849,1860,1871,1881,1890,1899,1907,1915,1923,1930,1936,1943,1949,1954,1959,1964,1969,1974,1978,1982};
extern const Song songs[], jingles[];
extern const uint8_t noises[][2];
extern const uint8_t s_coin[], s_bling[], s_reveal[], s_magic[], s_goal[], s_fair[], s_good[], s_great[], s_new[], n_open[], n_close[];

const Song *sg;                           /* what is playing: a song, or a jingle (jbusy), after which the song begins again */
const uint8_t *const *ord[NV];            /* the current bar of each voice, 0: silent */
const uint8_t *vp[NV];
uint8_t cnt[NV];
static uint8_t len[NV];                   /* the length that holds until the bar gives another */
uint8_t song_now = M_NONE;                /* (these are not static: the tests read them) */
static uint8_t jbusy;
static const uint8_t *fx, *nx;            /* effects: a melody on square 1, a sequence of noises */
static uint8_t wt, w1, w2;                /* the bass is struck like a string: half as loud after w1 frames, a quarter after w2 */
static uint8_t fxcnt, nxcnt, fxenv, hold, nhold;    /* hold: frames that square 1 / the noise channel still belong to an effect */

static void sq1(uint8_t n, uint8_t duty, uint8_t env) {
    uint16_t f = period[n - 1];
    NR10_REG = 0; NR11_REG = duty; NR12_REG = env; NR13_REG = (uint8_t)f; NR14_REG = 0x80 | (uint8_t)(f >> 8);
}
static void noise(uint8_t env, uint8_t poly) { NR41_REG = 0; NR42_REG = env; NR43_REG = poly; NR44_REG = 0x80; }
static void play(uint8_t v, uint8_t n, uint8_t len) {
    uint16_t f;
    if (n == HOLD) return;
    f = n ? period[n - 1] : 0;
    if (v == 0) {
        if (!n) { NR22_REG = 0; NR24_REG = 0x80; return; }
        NR21_REG = sg->duty; NR22_REG = sg->env; NR23_REG = (uint8_t)f; NR24_REG = 0x80 | (uint8_t)(f >> 8);
    } else if (v == 1) {
        if (hold || fx) return;
        if (n) sq1(n, sg->hduty, sg->henv); else { NR12_REG = 0; NR14_REG = 0x80; }
    } else if (v == 2) {
        NR30_REG = 0;
        wt = 255;
        if (n) {
            NR30_REG = 0x80; NR32_REG = 0x20; NR33_REG = (uint8_t)f; NR34_REG = 0x80 | (uint8_t)(f >> 8);
            wt = 0; w1 = len > 60 ? 20 : len / 3; w2 = len > 64 ? 48 : (len >> 1) + (len >> 2);
        }
    } else if (n && !nhold && !nx) noise(noises[n - 1][0], noises[n - 1][1]);
}
static void start(const Song *s) {
    sg = s;
    for (uint8_t v = 0; v < NV; v++) { ord[v] = s->v[v]; if (ord[v]) vp[v] = *ord[v]; cnt[v] = 1; }
}
static void silence(void) { for (uint8_t v = 0; v < NV; v++) { ord[v] = 0; play(v, 0, 0); } }

void snd_tick(void) {
    uint8_t v;
    if (hold) hold--;
    if (nhold) nhold--;
    if (fx && !--fxcnt) {
        if (*fx == END) { fx = 0; NR12_REG = 0; NR14_REG = 0x80; }
        else { sq1(fx[0], 0x80, fxenv); fxcnt = fx[1]; fx += 2; }
    }
    if (nx && !--nxcnt) {
        if (*nx == END) nx = 0;
        else { noise(noises[nx[0] - 1][0], noises[nx[0] - 1][1]); nxcnt = nx[1]; nx += 2; }
    }
    if (wt < 254) { wt++; if (wt == w1) NR32_REG = 0x40; if (wt == w2) NR32_REG = 0x60; }
    for (v = 0; v < NV; v++) {
        if (!ord[v] || --cnt[v]) continue;
        if (*vp[v] == END) {
            if (!*++ord[v]) {
                if (jbusy) {                      /* the jingle's voices all end together */
                    jbusy = 0; silence();
                    if (song_now != M_NONE && !(opts & OPT_QUIET)) start(&songs[song_now]);
                    return;
                }
                ord[v] = sg->v[v];
            }
            vp[v] = *ord[v];
        }
        if (*vp[v] & 0x80) len[v] = *vp[v]++ & 0x7F;
        cnt[v] = len[v] * sg->unit;
        play(v, *vp[v]++, cnt[v]);
    }
}
/* the calls below come with interrupts off */
void p_music(uint8_t id) {
    if (id == song_now) return;
    song_now = id;
    if (id == M_NONE) { jbusy = 0; silence(); }
    else if (!jbusy) { silence(); if (!(opts & OPT_QUIET)) start(&songs[id]); }       /* else it begins after the jingle */
}
void p_jingle(uint8_t id) { silence(); jbusy = 1; start(&jingles[id]); }
uint8_t p_busy(void) { return jbusy; }

static void ch1(uint8_t sweep, uint8_t env, uint16_t f) {
    fx = 0; hold = (env >> 4) * (env & 7) + 2;
    NR10_REG = sweep; NR11_REG = 0x80; NR12_REG = env; NR13_REG = (uint8_t)f; NR14_REG = 0x80 | (uint8_t)(f >> 8);
}
static void ch4(uint8_t env, uint8_t poly) { nx = 0; nhold = 8; noise(env, poly); }
static void tune(const uint8_t *p, uint8_t env) { fx = p; fxcnt = 1; fxenv = env; }
void p_sfx(uint8_t id) {
    switch (id) {
        case SFX_MOVE: ch1(0x00, 0x51, 1950); break;
        case SFX_OK: ch1(0x15, 0xA2, 1750); break;
        case SFX_ERR: ch1(0x00, 0x93, 1180); ch4(0x92, 0x6E); break;
        case SFX_BACK: ch1(0x1D, 0x62, 1800); break;
        case SFX_STEP: ch4(0x21, 0x42); break;                       /* hardly more than a hint of a step */
        case SFX_GOAL: tune(s_goal, 0xC3); break;
        case SFX_UNDO: ch1(0x2E, 0x93, 1900); break;
        case SFX_COIN: tune(s_coin, 0xB2); break;
        case SFX_REVEAL: tune(s_reveal, 0x82); break;
        case SFX_PAGE: ch4(0x31, 0x21); break;
        case SFX_TYPE: ch1(0x00, 0x41, 1980); break;
        case SFX_MAGIC: tune(s_magic, 0xC2); break;
        case SFX_TALK: ch1(0x00, 0x41, talk_pitch); break;
        case SFX_BARK: ch1(0x2C, 0xB1, 1450); ch4(0x71, 0x52); break;
        case SFX_WIND: ch4(0x53, 0x55); break;
        case SFX_BLING: tune(s_bling, 0xA1); break;
        case SFX_OPEN: ch1(0x76, 0x37, 700); NR11_REG = 0; nx = n_open; nxcnt = 1; break;        /* the latch, then it swings on creaking hinges */
        case SFX_FAIR: tune(s_fair, 0x92); break;
        case SFX_FAIR + 1: tune(s_good, 0xA2); break;
        case SFX_FAIR + 2: tune(s_great, 0xB2); break;
        case SFX_NEW: tune(s_new, 0xC3); break;
        case SFX_CLOSE: nx = n_close; nxcnt = 1; break;
    }
}
void p_init(void) {
    static const uint8_t wave[16] = {0xAC,0xEF,0xFF,0xFE,0xEE,0xDD,0xCB,0xAA,0x98,0x77,0x65,0x43,0x21,0x00,0x13,0x58}      /* a sine with a little of the next two harmonics */;
    NR52_REG = 0x80; NR50_REG = 0x77; NR51_REG = 0xFF; NR30_REG = 0;
    for (uint8_t i = 0; i < 16; i++) ((volatile uint8_t *)0xFF30)[i] = wave[i];
}

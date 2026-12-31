/* what all the minigames share: text, pictures, sounds, the pad (main.c) */
#ifndef COMMON_H
#define COMMON_H
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>
#include <rand.h>
/* background tiles: 0-127 the font, 128-143 below, 144-255 the game's own. Sprite tiles: 0-119 the game's */
#define T_WHITE 128
#define T_LIGHT 129
#define T_DARK 130
#define T_BLACK 131
#define T_FRAME 132
#define T_HEART 140
#define T_NOHEART 141
#define T_FULL 142
#define T_EMPTY 143
#define T_GAME 144
enum { S_MOVE, S_OK, S_BAD, S_WIN, S_LOSE, S_TICK, S_DROP, S_FALL };
extern uint8_t k, kn, quit, win;       /* keys held, keys just pressed; the player wants out; texts go to the window */
extern uint8_t lives; extern uint16_t score;
extern uint8_t clock;
void joy(void) NONBANKED;                              /* waits for the next frame and reads the pad; SELECT: pause */
void wait(uint8_t n) NONBANKED;
void wait_key(void) NONBANKED;
void at(uint8_t x, uint8_t y, const char *s) NONBANKED;
void line(uint8_t y, const char *s) NONBANKED;           /* the whole line: text and blanks */
void num(uint8_t x, uint8_t y, uint16_t n, uint8_t w) NONBANKED;     /* w: right-aligned in so many places; 0: from the left */
uint8_t numlen(uint16_t n) NONBANKED;
void put(uint8_t x, uint8_t y, uint8_t t) NONBANKED;
void fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t t) NONBANKED;
void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h) NONBANKED;
void screen_off(void) NONBANKED;           /* dark, no sprites, an empty page */
void screen_on(void) NONBANKED;
void hud(uint8_t y) NONBANKED;                           /* score and hearts */
void miss(void) NONBANKED;                             /* a heart less, with its sound */
uint8_t rnd(uint8_t n) NONBANKED;
void sfx(uint8_t s) NONBANKED;
void face(uint8_t who, uint8_t x, uint8_t y) NONBANKED;      /* a host's portrait; tiles 144-159 */
void figure(uint8_t who, uint8_t tile) NONBANKED;     /* a host's two pictures as sprite tiles */
void spr16(uint8_t s, uint8_t tile, uint8_t x, uint8_t y) NONBANKED;     /* sprites s..s+3, screen coordinates */
void hide(uint8_t s, uint8_t n) NONBANKED;
extern const uint8_t font[], common_t[], pause_t[], faces[], figures[];
void menu(void) BANKED; uint8_t intro(uint8_t g) BANKED; void result(uint8_t g) BANKED; void scores_load(void) BANKED;
void g_rush(void) BANKED; void g_tauto(void) BANKED; void g_sieve(void) BANKED; void g_euclid(void) BANKED;
void g_nim(void) BANKED; void g_stack(void) BANKED; void g_fetch(void) BANKED; void g_domino(void) BANKED;
extern uint8_t game;
#endif

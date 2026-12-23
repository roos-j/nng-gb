/* Small proportional text on the maps (smalltext.c): the window's first six rows are a bitmap, drawn in RAM and shown
   through tiles 0-119 at 0x9000, where the text screens have their font (text_mode loads it again). */
#ifndef SMALLTEXT_H
#define SMALLTEXT_H
#include <stdint.h>
#include <gb/gb.h>
#include "modemem.h"
#define ST_ROWS 6
#define ST_BUF (MM.raw + 2600)                      /* 960 bytes behind the map's cells (at most 2464) */
#define HUD_TXT(i) ((char *)MM.raw + 3560 + 48 * (i))     /* the bottom line's two texts (hud() in common.c; the tests read them) */
void sm_init(void) BANKED;                          /* display off: the window's cells, all tiles empty */
void sm_clear(void) BANKED;
uint8_t sm_text(uint8_t x, uint8_t y, const char *s) BANKED;     /* s in RAM; '\t': the rest is flush right; returns the end */
uint8_t sm_width(const char *s) BANKED;
void sm_centre(uint8_t y, const char *s, uint8_t big) BANKED;    /* big: twice the size */
void sm_show(uint8_t row, uint8_t rows) BANKED;     /* put these tile rows on the screen */
void sm_cells(uint8_t x0, uint8_t x1, uint8_t y) BANKED;         /* only the tiles under a letter at pixel y */
void hud_draw(void) BANKED;                         /* the bottom line from HUD_TXT */
#define WIN_TOP (144 - ST_ROWS * 8)
void win_slide(uint8_t up) BANKED;                  /* the panel comes up (1) or goes down to the bottom line's height (0) */
#endif

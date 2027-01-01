/* Sandbox mode UI (sb_ui.c bank 27, sb_ui2.c bank 42). */
#ifndef SB_UI_H
#define SB_UI_H
#include <stdint.h>
#include "sb_syn.h"

typedef struct {
    char name[13];
    uint16_t cur, cline, scroll, crow, err_tok, ck_tok, ck_row;   /* ck: a token that begins a line above the picture, and its row: drawing starts there */
    uint8_t pend_indent, dirty, readonly, fsel;
    uint8_t last_err, last_ok, last_run; uint16_t first_err;
    char status[21];
    uint8_t file, piece, npiece;    /* a file of the library that is longer than the token buffer: its number, the first of the three pieces here, how many there are (else 0) */
    char hist[6][14];               /* names typed on the keyboard (most recent first) */
    uint8_t dir, sel, sel0;         /* (kept when a file is opened) the folder shown in the file manager: 0 the top level, 1.. the user's, DIR_BASIC, DIR_LEVELS; the row; that of the top level */
} EdState;

typedef struct {
    uint8_t items[NTOK + 4], nitems, have[17];
    uint16_t cand_off[32]; uint8_t ncand; uint16_t cand_top;
    uint16_t vt_len; uint8_t nuser, lm_select;
} UiScratch;

/* sb_ui.c */
void ui_glyphs(void) BANKED;
uint8_t ui_glyph(const char **pp) BANKED;
/* string arguments may come from any bank (the NONBANKED wrappers copy them) */
uint8_t ui_put(uint8_t x, uint8_t y, const char *s, uint8_t inv) NONBANKED;
void ui_status(const char *s) NONBANKED;
void ui_help(const char *s) NONBANKED;
uint8_t ui_width_w(const char *s) BANKED;
uint8_t ui_put_w(uint8_t x, uint8_t y, const char *s, uint8_t inv) BANKED;
void ui_status_w(const char *s) BANKED;
void ui_help_w(const char *s) BANKED;
void ui_clear_rows(uint8_t y0, uint8_t y1) BANKED;
void ui_tok_text(uint16_t i, char *buf) BANKED;
void ed_draw(void) BANKED;
void ed_draw_text(void) BANKED;
void ed_left(void) BANKED;
void ed_right(void) BANKED;
void ed_up(void) BANKED;
void ed_down(void) BANKED;
void ed_insert(const Tk *tk) BANKED;
void ed_backspace(void) BANKED;
void ed_newline(void) BANKED;
void ed_indent(int8_t d) BANKED;
void sb_main(void) BANKED;

/* the user's files: SRAM bank 15. 'S' 'H', how many files; FS_MAXF entries; the folders' names (they lie at the front, 0: none); the files' bytes.
   A name is there once, whatever the folder: import knows no folders */
#define FS_BANK 15
#define FS_MAGIC ((uint8_t *)0xA000)
#define FS_N (*(uint8_t *)0xA002)
#define FS_ENT ((FsEnt *)0xA004)
#define FS_MAXF 20
#define FS_MAXD 8
#define FS_DIRS ((char *)(0xA004 + FS_MAXF * sizeof(FsEnt)))      /* 12 bytes each */
#define FS_DATA (0xA004 + FS_MAXF * sizeof(FsEnt) + FS_MAXD * 12)
#define FS_END 0xB714
typedef struct { char name[12]; uint16_t off, len; uint8_t dir; } FsEnt;
#define DIR_BASIC 254
#define DIR_LEVELS 253

/* sb_ui2.c */
void fs_init(void) BANKED;
uint8_t ui_files(void) BANKED;
#endif

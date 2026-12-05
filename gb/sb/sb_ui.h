/* Sandbox mode UI (sb_ui.c bank 27, sb_ui2.c bank 42). */
#ifndef SB_UI_H
#define SB_UI_H
#include <stdint.h>
#include "sb_syn.h"

typedef struct {
    char name[13];
    uint16_t cur, cline, scroll, crow, nrows, err_tok;
    uint8_t pend_indent, dirty, readonly, fsel;
    uint8_t last_err, last_ok, last_run; uint16_t first_err;
    char status[21];
    char hist[6][14];               /* names typed on the keyboard (most recent first) */
} EdState;

typedef struct {
    uint8_t items[124], nitems, have[16];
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
void ed_left(void) BANKED;
void ed_right(void) BANKED;
void ed_up(void) BANKED;
void ed_down(void) BANKED;
void ed_insert(const Tk *tk) BANKED;
void ed_backspace(void) BANKED;
void ed_newline(void) BANKED;
void ed_indent(int8_t d) BANKED;
void sb_main(void) BANKED;

/* sb_ui2.c */
void fs_init(void) BANKED;
uint8_t ui_files(void) BANKED;
#endif

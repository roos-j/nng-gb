/* bank 0: UI text helpers taking strings from any bank (sb_ui.c) */
#include <gb/gb.h>
#include <stdint.h>
#include "sbstatic.h"

/* UI text from any bank (sb_ui.c) */
uint8_t ui_width_w(const char *s) BANKED;
uint8_t ui_put_w(uint8_t x, uint8_t y, const char *s, uint8_t inv) BANKED;
void ui_status_w(const char *s) BANKED;
void ui_help_w(const char *s) BANKED;
#define ui_buf (SBS->v.ui_buf)
static void ui_copy(const char *s) { uint8_t i; for (i = 0; i < 63 && s[i]; i++) ui_buf[i] = s[i]; ui_buf[i] = 0; }
uint8_t ui_put(uint8_t x, uint8_t y, const char *s, uint8_t inv) NONBANKED { ui_copy(s); return ui_put_w(x, y, ui_buf, inv); }
void ui_status(const char *s) NONBANKED { ui_copy(s); ui_status_w(ui_buf); }
void ui_help(const char *s) NONBANKED { ui_copy(s); ui_help_w(ui_buf); }


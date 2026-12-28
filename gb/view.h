/* The proof view (view.c) and the step log it shows. */
#ifndef VIEW_H
#define VIEW_H
#include <stdint.h>
#include <gb/gb.h>
#define VL 48                   /* lines at most */
#define VIEW_ROWS 12            /* lines on screen */
#define AUTO_SCROLL 255
/* the lines, end to end: line k is t[off[k]] .. t[off[k+1]-1]; a line that starts with two spaces continues the one above;
   before that there may be 0x80 + how far the line is indented */
typedef struct { uint16_t off[VL + 1]; uint8_t t[sizeof(MM.p.vlines) - 2 * (VL + 1)]; } ViewText;
extern uint8_t nvl, view_scroll, proof_steps;
void build_state_view(void) BANKED;
void draw_state_area(void) BANKED;
void view_rule(void) BANKED;
void view_keys(uint8_t k) BANKED;
/* the steps of the current proof as Lean-like text, in cartridge RAM bank 14 (the sandbox's otherwise): SL_N entries, each SL_W chars, then how many goals
   there were (+ 0x80: "have h : P := by"), then which such facts are open (log_step in shop.c): the line is indented by as many places */
#define LOG_BANK 14
#define SLOG ((char *)0xA000)
#define SL_N 128
#define SL_W 48
#define SL_S 50
#define LOG_AT(i) (SLOG + (uint16_t)((uint8_t)(i) % SL_N) * SL_S)
#endif

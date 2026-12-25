/* The proof view (view.c) and the step log it shows. */
#ifndef VIEW_H
#define VIEW_H
#include <stdint.h>
#include <gb/gb.h>
#define VL 40                   /* lines at most */
#define VIEW_ROWS 12            /* lines on screen */
#define AUTO_SCROLL 255
/* the lines, end to end: line k is t[off[k]] .. t[off[k+1]-1]; a line that starts with two spaces continues the one above */
typedef struct { uint16_t off[VL + 1]; uint8_t t[800 - 2 * (VL + 1)]; } ViewText;
extern uint8_t nvl, view_scroll, proof_steps;
void build_state_view(void) BANKED;
void draw_state_area(void) BANKED;
void view_rule(void) BANKED;
void view_keys(uint8_t k) BANKED;
/* the steps of the current proof as Lean-like text, in cartridge RAM bank 0 (SL_N entries of SL_W chars), between the
   save files (up to 0xA470) and the elaborator's work space (0xA800) */
#define SLOG ((char *)0xA470)
#define SL_N 24
#define SL_W 38
#endif

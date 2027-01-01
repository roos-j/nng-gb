#pragma bank 36
/* Pages of text and listings in the small font (view.c draws the lines) */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "vwf.h"
#define X0 1          /* left margin */
extern uint8_t vw_small, vw_paged;
#include "npc.h"
uint8_t page_key;
/* A line that begins with C_CODE is a line of a real Lean listing: the spaces after it count, and what does not fit into one line goes
   on further in. Such a line is not parted between two pages */
static uint8_t only_code, cut_off;       /* stop behind the listing; the text goes on behind the buffer */
static uint16_t flow(const char *s, uint16_t n, uint8_t who, uint8_t draw) {
    uint16_t i = 0, from, end, k, start = 0;
    uint8_t r = 0, x, w, c, m, l, fast = SKIP, in = 0;
    while (i < n && r <= vw_last) {
        c = s[i];
        if (c == C_PARA) { if (only_code) return i; in = 0; i++; if (r) r++; continue; }
        if (c == C_NL) { in = 0; i++; r++; continue; }
        x = who != 255 && r < 5 ? 42 : X0;               /* beside the portrait */
        if (c == C_CODE) { start = i++; while (i < n && s[i] == ' ') { x += 5; i++; } in = x + 9; }
        else if (c == ' ') { i++; continue; }
        else if (in) x = in;
        for (from = k = i, end = 0, w = x; ; k++) {
            if (k == n) { end = n; break; }
            c = s[k];
            if (c == C_PARA || c == C_NL || c == C_CODE) { end = k; break; }
            if (w + vw_adv6[c & 0x7F] > VW_W + 1 && c != ' ') break;
            w += vw_adv6[c & 0x7F];
            if (c == ' ') end = k; else if (((c & 0x7F) == '_' || (c & 0x7F) == ',') && !end) end = 0;
        }
        if (k == n && cut_off) { if (in && start) i = start; break; }     /* the text goes on behind the buffer */
        if (!end) end = k;                               /* a word longer than the line */
        if (in && start && end < n && r == vw_last) {    /* the last row, and the line goes on: all of it on the next page */
            for (k = end; k < n && s[k] == ' '; k++) ;
            if (k < n && s[k] != C_CODE && s[k] != C_PARA) return start;
        }
        l = end - from;
        if (draw) {
            if (who != 255 && !fast) for (m = 3; m < l && !fast; m += 3) {
                vw_put(r, x, (const uint8_t *)s + from, m);
                talk_pitch = npc_pitch(who) + ((s[from + m] & 7) << 3);
                if (m & 1) sfx(SFX_TALK);
                page_key = getkey() & (J_A | J_B | J_START | J_SELECT | J_DOWN);
                fast = page_key != 0;
            }
            vw_put(r, x, (const uint8_t *)s + from, l);
        }
        i = end; r++;
        if (i < n && s[i] == C_NL) i++;
    }
    if (draw) vw_end();
    return i;
}
uint16_t vw_page(const char *s, uint16_t n, uint8_t who, uint8_t draw) BANKED {
    vw_begin(3, 12); vw_paged = 1;
    page_key = 0; only_code = 0; cut_off = n == PAGE_MAX;
    if (draw && who != 255) { vw_end(); flush(); if (draw == 2) face_show(who, 3); wait_release(); }
    return flow(s, n, who, draw);
}
/* with the normal font: the listing at s in the small font, from this row of the screen on */
uint16_t vw_code(const char *s, uint16_t n, uint8_t row, uint8_t more, uint8_t draw) BANKED {
    vw_small = 1;
    vw_begin(row, vw_plain == 3 && row < 11 ? 6 : 17 - row); vw_paged = 1;
    only_code = 1; cut_off = more;
    return flow(s, n, 255, draw);
}

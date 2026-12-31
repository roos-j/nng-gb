#pragma bank 27
/* Sandbox mode UI, part 1: text output with Lean symbols, the file manager and the token editor. */
#include <gb/gb.h>
#include <string.h>
#include "sb.h"
#include "sb_syn.h"
#include "sb_elab.h"
#include "sbstatic.h"
#include "sb_ui.h"
#include "../common.h"

/* ---------------------------------------------------------------- glyphs */
/* extra glyphs (replacing coin/star/... while in sandbox mode): λ ⟨ ⟩ ✝, and ~ (its own slot is part of a
   button icon) in place of ⇒ */
#define G_TILDE 22
static const uint8_t extra_glyphs[5][8] = {
    {0x20, 0x10, 0x10, 0x28, 0x28, 0x44, 0x82, 0x00},
    {0x0C, 0x18, 0x30, 0x60, 0x30, 0x18, 0x0C, 0x00},
    {0x30, 0x18, 0x0C, 0x06, 0x0C, 0x18, 0x30, 0x00},
    {0x10, 0x10, 0x7C, 0x10, 0x10, 0x10, 0x00, 0x00},
    {0x00, 0x00, 0x62, 0xF6, 0xBC, 0x18, 0x00, 0x00},
};
void ui_glyphs(void) BANKED {
    uint8_t i, r, buf[16];
    for (i = 0; i < 5; i++) {
        uint8_t s = i < 4 ? 27 + i : G_TILDE;
        for (r = 0; r < 8; r++) buf[2 * r] = buf[2 * r + 1] = extra_glyphs[i][r];
        set_bkg_data(s, 1, buf);
        for (r = 0; r < 16; r++) buf[r] = ~buf[r];
        set_bkg_data(128 + s, 1, buf);
    }
}
/* next glyph of an UTF-8 string (font code), advancing *p */
uint8_t ui_glyph(const char **pp) BANKED {
    const uint8_t *p = (const uint8_t *)*pp;
    uint8_t c = p[0], g = '?', n = 1;
    if (c < 0x80) { g = c == '~' ? G_TILDE : c; }
    else if (c == 0xC2 && p[1] == 0xB7) { g = 26; n = 2; }            /* · */
    else if (c == 0xC2 && p[1] == 0xAC) { g = 20; n = 2; }            /* ¬ */
    else if (c == 0xC3 && p[1] == 0x97) { g = 23; n = 2; }            /* × */
    else if (c == 0xCE && p[1] == 0xBB) { g = 27; n = 2; }            /* λ */
    else if (c == 0xE2) {
        uint16_t w = (uint16_t)p[1] << 8 | p[2];
        n = 3;
        switch (w) {
        case 0x8692: g = C_RARR; break;     /* → */
        case 0x8690: g = C_LARR; break;     /* ← */
        case 0x8880: g = C_ALL; break;      /* ∀ */
        case 0x8883: g = C_EX; break;       /* ∃ */
        case 0x89A0: g = C_NE; break;       /* ≠ */
        case 0x89A4: g = C_LE; break;       /* ≤ */
        case 0x89A5: g = 14; break;         /* ≥ */
        case 0x88A7: g = C_AND; break;      /* ∧ */
        case 0x88A3: g = '|'; break;       /* ∣ */
        case 0x88A8: g = C_OR; break;       /* ∨ */
        case 0x8694: g = 21; break;         /* ↔ */
        case 0x8AA2: g = C_TURN; break;     /* ⊢ */
        case 0x9FA8: g = 28; break;         /* ⟨ */
        case 0x9FA9: g = 29; break;         /* ⟩ */
        case 0x9C9D: g = 30; break;         /* ✝ */
        case 0x8495: g = C_NAT; break;      /* ℕ */
        case 0x8898: g = 'o'; break;        /* ∘ */
        case 0x80A2: g = '*'; break;        /* • */
        case 0x8A95: g = '+'; break;        /* ⊕ */
        case 0x8988: g = G_TILDE; break;        /* ≈ */
        case 0x8B86: g = '*'; break;        /* ⋆ */
        case 0x80A6: g = G_TILDE; break;        /* … */
        default:
            if (p[1] == 0x82 && p[2] >= 0x80 && p[2] <= 0x89) g = '0' + p[2] - 0x80;   /* ₀..₉ */
        }
    } else { n = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2; }
    *pp += n;
    return g;
}
uint8_t ui_width_w(const char *s) BANKED { uint8_t w = 0; while (*s) { ui_glyph(&s); w++; } return w; }
/* draw an UTF-8 string; returns the number of cells used */
uint8_t ui_put_w(uint8_t x, uint8_t y, const char *s, uint8_t inv) BANKED {
    uint8_t x0 = x;
    while (*s && x < 20) scr[y][x++] = ui_glyph(&s) | inv;
    return x - x0;
}
void ui_clear_rows(uint8_t y0, uint8_t y1) BANKED { for (; y0 <= y1; y0++) memset(scr[y0], ' ', 20); }
void ui_status_w(const char *s) BANKED { ui_clear_rows(16, 16); ui_put_w(0, 16, s, 0); }
void ui_help_w(const char *s) BANKED { ui_clear_rows(17, 17); put_keys(scr[17] + 1, scr[17] + 20, s, INV); { uint8_t x; for (x = 0; x < 20; x++) scr[17][x] |= INV; } }

/* text of token i */
void ui_tok_text(uint16_t i, char *buf) BANKED {
    Tk t;
    tk_get(i, &t);
    switch (t.k) {
    case TK_FIX: tok_text(t.v, buf, 24); return;
    case TK_ID: name_str(t.v, buf, 40); return;
    case TK_STR: buf[0] = '"'; name_str(t.v, buf + 1, 38); strcat(buf, "\""); return;
    case TK_NUM: {
        uint16_t v = t.v; char tmp[6]; uint8_t k = 5;
        tmp[5] = 0;
        do { tmp[--k] = '0' + v % 10; v /= 10; } while (v);
        strcpy(buf, tmp + k);
        return;
    }
    case TK_BIG: big_to_str(t.v, buf, 40); return;
    }
    buf[0] = 0;
}
static uint8_t no_space_after(const Tk *t) {
    return t->k == TK_FIX && (t->v == K_LPAREN || t->v == K_LBRACK || t->v == K_LBRACE || t->v == K_LANGLE || t->v == K_AT || t->v == K_DOT);
}
static uint8_t no_space_before(const Tk *t) {
    return t->k == TK_FIX && (t->v == K_RPAREN || t->v == K_RBRACK || t->v == K_RBRACE || t->v == K_RANGLE || t->v == K_COMMA || t->v == K_DOT);
}

/* progress bar while checking a file (rows 16-17); redrawn only when it grows */
void ui_progress(uint16_t done, uint16_t total) BANKED {
    uint8_t n = total ? (uint8_t)((done * 20u) / total) : 20, i, pct;   /* token positions: < 3276 */
    if (n > 20) n = 20;
    if (SBS->ss.progress == n + 1) return;
    SBS->ss.progress = n + 1;
    pct = n * 5;
    memset(scr[16], ' ', 20);
    memcpy(scr[16], "Checking...", 11);
    if (pct >= 100) { scr[16][16] = '1'; scr[16][17] = '0'; scr[16][18] = '0'; }
    else { if (pct >= 10) scr[16][17] = '0' + pct / 10; scr[16][18] = '0' + pct % 10; }
    scr[16][19] = '%';
    for (i = 0; i < 20; i++) scr[17][i] = i < n ? (' ' | INV) : C_HLINE;
    flush();
}

/* ---------------------------------------------------------------- editor */
#define ED_TOP 1
#define ED_ROWS 15
#define ED (SBS->ed)

static void tk_line_of(uint16_t i, uint16_t *line) { Tk t; tk_get(i, &t); *line = t.line; }

/* layout: draw rows [scroll, scroll+ED_ROWS) and find the cursor row */
static void caret(uint16_t r, uint8_t c) {
    if (r >= ED.scroll && r < ED.scroll + ED_ROWS && c < 20) scr[ED_TOP + r - ED.scroll][c] = '_' | INV;
    ED.crow = r;
}
void ed_draw_text(void) BANKED {
    uint16_t i, line = 0xFFFF, row = 0;
    uint8_t col = 0, indent = 0, first = 1;
    Tk t, prev;
    char buf[44];
    ui_clear_rows(ED_TOP, ED_TOP + ED_ROWS - 1);
    ED.crow = 0xFFFF;
    prev.k = TK_END;
    i = 0;
    if (ED.ck_tok && ED.cur > ED.ck_tok && ED.ck_row <= ED.scroll) { i = ED.ck_tok; row = ED.ck_row; }      /* nothing before it has changed: that happens at the cursor */
    else ED.ck_tok = 0;
    for (; i < ntoks; i++) {
        uint8_t w, sp;
        tk_get(i, &t);
        if (t.line != line) {
            if (line == 0xFFFF && i) ;
            else if (line == 0xFFFF) {
                if (ED.cur == 0 && ED.cline < t.line) caret(ED.cline, ED.pend_indent);
                row = t.line;
            } else {
                if (ED.cur == i && ED.cline != t.line) {
                    if (ED.cline == line) caret(row, col);
                    else caret(row + (ED.cline - line), ED.pend_indent);
                }
                row += t.line > line ? t.line - line : 1;
            }
            line = t.line;
            if (row > ED.scroll + ED_ROWS && ED.crow != 0xFFFF) return;            /* below the picture */
            if (row + 8 <= ED.scroll && i < ED.cur) { ED.ck_tok = i; ED.ck_row = row; }
            indent = t.col > 16 ? 16 : t.col;
            col = indent; first = 1;
        }
        ui_tok_text(i, buf);
        w = ui_width_w(buf);
        sp = (!first && !no_space_after(&prev) && !no_space_before(&t)) ? 1 : 0;
        if (col + sp + w > 20 && !first) { row++; col = indent + 2; sp = 0; }
        col += sp;
        if (ED.cur == i && ED.cline == t.line) ED.crow = row;
        if (row >= ED.scroll && row < ED.scroll + ED_ROWS) {
            uint8_t inv = (ED.cur == i && ED.cline == t.line) || ED.err_tok == i ? INV : 0;
            ui_put_w(col, ED_TOP + row - ED.scroll, buf, inv);
        }
        col += w; if (col > 20) col = 20;
        first = 0;
        prev = t;
    }
    if (ED.cur == ntoks) {
        if (!ntoks) caret(ED.cline, ED.pend_indent);
        else if (ED.cline == line) caret(row, col);
        else caret(row + (ED.cline - line), ED.pend_indent);
    }
}
void ed_draw(void) BANKED {
    uint8_t k;
    for (k = 0; k < 3; k++) {
        ed_draw_text();
        if (ED.crow == 0xFFFF) break;
        if (ED.crow < ED.scroll) { ED.scroll = ED.crow; continue; }
        if (ED.crow >= ED.scroll + ED_ROWS) { ED.scroll = ED.crow - ED_ROWS + 1; continue; }
        break;
    }
    ui_clear_rows(0, 0);
    ui_put_w(1, 0, ED.name, 0);
    if (ED.dirty) ui_put_w(1 + strlen(ED.name), 0, "*", 0);
    if (ED.readonly) ui_put_w(14, 0, "[view]", 0);
    {
        uint8_t x; for (x = 0; x < 20; x++) scr[0][x] |= INV;
    }
    ui_status_w(ED.status);
    ui_help_w(ED.readonly ? "B:back START:menu" : "A:+ B:- SEL:nl START:menu");
    flush();
}

/* ---------------------------------------------------------------- cursor movement */
static uint16_t line_of(uint16_t i) { uint16_t l; tk_line_of(i, &l); return l; }
void ed_left(void) BANKED {
    if (ED.cur > 0 && line_of(ED.cur - 1) == ED.cline) { ED.cur--; return; }
    if (ED.cur > 0) ED.cline = line_of(ED.cur - 1);
    else if (ED.cline > 0 && ntoks == 0) ED.cline--;
}
void ed_right(void) BANKED {
    if (ED.cur < ntoks && line_of(ED.cur) == ED.cline) {
        ED.cur++;
        return;
    }
    if (ED.cur < ntoks) ED.cline = line_of(ED.cur);
}
static void goto_line(uint16_t target, uint8_t k) {
    /* position on line target: before its k-th token (or its end) */
    uint16_t i;
    for (i = 0; i < ntoks && line_of(i) < target; i++) {}
    if (i < ntoks && line_of(i) == target) {
        while (k-- && i < ntoks && line_of(i) == target) i++;
        ED.cur = i; ED.cline = target;
        return;
    }
    if (i > 0) { ED.cur = i; ED.cline = line_of(i - 1); return; }
    ED.cur = 0; ED.cline = 0;
}
static uint8_t index_in_line(void) {
    uint8_t k = 0; uint16_t i = ED.cur;
    while (i > 0 && line_of(i - 1) == ED.cline) { i--; k++; }
    return k;
}
void ed_up(void) BANKED {
    uint16_t l = ED.cline;
    uint8_t k = index_in_line();
    uint16_t i = ED.cur;
    while (i > 0 && line_of(i - 1) >= l) i--;
    if (i == 0) { ED.cur = 0; if (ntoks) ED.cline = line_of(0); return; }
    goto_line(line_of(i - 1), k);
}
void ed_down(void) BANKED {
    uint8_t k = index_in_line();
    uint16_t i = ED.cur;
    while (i < ntoks && line_of(i) <= ED.cline) i++;
    if (i >= ntoks) { ED.cur = ntoks; if (ntoks) ED.cline = line_of(ntoks - 1); return; }
    goto_line(line_of(i), k);
}

/* ---------------------------------------------------------------- edits */
static uint8_t line_indent(uint16_t line) {
    uint16_t i;
    Tk t;
    for (i = 0; i < ntoks; i++) { tk_get(i, &t); if (t.line == line) return t.col; if (t.line > line) break; }
    return ED.cline == line ? ED.pend_indent : 0;
}
/* the indentation a new line after `line` should get */
static uint8_t smart_indent(uint16_t line) {
    uint16_t i, last = 0xFFFF;
    Tk t;
    uint8_t ind = line_indent(line);
    for (i = 0; i < ntoks; i++) { tk_get(i, &t); if (t.line == line) last = i; if (t.line > line) break; }
    if (last != 0xFFFF) {
        tk_get(last, &t);
        if (t.k == TK_FIX && (t.v == K_BY || t.v == K_ASSIGN || t.v == K_WHERE || t.v == K_WITH || t.v == K_DARROW || t.v == K_CDOT)) return ind + 2;
        tk_get(0, &t);
        { Tk f; uint16_t j; for (j = 0; j < ntoks; j++) { tk_get(j, &f); if (f.line == line) break; }
          if (f.k == TK_FIX && j < ntoks && (f.v == K_DEF || f.v == K_THEOREM || f.v == K_INDUCTIVE || f.v == K_STRUCTURE || f.v == K_EXAMPLE) && ind == 0) return 2; }
    }
    return ind;
}
void ed_insert(const Tk *src) BANKED {
    Tk t;
    uint8_t first = !(ED.cur > 0 && line_of(ED.cur - 1) == ED.cline);
    memcpy(&t, src, sizeof t);
    t.line = ED.cline;
    if (first) {
        /* becomes the first token of its line: takes the line's indentation */
        if (ED.cur < ntoks && line_of(ED.cur) == ED.cline) { Tk o; tk_get(ED.cur, &o); t.col = o.col; }
        else t.col = ED.pend_indent;
    }
    tk_insert(ED.cur, &t);
    ED.cur++;
    tk_fix_cols();
    ED.dirty = 1;
}
void ed_backspace(void) BANKED {
    if (ED.cur > 0 && line_of(ED.cur - 1) == ED.cline) {
        Tk d;
        uint8_t was_first = !(ED.cur > 1 && line_of(ED.cur - 2) == ED.cline);
        tk_get(ED.cur - 1, &d);
        tk_delete(ED.cur - 1);
        ED.cur--;
        if (was_first) {
            if (ED.cur < ntoks && line_of(ED.cur) == ED.cline) { Tk n; tk_get(ED.cur, &n); n.col = d.col; tk_set(ED.cur, &n); }
            else ED.pend_indent = d.col;
        }
        tk_fix_cols();
        ED.dirty = 1;
        return;
    }
    /* at the start of a line: join it with the previous line */
    if (ED.cur > 0) {
        uint16_t pl = line_of(ED.cur - 1), d = ED.cline - pl;
        if (d) {
            tk_shift_lines(ED.cur, -(int16_t)d);
            ED.cline = pl;
            tk_fix_cols();
            ED.dirty = 1;
        }
    } else if (ED.cline > 0) {
        tk_shift_lines(0, -(int16_t)ED.cline);
        ED.cline = 0;
        ED.dirty = 1;
    }
}
void ed_newline(void) BANKED {
    uint8_t ind = smart_indent(ED.cline);
    if (ED.cur < ntoks && line_of(ED.cur) == ED.cline && ED.cur > 0 && line_of(ED.cur - 1) == ED.cline) {
        /* split the line before the cursor token */
        Tk t;
        tk_shift_lines(ED.cur, 1);
        tk_get(ED.cur, &t); t.col = ind; tk_set(ED.cur, &t);
        ED.cline++;
        tk_fix_cols();
    } else if (ED.cur < ntoks && line_of(ED.cur) == ED.cline) {
        /* at the start of a line: an empty line above */
        tk_shift_lines(ED.cur, 1);
        ED.pend_indent = ind;
        return;
    } else {
        /* at the end of a line: a new line after it */
        tk_shift_lines(ED.cur, 1);
        ED.cline++;
        ED.pend_indent = ind;
    }
    ED.dirty = 1;
}
void ed_indent(int8_t d) BANKED {
    uint16_t i;
    Tk t;
    for (i = 0; i < ntoks; i++) {
        tk_get(i, &t);
        if (t.line == ED.cline) {
            int16_t c = (int16_t)t.col + d;
            t.col = c < 0 ? 0 : c > 30 ? 30 : c;
            tk_set(i, &t);
            tk_fix_cols();
            ED.dirty = 1;
            return;
        }
    }
    { int16_t c = (int16_t)ED.pend_indent + d; ED.pend_indent = c < 0 ? 0 : c > 30 ? 30 : c; }
}

/* ---------------------------------------------------------------- main loop */
void sb_main(void) BANKED {
    ENABLE_RAM;
    memset(&SBS->ed, 0, sizeof(EdState));
    memset(&SBS->ss, 0, sizeof(Sess));
    ui_glyphs();
    sb_init();
    fs_init();
    for (;;) {
        volatile uint8_t more = 1;                  /* whatever fails outside of a check (no room for a name or a token) ends here, and not with a jump to nowhere */
        SB_CATCH_BEGIN
            more = ui_files();
        SB_CATCH_ELSE
        SB_CATCH_END
        if (!more) break;
    }
}

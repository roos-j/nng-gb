#pragma bank 42
/* Sandbox mode UI, part 2: file storage, the file manager, next-token menu, name/number entry
   (preset / history / keyboard), running Lean and the message viewer. */
#include <gb/gb.h>
#include <string.h>
#include <stddef.h>
#include "sb.h"
#include "sb_syn.h"
#include "sb_elab.h"
#include "sbstatic.h"
#include "sb_ui.h"
#include "sbfiles.h"
#include "../common.h"

#define ED (SBS->ed)
#define US (SBS->u.ui)
#define last_err (ED.last_err)
#define last_ok (ED.last_ok)
#define last_run (ED.last_run)
#define first_err_pos (ED.first_err)
#define vt_len (US.vt_len)
#define ncand (US.ncand)
#define cand_off (US.cand_off)
#define cand_top (US.cand_top)
#define items (US.items)
#define nitems (US.nitems)
#define have (US.have)
#define nuser (US.nuser)
#define lm_select (US.lm_select)
void out_err_scratch(uint16_t pos) BANKED;

/* ---------------------------------------------------------------- file storage (SRAM bank 15) */
static FsEnt *fe(uint8_t i) { sb_ram_bank(FS_BANK); return FS_ENT + i; }
/* up to build 73: 'S' 'F', at most 10 files, 16 bytes each (no folder), then the bytes */
#define OLD_DATA 0xA0A4
static void fs_convert(void) {
    uint8_t i;
    uint16_t t = OLD_DATA;
    FsEnt e;
    e.dir = 0;
    for (i = 0; i < FS_N; i++) { memcpy(&e, (uint8_t *)0xA004 + i * 16, 16); if (e.off + e.len > t) t = e.off + e.len; }
    memmove((uint8_t *)FS_DATA, (uint8_t *)OLD_DATA, t - OLD_DATA);
    for (i = FS_N; i; i--) { memcpy(&e, (uint8_t *)0xA004 + (i - 1) * 16, 16); e.off += FS_DATA - OLD_DATA; memcpy(FS_ENT + i - 1, &e, sizeof e); }
}
/* up to build 74 there were fewer tokens: "#print axioms" (behind the 39 words) and the divisor sign (behind the symbols, before the names of tactics) are new */
static void tok_convert(uint8_t *p, uint16_t len) {
    uint8_t *e = p + len, n;
    while (p < e && *p) {
        n = *p;
        if (n == 1) p += 2;
        else if (n == 2 || n == 4) p += 2 + p[1];
        else if (n == 3) { p++; while (*p++ & 0x80) ; }
        else { n -= 0x10; *p++ += n >= 88 ? 2 : n >= 39 ? 1 : 0; }
    }
}
void fs_init(void) BANKED {
    uint8_t i;
    sb_ram_bank(FS_BANK);
    if (FS_MAGIC[0] == 'S' && FS_MAGIC[1] == 'H' && FS_N <= FS_MAXF) return;
    if (FS_MAGIC[0] != 'S' || (FS_MAGIC[1] != 'F' && FS_MAGIC[1] != 'G') || FS_N > (FS_MAGIC[1] == 'F' ? 10 : FS_MAXF)) { FS_N = 0; FS_MAGIC[1] = 'F'; }
    if (FS_MAGIC[1] == 'F') { fs_convert(); memset(FS_DIRS, 0, FS_MAXD * 12); }
    for (i = 0; i < FS_N; i++) tok_convert((uint8_t *)FS_ENT[i].off, FS_ENT[i].len);
    FS_MAGIC[0] = 'S'; FS_MAGIC[1] = 'H';
}
static uint8_t fs_n(void) { sb_ram_bank(FS_BANK); return FS_N; }
static uint16_t fs_tail(void) {
    uint8_t i, n = fs_n();
    uint16_t t = FS_DATA;
    for (i = 0; i < n; i++) { FsEnt *e = fe(i); if (e->off + e->len > t) t = e->off + e->len; }
    return t;
}
static int8_t fs_find(const char *name) {
    uint8_t i, n = fs_n();
    for (i = 0; i < n; i++) { FsEnt *e = fe(i); if (!strncmp(e->name, name, 12)) return i; }
    return -1;
}
static void fs_delete(uint8_t i) {
    FsEnt d;
    uint8_t k, n = fs_n();
    uint16_t t = fs_tail();
    memcpy(&d, fe(i), sizeof d);
    sb_ram_bank(FS_BANK);
    memmove((uint8_t *)d.off, (uint8_t *)(d.off + d.len), t - (d.off + d.len));
    for (k = 0; k < n; k++) { FsEnt *e = fe(k); if (e->off > d.off) e->off -= d.len; }
    memmove(FS_ENT + i, FS_ENT + i + 1, (n - i - 1) * sizeof(FsEnt));
    FS_N = n - 1;
}
/* copy len bytes from SRAM bank sb:src to bank db:dst (through a small buffer) */
static void xcopy(uint8_t db, uint16_t dst, uint8_t sbk, uint16_t src, uint16_t len) {
    uint8_t buf[32];
    while (len) {
        uint8_t n = len > 32 ? 32 : len;
        sb_ram_bank(sbk); memcpy(buf, (uint8_t *)src, n);
        sb_ram_bank(db); memcpy((uint8_t *)dst, buf, n);
        src += n; dst += n; len -= n;
    }
}
static uint8_t fs_save(const char *name, uint8_t sbk, uint16_t src, uint16_t len) {
    int8_t i = fs_find(name);
    uint8_t dir = ED.dir > FS_MAXD ? 0 : ED.dir;
    uint16_t t = fs_tail() + len;
    if (i >= 0) { dir = fe(i)->dir; t -= FS_ENT[i].len; }      /* it takes the place of the old one */
    if (t > FS_END || (i < 0 && fs_n() >= FS_MAXF)) return 0;
    if (i >= 0) fs_delete(i);
    t = fs_tail();
    xcopy(FS_BANK, t, sbk, src, len);
    {
        FsEnt *e = fe(fs_n());
        memset(e->name, 0, 12); strncpy(e->name, name, 11);
        e->off = t; e->len = len; e->dir = dir;
    }
    sb_ram_bank(FS_BANK); FS_N++;
    return 1;
}

/* ---------------------------------------------------------------- small widgets */
static void title(const char *s) {
    uint8_t x;
    cls();
    ui_put(1, 0, s, INV);
    for (x = 0; x < 20; x++) scr[0][x] |= INV;
}
/* left and right in a list, as in the lists of the game: to the first or last line in sight, then to the end of the list */
static uint8_t skip(uint8_t k, uint8_t sel, uint8_t top, uint8_t more, uint8_t n) {
    uint8_t e = top + more < n ? top + more : n - 1;
    sfx(SFX_MOVE);
    if (k & J_LEFT) return sel > top ? top : 0;
    return sel < e ? e : n - 1;
}
/* vertical menu of n items given by a callback; returns the index or 255 */
typedef void (*ItemFn)(uint8_t i, char *buf);
static void file_item(uint8_t i, char *buf);       /* the list of files: there SELECT tells what the sandbox is, and START is for what is the user's own (lm_select) */
void sandbox_doc(void) BANKED;         /* sb_doc.c */
static uint8_t list_menu(const char *head, uint8_t n, ItemFn item, uint8_t sel, const char *help) {
    uint8_t top = 0, i;
    char buf[24];
    wait_release();
    for (;;) {
        uint8_t k;
        if (sel < top) top = sel;
        if (sel >= top + 14) top = sel - 13;
        title(head);
        for (i = 0; i < 14 && top + i < n; i++) {
            item(top + i, buf);
            ui_put(1, 2 + i, buf, top + i == sel ? INV : 0);
            if (top + i == sel) putc_at(0, 2 + i, 3);
        }
        if (top > 0) putc_at(19, 1, C_UP);
        if (top + 14 < n) putc_at(19, 16, C_DOWN);
        ui_help(help);
        flush();
        while (!(k = getkey())) ;                 /* (drawn anew only when something has changed: so a button that is held repeats in time) */
        if (k & J_UP) { sel = sel ? sel - 1 : n - 1; sfx(SFX_MOVE); }
        if (k & J_DOWN) { sel = sel + 1 < n ? sel + 1 : 0; sfx(SFX_MOVE); }
        if (k & (J_LEFT | J_RIGHT)) sel = skip(k, sel, top, 13, n);
        lm_select = 0;
        if (k & (item == file_item ? J_A : J_A | J_START)) { sfx(SFX_OK); wait_release(); return sel; }
        if ((k & J_SELECT) && item == file_item) { sfx(SFX_OK); sandbox_doc(); }
        if ((k & J_START) && item == file_item) { lm_select = 1; wait_release(); return sel; }
        if (k & J_B) { sfx(SFX_BACK); wait_release(); return 255; }
    }
}
static uint8_t confirm(const char *q) {
    uint8_t k;
    title("Confirm");
    frame(0, 4, 19, 8); ui_put(1, 6, q, 0);
    ui_help("A:yes  B:no");
    flush();
    wait_release();
    for (;;) { k = getkey(); if (k & (J_A | J_START)) { wait_release(); return 1; } if (k & J_B) { wait_release(); return 0; } }
}
static void wait_key(void) { wait_release(); while (!(getkey() & (J_A | J_B | J_START))) {} wait_release(); }

/* ---------------------------------------------------------------- text viewer (scratch in bank 14) */
#define VT_BASE 0xA000      /* text (bank 14, the syntax arena is free while viewing) */
#define VT_END 0xAF00
#define VT_LINES ((uint16_t *)0xAF00)
#define VT_MAXL 128
static void vt_reset(void) { vt_len = 0; }
static void vt_add(const char *s) {
    while (*s && VT_BASE + vt_len < VT_END - 1) { sb_ram_bank(SYN_BANK); *(char *)(VT_BASE + vt_len++) = *s++; }
}
static void vt_show(const char *head) {
    uint16_t nl = 0, p = 0, top = 0;
    uint8_t i;
    char line[64];
    sb_ram_bank(SYN_BANK); *(char *)(VT_BASE + vt_len) = 0;
    /* wrap into lines of 20 cells */
    while (p < vt_len && nl < VT_MAXL) {
        uint8_t w = 0;
        uint16_t q = p, last_sp = 0;
        sb_ram_bank(SYN_BANK);
        VT_LINES[nl++] = p;
        for (;;) {
            char c;
            sb_ram_bank(SYN_BANK);
            c = *(char *)(VT_BASE + q);
            if (!c) { p = q; break; }
            if (c == '\n') { p = q + 1; break; }
            if (w == 20) { p = last_sp > p ? last_sp + 1 : q; break; }
            if (c == ' ') last_sp = q;
            { uint8_t b = (uint8_t)c; q += b < 0x80 ? 1 : b >= 0xF0 ? 4 : b >= 0xE0 ? 3 : 2; }
            w++;
        }
    }
    wait_release();
    for (;;) {
        uint8_t k;
        title(head);
        for (i = 0; i < 16 && top + i < nl; i++) {
            uint16_t a = VT_LINES[top + i], b;
            uint8_t n = 0;
            sb_ram_bank(SYN_BANK);
            b = top + i + 1 < nl ? VT_LINES[top + i + 1] : vt_len;
            while (a < b && n < 63) { char c; sb_ram_bank(SYN_BANK); c = *(char *)(VT_BASE + a++); if (c == '\n') break; line[n++] = c; }
            line[n] = 0;
            ui_put(0, 1 + i, line, 0);
        }
        if (top > 0) putc_at(19, 0, C_UP | INV);
        if (top + 16 < nl) putc_at(19 - cheat_on, 17, C_DOWN);
        ui_help("\x08\x09:scroll  B:back");
        flush();
        while (!(k = getkey())) ;
        if ((k & J_DOWN) && top + 16 < nl) top++;
        if ((k & J_UP) && top) top--;
        if (k & J_RIGHT) top = top + 16 < nl ? top + 15 : top;
        if (k & J_LEFT) top = top > 15 ? top - 15 : 0;
        if (k & (J_A | J_B | J_START)) { wait_release(); return; }
    }
}

/* ---------------------------------------------------------------- running Lean */
static void run_buffer(uint16_t cursor, uint16_t stop, uint16_t only) {
    uint16_t t, n;
    uint8_t i, k;
    uint16_t pos;
    char buf[8];
    /* serialize the buffer to the free end of the file storage */
    fs_init();
    t = fs_tail();
    ui_status("Saving buffer...");
    flush();
    {
        volatile uint8_t ok = 0;
        SB_CATCH_BEGIN
            n = tokens_save(FS_BANK, t, FS_END - t);
            ok = 1;
        SB_CATCH_ELSE
        SB_CATCH_END
        if (!ok) { strcpy(ED.status, "Storage full!"); return; }
    }
    ui_status("Checking...");
    flush();
    sb_init();
    sess_begin();
    SS.main_off = t; SS.main_len = n;
    SS.cursor = cursor; SS.stop_pos = stop; SS.only = only;
    SS.progress = 0xFF;
    ui_progress(0, 1);
    {
        volatile uint8_t ok = 0;
        SB_CATCH_BEGIN
            tokens_load(FS_BANK, t, n);
            last_err = sess_run_tokens();
            ok = 1;
        SB_CATCH_ELSE
        SB_CATCH_END
        if (!ok) { strcpy(ED.status, "Error: "); strncat(ED.status, sb_errmsg, 12); last_err = 1; }
    }
    last_run = 1;
    last_ok = 0; first_err_pos = 0xFFFF;
    for (i = 0; i < out_count(); i++) {
        if (!out_get(i, &k, &pos, buf, 2)) break;
        if (k == MSG_OK) last_ok++;
        if (k == MSG_ERR && first_err_pos == 0xFFFF) first_err_pos = pos;
    }
    ED.err_tok = first_err_pos;
    if (ED.cur > ntoks) ED.cur = ntoks;
    if (ED.cur < ntoks) { Tk tt; tk_get(ED.cur, &tt); ED.cline = tt.line; }
    else if (ntoks) { Tk tt; tk_get(ntoks - 1, &tt); ED.cline = tt.line; }
}
static void show_messages(uint8_t only_goal) {
    uint8_t i, k, any = 0;
    uint16_t pos;
    static const char *const kinds[] = {"ok ", "", "warning: ", "error: ", ""};
    char buf[200];
    vt_reset();
    for (i = 0; i < out_count(); i++) {
        if (!out_get(i, &k, &pos, buf, sizeof buf)) break;
        if (only_goal && k != MSG_GOAL) continue;
        if (!only_goal && k == MSG_GOAL) continue;
        any = 1;
        vt_add(kinds[k]); vt_add(buf); vt_add("\n");
        if (k != MSG_OK) vt_add("\n");
    }
    if (!any) vt_add(only_goal ? "No goals at the cursor\n(move into a tactic\nproof and try again)" : last_run ? "No messages." : "Not checked yet.");
    vt_show(only_goal ? "Goals" : "Messages");
}

/* ---------------------------------------------------------------- name / number entry */
#define CAND_BASE 0xA000     /* candidate strings in bank 14 */
#define CAND_MAX 32
static void cand_reset(void) { ncand = 0; cand_top = CAND_BASE; }
static void cand_get(uint8_t i, char *out) {
    uint8_t k = 0;
    uint16_t a = cand_off[i];
    for (; k < 15; k++) { char c; sb_ram_bank(SYN_BANK); c = *(char *)(a + k); out[k] = c; if (!c) return; }
    out[15] = 0;
}
static void cand_add(const char *s) {
    uint8_t i, l = strlen(s);
    char tmp[16];
    if (!l || l > 14 || ncand >= CAND_MAX) return;
    for (i = 0; i < ncand; i++) { cand_get(i, tmp); if (!strcmp(tmp, s)) return; }
    cand_off[ncand++] = cand_top;
    sb_ram_bank(SYN_BANK);
    memcpy((char *)cand_top, s, l + 1);
    cand_top += l + 1;
}
static const char *const preset_names[] = {"x", "y", "n", "m", "a", "b", "c", "h", "h1", "h2", "p", "q", "f", "k", "ih", "hx", "foo"};
static const char *const preset_consts[] = {"rfl", "Nat", "zero", "succ", "Nat.succ", "Nat.zero", "trivial", "id", "True", "False"};
static const char *const preset_nums[] = {"0", "1", "2", "3", "4", "5", "10", "37", "100"};
/* identifiers (or numbers) in the buffer between token a and b, most recent first */
static void cand_from_buffer(uint16_t a, uint16_t b, uint8_t nums) {
    char buf[44];
    Tk t;
    while (b > a) {
        b--;
        tk_get(b, &t);
        if ((!nums && t.k == TK_ID) || (nums && t.k == TK_NUM)) { ui_tok_text(b, buf); cand_add(buf); }
    }
}
static uint16_t cmd_start(uint16_t i) {
    Tk t;
    while (i > 0) {
        tk_get(i - 1, &t);
        if (t.k == TK_FIX && t.col == 0 && t.v < TOK_FIRST_SYM && (t.v <= K_IMPORT || t.v == K_H_CHECK || t.v == K_H_REDUCE || t.v == K_H_EVAL || t.v == K_H_PRINT || t.v == K_H_AXIOMS)) return i - 1;
        i--;
    }
    return 0;
}
static void build_cands(uint8_t mode, uint8_t nums, uint8_t term) {
    uint8_t i;
    cand_reset();
    if (mode == 0) {
        if (nums) { for (i = 0; i < sizeof(preset_nums) / 2; i++) cand_add(preset_nums[i]); return; }
        if (term) {
            cand_from_buffer(cmd_start(ED.cur), ED.cur, 0);
            for (i = 0; i < sizeof(preset_consts) / 2; i++) cand_add(preset_consts[i]);
        } else for (i = 0; i < sizeof(preset_names) / 2; i++) cand_add(preset_names[i]);
        return;
    }
    if (!nums) for (i = 0; i < 6; i++) if (ED.hist[i][0]) cand_add(ED.hist[i]);
    cand_from_buffer(0, ntoks, nums);
}
static const char kb_chars[7][11] = {"abcdefghij", "klmnopqrst", "uvwxyz._'!", "ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789?   "};
static const char kb_nums[2][11] = {"0123456789", "          "};
/* returns 1 with the chosen text in out */
static uint8_t entry_dialog(char *out, uint8_t nums, uint8_t term) {
    uint8_t mode = 0, sel = 0, kx = 0, ky = 0, len = 0;
    char cur[16], typed[16];
    typed[0] = 0;
    build_cands(0, nums, term);
    if (!ncand) { mode = 2; }
    wait_release();
    for (;;) {
        uint8_t k, i;
        title(nums ? "Enter a number" : "Enter a name");
        ui_put(1, 1, "PRESET", mode == 0 ? INV : 0);
        ui_put(8, 1, "HISTORY", mode == 1 ? INV : 0);
        ui_put(16, 1, "KEYS", mode == 2 ? INV : 0);
        if (mode < 2) {
            if (!ncand) ui_put(2, 5, "(nothing yet)", 0);
            else {
                uint8_t top = sel > 5 ? sel - 5 : 0;
                for (i = 0; i < 12 && top + i < ncand; i++) {
                    cand_get(top + i, cur);
                    ui_put(3, 3 + i, cur, top + i == sel ? INV : 0);
                    if (top + i == sel) putc_at(1, 3 + i, 3);
                }
            }
            ui_help("\x08\x09 A:ok SEL:mode");
        } else {
            ui_put(1, 3, ">", 0); ui_put(3, 3, typed, 0); putc_at(3 + len, 3, '_' | INV);
            for (i = 0; i < (nums ? 1 : 7); i++) {
                uint8_t x;
                for (x = 0; x < 10; x++) {
                    char c = nums ? kb_nums[i][x] : kb_chars[i][x];
                    putc_at(1 + 2 * x, 6 + 2 * i, (uint8_t)c | (i == ky && x == kx ? INV : 0));
                }
            }
            ui_help("A:type B:del START:ok");
        }
        flush();
        while (!(k = getkey())) ;
        if (k & J_SELECT) { mode = (mode + 1) % 3; sel = 0; build_cands(mode < 2 ? mode : 0, nums, term); sfx(SFX_MOVE); continue; }
        if (mode < 2) {
            if (ncand && (k & (J_LEFT | J_RIGHT))) sel = skip(k, sel, sel > 5 ? sel - 5 : 0, 11, ncand);
            if (k & J_UP) { if (ncand) sel = sel ? sel - 1 : ncand - 1; sfx(SFX_MOVE); }
            if (k & J_DOWN) { if (ncand) sel = sel + 1 < ncand ? sel + 1 : 0; sfx(SFX_MOVE); }
            if ((k & (J_A | J_START)) && ncand) { cand_get(sel, out); sfx(SFX_OK); wait_release(); return 1; }
            if (k & J_B) { sfx(SFX_BACK); wait_release(); return 0; }
        } else {
            uint8_t rows = nums ? 1 : 7;
            if (k & J_LEFT) kx = kx ? kx - 1 : 9;
            if (k & J_RIGHT) kx = kx < 9 ? kx + 1 : 0;
            if (k & J_UP) ky = ky ? ky - 1 : rows - 1;
            if (k & J_DOWN) ky = ky + 1 < rows ? ky + 1 : 0;
            if (k & J_A) {
                char c = nums ? kb_nums[ky][kx] : kb_chars[ky][kx];
                if (c != ' ' && len < 14) { typed[len++] = c; typed[len] = 0; sfx(SFX_TYPE); }
            }
            if (k & J_B) {
                if (len) { typed[--len] = 0; sfx(SFX_UNDO); }
                else { sfx(SFX_BACK); wait_release(); return 0; }
            }
            if ((k & J_START) && len) {
                strcpy(out, typed);
                if (!nums) {   /* remember it */
                    memmove(ED.hist[1], ED.hist[0], 5 * 14);
                    strcpy(ED.hist[0], typed);
                }
                sfx(SFX_OK); wait_release();
                return 1;
            }
        }
    }
}

/* ---------------------------------------------------------------- next-token menu */
#define IT_NAME 250
#define IT_NUM 251
#define IT_STR 252
static void add_item(uint8_t v) {
    if (v < NTOK) { if (have[v >> 3] & (1 << (v & 7))) return; have[v >> 3] |= 1 << (v & 7); }
    items[nitems++] = v;
}
static void item_text(uint8_t i, char *buf) {
    uint8_t v = items[i];
    if (v == IT_NAME) { strcpy(buf, "\xe2\x80\xb9name\xe2\x80\xba"); strcpy(buf, "<name...>"); return; }
    if (v == IT_NUM) { strcpy(buf, "<number...>"); return; }
    if (v == IT_STR) { strcpy(buf, "<\"symbol\"...>"); return; }
    tok_text(v, buf, 24);
}
static void sym_text(uint8_t i, char *buf) { tok_text(TOK_FIRST_SYM + 28 + i, buf, 24); }
static void suggest(void) {
    uint8_t cats, i, sel;
    Expected ex;
    Tk t;
    parse_expected(ED.cur);
    memcpy(&ex, &sb_expected, sizeof ex);
    cats = ex.cats;
    nitems = 0;
    memset(have, 0, sizeof have);
    if (cats & EX_TACTIC) {
        for (i = TOK_FIRST_TAC; i < NTOK; i++) add_item(i);
        add_item(K_CDOT); add_item(K_HAVE); add_item(K_SHOW); add_item(K_EXISTS);
    }
    if (cats & (EX_IDENT | EX_TERM | EX_FIELD | EX_LEVEL)) add_item(IT_NAME);
    if (cats & (EX_NUM | EX_TERM | EX_LEVEL)) add_item(IT_NUM);
    if (cats & EX_STR) add_item(IT_STR);
    for (i = 0; i < NTOK; i++) if (ex.toks[i >> 3] & (1 << (i & 7))) add_item(i);
    if (cats & EX_TERM) {
        static const uint8_t ts[] = {K_LPAREN, K_LANGLE, K_FUN, K_FORALL, K_SYM_EX, K_UNDER, K_AT, K_BY, K_SHOW, K_HAVE, K_LET, K_MATCH, K_TYPE, K_PROP, K_SORT, K_QUEST};
        for (i = 0; i < sizeof ts; i++) add_item(ts[i]);
        { uint8_t c = nt_count(); Notation nt; for (i = 0; i < c; i++) { nt_get(i, &nt); if (nt.kind == NT_PREFIX) add_item(nt.tok); } }
    }
    if (!nitems) for (i = 0; i < NTOK; i++) add_item(i);
    sel = list_menu("Insert", nitems, item_text, 0, "A:insert  B:back");
    if (sel == 255) return;
    memset(&t, 0, sizeof t);
    if (items[sel] == IT_NAME || items[sel] == IT_NUM) {
        char buf[16];
        uint8_t nums = items[sel] == IT_NUM;
        if (!entry_dialog(buf, nums, (cats & (EX_TERM | EX_FIELD)) != 0)) return;
        if (nums) {
            uint16_t v = 0; uint8_t j;
            for (j = 0; buf[j]; j++) v = v * 10 + buf[j] - '0';
            t.k = TK_NUM; t.v = v;
        } else { t.k = TK_ID; t.v = name_intern_w(buf); }
    } else if (items[sel] == IT_STR) {
        uint8_t s = list_menu("Notation symbol", NTOK - TOK_FIRST_SYM - 28 - (NTOK - TOK_FIRST_TAC), sym_text, 0, "A:ok  B:back");
        char buf[12];
        if (s == 255) return;
        buf[0] = ' '; tok_text(TOK_FIRST_SYM + 28 + s, buf + 1, 8); strcat(buf, " ");
        t.k = TK_STR; t.v = name_intern_w(buf);
    } else { t.k = TK_FIX; t.v = items[sel]; }
    ed_insert(&t);
}

/* ---------------------------------------------------------------- editor */
static uint8_t tab8(const uint8_t *p) { uint8_t b; sb_rom_copy(SBF_BANK, p, &b, 1); return b; }
static uint16_t tab16(const void *p) { uint16_t w; sb_rom_copy(SBF_BANK, p, &w, 2); return w; }
#define FIRST tab8(&sbf_first[ED.file])
/* piece i of the ROM, its tokens from place `at` on; the place after them */
static uint16_t ed_piece(uint8_t i, uint16_t at) {
    uint16_t len = tab16(&sbf_len[i]), j;
    const uint8_t *src = (const uint8_t *)tab16(&sbf_data[i]);
    uint8_t b[32], bank = tab8(&sbf_bank[i]);
    for (j = 0; j < len; j += 32) {
        uint8_t n = len - j < 32 ? len - j : 32;
        sb_rom_copy(bank, src + j, b, n);
        sb_ram_bank(SYN_BANK);
        memcpy((uint8_t *)0xA000 + j, b, n);
    }
    return tokens_at(SYN_BANK, 0xA000, len, at, tab16(&sbf_line[i]));
}
/* file ED.file of the ROM: all of it, or three pieces from ED.piece on */
static void ed_load_rom(void) {
    uint8_t i = FIRST + ED.piece, k = ED.npiece ? 3 : 1;
    sb_init();
    for (ntoks = 0; k; k--) ntoks = ed_piece(i++, ntoks);
}
/* a long file of the library: when the cursor comes near the end of what is here, the piece at the other end makes room for the next one, and everything stays where it is on the screen */
#define EDGE 100
/* the row of token i, the first of its line */
static uint16_t ed_row(uint16_t i) {
    uint16_t cur = ED.cur, cline = ED.cline, scroll = ED.scroll, r;
    Tk t;
    tk_get(i, &t);
    ED.cur = i; ED.cline = t.line; ED.scroll = t.line; ED.ck_tok = 0;
    ed_draw_text(); r = ED.crow - t.line;
    ED.cur = cur; ED.cline = cline; ED.scroll = scroll; ED.ck_tok = 0;
    return r;                          /* (without its line: that is by how much the lines before it are longer than a row) */
}
static void ed_window(void) {
    while (ED.npiece) {
        uint8_t fwd = ED.cur + EDGE >= ntoks && ED.piece + 3 < ED.npiece, i;
        volatile uint8_t ok = 0;
        uint16_t n;
        if (!fwd && (ED.cur >= EDGE || !ED.piece)) return;
        if (!fwd) ED.piece--;
        i = FIRST + ED.piece;
        n = tab8(&sbf_ntok[i]);
        if (fwd) { ED.scroll -= ed_row(n); ED.piece++; }
        SB_CATCH_BEGIN
            ntoks -= fwd ? n : tab8(&sbf_ntok[i + 3]);
            sb_ram_bank(SYN_BANK);
            if (fwd) { memmove((Tk *)TK_ADDR, (Tk *)TK_ADDR + n, ntoks * sizeof(Tk)); ntoks = ed_piece(i + 3, ntoks); }
            else { memmove((Tk *)TK_ADDR + n, (Tk *)TK_ADDR, ntoks * sizeof(Tk)); ed_piece(i, 0); ntoks += n; }
            ok = 1;
        SB_CATCH_ELSE
        SB_CATCH_END
        if (!ok) ed_load_rom();        /* no room for more names: without those of the pieces that are gone */
        if (fwd) ED.cur -= n; else { ED.cur += n; ED.scroll += ed_row(n); }
        ED.err_tok = 0xFFFF;
    }
}
static void ed_open(uint8_t idx, uint8_t builtin) {
    volatile uint8_t ok = 0;
    memset(&ED, 0, offsetof(EdState, hist));
    ED.err_tok = 0xFFFF;
    last_run = 0;
    SB_CATCH_BEGIN
        if (builtin) {
            char nm[16];
            const char *p;
            sb_rom_copy(SBF_BANK, &sbf_name[idx], &p, 2);
            sb_rom_copy(SBF_BANK, p, nm, 12);
            nm[12] = 0;
            strcpy(ED.name, nm);
            ED.readonly = 1;
            ED.file = idx;
            idx = tab8(&sbf_first[idx + 1]) - tab8(&sbf_first[idx]);
            if (idx > 1) ED.npiece = idx;
            ed_load_rom();
        } else if (idx == 255) {
            sb_init();
            ntoks = 0;
        } else {
            FsEnt e;
            memcpy(&e, fe(idx), sizeof e);
            memcpy(ED.name, e.name, 12); ED.name[12] = 0;
            sb_init();
            tokens_load(FS_BANK, e.off, e.len);
        }
        ok = 1;
    SB_CATCH_ELSE
        ntoks = 0;
    SB_CATCH_END
    if (!ok) strcpy(ED.status, "file too long");
    if (ntoks) { Tk t; tk_get(0, &t); ED.cline = t.line; }
}
static uint8_t ed_save(uint8_t ask) {
    char nm[16];
    uint16_t n;
    volatile uint8_t ok = 0;
    if (ask || !ED.name[0] || ED.readonly) {
        if (!entry_dialog(nm, 0, 0)) return 0;
        nm[11] = 0;
        if (fs_find(nm) >= 0 && (ED.readonly || strcmp(nm, ED.name)) && !confirm("Replace this file?")) return 0;
        strcpy(ED.name, nm);
        ED.readonly = 0;
    }
    SB_CATCH_BEGIN
        n = tokens_save(SYN_BANK, 0xA000, 0x1000);
        ok = 1;
    SB_CATCH_ELSE
    SB_CATCH_END
    if (!ok || !fs_save(ED.name, SYN_BANK, 0xA000, n)) { strcpy(ED.status, "Save failed: full"); return 0; }
    ED.dirty = 0;
    strcpy(ED.status, "Saved.");
    return 1;
}
static const char *const ed_menu_items[] = {"Check file", "Check theorem", "Goals at cursor", "Messages", "Indent +2", "Indent -2",
                                             "Save", "Save as...", "Close"};
/* what cannot be changed has no editing in its menu, and a long file of the library (which is checked, and too long to copy) not even the checks */
static const uint8_t view_items[] = {0, 1, 2, 3, 7, 8};
static uint8_t ed_item(uint8_t i) { return ED.npiece ? 8 : ED.readonly ? view_items[i] : i; }
static void ed_menu_item(uint8_t i, char *buf) { strcpy(buf, ed_menu_items[ed_item(i)]); }
static void ui_editor(void) {
    wait_release();
    for (;;) {
        uint8_t k;
        ed_draw();
        ed_window();                     /* (after the picture: so it hardly shows) */
        while (!(k = getkey())) {}
        ED.status[0] = 0;
        if (k & J_LEFT) ed_left();
        if (k & J_RIGHT) ed_right();
        if (k & J_UP) ed_up();
        if (k & J_DOWN) ed_down();
        if (ED.readonly && (k & J_B)) { sfx(SFX_BACK); wait_release(); return; }
        if (ED.readonly && (k & (J_A | J_SELECT))) { sfx(SFX_ERR); continue; }
        if (k & J_A) { suggest(); wait_release(); }
        if (k & J_B) { ed_backspace(); sfx(SFX_UNDO); }
        if (k & J_SELECT) { ed_newline(); sfx(SFX_MOVE); }
        if (k & J_START) {
            uint8_t c = list_menu("Menu", ED.npiece ? 1 : ED.readonly ? sizeof(view_items) : 9, ed_menu_item, 0, "A:ok  B:back");
            if (c != 255) c = ed_item(c);
            switch (c) {
            case 0: case 1: case 2:
                if (c == 2) { run_buffer(ED.cur, ED.cur, cmd_start(ED.cur < ntoks ? ED.cur + 1 : ED.cur)); show_messages(1); break; }
                {                 /* the file, or the theorem at the cursor: those before it are believed */
                uint16_t p = c ? cmd_start(ED.cur < ntoks ? ED.cur + 1 : ED.cur) : 0;
                if (c) run_buffer(0xFFFF, p, p); else run_buffer(0xFFFF, 0xFFFF, 0xFFFF);
                if (!ED.status[0]) {
                    if (last_err) { strcpy(ED.status, "Errors: see Messages"); if (first_err_pos != 0xFFFF) { ED.cur = first_err_pos; ED.cline = 0; if (ED.cur < ntoks) { Tk t; tk_get(ED.cur, &t); ED.cline = t.line; } } sfx(SFX_ERR); }
                    else { strcpy(ED.status, "All good!"); sfx(SFX_GOAL); }
                }
                break;
            }
            case 3: show_messages(0); break;
            case 4: ed_indent(2); break;
            case 5: ed_indent(-2); break;
            case 6: case 7:
                ed_save(c - 6);
                break;
            case 8:
                if (ED.dirty && !confirm("Discard changes?")) break;
                return;
            }
            wait_release();
        }
    }
}

/* ---------------------------------------------------------------- file manager */
/* the top level: the user's folders and files, the Basic folder (the library modules you can import), the Levels folder (the game's worlds, modules as well), the examples, and what makes new ones */
#define FIRST_EX (SBF_NBASIC + SBF_NLEVELS)
#define NTOP (SBF_N - FIRST_EX)
static void builtin_name(uint8_t i, char *buf) {
    const char *p;
    sb_rom_copy(SBF_BANK, &sbf_name[i], &p, 2);
    buf[0] = '*'; buf[1] = ' ';
    sb_rom_copy(SBF_BANK, p, buf + 2, 18);
    buf[19] = 0;
}
static char *dir_name(uint8_t k) { sb_ram_bank(FS_BANK); return FS_DIRS + (k - 1) * 12; }      /* from 1 on */
static uint8_t ndirs(void) { uint8_t k = 0; while (k < FS_MAXD && *dir_name(k + 1)) k++; return k; }
/* the j-th file of the folder shown, or how many there are (j 255) */
static uint8_t in_dir(uint8_t j) {
    uint8_t i, n = fs_n(), c = 0;
    for (i = 0; i < n; i++) if (fe(i)->dir == ED.dir && c++ == j) return i;
    return c;
}
static uint8_t nfold;
static void dir_item(uint8_t i, char *buf) { buf[0] = '>'; buf[1] = ' '; strncpy(buf + 2, dir_name(i + 1), 12); strcat(buf, "/"); }
static void to_item(uint8_t i, char *buf) { if (i) dir_item(i - 1, buf); else strcpy(buf, "(no folder)"); }
static void file_item(uint8_t i, char *buf) {
    if (ED.dir >= DIR_LEVELS) { builtin_name(ED.dir == DIR_BASIC ? i : SBF_NBASIC + i, buf); return; }
    if (i < nfold) { dir_item(i, buf); return; }
    i -= nfold;
    if (i < nuser) { FsEnt *e = fe(in_dir(i)); memcpy(buf, e->name, 12); buf[12] = 0; return; }
    i -= nuser;
    if (!ED.dir) {
        if (!i--) { strcpy(buf, "> Basic/"); return; }
        if (!i--) { strcpy(buf, "> Levels/"); return; }
        if (i < NTOP) { builtin_name(FIRST_EX + i, buf); return; }
        i -= NTOP;
    }
    strcpy(buf, i ? "+ New folder" : "+ New file");
}
static const char *const file_ops[] = {"Move", "Rename", "Delete"};
static void file_op(uint8_t i, char *buf) { strcpy(buf, file_ops[i]); }
static void dir_op(uint8_t i, char *buf) { strcpy(buf, file_ops[i + 1]); }
static void say(const char *s) { title(s); ui_help("B:back"); flush(); sfx(SFX_ERR); wait_key(); }
static uint8_t ask_name(char *nm) {
    memset(nm, 0, 16);
    if (!entry_dialog(nm, 0, 0)) return 0;
    nm[11] = 0;
    return 1;
}
static uint8_t dir_there(const char *nm) {
    uint8_t k = ndirs();
    while (k && strncmp(dir_name(k), nm, 12)) k--;
    if (k) say("Name taken");
    return k;
}
/* START on something of the user's */
static void manage_file(uint8_t f) {
    char nm[24];
    uint8_t k;
    memcpy(nm, fe(f)->name, 12); nm[12] = 0;
    k = list_menu(nm, 3, file_op, 0, "A:ok  B:back");
    if (k == 0) {
        if (!nfold && !(nfold = ndirs())) { say("No folders yet"); return; }
        k = list_menu("Move to", nfold + 1, to_item, 0, "A:ok  B:back");
        if (k != 255) fe(f)->dir = k;
    } else if (k == 1) {
        if (!ask_name(nm)) return;
        if (fs_find(nm) >= 0) say("Name taken"); else memcpy(fe(f)->name, nm, 12);
    } else if (k == 2 && confirm("Delete this file?")) { fs_delete(f); sfx(SFX_UNDO); }
}
static void manage_dir(uint8_t d) {
    char nm[24];
    uint8_t k, i;
    memcpy(nm, dir_name(d), 12); nm[12] = 0;
    k = list_menu(nm, 2, dir_op, 0, "A:ok  B:back");
    if (k == 0) {
        if (ask_name(nm) && !dir_there(nm)) memcpy(dir_name(d), nm, 12);
    } else if (k == 1) {
        for (i = fs_n(); i; i--) if (fe(i - 1)->dir == d) { say("Not empty"); return; }
        if (!confirm("Delete the folder?")) return;
        dir_name(1);
        memmove(FS_DIRS + (d - 1) * 12, FS_DIRS + d * 12, (FS_MAXD - d) * 12);
        *dir_name(FS_MAXD) = 0;
        for (i = fs_n(); i; i--) if (fe(i - 1)->dir > d) FS_ENT[i - 1].dir--;
        sfx(SFX_UNDO);
    }
}
uint8_t ui_files(void) BANKED {
    uint8_t c, n;
    char nm[24];
    fs_init();
    nfold = ED.dir ? 0 : ndirs();
    nuser = in_dir(255);
    n = ED.dir == DIR_BASIC ? SBF_NBASIC : ED.dir == DIR_LEVELS ? SBF_NLEVELS : ED.dir ? nuser + 1 : nfold + nuser + 2 + NTOP + 2;
    strcpy(nm, !ED.dir ? "Sandbox: files" : ED.dir == DIR_BASIC ? "Basic" : "Levels");
    if (ED.dir && ED.dir < DIR_LEVELS) { memcpy(nm, dir_name(ED.dir), 12); nm[12] = 0; }
    c = list_menu(nm, n, file_item, ED.sel, ED.dir >= DIR_LEVELS ? "A:open SEL:info B:back" : "A:open SEL:info START:edit");
    if (c == 255) {
        if (!ED.dir) return !confirm("Leave the sandbox?");
        ED.dir = 0; ED.sel = ED.sel0;
        return 1;
    }
    ED.sel = c;
    if (lm_select && (ED.dir >= DIR_LEVELS || c >= nfold + nuser)) { sfx(SFX_ERR); return 1; }
    if (ED.dir >= DIR_LEVELS) { ed_open(ED.dir == DIR_BASIC ? c : SBF_NBASIC + c, 1); goto edit; }
    if (c < nfold) {
        if (lm_select) manage_dir(c + 1);
        else { ED.sel0 = c; ED.sel = 0; ED.dir = c + 1; }
        return 1;
    }
    c -= nfold;
    if (c < nuser) {
        c = in_dir(c);
        if (lm_select) { manage_file(c); return 1; }
        ed_open(c, 0);
        goto edit;
    }
    c -= nuser;
    if (!ED.dir) {
        if (c < 2) { ED.sel0 = ED.sel; ED.sel = 0; ED.dir = c ? DIR_LEVELS : DIR_BASIC; return 1; }
        c -= 2;
        if (c < NTOP) { ed_open(FIRST_EX + c, 1); goto edit; }
        c -= NTOP;
    }
    if (c) {
        if (nfold == FS_MAXD) { say("No more folders"); return 1; }
        if (ask_name(nm) && !dir_there(nm)) memcpy(dir_name(nfold + 1), nm, 12);
        return 1;
    }
    if (!ask_name(nm)) return 1;
    n = fs_find(nm);
    if (n != 255) { ed_open(n, 0); strcpy(ED.status, "It exists already"); }
    else { ed_open(255, 0); strcpy(ED.name, nm); }
edit:
    ui_editor();
    return 1;
}

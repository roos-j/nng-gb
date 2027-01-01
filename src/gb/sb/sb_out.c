#pragma bank 31
/* Output: the message log (SRAM bank 15) and the pretty printer (port of src/reference/sandbox/pretty.py). */
#include <string.h>
#include "sb.h"
#include "sb_elab.h"
#include "sbstatic.h"
#include "sbenv.h"

#define OUT_BANK 15
#define LOG_BASE 0xB714           /* = FS_END in sb_ui.h */
#define LOG_END 0xBF00
#define ERR_BASE 0xBF00
#define ERR_END 0xC000
#define log_top (SBS->v.log_top)
#define cur_start (SBS->v.cur_start)
#define wp (SBS->v.wp)
#define wend (SBS->v.wend)
#define nmsgs (SBS->v.nmsgs)

static void ch(char c) {
    if (wp + 1 >= wend) return;
    sb_ram_bank(OUT_BANK);
    *(char *)wp = c;
    wp++;
}
void out_reset(void) BANKED { log_top = LOG_BASE; nmsgs = 0; }
void out_begin(uint8_t kind, uint16_t pos) BANKED {
    cur_start = log_top;
    wp = log_top + 5; wend = LOG_END;
    sb_ram_bank(OUT_BANK);
    *(uint8_t *)cur_start = kind;
    *(uint16_t *)(cur_start + 1) = pos;
}
void out_end(void) BANKED {
    sb_ram_bank(OUT_BANK);
    if (wp + 1 > LOG_END) return;
    *(char *)wp = 0;
    *(uint16_t *)(cur_start + 3) = wp - (cur_start + 5);
    log_top = wp + 1;
    nmsgs++;
}
/* error scratch: one message, built while failing */
void err_begin(void) BANKED { wp = ERR_BASE; wend = ERR_END; }
void err_end(void) BANKED { sb_ram_bank(OUT_BANK); *(char *)wp = 0; }
/* copy the error scratch into the log */
void out_err_scratch(uint16_t pos) BANKED {
    uint16_t i;
    out_begin(MSG_ERR, pos);
    for (i = ERR_BASE; i < ERR_END; i++) { char c; sb_ram_bank(OUT_BANK); c = *(char *)i; if (!c) break; ch(c); }
    out_end();
}
uint8_t out_count(void) BANKED { return nmsgs; }
uint8_t out_get(uint8_t i, uint8_t *kind, uint16_t *pos, char *buf, uint16_t max) BANKED {
    uint16_t p = LOG_BASE, len, k;
    while (i--) { sb_ram_bank(OUT_BANK); p += 5 + *(uint16_t *)(p + 3) + 1; }
    if (p >= log_top) return 0;
    sb_ram_bank(OUT_BANK);
    *kind = *(uint8_t *)p; *pos = *(uint16_t *)(p + 1); len = *(uint16_t *)(p + 3);
    for (k = 0; k < len && k + 1 < max; k++) { sb_ram_bank(OUT_BANK); buf[k] = *(char *)(p + 5 + k); }
    buf[k] = 0;
    return 1;
}

#define sbuf (SBS->v.sbuf)
static void str_ram(const char *s) { while (*s) ch(*s++); }
void out_strw(const char *s) BANKED { str_ram(s); }
void out_str(const char *s) NONBANKED;
void out_name(uint16_t n) BANKED { name_str(n, sbuf, 48); str_ram(sbuf); }
void out_num(uint16_t v) BANKED {
    char b[6]; uint8_t i = 5;
    b[5] = 0;
    do { b[--i] = '0' + v % 10; v /= 10; } while (v);
    str_ram(b + i);
}
#define S(x) out_str(x)

/* ---------------------------------------------------------------- levels */
static void pp_level(E l);
static void pp_level_atom(E l) {
    uint8_t t = sb_tag(l);
    if (t == T_LMAX || t == T_LIMAX) { ch('('); pp_level(l); ch(')'); }
    else pp_level(l);
}
static void pp_level(E l) {
    SbNode n;
    uint16_t k = 0;
    for (;;) { sb_rd(l, &n); if (TAG(n) != T_LSUCC) break; k++; l = n.a; }
    switch (TAG(n)) {
    case T_LZERO: out_num(k); return;
    case T_LPARAM: out_name(n.a); break;
    case T_LMVAR: S("?u"); break;
    case T_LMAX: case T_LIMAX:
        if (k) ch('(');
        S(TAG(n) == T_LMAX ? "max " : "imax "); pp_level_atom(n.a); ch(' '); pp_level_atom(n.b);
        if (k) ch(')');
        break;
    }
    if (k) { ch('+'); out_num(k); }
}

/* ---------------------------------------------------------------- names in scope */
#define MAXPNM 24
#define pn_name (SBS->v.pn_name)
#define pn_suf (SBS->v.pn_suf)
#define pnn (SBS->v.pnn)
static void push_name(uint16_t n) {
    uint8_t s = 0, i, clash;
    if (pnn >= MAXPNM) return;
    do {
        clash = 0;
        for (i = 0; i < pnn; i++) if (pn_name[i] == n && pn_suf[i] == s) { clash = 1; s++; break; }
    } while (clash);
    pn_name[pnn] = n; pn_suf[pnn] = s; pnn++;
}
static void out_bound(uint8_t i) {
    if (i >= pnn) { ch('#'); out_num(i); return; }
    out_name(pn_name[pnn - 1 - i]);
    if (pn_suf[pnn - 1 - i]) { ch('_'); out_num(pn_suf[pnn - 1 - i]); }
}

/* shortest suffix of n that resolves to n */
static void out_const(uint16_t n) {
    char buf[48];
    int8_t i;
    name_str(n, buf, 48);
    for (i = strlen(buf) - 1; i >= 0; i--) {
        if (i == 0 || buf[i - 1] == '.') {
            uint16_t c = name_find_w(buf + i);
            if (c != 0xFFFF && el_lookup_local(c) == NONE && sess_resolve(c) == n) { str_ram(buf + i); return; }
        }
    }
    str_ram(buf);
}

/* notations of a function */
static uint8_t infix_of(uint16_t fn, Notation *nt) {
    uint8_t i, c = nt_count();
    for (i = 0; i < c; i++) { nt_get(i, nt); if (nt->fn == fn) return 1; }
    return 0;
}

/* bitmask of the explicit arguments of f applied to n args */
static uint16_t explicit_mask(E f, uint8_t n, const E *args) {
    volatile uint16_t mask = 0xFFFF;
    SB_CATCH_BEGIN
        E t = meta_infer(f);
        uint8_t i;
        uint16_t m = 0;
        for (i = 0; i < n; i++) {
            SbNode p;
            t = meta_inst(t);
            sb_rd(t, &p);
            if (TAG(p) != T_PI) { t = meta_whnf(t); sb_rd(t, &p); }
            if (TAG(p) == T_PI) {
                if (BINFO(p) == BI_DEFAULT) m |= 1 << i;
                t = inst1(p.b, args[i]);
            } else m |= 1 << i;
        }
        mask = m;
    SB_CATCH_ELSE
        mask = 0xFFFF;
    SB_CATCH_END
    return mask;
}

static void pp(E e, uint16_t prec, uint8_t depth);
#define PAR_OPEN(p) uint8_t _par = (p) < prec; if (_par) ch('(')
#define PAR_CLOSE() if (_par) ch(')')

/* the type of the name pushed last: it stands outside of that name (whose place the names in the type use meanwhile) */
static void pp_ty(E t, uint8_t depth) {
    uint8_t k = --pnn, s = 0;
    uint16_t n = 0;
    if (k < MAXPNM) { n = pn_name[k]; s = pn_suf[k]; }
    pp(t, 0, depth);
    pnn = k;
    if (k < MAXPNM) { pn_name[k] = n; pn_suf[k] = s; }
    pnn++;
}

/* imax a b is 0 where b is, and so on */
static E lv_simp(E l) {
    SbNode n, m;
    E a, b, t;
    uint8_t im;
    sb_rd(l, &n);
    if (TAG(n) == T_LSUCC) { a = lv_simp(n.a); return a == n.a ? l : lv_succ(a); }
    if (TAG(n) != T_LMAX && TAG(n) != T_LIMAX) return l;
    im = TAG(n) == T_LIMAX;
    a = lv_simp(n.a); b = lv_simp(n.b);
    if (im) {
        if (lv_is_zero(b) || lv_is_zero(a)) return b;
        for (t = b;;) {                         /* never 0: the same as max */
            sb_rd(t, &m);
            if (TAG(m) == T_LSUCC) { im = 0; break; }
            if (TAG(m) != T_LIMAX) break;
            t = m.b;
        }
        if (im) return lv_imax(a, b);
    }
    if (lv_is_zero(a) || expr_eq(a, b)) return b;
    if (lv_is_zero(b)) return a;
    {   /* k and l steps above the same: the higher one */
        E x = a, y = b;
        int8_t d = 0;
        for (;; x = n.a, d++) { sb_rd(x, &n); if (TAG(n) != T_LSUCC) break; }
        for (;; y = m.a, d--) { sb_rd(y, &m); if (TAG(m) != T_LSUCC) break; }
        if (expr_eq(x, y)) return d >= 0 ? a : b;
    }
    return lv_max(a, b);
}

static void pp_sort(E l, uint16_t prec) {
    SbNode n;
    uint16_t k = 0;
    E b;
    l = lv_simp(meta_inst_level(l));
    b = l;
    for (;;) { sb_rd(b, &n); if (TAG(n) != T_LSUCC) break; k++; b = n.a; }
    if (TAG(n) == T_LZERO) {
        if (k == 0) { S("Prop"); return; }
        if (k == 1) { S("Type"); return; }
        { PAR_OPEN(1024); S("Type "); out_num(k - 1); PAR_CLOSE(); }
        return;
    }
    {
        PAR_OPEN(1024);
        if (k >= 1) { S("Type "); sb_rd(l, &n); pp_level_atom(n.a); }
        else { S("Sort "); pp_level_atom(l); }
        PAR_CLOSE();
    }
}

static void pp_lam(E e, uint16_t prec, uint8_t depth) {
    SbNode n;
    uint8_t saved = pnn;
    PAR_OPEN(0);
    S("fun");
    for (;;) {
        sb_rd(e, &n);
        if (TAG(n) != T_LAM) break;
        S(BINFO(n) == BI_DEFAULT ? " (" : " {");
        push_name(n.c);
        out_bound(0);
        S(" : ");
        pp_ty(n.a, depth + 1);
        ch(BINFO(n) == BI_DEFAULT ? ')' : '}');
        e = n.b;
    }
    S(" => ");
    pp(e, 0, depth + 1);
    pnn = saved;
    PAR_CLOSE();
}

static void pp_pi(E e, uint16_t prec, uint8_t depth) {
    SbNode n;
    uint8_t saved = pnn, first = 1, single;
    sb_rd(e, &n);
    if (!has_loose_bvar(n.b, 0)) {
        PAR_OPEN(25);
        pp(n.a, 26, depth + 1);
        S(" \xe2\x86\x92 ");
        push_name(name_find("_"));
        pp(n.b, 25, depth + 1);
        pnn = saved;
        PAR_CLOSE();
        return;
    }
    {
        PAR_OPEN(0);
        /* a single explicit group prints as ∀ x y : T, body */
        {
            E t = e, ty = n.a; SbNode m; uint8_t k = 0;
            single = BINFO(n) == BI_DEFAULT;
            for (;;) {
                sb_rd(t, &m);
                if (TAG(m) != T_PI || !has_loose_bvar(m.b, 0)) break;
                if (BINFO(m) != BI_DEFAULT || lift(ty, k, 0) != m.a) single = 0;
                k++; t = m.b;
            }
        }
        S("\xe2\x88\x80");
        if (single) {
            E ty = n.a;
            for (;;) {
                sb_rd(e, &n);
                if (TAG(n) != T_PI || !has_loose_bvar(n.b, 0)) break;
                ch(' '); push_name(n.c); out_bound(0);
                e = n.b;
            }
            S(" : ");
            pp(lift(ty, pnn - saved, 0), 0, depth + 1);
        } else {
            for (;;) {
                sb_rd(e, &n);
                if (TAG(n) != T_PI || !has_loose_bvar(n.b, 0)) break;
                S(BINFO(n) == BI_DEFAULT ? " (" : " {");
                push_name(n.c); out_bound(0); S(" : ");
                pp_ty(n.a, depth + 1);
                ch(BINFO(n) == BI_DEFAULT ? ')' : '}');
                e = n.b;
            }
        }
        S(", ");
        pp(e, 0, depth + 1);
        (void)first;
        pnn = saved;
        PAR_CLOSE();
    }
}

static void pp_app(E e, uint16_t prec, uint8_t depth) {
    E args[12], f = app_fn(e);
    uint8_t na = app_args(e, args, 12), i, nex = 0;
    uint16_t mask = 0xFFFF;
    SbNode h;
    if (na > 12) na = 12;
    sb_rd(f, &h);
    if (TAG(h) == T_CONST) {
        char buf[40];
        uint8_t l;
        Notation nt;
        name_str(h.a, buf, 40);
        l = strlen(buf);
        if (na == 1 && l > 6 && !strcmp(buf + l - 6, ".ofNat") && sb_tag(args[0]) == T_LIT) { pp(args[0], prec, depth); return; }
        if (h.a == N_Exists && na == 2 && sb_tag(args[1]) == T_LAM) {
            SbNode lm; uint8_t saved = pnn;
            PAR_OPEN(0);
            sb_rd(args[1], &lm);
            S("\xe2\x88\x83 "); push_name(lm.c); out_bound(0); S(", ");
            pp(lm.b, 0, depth + 1);
            pnn = saved;
            PAR_CLOSE();
            return;
        }
        mask = explicit_mask(f, na, args);
        for (i = 0; i < na; i++) if (mask & (1 << i)) nex++;
        if (infix_of(h.a, &nt) && ((nt.kind != NT_PREFIX && nex == 2) || (nt.kind == NT_PREFIX && nex == 1))) {
            E ex[2]; uint8_t j = 0; char tb[8];
            uint16_t p = nt.prec;
            for (i = 0; i < na; i++) if (mask & (1 << i)) ex[j++] = args[i];
            tok_text(nt.tok, tb, 8);
            {
                PAR_OPEN(p);
                if (nt.kind == NT_PREFIX) { str_ram(tb); pp(ex[0], p, depth + 1); }
                else {
                    pp(ex[0], nt.kind == NT_INFIXL ? p : p + 1, depth + 1);
                    ch(' '); str_ram(tb); ch(' ');
                    pp(ex[1], nt.kind == NT_INFIXR ? p : p + 1, depth + 1);
                }
                PAR_CLOSE();
            }
            return;
        }
        if (!nex) { out_const(h.a); return; }
        {
            PAR_OPEN(1023);
            out_const(h.a);
            for (i = 0; i < na; i++) if (mask & (1 << i)) { ch(' '); pp(args[i], 1024, depth + 1); }
            PAR_CLOSE();
        }
        return;
    }
    if (TAG(h) == T_FVAR) mask = explicit_mask(f, na, args);
    for (i = 0; i < na; i++) if (mask & (1 << i)) nex++;
    if (!nex) { pp(f, prec, depth + 1); return; }
    {
        PAR_OPEN(1023);
        pp(f, 1024, depth + 1);
        for (i = 0; i < na; i++) if (mask & (1 << i)) { ch(' '); pp(args[i], 1024, depth + 1); }
        PAR_CLOSE();
    }
}

static void pp(E e, uint16_t prec, uint8_t depth) {
    SbNode n;
    if (depth > 40) { S("\xe2\x80\xa6"); return; }
    e = meta_inst(e);
    sb_rd(e, &n);
    switch (TAG(n)) {
    case T_BVAR: out_bound((uint8_t)n.a); return;
    case T_FVAR: out_name(lctx_name(e)); return;
    case T_MVAR: { uint16_t nm = meta_name(n.a); ch('?'); if (nm != 0xFFFF && nm) out_name(nm); else ch('m'); return; }
    case T_LIT: if (SMALL(n)) out_num(n.a); else big_print(e); return;
    case T_SORT: pp_sort(n.a, prec); return;
    case T_CONST: out_const(n.a); return;
    case T_PROJ: pp(n.c, 1024, depth + 1); ch('.'); out_num(n.b + 1); return;
    case T_LAM: pp_lam(e, prec, depth); return;
    case T_PI: pp_pi(e, prec, depth); return;
    case T_LET: {
        SbNode lb; uint8_t saved = pnn;
        PAR_OPEN(0);
        sb_rd(n.c, &lb);
        S("let "); push_name(lb.b); out_bound(0); S(" := ");
        pp_ty(n.b, depth + 1);
        S("; "); pp(lb.a, 0, depth + 1);
        pnn = saved;
        PAR_CLOSE();
        return;
    }
    case T_APP: pp_app(e, prec, depth); return;
    }
    ch('?');
}

void out_expr(E e) BANKED { pnn = 0; pp(e, 0, 0); }

/* hypotheses and target of a goal */
void out_goal(uint16_t g) BANKED {
    E ctx = list_rev(meta_mctx(g));
    SbNode c;
    uint16_t tag = meta_name(g);
    if (tag != 0xFFFF && tag) { S("case "); out_name(tag); ch('\n'); }
    while (ctx != NIL) {
        sb_rd(ctx, &c);
        out_name(lctx_name(c.a)); S(" : "); out_expr(lctx_type(c.a)); ch('\n');
        ctx = c.b;
    }
    S("\xe2\x8a\xa2 "); out_expr(meta_mtype(g));
}
void out_goals(void) BANKED {
    uint8_t i, k = 0;
    for (i = 0; i < EL.ngoals; i++) {
        if (meta_assigned(EL.goals[i])) continue;
        if (k++) S("\n\n");
        out_goal(EL.goals[i]);
    }
    if (!k) S("no goals");
}

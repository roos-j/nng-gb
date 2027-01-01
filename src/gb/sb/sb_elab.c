#pragma bank 32
/* Term elaboration (port of src/reference/sandbox/elab.py): surface syntax -> kernel terms with metavariables. */
#include <string.h>
#include "sb.h"
#include "sb_elab.h"
#include "sbstatic.h"
#include "sbenv.h"

/* ---------------------------------------------------------------- names */
uint16_t nm_join_sw(uint16_t prefix, const char *suffix, uint8_t intern) BANKED {
    char buf[48];
    uint8_t l = 0, i = 0;
    if (prefix != 0xFFFF) { name_str(prefix, buf, 48); l = strlen(buf); if (l < 46) buf[l++] = '.'; }
    while (suffix[i] && l < 47) buf[l++] = suffix[i++];
    buf[l] = 0;
    return intern ? name_intern_w(buf) : name_find_w(buf);
}
uint16_t nm_join(uint16_t prefix, uint16_t suffix, uint8_t intern) BANKED {
    char s[48];
    name_str(suffix, s, 48);
    return nm_join_sw(prefix, s, intern);
}
uint16_t nm_prefix(uint16_t n) BANKED {
    char buf[48];
    int8_t i;
    name_str(n, buf, 48);
    for (i = strlen(buf) - 1; i > 0; i--) if (buf[i] == '.') { buf[i] = 0; return name_find_w(buf); }
    return 0xFFFF;
}
uint16_t nm_last(uint16_t n, uint8_t intern) BANKED {
    char buf[48];
    int8_t i;
    name_str(n, buf, 48);
    for (i = strlen(buf) - 1; i > 0; i--) if (buf[i] == '.') break;
    if (i <= 0) return n;
    return intern ? name_intern_w(buf + i + 1) : name_find_w(buf + i + 1);
}
uint8_t nm_has_dot(uint16_t n) BANKED {
    char buf[48];
    uint8_t i;
    name_str(n, buf, 48);
    for (i = 0; buf[i]; i++) if (buf[i] == '.') return 1;
    return 0;
}

static uint8_t env_has(uint16_t n) { Decl d; return n != 0xFFFF && env_find(n, &d); }
uint8_t env_kind(uint16_t n) BANKED { Decl d; if (n == 0xFFFF || !env_find(n, &d)) return 0xFF; return d.kind; }

uint16_t sess_cur_ns(void) BANKED {
    int8_t i;
    for (i = SS.nns - 1; i >= 0; i--) if (SS.ns_kind[i] == 0) return SS.ns_full[i];
    return 0xFFFF;
}
uint16_t sess_full(uint16_t n) BANKED { return nm_join(sess_cur_ns(), n, 1); }
uint16_t sess_resolve(uint16_t n) BANKED {
    char s[48];
    uint16_t ns = sess_cur_ns(), c;
    int8_t i;
    name_str(n, s, 48);
    while (ns != 0xFFFF) {
        c = nm_join_s(ns, s, 0);
        if (env_has(c)) return c;
        ns = nm_prefix(ns);
    }
    if (env_has(n)) return n;
    for (i = SS.nopen - 1; i >= 0; i--) {
        c = nm_join_s(SS.opened[i], s, 0);
        if (env_has(c)) return c;
    }
    if (!strncmp(s, "_root_.", 7)) { c = name_find_w(s + 7); if (env_has(c)) return c; }
    if (n == name_find("true")) return name_find("Bool.true");              /* (Lean exports them) */
    if (n == name_find("false")) return name_find("Bool.false");
    return 0xFFFF;
}

/* ---------------------------------------------------------------- lists */
E list_cons(E a, E l) BANKED { return mk_lcons(a, l); }
E list_rev(E l) BANKED {
    E r = NIL; SbNode n;
    while (l != NIL) { sb_rd(l, &n); r = mk_lcons(n.a, r); l = n.b; }
    return r;
}
E list_append(E l, E x) BANKED { return list_rev(mk_lcons(x, list_rev(l))); }

/* ---------------------------------------------------------------- errors */
void err_begin(void) BANKED;
void err_end(void) BANKED;
void el_err_ew(const char *msg, E e) BANKED {
    err_begin();
    out_str(msg);
    out_expr(e);
    err_end();
    sb_fail("\x01");
}

/* ---------------------------------------------------------------- state */
void el_begin(void) BANKED {
    meta_reset();
    EL.locals = NIL; EL.nlp = 0; EL.rec_name = 0xFFFF; EL.rec_name2 = 0xFFFF; EL.rec_f = NONE; EL.ri_on = 0;
    EL.npn = 0; EL.npt = 0; EL.ngoals = 0;
    tc_meta = 1;
}
E el_new_mvar(E type, uint8_t kind) BANKED { return meta_new(type, EL.locals, kind, 0xFFFF); }
E el_new_type_mvar(void) BANKED { return el_new_mvar(mk_sort(meta_new_lmvar()), MK_NATURAL); }
E el_push_local(uint16_t name, E type, E val, uint8_t bi) BANKED {
    E f = lctx_add(name, type, val, bi);
    EL.locals = mk_lcons(f, EL.locals);
    return f;
}
E el_lookup_local(uint16_t name) BANKED {
    E l = EL.locals; SbNode n;
    while (l != NIL) { sb_rd(l, &n); if (lctx_name(n.a) == name) return n.a; l = n.b; }
    return NONE;
}

/* ---------------------------------------------------------------- binding with delayed mvars */
#define MAXSUB 12
#define sub_id (SBS->v.sub_id)
#define sub_val (SBS->v.sub_val)
#define nsub (SBS->v.nsub)
static E subst_mvars(E e) {
    SbNode n;
    if (e == NONE || IS_ROM(e)) return e;
    sb_rd(e, &n);
    if (!HASMV(n)) return e;
    switch (TAG(n)) {
    case T_MVAR: { uint8_t i; for (i = 0; i < nsub; i++) if (sub_id[i] == n.a) return sub_val[i]; return e; }
    case T_APP: return mk_app(subst_mvars(n.a), subst_mvars(n.b));
    case T_LAM: case T_PI: return mk_bind(TAG(n), BINFO(n), n.c, subst_mvars(n.a), subst_mvars(n.b));
    case T_LET: { SbNode lb; sb_rd(n.c, &lb); return mk_let(lb.b, subst_mvars(n.a), subst_mvars(n.b), subst_mvars(lb.a)); }
    case T_PROJ: return mk_proj(n.a, n.b, subst_mvars(n.c));
    }
    return e;
}
static uint8_t in_fvs(E x, uint8_t n, const E *fvs) { uint8_t i; for (i = 0; i < n; i++) if (fvs[i] == x) return 1; return 0; }
/* replace unassigned ?m whose context contains some of fvs by a delayed ?d deps */
static E elim_mvar_deps(uint8_t n, const E *fvs, E e) {
    uint16_t ids[MAXSUB];
    uint8_t k, i, j;
    if (!n) return e;
    e = meta_inst(e);
    if (!sb_hasmv(e)) return e;
    k = meta_direct_mvars(e, ids, MAXSUB);
    nsub = 0;
    for (i = 0; i < k; i++) {
        E ctx = meta_mctx(ids[i]), c, base = NIL, pt;
        E deps[12]; uint8_t nd = 0;
        SbNode cn;
        uint16_t nm;
        /* does the context mention fvs? (deps oldest first) */
        for (c = ctx; c != NIL; c = cn.b) { sb_rd(c, &cn); if (in_fvs(cn.a, n, fvs) && nd < 12) nd++; }
        if (!nd) continue;
        j = nd; nd = 0;
        {
            E rc = list_rev(ctx);
            for (c = rc; c != NIL; c = cn.b) {
                sb_rd(c, &cn);
                if (in_fvs(cn.a, n, fvs)) { if (nd < 12) deps[nd++] = cn.a; }
                else base = mk_lcons(cn.a, base);
            }
        }
        (void)j;
        pt = abstr(meta_mtype(ids[i]), nd, deps, 0);
        for (j = nd; j-- > 0;)
            pt = mk_bind(T_PI, lctx_binfo(deps[j]), lctx_name(deps[j]), abstr(meta_inst(lctx_type(deps[j])), j, deps, 0), pt);
        nm = mv_id(meta_new(pt, base, meta_kind(ids[i]), meta_name(ids[i])));
        {
            E dl = NIL;
            for (j = nd; j-- > 0;) dl = mk_lcons(deps[j], dl);
            meta_set_delayed(nm, dl, mk_mvar(ids[i]));
        }
        if (nsub < MAXSUB) { sub_id[nsub] = ids[i]; sub_val[nsub] = apps(mk_mvar(nm), nd, deps); nsub++; }
    }
    if (!nsub) return e;
    return subst_mvars(meta_inst(e));
}
E el_mk_binding(uint8_t n, const E *fvs, E body, uint8_t tag) BANKED {
    E r;
    uint8_t i;
    body = elim_mvar_deps(n, fvs, meta_inst(body));
    r = abstr(body, n, fvs, 0);
    for (i = n; i-- > 0;) {
        E t = abstr(elim_mvar_deps(i, fvs, meta_inst(lctx_type(fvs[i]))), i, fvs, 0);
        E v = lctx_value(fvs[i]);
        if (v != NONE) r = mk_let(lctx_name(fvs[i]), t, abstr(elim_mvar_deps(i, fvs, meta_inst(v)), i, fvs, 0), r);
        else r = mk_bind(tag, lctx_binfo(fvs[i]), lctx_name(fvs[i]), t, r);
    }
    return r;
}
/* the same for a list of fvars given newest first (at most 16) */
E el_mk_binding_list(E l, uint8_t n, E body, uint8_t tag) BANKED {
    E fvs[16];
    SbNode c;
    uint8_t k = n;
    if (n > 16) sb_fail("too many binders");
    while (k && l != NIL) { sb_rd(l, &c); fvs[--k] = c.a; l = c.b; }
    return el_mk_binding(n, fvs, body, tag);
}

/* ---------------------------------------------------------------- levels */
static E elab_level(S l) {
    Syn s;
    syn_get(l, &s);
    switch (s.k) {
    case S_LNUM: { E r = lv_zero(); uint16_t k; for (k = 0; k < s.x; k++) r = lv_succ(r); return r; }
    case S_LPARAM: {
        uint8_t i;
        for (i = 0; i < EL.nlp; i++) if (EL.lp[i] == s.x) return lv_param(s.x);
        for (i = 0; i < SS.nuniv; i++) if (SS.univ[i] == s.x) {
            if (EL.nlp >= MAXLP) sb_fail("too many universe parameters");
            EL.lp[EL.nlp++] = s.x;
            return lv_param(s.x);
        }
        sb_fail("unknown universe level");
    }
    case S_LSUCC: { E r = elab_level(s.x); uint16_t k; for (k = 0; k < s.y; k++) r = lv_succ(r); return r; }
    case S_LMAX: return lv_max(elab_level(s.x), elab_level(s.y));
    case S_LIMAX: return lv_imax(elab_level(s.x), elab_level(s.y));
    }
    sb_fail("bad level");
    return NONE;
}

/* ---------------------------------------------------------------- main entries */
E el_elab_type(S stx) BANKED {
    E e = el_elab(stx, NONE), t;
    SbNode n;
    t = meta_whnf(meta_infer(e));
    sb_rd(t, &n);
    if (TAG(n) == T_SORT) return e;
    if (sb_tag(app_fn(t)) == T_MVAR && meta_unify(t, mk_sort(meta_new_lmvar()))) return e;
    el_err_e("type expected, got ", e);
    return NONE;
}
static void mismatch(E e, E t, E expected) {
    err_begin();
    out_str("type mismatch\n  "); out_expr(e);
    out_str("\nhas type\n  "); out_expr(t);
    out_str("\nbut is expected to have type\n  "); out_expr(expected);
    err_end();
    sb_fail("\x01");
}
E el_check_expected(E e, E expected) BANKED {
    E t;
    if (expected == NONE) return e;
    t = meta_infer(e);
    if (meta_unify(t, expected)) return e;
    mismatch(e, t, expected);
    return NONE;
}
E el_elab_check(S stx, E expected) BANKED { return el_check_expected(el_elab(stx, expected), expected); }

E el_sort_level(E t) BANKED {
    SbNode n;
    E s = meta_whnf(meta_infer(t));
    sb_rd(s, &n);
    return TAG(n) == T_SORT ? meta_inst_level(n.a) : meta_new_lmvar();
}
E el_mk_eq(E ty, E a, E b) BANKED {
    E e = mk_app(mk_const(N_Eq, mk_lcons(el_sort_level(ty), NIL)), ty);
    return mk_app(mk_app(e, a), b);
}
E el_mk_refl(E ty, E a) BANKED {
    return mk_app(mk_app(mk_const(N_Eq_refl, mk_lcons(el_sort_level(ty), NIL)), ty), a);
}

E el_mk_const(uint16_t c) BANKED {
    Decl d;
    if (!env_find(c, &d)) sb_fail("unknown constant");
    return mk_const(c, meta_new_level_list(d.nlp));
}

/* ---------------------------------------------------------------- numerals */
E el_numeral(E lit, E ty) BANKED {
    E t = meta_inst(ty);
    uint8_t k;
    for (k = 0; k < 3; k++) {
        SbNode h;
        sb_rd(app_fn(t), &h);
        if (TAG(h) != T_CONST) return NONE;
        if (h.a == N_Nat) return lit;
        {
            uint16_t of = nm_join_s(h.a, "ofNat", 0);
            Decl d;
            if (of != 0xFFFF && env_find(of, &d)) return mk_app(mk_const(of, meta_new_level_list(d.nlp)), lit);
        }
        {
            E t2 = meta_whnf(t);
            if (t2 == t) return NONE;
            t = t2;
        }
    }
    return NONE;
}
static E e_num(E lit, E expected) {
    if (expected != NONE) {
        E r = el_numeral(lit, expected);
        if (r != NONE) return r;
        if (sb_tag(app_fn(meta_inst(expected))) == T_MVAR) {
            E mv = el_new_mvar(expected, MK_NATURAL);
            if (EL.npn >= MAXPN) sb_fail("too many numerals");
            EL.pn_mv[EL.npn] = mv_id(mv); EL.pn_n[EL.npn] = lit; EL.pn_ty[EL.npn] = expected; EL.npn++;
            return mv;
        }
    }
    return lit;
}

/* ---------------------------------------------------------------- identifiers */
#define rs_fields (SBS->v.rs_fields)
#define rs_nf (SBS->v.rs_nf)
/* resolve a (dotted) name: head term, pending field accesses in rs_fields */
static E resolve(uint16_t name) {
    E f;
    uint16_t c, pre;
    char buf[48];
    int8_t i;
    rs_nf = 0;
    if (EL.rec_name != 0xFFFF && (name == EL.rec_name || name == EL.rec_name2)) return EL.rec_f;
    f = el_lookup_local(name);
    if (f != NONE) return f;
    c = sess_resolve(name);
    if (c != 0xFFFF) return el_mk_const(c);
    /* dotted: local or constant prefix, then fields */
    name_str(name, buf, 48);
    for (i = strlen(buf) - 1; i > 0; i--) {
        if (buf[i] != '.') continue;
        buf[i] = 0;
        pre = name_find_w(buf);
        f = NONE;
        if (pre != 0xFFFF) {
            f = el_lookup_local(pre);
            if (f == NONE && EL.rec_name != 0xFFFF && pre == EL.rec_name) f = EL.rec_f;
            if (f == NONE) { c = sess_resolve(pre); if (c != 0xFFFF) f = el_mk_const(c); }
        }
        if (f != NONE) {
            /* fields: the components after position i */
            uint8_t j = i + 1, k;
            char tmp[48];
            name_str(name, tmp, 48);
            while (tmp[j - 1] && rs_nf < 4) {
                k = j;
                while (tmp[k] && tmp[k] != '.') k++;
                {
                    char save = tmp[k];
                    tmp[k] = 0;
                    rs_fields[rs_nf++] = name_intern_w(tmp + j);
                    tmp[k] = save;
                    if (!save) break;
                }
                j = k + 1;
            }
            return f;
        }
    }
    err_begin(); out_str("unknown identifier '"); out_name(name); out_str("'"); err_end();
    sb_fail("\x01");
    return NONE;
}

/* ---------------------------------------------------------------- application */
static E apply_args_first(E f, S args, E expected, uint8_t explicit, E first, uint16_t first_T);
static uint8_t is_postponable(S stx) {
    Syn s;
    for (;;) {
        syn_get(stx, &s);
        switch (s.k) {
        case S_ANON: case S_HOLE: case S_SYNTH: case S_BY: case S_NUM: case S_FUN: case S_MATCHFUN: case S_CDOT: return 1;
        case S_PAREN: stx = s.x; continue;
        }
        return 0;
    }
}
/* e.fld: structure field / dot notation T.fld, or .i projection */
static E elab_field(E e, uint16_t fld, uint8_t numeric) {
    E t0 = meta_inst(meta_infer(e)), t, ty;
    uint8_t pass;
    t = meta_whnf(t0);
    for (pass = 0; pass < 2; pass++) {
        SbNode h;
        uint16_t T;
        ty = pass ? t : t0;
        sb_rd(app_fn(ty), &h);
        if (TAG(h) != T_CONST) continue;
        T = h.a;
        if (numeric) {
            Decl d;
            if (env_find(T, &d) && d.kind == K_INDUCT && d.nctors == 1 && d.nindices == 0) {
                /* structure: use the projection function named after the field */
                Decl c;
                E ct;
                uint16_t k;
                env_find(env_ctor_name(&d, 0), &c);
                if (fld < 1 || fld > c.nfields) continue;
                ct = c.type;
                for (k = 0; k < c.nparams + fld - 1; k++) { SbNode p; sb_rd(ct, &p); if (TAG(p) != T_PI) break; ct = p.b; }
                {
                    SbNode p; sb_rd(ct, &p);
                    if (TAG(p) == T_PI) {
                        uint16_t pn = nm_join(T, p.c, 0);
                        if (pn != 0xFFFF && env_has(pn)) return apply_args_first(el_mk_const(pn), 0, NONE, 0, e, T);
                    }
                }
                return mk_proj(T, fld - 1, e);
            }
            continue;
        }
        {
            uint16_t c = nm_join(T, fld, 0);
            if (c != 0xFFFF && env_has(c)) return apply_args_first(el_mk_const(c), 0, NONE, 0, e, T);
        }
    }
    if (numeric) el_err_e("invalid projection ", e);
    err_begin(); out_str("invalid field '"); out_name(fld); out_str("' for "); out_expr(t0); err_end();
    sb_fail("\x01");
    return NONE;
}

#define MAXPP 6
static E apply_args_first(E f, S args, E expected, uint8_t explicit, E first, uint16_t first_T) {
    E ft = meta_infer(f);
    uint16_t pp_mv[MAXPP]; S pp_stx[MAXPP]; E pp_dom[MAXPP];
    uint8_t npp = 0, used_first = first == NONE, nnamed = 0, named_used = 0;
    S a = args;
    Syn c, as;
    /* count named arguments */
    { S x = args; while (x) { syn_get(x, &c); syn_get(c.x, &as); if (as.k == S_NAMED) nnamed++; x = c.y; } }
    for (;;) {
        SbNode p;
        E dom, mv;
        ft = meta_inst(ft);
        sb_rd(ft, &p);
        if (TAG(p) != T_PI) {
            E w = meta_whnf(ft);
            sb_rd(w, &p);
            if (TAG(p) != T_PI) break;
            ft = w;
        }
        dom = p.a;
        if (nnamed) {
            /* a named argument for this binder? */
            S x = args; uint8_t idx = 0, hit = 0;
            while (x) {
                syn_get(x, &c); syn_get(c.x, &as);
                if (as.k == S_NAMED && as.x == p.c && !(named_used & (1 << idx))) { named_used |= 1 << idx; hit = 1; break; }
                x = c.y; idx++;
            }
            if (hit) {
                E av = el_elab_check(as.y, dom);
                nnamed--;
                f = mk_app(f, av); ft = inst1(p.b, av); continue;
            }
        }
        if (!used_first && BINFO(p) == BI_DEFAULT) {
            E dh = app_fn(meta_whnf(dom)), d0 = app_fn(meta_inst(dom));
            SbNode h0, h1;
            sb_rd(d0, &h0); sb_rd(dh, &h1);
            if ((TAG(h0) == T_CONST && h0.a == first_T) || (TAG(h1) == T_CONST && h1.a == first_T)) {
                E av = el_check_expected(first, dom);
                used_first = 1;
                f = mk_app(f, av); ft = inst1(p.b, av); continue;
            }
        }
        if (BINFO(p) != BI_DEFAULT && !explicit) {
            mv = el_new_mvar(dom, MK_NATURAL);
            f = mk_app(f, mv); ft = inst1(p.b, mv); continue;
        }
        /* next positional argument */
        while (a) { syn_get(a, &c); syn_get(c.x, &as); if (as.k != S_NAMED) break; a = c.y; }
        if (!a) {
            if (nnamed || !used_first) { mv = el_new_mvar(dom, MK_NATURAL); f = mk_app(f, mv); ft = inst1(p.b, mv); continue; }
            break;
        }
        a = c.y;
        if (is_postponable(c.x) && npp < MAXPP) {
            mv = el_new_mvar(dom, MK_NATURAL);
            pp_mv[npp] = mv_id(mv); pp_stx[npp] = c.x; pp_dom[npp] = dom; npp++;
            f = mk_app(f, mv); ft = inst1(p.b, mv); continue;
        }
        {
            E av = el_elab_check(c.x, dom);
            f = mk_app(f, av); ft = inst1(p.b, av);
        }
    }
    if (nnamed) sb_fail("invalid argument name");
    while (a) { syn_get(a, &c); syn_get(c.x, &as); if (as.k != S_NAMED) break; a = c.y; }
    if (a) {
        err_begin(); out_str("function expected: "); out_expr(f); out_str(" : "); out_expr(ft);
        out_str(" cannot take more arguments"); err_end();
        sb_fail("\x01");
    }
    if (!used_first) sb_fail("invalid field notation");
    if (expected != NONE) meta_unify(meta_infer(f), expected);
    {
        uint8_t i;
        for (i = 0; i < npp; i++) {
            E av = el_elab_check(pp_stx[i], meta_inst(pp_dom[i]));
            if (!meta_unify(mk_mvar(pp_mv[i]), av)) el_err_e("type mismatch in argument ", av);
        }
    }
    return f;
}
E el_apply_args(E f, S args, E expected, uint8_t explicit) BANKED {
    return apply_args_first(f, args, expected, explicit, NONE, 0xFFFF);
}

static E elab_app(S fstx, S args, E expected, uint8_t explicit) {
    Syn fs;
    E f;
    uint8_t i;
    syn_get(fstx, &fs);
    if (fs.k == S_IDENT || fs.k == S_EXPLICIT) {
        f = resolve(fs.x);
        if (fs.k == S_EXPLICIT) explicit = 1;
        {
            uint16_t flds[4]; uint8_t nf = rs_nf;
            memcpy(flds, rs_fields, sizeof flds);
            for (i = 0; i < nf; i++) f = elab_field(f, flds[i], 0);
        }
    } else if (fs.k == S_PROJ) {
        f = el_elab(fs.x, NONE);
        f = elab_field(f, fs.y, fs.a);
    } else f = el_elab(fstx, NONE);
    return el_apply_args(f, args, expected, explicit);
}
E el_elab_app_name(uint16_t fname, S args, E expected) BANKED {
    return el_apply_args(el_mk_const(fname), args, expected, 0);
}

/* ---------------------------------------------------------------- operators (overloaded notation) */
void el_likely(S args, uint8_t nf, uint16_t *fns) BANKED;       /* sb_auto2.c */
static E overloaded(uint8_t tok, uint8_t prefix, S args, E expected) {
    uint16_t fns[6];
    uint8_t nf = 0, i, cnt = nt_count();
    Notation nt;
    for (i = 0; i < cnt && nf < 6; i++) {
        uint16_t r;
        nt_get(i, &nt);
        if (nt.tok != tok || (nt.kind == NT_PREFIX) != prefix) continue;
        r = sess_resolve(nt.fn);
        if (r != 0xFFFF) fns[nf++] = r;
    }
    if (!nf) sb_fail("notation refers to unknown functions");
    if (nf == 1) return el_elab_app_name(fns[0], args, expected);
    el_likely(args, nf, fns);
    for (i = 0; i < nf; i++) {
        uint16_t mark = meta_save();
        uint8_t np = EL.npn, npt = EL.npt;
        volatile E r = NONE;
        SB_CATCH_BEGIN
            E e = el_elab_app_name(fns[i], args, expected);
            if (expected != NONE) el_check_expected(e, expected);
            r = e;
        SB_CATCH_ELSE
            r = NONE;
        SB_CATCH_END
        if (r != NONE) return r;
        meta_restore(mark);
        EL.npn = np; EL.npt = npt;
    }
    err_begin(); out_str("overloaded notation: no interpretation works"); err_end();
    sb_fail("\x01");
    return NONE;
}

/* ---------------------------------------------------------------- binders */
uint8_t el_binders(S bs, E *fvs, uint8_t max) BANKED {
    uint8_t k = 0;
    while (bs) {
        Syn c, b;
        S nl;
        syn_get(bs, &c); syn_get(c.x, &b);
        for (nl = b.x; nl;) {
            Syn nc, ni;
            E t;
            syn_get(nl, &nc); syn_get(nc.x, &ni);
            t = b.y ? el_elab_type(b.y) : el_new_type_mvar();
            if (k >= max) sb_fail("too many binders");
            fvs[k++] = el_push_local(ni.x, t, NONE, b.a);
            nl = nc.y;
        }
        bs = c.y;
    }
    return k;
}

static E e_pi(S bs, S body) {
    E fvs[12], r, saved = EL.locals;
    uint8_t n = el_binders(bs, fvs, 12);
    E b = el_elab_type(body);
    r = el_mk_binding(n, fvs, b, T_PI);
    EL.locals = saved;
    return r;
}
static E e_arrow(S a, S b) {
    E saved = EL.locals, t = el_elab_type(a), f, r;
    f = el_push_local(name_intern("a\xe2\x9c\x9d"), t, NONE, BI_DEFAULT);
    r = el_mk_binding(1, &f, el_elab_type(b), T_PI);
    EL.locals = saved;
    return r;
}
/* ∃ binders, body  ==  Exists (fun x => ∃ rest, body)  (built as syntax) */
static S exists_stx(S bs, S nl, S body) {
    Syn c, b, nc;
    S rest, bnd;
    if (!bs) return body;
    syn_get(bs, &c); syn_get(c.x, &b);
    if (!nl) nl = b.x;
    syn_get(nl, &nc);
    rest = nc.y ? exists_stx(bs, nc.y, body) : exists_stx(c.y, 0, body);
    bnd = syn_mk(S_BINDER, BI_DEFAULT, syn_cons(nc.x, 0), b.y, 0);
    return syn_mk(S_APP, 0, syn_mk(S_IDENT, 0, N_Exists, 0, 0),
                  syn_cons(syn_mk(S_FUN, 0, syn_cons(bnd, 0), rest, 0), 0), 0);
}

static E e_fun(S bs, S body, E expected) {
    E fvs[12], exp = expected != NONE ? meta_inst(expected) : NONE, saved = EL.locals, r;
    uint8_t n = 0;
    while (bs) {
        Syn c, b;
        S nl;
        syn_get(bs, &c); syn_get(c.x, &b);
        for (nl = b.x; nl;) {
            Syn nc, ni;
            E t, et = NONE, f;
            SbNode w;
            uint8_t bi = b.a;
            syn_get(nl, &nc); syn_get(nc.x, &ni);
            if (exp != NONE) {
                E x = exp;
                sb_rd(x, &w);
                if (TAG(w) != T_PI) { x = meta_whnf(x); sb_rd(x, &w); }
                if (TAG(w) == T_PI) et = x;
            }
            if (b.y) {
                t = el_elab_type(b.y);
                if (et != NONE && !meta_unify(t, w.a)) el_err_e("binder type mismatch: ", t);
            } else if (et != NONE) { t = w.a; bi = BINFO(w); }
            else t = el_new_type_mvar();
            if (n >= 12) sb_fail("too many binders");
            f = el_push_local(ni.x, t, NONE, bi);
            fvs[n++] = f;
            exp = et != NONE ? inst1(w.b, f) : NONE;
            nl = nc.y;
        }
        bs = c.y;
    }
    r = el_mk_binding(n, fvs, el_elab_check(body, exp), T_LAM);
    EL.locals = saved;
    return r;
}

/* let/have: value with binders */
#define lh_ty (SBS->v.lh_ty)
static E elab_with_binders(S bs, S tstx, S vstx) {
    E fvs[8], saved = EL.locals, ty = NONE, val;
    uint8_t n = el_binders(bs, fvs, 8);
    if (tstx) ty = el_elab_type(tstx);
    val = el_elab_check(vstx, ty);
    if (ty == NONE) ty = meta_infer(val);
    val = el_mk_binding(n, fvs, val, T_LAM);
    lh_ty = el_mk_binding(n, fvs, ty, T_PI);
    EL.locals = saved;
    return val;
}
static E e_let_have(Syn *s, E expected, uint8_t is_let) {
    Syn pr;
    E val, ty, f, b, r, saved = EL.locals;
    syn_get(s->y, &pr);
    val = elab_with_binders(pr.x, pr.y, pr.z);
    ty = lh_ty;
    f = el_push_local(s->x, ty, is_let ? val : NONE, BI_DEFAULT);
    b = el_elab_check(s->z, expected);
    r = el_mk_binding(1, &f, b, T_LAM);
    EL.locals = saved;
    return is_let ? r : mk_app(r, val);
}

/* ⟨a, b, ...⟩ */
static E e_anon(S list, E expected) {
    E t, f, ft;
    SbNode I;
    Decl d, c;
    E iargs[12];
    uint8_t na, cnt = 0, i;
    S x;
    if (expected == NONE) sb_fail("invalid \xe2\x9f\xa8...\xe2\x9f\xa9 notation, expected type is not known");
    t = meta_whnf(meta_inst(expected));
    sb_rd(app_fn(t), &I);
    if (TAG(I) != T_CONST || !env_find(I.a, &d) || d.kind != K_INDUCT || d.nctors != 1)
        el_err_e("invalid \xe2\x9f\xa8...\xe2\x9f\xa9 notation, not a structure: ", t);
    env_find(env_ctor_name(&d, 0), &c);
    na = app_args(t, iargs, 12);
    for (x = list; x;) { Syn cs; syn_get(x, &cs); cnt++; x = cs.y; }
    f = apps(mk_const(c.name, I.b), d.nparams, iargs);
    ft = meta_infer(f);
    x = list;
    for (i = 0; i < c.nfields; i++) {
        Syn cs;
        SbNode p;
        E av;
        ft = meta_whnf(ft);
        sb_rd(ft, &p);
        if (TAG(p) != T_PI) break;
        if (!x) sb_fail("invalid \xe2\x9f\xa8...\xe2\x9f\xa9 notation: too few arguments");
        syn_get(x, &cs);
        if (i == c.nfields - 1 && cs.y) {
            /* more arguments than fields: the rest form a nested ⟨...⟩ */
            S rest = syn_mk(S_ANON, 0, x, 0, 0);
            av = el_elab_check(rest, p.a);
            x = 0;
        } else {
            av = el_elab_check(cs.x, p.a);
            x = cs.y;
        }
        f = mk_app(f, av); ft = inst1(p.b, av);
    }
    if (x) sb_fail("invalid \xe2\x9f\xa8...\xe2\x9f\xa9 notation: too many arguments");
    (void)na;
    return el_check_expected(f, expected);
}

static E e_sorry(E expected) {
    if (expected == NONE) sb_fail("sorry: expected type must be known");
    return mk_app(mk_const(N_sorryAx, mk_lcons(el_sort_level(expected), NIL)), expected);
}

static E e_by(S tac, E expected) {
    E mv;
    if (expected == NONE) sb_fail("by: expected type must be known");
    mv = el_new_mvar(expected, MK_SYNTH);
    if (EL.npt >= MAXPT) sb_fail("too many tactic blocks");
    EL.pt_mv[EL.npt] = mv_id(mv); EL.pt_tac[EL.npt] = tac; EL.pt_loc[EL.npt] = EL.locals; EL.npt++;
    return mv;
}

static E e_tuple(S list, E expected) {
    /* (a, b, c) = Prod.mk a (Prod.mk b c) */
    Syn c;
    syn_get(list, &c);
    if (!c.y) return el_elab(c.x, expected);
    {
        S rest = syn_mk(S_TUPLE, 0, c.y, 0, 0);
        S args = syn_cons(c.x, syn_cons(rest, 0));
        return el_elab_app_name(N_Prod_mk, args, expected);
    }
}

/* ---------------------------------------------------------------- dispatch */
E el_elab(S stx, E expected) BANKED {
    Syn s;
    syn_get(stx, &s);
    switch (s.k) {
    case S_PAREN: return el_elab(s.x, expected);
    case S_SORT:
        if (s.a == 0) return mk_sort(lv_zero());
        {
            E l = s.x ? elab_level(s.x) : lv_zero();
            return mk_sort(s.a == 1 ? lv_succ(l) : l);
        }
    case S_HOLE: return el_new_mvar(expected != NONE ? expected : el_new_type_mvar(), MK_NATURAL);
    case S_SYNTH: {
        E m = el_new_mvar(expected != NONE ? expected : el_new_type_mvar(), MK_SYNTH);
        if (s.x) meta_set_name(mv_id(m), s.x);
        return m;
    }
    case S_NUM: return e_num(s.a ? s.x : mk_lit_small(s.x), expected);
    case S_SORRY: return e_sorry(expected);
    case S_STR: sb_fail("string literals are not supported");
    case S_IDENT: case S_EXPLICIT: return elab_app(stx, 0, expected, 0);
    case S_APP: return elab_app(s.x, s.y, expected, 0);
    case S_BINOP: return overloaded(s.a, 0, syn_cons(s.x, syn_cons(s.y, 0)), expected);
    case S_PREFIX: return overloaded(s.a, 1, syn_cons(s.x, 0), expected);
    case S_PI: return e_pi(s.x, s.y);
    case S_ARROW: return e_arrow(s.x, s.y);
    case S_EXISTS: return el_elab(exists_stx(s.x, 0, s.y), expected);
    case S_FUN: return e_fun(s.x, s.y, expected);
    case S_CDOT: sb_fail("\xc2\xb7 is only allowed in tactic blocks");
    case S_LET: return e_let_have(&s, expected, 1);
    case S_HAVE: return e_let_have(&s, expected, 0);
    case S_SHOW: {
        E ty = el_elab_type(s.x);
        if (expected != NONE && !meta_unify(ty, expected)) el_err_e("type mismatch: show ", ty);
        if (!s.y) sb_fail("show needs from or by");
        return el_elab_check(s.y, ty);
    }
    case S_ASCRIBE: {
        E ty = el_elab_type(s.y);
        return el_check_expected(el_elab_check(s.x, ty), expected);
    }
    case S_TUPLE: return e_tuple(s.x, expected);
    case S_ANON: return e_anon(s.x, expected);
    case S_BY: return e_by(s.x, expected);
    case S_MATCH: return mt_elab_match(stx, expected);
    case S_MATCHFUN: return mt_elab_match_fun(stx, expected);
    case S_PROJ: {
        E e = el_elab(s.x, NONE);
        return el_check_expected(elab_field(e, s.y, s.a), expected);
    }
    case S_NAMED: sb_fail("unexpected named argument");
    }
    sb_fail("unsupported syntax");
    return NONE;
}

/* ---------------------------------------------------------------- finishing */
void el_synthesize(void) BANKED {
    uint8_t i;
    for (i = 0; i < EL.npn; i++) {
        E r;
        r = el_numeral(EL.pn_n[i], EL.pn_ty[i]);
        if (r == NONE) {
            if (sb_tag(app_fn(meta_inst(EL.pn_ty[i]))) == T_MVAR) {
                meta_unify(EL.pn_ty[i], mk_const(N_Nat, NIL));
                r = EL.pn_n[i];
            } else el_err_e("failed to synthesize numeral of type ", EL.pn_ty[i]);
        }
        if (!meta_unify(mk_mvar(EL.pn_mv[i]), r)) el_err_e("type mismatch: a numeral is not ", mk_mvar(EL.pn_mv[i]));      /* (nothing else may take its place) */
    }
    EL.npn = 0;
    while (EL.npt) {
        uint16_t mv = EL.pt_mv[0];
        S tac = EL.pt_tac[0];
        E loc = EL.pt_loc[0];
        EL.npt--;
        memmove(EL.pt_mv, EL.pt_mv + 1, EL.npt * 2);
        memmove(EL.pt_tac, EL.pt_tac + 1, EL.npt * 2);
        memmove(EL.pt_loc, EL.pt_loc + 1, EL.npt * 2);
        tac_run_block(mv, tac, loc);
    }
    meta_solve_postponed();
}

E el_finalize(E e) BANKED {
    uint16_t ms[1];
    e = meta_inst(e);
    if (meta_unassigned(e, ms, 1)) {
        err_begin();
        out_str("don't know how to synthesize placeholder\n");
        out_goal(ms[0]);
        err_end();
        sb_fail("\x01");
    }
    return e;
}

/* remaining universe metavariables become fresh parameters u_1, u_2, ... */
#define lm_ids (SBS->v.lm_ids)
#define nlm (SBS->v.nlm)
static void scan_level(E l) {
    SbNode n;
    l = meta_inst_level(l);
    if (!sb_hasmv(l)) return;
    sb_rd(l, &n);
    switch (TAG(n)) {
    case T_LMVAR: { uint8_t i; for (i = 0; i < nlm; i++) if (lm_ids[i] == n.a) return; if (nlm < 8) lm_ids[nlm++] = n.a; return; }
    case T_LSUCC: scan_level(n.a); return;
    case T_LMAX: case T_LIMAX: scan_level(n.a); scan_level(n.b); return;
    }
}
static void scan_lm(E e) {
    SbNode n;
    while (e != NONE && !IS_ROM(e)) {
        sb_rd(e, &n);
        if (!HASMV(n)) return;
        switch (TAG(n)) {
        case T_SORT: scan_level(n.a); return;
        case T_CONST: { E l = n.b; SbNode c; while (l != NIL) { sb_rd(l, &c); scan_level(c.a); l = c.b; } return; }
        case T_APP: case T_LAM: case T_PI: scan_lm(n.a); e = n.b; continue;
        case T_LET: { SbNode lb; scan_lm(n.a); scan_lm(n.b); sb_rd(n.c, &lb); e = lb.a; continue; }
        case T_PROJ: e = n.c; continue;
        default: return;
        }
    }
}
void el_level_mvars_to_params(E *es, uint8_t n) BANKED {
    uint8_t i, k = 1;
    nlm = 0;
    for (i = 0; i < n; i++) { es[i] = meta_inst(es[i]); scan_lm(es[i]); }
    for (i = 0; i < nlm; i++) {
        char buf[8];
        uint16_t nm;
        uint8_t j, clash;
        do {
            buf[0] = 'u'; buf[1] = '_'; buf[2] = '0' + k; buf[3] = 0;
            nm = name_intern_w(buf);
            clash = 0;
            for (j = 0; j < EL.nlp; j++) if (EL.lp[j] == nm) clash = 1;
            k++;
        } while (clash);
        if (EL.nlp >= MAXLP) sb_fail("too many universe parameters");
        EL.lp[EL.nlp++] = nm;
        meta_unify_level(lv_mvar(lm_ids[i]), lv_param(nm));
    }
    for (i = 0; i < n; i++) es[i] = meta_inst(es[i]);
}
/* the declaration's universe parameters (in order) that occur in es */
#define used_lp (SBS->v.used_lp)
#define nused (SBS->v.nused)
static void scan_lp_level(E l) {
    SbNode n;
    sb_rd(l, &n);
    switch (TAG(n)) {
    case T_LPARAM: { uint8_t i; for (i = 0; i < nused; i++) if (used_lp[i] == n.a) return; if (nused < MAXLP) used_lp[nused++] = n.a; return; }
    case T_LSUCC: scan_lp_level(n.a); return;
    case T_LMAX: case T_LIMAX: scan_lp_level(n.a); scan_lp_level(n.b); return;
    }
}
static void scan_lp(E e) {
    SbNode n;
    while (e != NONE) {
        sb_rd(e, &n);
        switch (TAG(n)) {
        case T_SORT: scan_lp_level(n.a); return;
        case T_CONST: { E l = n.b; SbNode c; while (l != NIL) { sb_rd(l, &c); scan_lp_level(c.a); l = c.b; } return; }
        case T_APP: case T_LAM: case T_PI: scan_lp(n.a); e = n.b; continue;
        case T_LET: { SbNode lb; scan_lp(n.a); scan_lp(n.b); sb_rd(n.c, &lb); e = lb.a; continue; }
        case T_PROJ: e = n.c; continue;
        default: return;
        }
    }
}
E el_order_lparams(E *es, uint8_t n) BANKED {
    uint8_t i, j;
    E r = NIL;
    nused = 0;
    for (i = 0; i < n; i++) scan_lp(es[i]);
    for (i = EL.nlp; i-- > 0;) {
        for (j = 0; j < nused; j++) if (used_lp[j] == EL.lp[i]) { r = mk_lcons(lv_param(EL.lp[i]), r); break; }
    }
    return r;
}

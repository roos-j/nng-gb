#pragma bank 39
/* Commands and the per-file session (port of src/reference/sandbox/commands.py and Session.run). */
#include <string.h>
#include "sb.h"
#include "sb_elab.h"
#include "sb_ui.h"
#include "sbstatic.h"
#include "sbenv.h"

void err_begin(void) BANKED;
void err_end(void) BANKED;
void out_err_scratch(uint16_t pos) BANKED;
void sb_add_inductive(uint16_t name, E lparams, uint8_t nparams, E type,
                      uint8_t nctors, const uint16_t *cnames, const E *ctypes) BANKED;

static S hd(S l) { Syn c; syn_get(l, &c); return c.x; }
static S tl(S l) { Syn c; syn_get(l, &c); return c.y; }
static void msg_name(uint8_t kind, uint16_t n) { out_begin(kind, SS.cmd_pos); out_name(n); out_end(); }

/* ---------------------------------------------------------------- variables used by a declaration */
#define vbuf (SBS->v.vbuf)
#define vlen (SBS->v.vlen)
static uint8_t head_is_v(uint16_t n) {
    char b[40];
    name_str(n, b, 40);
    return !strncmp(b, vbuf, vlen) && (b[vlen] == 0 || b[vlen] == '.');
}
static uint8_t smentions(S s) {
    Syn x;
    while (s) {
        syn_get(s, &x);
        switch (x.k) {
        case S_IDENT: case S_EXPLICIT: return head_is_v(x.x);
        case S_CONS: case S_APP: case S_ARROW: case S_BINOP: case S_ASCRIBE: case S_SHOW: case S_MATCH: case S_ALT:
        case T_ALLGOALS:
            if (smentions(x.x)) return 1;
            s = x.y; continue;
        case S_FUN: case S_PI: case S_EXISTS: if (smentions(x.x)) return 1; s = x.y; continue;
        case S_BINDER: s = x.y; continue;
        case S_PREFIX: case S_PAREN: case S_TUPLE: case S_ANON: case S_PROJ: case S_BY: case S_MATCHFUN:
        case T_SEQ: case T_EXACT: case T_APPLY: case T_REFINE: case T_SPECIALIZE: case T_EXISTS: case T_CHANGE:
        case T_RW: case T_RWRULE: case T_SIMP: case T_SHOW: case T_TRY: case T_REPEAT: case T_FIRST: case T_FOCUS: case T_INJECTION:
            s = x.x; continue;
        case S_NAMED: case T_BYCASES: s = x.y; continue;
        case S_LET: case S_HAVE: if (smentions(x.y)) return 1; s = x.z; continue;
        case S_PAIR: if (smentions(x.x) || smentions(x.y)) return 1; s = x.z; continue;
        case T_HAVE: if (smentions(x.y)) return 1; s = x.z; continue;
        case T_INDUCTION: case T_CASES: if (smentions(x.x)) return 1; s = x.z; continue;
        case T_ALTC: case T_CASE: s = x.z; continue;
        case C_CTOR: if (smentions(x.y)) return 1; s = x.z; continue;
        case C_FIELD: s = x.y; continue;
        default: return 0;
        }
    }
    return 0;
}
static uint8_t mentions_name(S s, uint16_t v) {
    name_str(v, vbuf, 24);
    vlen = strlen(vbuf);
    return smentions(s);
}
/* binders of a declaration prefixed by the section variables it uses */
static S binders_with_vars(S binders, S a, S b, S c) {
    uint8_t used[MAXVARS], i, changed = 1;
    S out = 0, last = 0;
    memset(used, 0, sizeof used);
    while (changed) {
        changed = 0;
        for (i = 0; i < SS.nvars; i++) {
            if (used[i]) continue;
            if (mentions_name(binders, SS.var_name[i]) || mentions_name(a, SS.var_name[i]) ||
                mentions_name(b, SS.var_name[i]) || mentions_name(c, SS.var_name[i])) { used[i] = 1; changed = 1; continue; }
            {
                uint8_t j;
                for (j = 0; j < SS.nvars; j++) if (used[j] && j != i) {
                    Syn bg; syn_get(parse_binder_at(SS.var_pos[j]), &bg);
                    if (mentions_name(bg.y, SS.var_name[i])) { used[i] = 1; changed = 1; break; }
                }
            }
        }
    }
    for (i = 0; i < SS.nvars; i++) {
        Syn bg;
        S nb, cell, bl;
        uint8_t bound = 0;
        if (!used[i]) continue;
        for (bl = binders; bl; bl = tl(bl)) {
            Syn b2; S nl;
            syn_get(hd(bl), &b2);
            for (nl = b2.x; nl; nl = tl(nl)) { Syn ni; syn_get(hd(nl), &ni); if (ni.x == SS.var_name[i]) bound = 1; }
        }
        if (bound) continue;
        syn_get(parse_binder_at(SS.var_pos[i]), &bg);
        nb = syn_mk(S_BINDER, bg.a, syn_cons(syn_mk(S_IDENT, 0, SS.var_name[i], 0, 0), 0), bg.y, 0);
        cell = syn_cons(nb, 0);
        if (!out) out = cell; else syn_set_y(last, cell);
        last = cell;
    }
    if (!out) return binders;
    syn_set_y(last, binders);
    return out;
}

static uint8_t uses_sorry(E e) {
    SbNode n;
    while (e != NONE) {
        sb_rd(e, &n);
        switch (TAG(n)) {
        case T_CONST: return n.a == N_sorryAx;
        case T_APP: case T_LAM: case T_PI: if (uses_sorry(n.a)) return 1; e = n.b; continue;
        case T_LET: { SbNode lb; if (uses_sorry(n.a) || uses_sorry(n.b)) return 1; sb_rd(n.c, &lb); e = lb.a; continue; }
        case T_PROJ: e = n.c; continue;
        default: return 0;
        }
    }
    return 0;
}
static void warn_sorry(uint16_t n) {
    out_begin(MSG_WARN, SS.cmd_pos);
    if (n != 0xFFFF) { out_name(n); out_str(": "); }
    out_str("declaration uses 'sorry'");
    out_end();
}

/* ---------------------------------------------------------------- equation lemmas f.eq_i */
#define eq_counter (SBS->v.eq_counter)
#define eq_vars (SBS->v.eq_vars)
#define neqv (SBS->v.neqv)
static S conv_pat(S p) {
    Syn s;
    syn_get(p, &s);
    switch (s.k) {
    case S_HOLE: {
        char b[8];
        uint16_t n;
        eq_counter++;
        b[0] = 'x'; b[1] = 0xe2; b[2] = 0x9c; b[3] = 0x9d; b[4] = '0' + eq_counter; b[5] = 0;
        n = name_intern_w(b);
        if (neqv < 8) eq_vars[neqv++] = n;
        return syn_mk(S_IDENT, 0, n, 0, 0);
    }
    case S_IDENT: {
        uint16_t c = sess_resolve(s.x);
        uint8_t i;
        if (c != 0xFFFF && env_kind(c) == K_CTOR) return p;
        for (i = 0; i < neqv; i++) if (eq_vars[i] == s.x) return p;
        if (neqv < 8) eq_vars[neqv++] = s.x;
        return p;
    }
    case S_APP: {
        S out = 0, last = 0, a;
        for (a = s.y; a; a = tl(a)) {
            S cell = syn_cons(conv_pat(hd(a)), 0);
            if (!out) out = cell; else syn_set_y(last, cell);
            last = cell;
        }
        return syn_mk(S_APP, 0, s.x, out, 0);
    }
    case S_PAREN: return syn_mk(S_PAREN, 0, conv_pat(s.x), 0, 0);
    case S_BINOP: return syn_mk(S_BINOP, s.a, conv_pat(s.x), conv_pat(s.y), 0);
    case S_ANON: {
        S out = 0, last = 0, a;
        for (a = s.x; a; a = tl(a)) {
            S cell = syn_cons(conv_pat(hd(a)), 0);
            if (!out) out = cell; else syn_set_y(last, cell);
            last = cell;
        }
        return syn_mk(S_ANON, 0, out, 0, 0);
    }
    }
    return p;
}
static void gen_equations(uint16_t full, S binders, S alts) {
    uint8_t i = 0;
    S a;
    for (a = alts; a; a = tl(a), i++) {
        Syn alt;
        S args = 0, last = 0, bl, pl, lhs, stmt;
        uint16_t en;
        char suf[8];
        syn_get(hd(a), &alt);
        eq_counter = 0; neqv = 0;
        for (bl = binders; bl; bl = tl(bl)) {
            Syn b; S nl;
            syn_get(hd(bl), &b);
            for (nl = b.x; nl; nl = tl(nl)) {
                Syn ni; S cell;
                syn_get(hd(nl), &ni);
                cell = syn_cons(syn_mk(S_IDENT, 0, ni.x, 0, 0), 0);
                if (!args) args = cell; else syn_set_y(last, cell);
                last = cell;
            }
        }
        for (pl = alt.x; pl; pl = tl(pl)) {
            S cell = syn_cons(conv_pat(hd(pl)), 0);
            if (!args) args = cell; else syn_set_y(last, cell);
            last = cell;
        }
        lhs = syn_mk(S_APP, 0, syn_mk(S_IDENT, 0, full, 0, 0), args, 0);
        stmt = syn_mk(S_BINOP, K_EQ, lhs, alt.y, 0);
        if (neqv) {
            S names = 0; uint8_t k;
            for (k = neqv; k-- > 0;) names = syn_cons(syn_mk(S_IDENT, 0, eq_vars[k], 0, 0), names);
            stmt = syn_mk(S_PI, 0, syn_cons(syn_mk(S_BINDER, BI_DEFAULT, names, 0, 0), 0), stmt, 0);
        }
        suf[0] = 'e'; suf[1] = 'q'; suf[2] = '_'; suf[3] = '1' + i; suf[4] = 0;
        en = nm_join_s(full, suf, 1);
        SB_CATCH_BEGIN
            E fvs[12], ty, tt, lps, t, xs[16], args2[4], pf;
            uint8_t nf, nx = 0;
            SbNode fh;
            sb_reset();
            el_begin();
            nf = el_binders(binders, fvs, 12);
            ty = el_elab_type(stmt);
            el_synthesize();
            ty = el_finalize(ty);
            tt = el_mk_binding(nf, fvs, ty, T_PI);
            el_level_mvars_to_params(&tt, 1);
            lps = el_order_lparams(&tt, 1);
            tc_meta = 0;
            t = tt;
            for (;;) {
                SbNode p;
                sb_rd(t, &p);
                if (TAG(p) != T_PI || nx >= 16) break;
                xs[nx] = lctx_add(p.c, p.a, NONE, BINFO(p));
                t = inst1(p.b, xs[nx]);
                nx++;
            }
            sb_rd(app_fn(t), &fh);
            app_args(t, args2, 4);
            pf = mk_lam_fv(nx, xs, mk_app(mk_app(mk_const(N_Eq_refl, fh.b), args2[0]), args2[1]));
            sb_add_decl(en, K_THM, lps, tt, pf);
        SB_CATCH_ELSE
        SB_CATCH_END
    }
}

/* ---------------------------------------------------------------- def / theorem / example / axiom */
static void kernel_check_example(E lps, E tt, E vt) {
    tc_meta = 0;
    tc_lparams = lps;
    tc_ensure_sort(tc_infer(tt, 0));
    if (!tc_is_def_eq(tc_infer(vt, 0), tt)) sb_fail("example: type mismatch");
}
static void cmd_def(Syn *c) {
    Syn pr, vs;
    uint16_t name = c->x, full = 0xFFFF;
    S binders, tstx, vstx;
    E fvs[12], ty = NONE, val, es[2], lps;
    uint8_t nf, recursive = 0;
    syn_get(c->z, &pr);
    tstx = pr.x; vstx = pr.y;
    if (c->a != DK_EXAMPLE) {
        full = sess_full(name);
        if (env_kind(full) != 0xFF) { err_begin(); out_name(full); out_str(" has already been declared"); err_end(); sb_fail("\x01"); }
    }
    binders = binders_with_vars(c->y, tstx, c->a == DK_THEOREM ? 0 : vstx, 0);      /* (as in Lean: a proof does not bring in variables) */
    el_begin();
    nf = el_binders(binders, fvs, 12);
    if (tstx) { ty = el_elab_type(tstx); el_synthesize(); ty = meta_inst(ty); }     /* the statement is settled before the proof */
    if (SS.only != 0xFFFF && SS.cmd_pos < SS.only && c->a != DK_DEF && ty != NONE) {      /* believed */
        if (c->a == DK_EXAMPLE) return;
        el_synthesize();
        ty = el_finalize(ty);
        es[0] = el_mk_binding(nf, fvs, ty, T_PI);
        el_level_mvars_to_params(es, 1);
        lps = el_order_lparams(es, 1);
        tc_meta = 0;
        sb_add_decl(full, K_AXIOM, lps, es[0], NONE);
        return;
    }
    if (c->a != DK_EXAMPLE) recursive = mentions_name(vstx, name) || mentions_name(vstx, full);
    if (recursive) {
        if (ty == NONE) sb_fail("recursive definitions need a type");
        val = mt_elab_recursive(full, name, nf, fvs, ty, vstx);
    } else {
        if (c->a == DK_THEOREM && ty == NONE) sb_fail("theorem needs a type");
        val = el_elab_check(vstx, ty);
        if (ty == NONE) ty = meta_infer(val);
        el_synthesize();
    }
    val = el_finalize(val); ty = el_finalize(ty);
    es[0] = el_mk_binding(nf, fvs, ty, T_PI);
    es[1] = el_mk_binding(nf, fvs, val, T_LAM);
    el_level_mvars_to_params(es, 2);
    lps = el_order_lparams(es, 2);
    if (c->a == DK_EXAMPLE) {
        kernel_check_example(lps, es[0], es[1]);
        if (uses_sorry(es[1])) warn_sorry(0xFFFF);
        return;
    }
    {
        uint8_t sorry = uses_sorry(es[1]);
#ifdef SB_DEBUG
        { SbNode vn; sb_rd(es[1], &vn); if (HASFV(vn)) { out_begin(MSG_INFO, 0); out_expr(es[1]); out_end(); sb_fail("free vars"); } }
#endif
        tc_meta = 0;
        sb_add_decl(full, c->a == DK_THEOREM ? K_THM : K_DEFN, lps, es[0], es[1]);
        if (sorry) warn_sorry(full);
    }
    syn_get(vstx, &vs);
    if (c->a == DK_DEF && vs.k == S_MATCHFUN) gen_equations(full, binders, vs.x);
    msg_name(MSG_OK, full);
}
static void cmd_axiom(Syn *c) {
    uint16_t full = sess_full(c->x);
    S binders = binders_with_vars(c->y, c->z, 0, 0);
    E fvs[12], ty, tt, lps;
    uint8_t nf;
    if (env_kind(full) != 0xFF) { err_begin(); out_name(full); out_str(" has already been declared"); err_end(); sb_fail("\x01"); }
    el_begin();
    nf = el_binders(binders, fvs, 12);
    ty = el_elab_type(c->z);
    el_synthesize();
    ty = el_finalize(ty);
    tt = el_mk_binding(nf, fvs, ty, T_PI);
    el_level_mvars_to_params(&tt, 1);
    lps = el_order_lparams(&tt, 1);
    tc_meta = 0;
    sb_add_decl(full, K_AXIOM, lps, tt, NONE);
    msg_name(MSG_OK, full);
}

/* ---------------------------------------------------------------- inductive / structure */
static E implicit_prefix(E t, uint8_t n) {
    SbNode p;
    if (!n) return t;
    sb_rd(t, &p);
    if (TAG(p) != T_PI) return t;
    return mk_bind(T_PI, BI_IMPLICIT, p.c, p.a, implicit_prefix(p.b, n - 1));
}
static uint8_t promotable_indices(E tt, uint8_t np, uint8_t nc, const E *cts) {
    uint8_t k = 0, nidx, best, i, j;
    SbNode p;
    E t = tt;
    for (;;) { sb_rd(t, &p); if (TAG(p) != T_PI) break; k++; t = p.b; }
    if (k <= np || !nc) return 0;
    nidx = k - np;
    best = nidx;
    for (i = 0; i < nc; i++) {
        E args[12];
        uint8_t nb = 0, na;
        t = cts[i];
        for (j = 0; j < np; j++) { sb_rd(t, &p); if (TAG(p) != T_PI) return 0; t = p.b; }
        for (;;) { sb_rd(t, &p); if (TAG(p) != T_PI) break; nb++; t = p.b; }
        na = app_args(t, args, 12);
        for (j = 0; j < best && j < nb && np + j < na; j++) {
            SbNode a;
            sb_rd(args[np + j], &a);
            if (!(TAG(a) == T_BVAR && a.a == nb - 1 - j)) break;
        }
        if (j < best) best = j;
    }
    return best;
}
static void cmd_inductive_core(uint16_t name, S bs0, S tstx, S ctors, uint8_t quiet) {
    uint16_t full = sess_full(name), cnames[10];
    S binders = binders_with_vars(bs0, tstx, ctors, 0), cl;
    E params[8], ty, ind_ty, I, cts[10], tt, all_e[11], lps, Ic, auto_u = NONE;
    uint8_t np, nc = 0, i, nparams;
    if (env_kind(full) != 0xFF) { err_begin(); out_name(full); out_str(" has already been declared"); err_end(); sb_fail("\x01"); }
    el_begin();
    np = el_binders(binders, params, 8);
    if (tstx) ty = el_elab_type(tstx);
    else { auto_u = meta_new_lmvar(); ty = mk_sort(auto_u); }
    el_synthesize();
    ind_ty = el_mk_binding(np, params, meta_inst(ty), T_PI);
    I = lctx_add(name, meta_inst(ind_ty), NONE, BI_DEFAULT);
    EL.rec_name = name; EL.rec_name2 = full; EL.rec_f = I;
    for (cl = ctors; cl; cl = tl(cl)) {
        Syn cs;
        E cf[10], rt, saved = EL.locals;
        uint8_t ncf;
        syn_get(hd(cl), &cs);
        if (nc >= 10) sb_fail("too many constructors");
        ncf = el_binders(cs.y, cf, 10);
        rt = cs.z ? el_elab_type(cs.z) : apps(I, np, params);
        el_synthesize();
        cts[nc] = el_mk_binding(ncf, cf, meta_inst(rt), T_PI);
        EL.locals = saved;
        cnames[nc] = nm_join(full, cs.x, 1);
        nc++;
    }
    if (auto_u != NONE && sb_tag(meta_inst_level(auto_u)) == T_LMVAR) {
        /* no result type: the smallest universe that fits all fields (at least Type) */
        E lv = lv_succ(lv_zero());
        for (i = 0; i < nc; i++) {
            E t = meta_inst(cts[i]);
            for (;;) {
                SbNode p, ds;
                E dsort;
                t = meta_whnf(t);
                sb_rd(t, &p);
                if (TAG(p) != T_PI) break;
                dsort = meta_whnf(meta_infer(p.a));
                sb_rd(dsort, &ds);
                if (TAG(ds) == T_SORT) {
                    E l = meta_inst_level(ds.a);
                    if (!sb_hasmv(l) && !lv_geq(lv, l)) lv = lv_max(lv, l);
                }
                t = inst1(p.b, lctx_add(p.c, p.a, NONE, BI_DEFAULT));
            }
        }
        meta_unify_level(auto_u, lv);
        ind_ty = meta_inst(ind_ty);
    }
    all_e[0] = el_finalize(ind_ty);
    for (i = 0; i < nc; i++) all_e[i + 1] = el_finalize(el_mk_binding(np, params, cts[i], T_PI));
    el_level_mvars_to_params(all_e, nc + 1);
    lps = el_order_lparams(all_e, nc + 1);
    Ic = mk_const(full, lps);
    tt = inst1(abstr(all_e[0], 1, &I, 0), Ic);
    for (i = 0; i < nc; i++) cts[i] = implicit_prefix(inst1(abstr(all_e[i + 1], 1, &I, 0), Ic), np);
    nparams = np + promotable_indices(tt, np, nc, cts);
    /* EL is overlaid by the kernel's inductive checker from here on */
    tc_meta = 0;
    sb_add_inductive(full, lps, nparams, tt, nc, cnames, cts);
    aux_add_defs(full);
    if (!quiet) msg_name(MSG_OK, full);
}
static void cmd_structure(Syn *c) {
    Syn pr, pr2;
    S fields, cbs = 0, last = 0, f, ctor;
    uint16_t full = sess_full(c->x), cname;
    uint8_t nfld = 0, idx;
    syn_get(c->z, &pr); syn_get(pr.y, &pr2);
    cname = pr2.x; fields = pr2.y;
    for (f = fields; f; f = tl(f)) {
        Syn fd; S cell;
        syn_get(hd(f), &fd);
        cell = syn_cons(syn_mk(S_BINDER, BI_DEFAULT, syn_cons(syn_mk(S_IDENT, 0, fd.x, 0, 0), 0), fd.y, 0), 0);
        if (!cbs) cbs = cell; else syn_set_y(last, cell);
        last = cell;
        nfld++;
    }
    ctor = syn_cons(syn_mk(C_CTOR, 0, cname, cbs, 0), 0);
    cmd_inductive_core(c->x, c->y, pr.x, ctor, 1);
    /* projections S.f {params} (self : S params) : T */
    for (idx = 0, f = fields; f; f = tl(f), idx++) {
        Syn fd;
        Decl ind, ct;
        E t, ps[8], selfv, levels, cty, all[9], val, typ;
        uint8_t j;
        SbNode p;
        syn_get(hd(f), &fd);
        sb_reset();
        tc_meta = 0;
        env_find(full, &ind);
        env_find(env_ctor_name(&ind, 0), &ct);
        levels = ind.lps;
        t = ind.type;
        for (j = 0; j < ind.nparams; j++) { t = tc_whnf(t); sb_rd(t, &p); ps[j] = lctx_add(p.c, p.a, NONE, BI_IMPLICIT); t = inst1(p.b, ps[j]); }
        selfv = lctx_add(name_intern("self"), apps(mk_const(full, levels), ind.nparams, ps), NONE, BI_DEFAULT);
        cty = inst_lparams(ct.type, ct.lps, levels);
        for (j = 0; j < ind.nparams; j++) { cty = tc_whnf(cty); sb_rd(cty, &p); cty = inst1(p.b, ps[j]); }
        for (j = 0; j < idx; j++) { cty = tc_whnf(cty); sb_rd(cty, &p); cty = inst1(p.b, mk_proj(full, j, selfv)); }
        cty = tc_whnf(cty); sb_rd(cty, &p);
        for (j = 0; j < ind.nparams; j++) all[j] = ps[j];
        all[ind.nparams] = selfv;
        val = mk_lam_fv(ind.nparams + 1, all, mk_proj(full, idx, selfv));
        typ = mk_pi_fv(ind.nparams + 1, all, p.a);
        sb_add_decl(nm_join(full, fd.x, 1), K_DEFN, levels, typ, val);
    }
    (void)nfld;
    msg_name(MSG_OK, full);
}

/* ---------------------------------------------------------------- queries */
static E normalize(E e, uint8_t depth) {
    SbNode n;
    if (depth > 60) return e;
    e = tc_whnf(e);
    sb_rd(e, &n);
    if (TAG(n) == T_APP) {
        E args[12], f = app_fn(e);
        uint8_t na = app_args(e, args, 12), i;
        if (na > 12) return e;
        if (sb_tag(f) != T_CONST) f = normalize(f, depth + 1);
        for (i = 0; i < na; i++) args[i] = normalize(args[i], depth + 1);
        return apps(f, na, args);
    }
    if (TAG(n) == T_LAM || TAG(n) == T_PI) {
        E x = lctx_add(n.c, n.a, NONE, BINFO(n));
        E b = normalize(inst1(n.b, x), depth + 1);
        return TAG(n) == T_LAM ? mk_lam_fv(1, &x, b) : mk_pi_fv(1, &x, b);
    }
    return e;
}
static void print_decl(uint16_t c, uint8_t full) {
    Decl d;
    env_find(c, &d);
    out_begin(MSG_INFO, SS.cmd_pos);
    if (full) {
        static const char * const kw[] = {"axiom ", "def ", "theorem ", "opaque ", "axiom ", "inductive ", "constructor ", "recursor "};
        out_str(kw[d.kind]);
    }
    out_name(c); out_str(" : "); out_expr(d.type);
    out_end();
}
static void cmd_query(Syn *c) {
    Syn s;
    E e;
    syn_get(c->x, &s);
    el_begin();
    if (c->k == C_PRINT) {
        uint16_t r;
        if (s.k != S_IDENT) sb_fail("#print expects a name");
        r = sess_resolve(s.x);
        if (r == 0xFFFF) { err_begin(); out_str("unknown constant "); out_name(s.x); err_end(); sb_fail("\x01"); }
        print_decl(r, 1);
        return;
    }
    if (c->k == C_CHECK && s.k == S_IDENT) {
        uint16_t r = sess_resolve(s.x);
        if (r != 0xFFFF) { print_decl(r, 0); return; }
    }
    e = el_elab(c->x, NONE);
    el_synthesize();
    e = meta_inst(e);
    if (c->k == C_CHECK) {
        E t = meta_infer(e);
        out_begin(MSG_INFO, SS.cmd_pos);
        out_expr(e); out_str(" : "); out_expr(t);
        out_end();
        return;
    }
    e = el_finalize(e);
    tc_meta = 0;
    tc_lparams = NIL;
    {
        uint8_t i;
        for (i = EL.nlp; i-- > 0;) tc_lparams = mk_lcons(lv_param(EL.lp[i]), tc_lparams);
    }
    tc_infer(e, 0);
    e = normalize(e, 0);
    out_begin(MSG_INFO, SS.cmd_pos);
    out_expr(e);
    out_end();
}

/* ---------------------------------------------------------------- #print axioms */
/* which nodes have been looked at: a bit for each, in the place of the unifier's tables (SRAM bank 10), which only matter within a command */
#define AX_SEEN ((uint8_t *)0xA000)
#define AX_BYTES (SB_MAX_NODE / 8 + SB_NNODES / 8 + 2)
typedef struct { uint8_t rom; uint8_t user[32]; uint8_t todo[32]; } Ax;
static Ax *ax;
static void ax_walk(E e) {
    SbNode n;
    while (e != NONE && e != NIL) {
        uint16_t i = IS_ROM(e) ? SB_MAX_NODE + (e & 0x7FFF) : e, k;
        uint8_t m = 1 << (i & 7);
        sb_ram_bank(10);
        if (AX_SEEN[i >> 3] & m) return;
        AX_SEEN[i >> 3] |= m;
        sb_rd(e, &n);
        switch (TAG(n)) {
        case T_CONST:
            if (n.a < SB_NNAMES) {
                uint8_t a;
                sb_rom_copy(SB_TABLES_BANK, &sb_name_decl[n.a], &k, 2);
                if (k != 0xFFFF) { sb_rom_copy(SB_TABLES_BANK, &sb_decl_mod[k], &a, 1); if ((SBS->modmask >> a) & 1) { sb_rom_copy(SB_TABLES_BANK, &sb_decl_ax[k], &a, 1); ax->rom |= a; return; } }
            }
            {
                Decl d;
                uint16_t cnt = env_count();
                for (k = SB_NDECLS; k < cnt && k < SB_NDECLS + 256; k++) if (env_get(k, &d) && d.name == n.a) { ax->todo[(uint8_t)(k - SB_NDECLS) >> 3] |= 1 << ((k - SB_NDECLS) & 7); break; }
            }
            return;
        case T_APP: case T_LAM: case T_PI: ax_walk(n.a); e = n.b; continue;
        case T_LET: { SbNode lb; ax_walk(n.a); ax_walk(n.b); sb_rd(n.c, &lb); e = lb.a; continue; }
        case T_PROJ: e = n.c; continue;
        default: return;
        }
    }
}
static void cmd_axioms(uint16_t nmx) {
    Ax A;
    uint16_t r = sess_resolve(nmx), k, cnt = env_count(), n;
    uint8_t i, more, any = 0;
    Decl d;
    if (r == 0xFFFF) { err_begin(); out_str("unknown constant "); out_name(nmx); err_end(); sb_fail("\x01"); }
    memset(&A, 0, sizeof A);
    ax = &A;
    sb_ram_bank(10); memset(AX_SEEN, 0, AX_BYTES);
    ax_walk(mk_const(r, NIL));
    do {
        more = 0;
        for (i = 0; i < 255 && SB_NDECLS + i < cnt; i++) {
            uint8_t m = 1 << (i & 7);
            if (!(A.todo[i >> 3] & m) || (A.user[i >> 3] & m)) continue;
            A.user[i >> 3] |= m; more = 1;
            env_get(SB_NDECLS + i, &d);
            ax_walk(d.type);
            if (d.kind == K_DEFN || d.kind == K_THM || d.kind == K_OPAQUE) ax_walk(d.value);
        }
    } while (more);
    out_begin(MSG_INFO, SS.cmd_pos);
    out_str("'"); out_name(r); out_str("' ");
    for (i = 0; i < SB_NAXIOMS; i++) if (A.rom & (1 << i)) {
        out_str(any ? ", " : "depends on axioms: ["); any = 1;
        sb_rom_copy(SB_TABLES_BANK, &sb_axioms[i], &n, 2); out_name(n);
    }
    for (k = SB_NDECLS; k < cnt && k < SB_NDECLS + 255; k++) {
        i = k - SB_NDECLS;
        if (!(A.user[i >> 3] & (1 << (i & 7)))) continue;
        env_get(k, &d);
        if (d.kind == K_AXIOM) { out_str(any ? ", " : "depends on axioms: ["); any = 1; out_name(d.name); }
    }
    out_str(any ? "]" : "does not depend on any axioms");
    out_end();
}

/* ---------------------------------------------------------------- scopes, imports */
static uint8_t is_namespace(uint16_t n) {
    char b[40], p[40];
    uint16_t i, cnt = name_count();
    uint8_t l;
    name_str(n, p, 36);
    l = strlen(p);
    p[l++] = '.'; p[l] = 0;
    for (i = 0; i < cnt; i++) {
        name_str(i, b, 40);
        if (!strncmp(b, p, l) && env_kind(i) != 0xFF) return 1;
    }
    return 0;
}
static uint8_t module_index(uint16_t n) {
    char b[24];
    uint8_t i;
    name_str(n, b, 24);
    for (i = 0; i < SB_NMODULES; i++) {
        char m[20];
        sb_rom_copy(SB_TABLES_BANK, sb_mod_name[i], m, 20);
        if (!strcmp(b, m)) return i;
    }
    return 0xFF;
}
/* user files (sb_ui.h) */
static uint8_t user_file(uint16_t n, uint16_t *off, uint16_t *len) {
    char want[24];
    uint8_t i, cnt;
    name_str(n, want, 24);
    sb_ram_bank(15);
    if (FS_MAGIC[0] != 'S' || FS_MAGIC[1] != 'H') return 0;
    cnt = FS_N;
    for (i = 0; i < cnt && i < FS_MAXF; i++) {
        FsEnt e;
        sb_ram_bank(15);
        memcpy(&e, FS_ENT + i, sizeof e);
        if (!strncmp(e.name, want, 12)) { *off = e.off; *len = e.len; return 1; }
    }
    return 0;
}
static void cmd_import(uint16_t n) {
    uint8_t m = module_index(n), i, nerr;
    uint16_t off, len, pos;
    Sess saved;
    if (m != 0xFF) {
        uint32_t mask;                                   /* with what the module itself imports */
        sb_rom_copy(SB_TABLES_BANK, &sb_mod_mask[m], &mask, 4);
        SBS->modmask |= mask;
        env_cache_clear();
        return;
    }
    for (i = 0; i < SBS->v.nimported; i++) if (SBS->v.imported[i] == n) return;
    if (!user_file(n, &off, &len)) { err_begin(); out_str("unknown file "); out_name(n); err_end(); sb_fail("\x01"); }
    if (SS.import_depth >= 3) sb_fail("imports nested too deeply");
    if (SBS->v.nimported < 6) SBS->v.imported[SBS->v.nimported++] = n;
    pos = parse_get_pos();
    memcpy(&saved, &SS, sizeof(Sess));
    SS.nns = 0; SS.nopen = 0; SS.nuniv = 0; SS.nvars = 0;
    SS.cursor = 0xFFFF; SS.stop_pos = 0xFFFF; SS.only = 0xFFFF;
    SS.import_depth++;
    SS.main_off = off; SS.main_len = len;
    tokens_load(15, off, len);
    nerr = sess_run_tokens();
    memcpy(&SS, &saved, sizeof(Sess));
    tokens_load(15, SS.main_off, SS.main_len);
    parse_set_pos(pos);
    if (nerr) { err_begin(); out_str("errors in imported file "); out_name(n); err_end(); sb_fail("\x01"); }
}

void cmd_run(S cmd) BANKED {
    Syn c;
    syn_get(cmd, &c);
    switch (c.k) {
    case C_DEF: cmd_def(&c); return;
    case C_AXIOM: cmd_axiom(&c); return;
    case C_INDUCTIVE: { Syn pr; syn_get(c.z, &pr); cmd_inductive_core(c.x, c.y, pr.x, pr.y, 0); return; }
    case C_STRUCTURE: cmd_structure(&c); return;
    case C_UNIVERSE: {
        S l;
        for (l = c.x; l; l = tl(l)) {
            Syn u; uint8_t i, have = 0;
            syn_get(hd(l), &u);
            for (i = 0; i < SS.nuniv; i++) if (SS.univ[i] == u.x) have = 1;
            if (!have) { if (SS.nuniv >= MAXUNIV) sb_fail("too many universes"); SS.univ[SS.nuniv++] = u.x; }
        }
        return;
    }
    case C_VARIABLE: {
        S l, nl;
        for (l = c.x; l; l = tl(l)) {
            Syn b;
            uint8_t k = 0;
            syn_get(hd(l), &b);
            for (nl = b.x; nl; nl = tl(nl), k++) {
                Syn ni;
                syn_get(hd(nl), &ni);
                if (SS.nvars >= MAXVARS) sb_fail("too many variables");
                SS.var_pos[SS.nvars] = b.z; SS.var_name[SS.nvars] = ni.x; SS.var_idx[SS.nvars] = k;
                SS.nvars++;
            }
        }
        return;
    }
    case C_NAMESPACE: case C_SECTION: {
        uint8_t i = SS.nns;
        if (i >= MAXNS) sb_fail("too deeply nested");
        SS.ns_kind[i] = c.k == C_SECTION;
        SS.ns_name[i] = c.x;
        SS.ns_full[i] = c.k == C_NAMESPACE ? nm_join(sess_cur_ns(), c.x, 1) : sess_cur_ns();
        SS.sc_univ[i] = SS.nuniv; SS.sc_vars[i] = SS.nvars; SS.sc_open[i] = SS.nopen;
        SS.nns++;
        return;
    }
    case C_END: {
        uint8_t i;
        if (!SS.nns) sb_fail("end without namespace/section");
        i = SS.nns - 1;
        if ((c.x ? c.x : 0) != (SS.ns_name[i] ? SS.ns_name[i] : 0)) {
            err_begin(); out_str("invalid end, expected 'end");
            if (SS.ns_name[i]) { out_str(" "); out_name(SS.ns_name[i]); }
            out_str("'"); err_end();
            sb_fail("\x01");
        }
        SS.nuniv = SS.sc_univ[i]; SS.nvars = SS.sc_vars[i]; SS.nopen = SS.sc_open[i];
        SS.nns--;
        return;
    }
    case C_OPEN: {
        S l;
        for (l = c.x; l; l = tl(l)) {
            Syn o;
            syn_get(hd(l), &o);
            if (!is_namespace(o.x)) { err_begin(); out_str("unknown namespace '"); out_name(o.x); out_str("'"); err_end(); sb_fail("\x01"); }
            if (SS.nopen >= MAXOPEN) sb_fail("too many open namespaces");
            SS.opened[SS.nopen++] = o.x;
        }
        return;
    }
    case C_IMPORT: cmd_import(c.x); return;
    case C_NOTATION: {
        Notation nt;
        uint16_t fn = sess_resolve(c.z);
        if (fn == 0xFFFF) { err_begin(); out_str("unknown function '"); out_name(c.z); out_str("'"); err_end(); sb_fail("\x01"); }
        nt.tok = tok_of_name(c.y);
        if (nt.tok == 0xFF) sb_fail("notation: unsupported token");
        nt.kind = c.a; nt.prec = c.x; nt.fn = fn;
        if (!nt_add(&nt)) sb_fail("notation: the token already has another precedence");
        return;
    }
    case C_CHECK: case C_REDUCE: case C_EVAL: case C_PRINT: cmd_query(&c); return;
    case C_AXIOMS: cmd_axioms(c.x); return;
    case C_INITQUOT: return;     /* the quotient is built in */
    }
    sb_fail("unknown command");
}

/* ---------------------------------------------------------------- session */
void sess_begin(void) BANKED {
    memset(&SS, 0, sizeof(Sess));
    SS.cursor = 0xFFFF; SS.stop_pos = 0xFFFF; SS.only = 0xFFFF;
    SBS->v.nimported = 0;
    SBS->modmask = 1;        /* the Prelude */
    env_cache_clear();
    env_user_reset();
    nt_reset_user();
    out_reset();
    sb_reset();
}

#ifdef SB_DEBUG
uint16_t sb_dbg_pos, sb_dbg_cnt;
#endif
/* elaborate the loaded token buffer; returns the number of errors */
uint8_t sess_run_tokens(void) BANKED {
    volatile uint8_t nerr = 0;
    parse_begin();
    while (!parse_at_end()) {
        volatile uint16_t start = parse_get_pos();
        if (SS.stop_pos != 0xFFFF && start > SS.stop_pos) break;
        if (SS.progress && !SS.import_depth) ui_progress(start, SS.stop_pos != 0xFFFF ? SS.stop_pos + 1 : ntoks);
        volatile S cmd = 0;
        volatile uint8_t stage = 0;
        SS.cmd_pos = start;
        SS.cursor_done = 0;
#ifdef SB_DEBUG
        sb_dbg_pos = start; sb_dbg_cnt++;
#endif
        SB_CATCH_BEGIN
            cmd = parse_command();
            stage = 1;
            sb_reset();
            tc_meta = 0;
            cmd_run(cmd);
            stage = 2;
        SB_CATCH_ELSE
        SB_CATCH_END
        tc_meta = 0;
        if (stage == 0) {
            out_begin(MSG_ERR, parse_pos);
            out_str("parse error: "); out_str(sb_errmsg);
            out_end();
            nerr++;
            parse_skip_bad(start);
        } else if (stage == 1) {
            if (sb_errmsg[0] == 1) out_err_scratch(start);
            else { out_begin(MSG_ERR, start); out_str(sb_errmsg); out_end(); }
            nerr++;
        }
    }
    if (SS.progress && !SS.import_depth) ui_progress(1, 1);
    return nerr;
}

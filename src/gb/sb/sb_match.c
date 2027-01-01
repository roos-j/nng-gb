#pragma bank 37
/* match, definitions by pattern matching, structural recursion via I.brecOn (port of src/reference/sandbox/match.py).
   Rows, patterns and bindings are kept as syntax nodes (P_ROW, P_CTOR, P_BIND, P_CAPP). */
#include <string.h>
#include "sb.h"
#include "sb_elab.h"
#include "sbstatic.h"
#include "sbenv.h"

void err_begin(void) BANKED;
void err_end(void) BANKED;
#define alts_used (SBS->v.alts_used)         /* rows that some case comes to */
#define WILD() syn_mk(S_HOLE, 0, 0, 0, 0)

/* fvar substitution olds -> news */
static E fsubst(E e, uint8_t n, const E *olds, const E *news) { return inst(abstr(e, n, olds, 0), n, news, 0); }

/* ---------------------------------------------------------------- patterns */
static uint16_t ctor_name(uint16_t n, E ty) {
    uint16_t cands[2], hd = 0xFFFF;
    uint8_t nc = 0, i;
    if (ty != NONE) {
        SbNode h;
        sb_rd(app_fn(meta_whnf(ty)), &h);
        if (TAG(h) == T_CONST) { hd = h.a; cands[nc++] = nm_join(h.a, n, 0); }
    }
    cands[nc++] = sess_resolve(n);
    for (i = 0; i < nc; i++) {
        Decl d;
        if (cands[i] == 0xFFFF || !env_find(cands[i], &d) || d.kind != K_CTOR) continue;
        if (hd != 0xFFFF && d.induct != hd) continue;
        return cands[i];
    }
    return 0xFFFF;
}
static S succs(S p, uint16_t k) {
    while (k--) p = syn_mk(P_CTOR, 0, N_Nat_succ, syn_cons(p, 0), 0);
    return p;
}
/* syntax -> pattern node (S_HOLE wild, S_IDENT var, P_CTOR, or S_ANON kept) */
static S to_pat(S stx, E ty) {
    Syn s;
    syn_get(stx, &s);
    switch (s.k) {
    case S_HOLE: case P_CTOR: return stx;
    case S_PAREN: return to_pat(s.x, ty);
    case S_NUM: if (s.a) sb_fail("number too large for a pattern"); return succs(syn_mk(P_CTOR, 0, N_Nat_zero, 0, 0), s.x);
    case S_BINOP: {
        Syn r;
        syn_get(s.y, &r);
        if (s.a == K_PLUS && r.k == S_NUM) return succs(to_pat(s.x, ty), r.x);
        break;
    }
    case S_IDENT: {
        uint16_t c = ctor_name(s.x, ty);
        if (c != 0xFFFF) return syn_mk(P_CTOR, 0, c, 0, 0);
        if (nm_has_dot(s.x)) sb_fail("invalid pattern");
        return stx;
    }
    case S_APP: {
        Syn h;
        syn_get(s.x, &h);
        if (h.k == S_IDENT) {
            uint16_t c = ctor_name(h.x, ty);
            if (c == 0xFFFF) { err_begin(); out_str("invalid pattern: "); out_name(h.x); out_str(" is not a constructor"); err_end(); sb_fail("\x01"); }
            return syn_mk(P_CTOR, 0, c, s.y, 0);
        }
        break;
    }
    case S_ANON: return stx;
    }
    sb_fail("invalid pattern");
    return 0;
}
static S anon_pat(S args, E ty) {
    E t = meta_whnf(ty);
    SbNode I;
    Decl d, c;
    uint8_t n = 0, k;
    S x, out = 0, last = 0;
    sb_rd(app_fn(t), &I);
    if (TAG(I) != T_CONST || !env_find(I.a, &d) || d.kind != K_INDUCT || d.nctors != 1) sb_fail("invalid \xe2\x9f\xa8...\xe2\x9f\xa9 pattern");
    env_find(env_ctor_name(&d, 0), &c);
    for (x = args; x;) { Syn cs; syn_get(x, &cs); n++; x = cs.y; }
    if (n > c.nfields && c.nfields) {
        /* args[:nf-1] + [anon(args[nf-1:])] */
        x = args;
        for (k = 0; k + 1 < c.nfields; k++) {
            Syn cs; S cell;
            syn_get(x, &cs);
            cell = syn_cons(cs.x, 0);
            if (!out) out = cell; else syn_set_y(last, cell);
            last = cell;
            x = cs.y;
        }
        {
            S cell = syn_cons(syn_mk(S_ANON, 0, x, 0, 0), 0);
            if (!out) out = cell; else syn_set_y(last, cell);
        }
        args = out;
    }
    return syn_mk(P_CTOR, 0, c.name, args, 0);
}

/* ---------------------------------------------------------------- compilation */
static uint8_t s_len(S l) { uint8_t k = 0; while (l) { Syn c; syn_get(l, &c); k++; l = c.y; } return k; }
static S s_tail(S l) { Syn c; syn_get(l, &c); return c.y; }
static S s_head(S l) { Syn c; syn_get(l, &c); return c.x; }
static E remap1(E f, E from, E to) {
    SbNode a, b;
    while (from != NIL) { sb_rd(from, &a); sb_rd(to, &b); if (a.a == f) return b.a; from = a.b; to = b.b; }
    return f;
}
static E remap_list(E l, E from, E to) {
    E r = NIL; SbNode c;
    l = list_rev(l);
    while (l != NIL) { sb_rd(l, &c); r = list_cons(remap1(c.a, from, to), r); l = c.b; }
    return r;
}
/* binds: P_BIND(x name, y fvar | 0, z P_CAPP(x ctor, y fields list) | 0) */
static S remap_binds(S binds, E from, E to) {
    S out = 0;
    if (from == NIL) return binds;
    while (binds) {
        Syn c, b;
        S nb;
        syn_get(binds, &c); syn_get(c.x, &b);
        if (b.z) {
            Syn ca; syn_get(b.z, &ca);
            nb = syn_mk(P_BIND, 0, b.x, 0, syn_mk(P_CAPP, 0, ca.x, remap_list(ca.y, from, to), 0));
        } else nb = syn_mk(P_BIND, 0, b.x, remap1(b.y, from, to), 0);
        out = syn_cons(nb, out);
        binds = c.y;
    }
    return out;
}
static S s_append_wilds(uint8_t n, S rest) { while (n--) rest = syn_cons(WILD(), rest); return rest; }
static S s_concat(S a, S b) {
    if (!a) return b;
    { Syn c; syn_get(a, &c); return syn_cons(c.x, s_concat(c.y, b)); }
}

static void leaf(uint16_t g, S row);
static void compile_match(uint16_t g, E vars, S rows) {
    E v, vty;
    S r, pats = 0, plast = 0;
    uint8_t all_var = 1, nr, i;
    CaseRes res[MAXCASES];
    if (!rows) { err_begin(); out_str("missing cases:\n"); out_goal(g); err_end(); sb_fail("\x01"); }
    if (vars == NIL) { leaf(g, s_head(rows)); return; }
    { SbNode c; sb_rd(vars, &c); v = c.a; }
    vty = meta_inst(lctx_type(v));
    for (r = rows; r; r = s_tail(r)) {
        Syn row, ps;
        S p, cell;
        syn_get(s_head(r), &row);
        p = s_head(row.x);
        p = to_pat(p, vty);
        syn_get(p, &ps);
        if (ps.k == S_ANON) { p = anon_pat(ps.x, vty); syn_get(p, &ps); }
        if (ps.k == P_CTOR) all_var = 0;
        cell = syn_cons(p, 0);
        if (!pats) pats = cell; else syn_set_y(plast, cell);
        plast = cell;
    }
    if (all_var) {
        S nrows = 0, p2 = pats;
        E rest;
        { SbNode c; sb_rd(vars, &c); rest = c.b; }
        for (r = rows; r; r = s_tail(r), p2 = s_tail(p2)) {
            Syn row, ps;
            S binds;
            syn_get(s_head(r), &row);
            syn_get(s_head(p2), &ps);
            binds = row.z;
            if (ps.k == S_IDENT) binds = syn_cons(syn_mk(P_BIND, 0, ps.x, v, 0), binds);
            nrows = syn_cons(syn_mk(P_ROW, row.a, s_tail(row.x), row.y, binds), nrows);
        }
        /* keep row order */
        { S rev = 0; while (nrows) { rev = syn_cons(s_head(nrows), rev); nrows = s_tail(nrows); } nrows = rev; }
        compile_match(g, rest, nrows);
        return;
    }
    nr = cs_elim(g, v, 0, 0, 0);
    memcpy(res, case_res, nr * sizeof(CaseRes));
    {
        SbNode h; Decl ind;
        sb_rd(app_fn(meta_whnf(vty)), &h);
        env_find(h.a, &ind);
        for (i = 0; i < nr; i++) {
            uint16_t cname = 0xFFFF;
            uint8_t k, nfl = list_len(res[i].fields);
            E rest;
            S nrows = 0, p2 = pats;
            for (k = 0; k < ind.nctors; k++) {
                uint16_t cn = env_ctor_name(&ind, k);
                if (nm_last(cn, 1) == res[i].ctor_short) cname = cn;
            }
            { SbNode c; sb_rd(vars, &c); rest = remap_list(c.b, res[i].remap_from, res[i].remap_to); }
            for (r = rows; r; r = s_tail(r), p2 = s_tail(p2)) {
                Syn row, ps;
                S binds;
                syn_get(s_head(r), &row);
                syn_get(s_head(p2), &ps);
                binds = remap_binds(row.z, res[i].remap_from, res[i].remap_to);
                if (ps.k == P_CTOR) {
                    Decl cd;
                    uint8_t ns = s_len(ps.y);
                    if (ps.x != cname) continue;
                    env_find(cname, &cd);
                    if (ns > cd.nfields) sb_fail("too many arguments in pattern");
                    nrows = syn_cons(syn_mk(P_ROW, row.a, s_append_wilds(cd.nfields - ns, s_concat(ps.y, s_tail(row.x))), row.y, binds), nrows);
                } else {
                    if (ps.k == S_IDENT) binds = syn_cons(syn_mk(P_BIND, 0, ps.x, 0, syn_mk(P_CAPP, 0, cname, res[i].fields, 0)), binds);
                    nrows = syn_cons(syn_mk(P_ROW, row.a, s_append_wilds(nfl, s_tail(row.x)), row.y, binds), nrows);
                }
            }
            { S rev = 0; while (nrows) { rev = syn_cons(s_head(nrows), rev); nrows = s_tail(nrows); } nrows = rev; }
            {
                /* vars := fields ++ rest */
                E fl = list_rev(res[i].fields), nv = rest;
                SbNode c;
                while (fl != NIL) { sb_rd(fl, &c); nv = list_cons(c.a, nv); fl = c.b; }
                compile_match(res[i].goal, nv, nrows);
            }
        }
    }
}

static void leaf(uint16_t g, S row) {
    Syn rw;
    S b;
    E e;
    uint32_t used;
    syn_get(row, &rw);
    alts_used |= 1UL << rw.a;
    for (b = rw.z; b; b = s_tail(b)) {
        Syn bd;
        syn_get(s_head(b), &bd);
        if (bd.z) {
            Syn ca;
            Decl cd;
            E c, ct, val, vt, loc, fl, args[12];
            uint8_t i, na = 0;
            uint16_t ng;
            syn_get(bd.z, &ca);
            c = el_mk_const(ca.x);
            ct = meta_infer(c);
            env_find(ca.x, &cd);
            st_set_locals(g);
            fl = ca.y;
            for (i = 0; i < cd.nparams + cd.nfields && i < 12; i++) {
                SbNode p;
                E a;
                ct = meta_whnf(ct);
                sb_rd(ct, &p);
                if (i < cd.nparams) a = el_new_mvar(p.a, MK_NATURAL);
                else { SbNode fc; sb_rd(fl, &fc); a = fc.a; fl = fc.b; }
                args[na++] = a;
                ct = inst1(p.b, a);
            }
            val = apps(c, na, args);
            vt = meta_infer(val);
            loc = lctx_add(bd.x, vt, val, BI_DEFAULT);
            ng = st_new_goal(list_cons(loc, meta_mctx(g)), st_gtype(g), meta_name(g));
            st_close_with(g, el_mk_binding(1, &loc, mk_mvar(ng), T_LAM));
            g = ng;
        } else lctx_set_name(bd.y, bd.x);
    }
    st_set_locals(g);
    used = alts_used;                           /* (a match inside begins anew) */
    e = el_elab_check(rw.y, st_gtype(g));
    alts_used = used;
    e = meta_inst(e);
    e = mt_replace_rec_calls(g, e);
    st_close_with(g, e);
}

static S mk_rows(S alts) {
    S out = 0, last = 0;
    uint8_t no = 0;
    while (alts) {
        Syn c, a;
        S cell;
        syn_get(alts, &c); syn_get(c.x, &a);
        cell = syn_cons(syn_mk(P_ROW, no < 31 ? no++ : 31, a.x, a.y, 0), 0);
        if (!out) out = cell; else syn_set_y(last, cell);
        last = cell;
        alts = c.y;
    }
    return out;
}
static void compile_alts(uint16_t g, E vars, S rows) {
    uint8_t no = 0;
    S r;
    alts_used = 0;
    compile_match(g, vars, rows);
    for (r = rows; r; r = s_tail(r), no++) if (no < 32 && !(alts_used >> no & 1)) sb_fail("redundant alternative: one is never reached");
}

/* generalize local y (with the hypotheses depending on it) for match */
static E generalize_var(uint16_t *g, E y) {
    E ctx = meta_mctx(*g), rc, news[8], olds[8], z, t2, newctx;
    uint8_t n = 0, i, after = 0;
    SbNode c;
    uint16_t ng;
    if (!list_has(ctx, y)) return y;
    olds[n] = y;
    news[n++] = z = lctx_add(lctx_name(y), meta_inst(lctx_type(y)), NONE, lctx_binfo(y));
    for (rc = list_rev(ctx); rc != NIL; rc = c.b) {
        sb_rd(rc, &c);
        if (c.a == y) { after = 1; continue; }
        if (!after || n >= 8) continue;
        for (i = 0; i < n; i++) if (st_depends(c.a, olds[i])) break;
        if (i < n) {
            E dt = fsubst(meta_inst(lctx_type(c.a)), n, olds, news);
            olds[n] = c.a;
            news[n++] = lctx_add(lctx_name(c.a), dt, NONE, lctx_binfo(c.a));
        }
    }
    t2 = fsubst(st_gtype(*g), n, olds, news);
    newctx = ctx;
    for (i = 0; i < n; i++) newctx = list_cons(news[i], newctx);
    ng = st_new_goal(newctx, t2, meta_name(*g));
    st_close_with(*g, apps(el_mk_binding(n, news, mk_mvar(ng), T_LAM), n, olds));
    *g = ng;
    return z;
}

E mt_elab_match(S stx, E expected) BANKED {
    Syn s;
    uint16_t g, root;
    E saved = EL.locals, names = NIL;
    S d, rows, r;
    uint8_t nd = 0;
    syn_get(stx, &s);
    if (expected == NONE) expected = el_new_type_mvar();
    g = root = mv_id(el_new_mvar(expected, MK_SYNTH));
    for (d = s.x; d; d = s_tail(d)) {
        Syn ds;
        E z;
        syn_get(s_head(d), &ds);
        if (ds.k == S_IDENT && el_lookup_local(ds.x) != NONE) {
            z = generalize_var(&g, el_lookup_local(ds.x));
        } else {
            E e = el_elab(s_head(d), NONE), t = meta_infer(e), abst;
            uint8_t found;
            char nb[4];
            uint16_t ng;
            nb[0] = 'x'; nb[1] = '0' + nd; nb[2] = 0;
            z = lctx_add(name_intern_w(nb), t, NONE, BI_DEFAULT);
            st_set_locals(g);
            abst = rw_kabstract(st_gtype(g), e, 0, &found);
            ng = st_new_goal(list_cons(z, meta_mctx(g)), inst1(abst, z), 0xFFFF);
            st_close_with(g, mk_app(el_mk_binding(1, &z, mk_mvar(ng), T_LAM), e));
            g = ng;
        }
        names = list_cons(z, names);
        nd++;
    }
    names = list_rev(names);
    rows = mk_rows(s.y);
    for (r = rows; r; r = s_tail(r)) { Syn rw; syn_get(s_head(r), &rw); if (s_len(rw.x) != nd) sb_fail("match: wrong number of patterns"); }
    compile_alts(g, names, rows);
    EL.locals = saved;
    return meta_inst(mk_mvar(root));
}

static E match_vars(uint8_t n, const E *fvs, S alts, E expected) {
    uint16_t g = mv_id(el_new_mvar(expected, MK_SYNTH));
    E saved = EL.locals, vars = NIL;
    S rows = mk_rows(alts), r;
    uint8_t i;
    for (r = rows; r; r = s_tail(r)) { Syn rw; syn_get(s_head(r), &rw); if (s_len(rw.x) != n) sb_fail("wrong number of patterns"); }
    for (i = n; i-- > 0;) vars = list_cons(fvs[i], vars);
    compile_alts(g, vars, rows);
    EL.locals = saved;
    return meta_inst(mk_mvar(g));
}

static uint16_t xname(uint8_t i, uint8_t dag) {
    char b[8];
    uint8_t k = 0;
    b[k++] = 'x';
    if (dag) { b[k++] = 0xe2; b[k++] = 0x9c; b[k++] = 0x9d; }
    if (i >= 10) b[k++] = '0' + i / 10;
    b[k++] = '0' + i % 10;
    b[k] = 0;
    return name_intern_w(b);
}

E mt_elab_match_fun(S stx, E expected) BANKED {
    Syn s, a0;
    E fvs[8], t, saved = EL.locals, body, r;
    uint8_t n, i;
    syn_get(stx, &s);
    if (expected == NONE) sb_fail("fun | ...: expected type must be known");
    syn_get(s_head(s.x), &a0);
    n = s_len(a0.x);
    if (n > 8) sb_fail("too many patterns");
    t = meta_inst(expected);
    for (i = 0; i < n; i++) {
        SbNode p;
        t = meta_whnf(t);
        sb_rd(t, &p);
        if (TAG(p) != T_PI) sb_fail("too many patterns");
        fvs[i] = el_push_local(xname(list_len(EL.locals), 0), p.a, NONE, BINFO(p));
        t = inst1(p.b, fvs[i]);
    }
    body = match_vars(n, fvs, s.x, t);
    r = el_mk_binding(n, fvs, body, T_LAM);
    EL.locals = saved;
    return r;
}

/* ---------------------------------------------------------------- structural recursion */
static E search_below(E p, E T, E motive, E y, uint8_t depth) {
    E args[4], W;
    SbNode h;
    uint8_t na;
    if (depth > 16) return NONE;
    T = meta_inst(T);
    na = app_args(T, args, 4);
    if (app_fn(T) == motive && na == 1) {
        uint16_t s0 = meta_save();
        if (meta_unify(args[0], y)) return p;
        meta_restore(s0);
        return NONE;
    }
    W = meta_whnf(T);
    sb_rd(app_fn(W), &h);
    na = app_args(W, args, 4);
    if (TAG(h) == T_CONST && h.a == N_PProd && na == 2) {
        E r = search_below(mk_proj(N_PProd, 0, p), args[0], motive, y, depth + 1);
        if (r != NONE) return r;
        return search_below(mk_proj(N_PProd, 1, p), args[1], motive, y, depth + 1);
    }
    return NONE;
}

#define rr_below (SBS->v.rr_below)
static E rr_go(E x) {
    SbNode n, h;
    if (!st_mentions(x, EL.rec_f)) return x;
    sb_rd(x, &n);
    sb_rd(app_fn(x), &h);
    if (TAG(h) == T_FVAR && app_fn(x) == EL.rec_f) {
        E args[12], y, p;
        uint8_t na = app_args(x, args, 12), i, j;
        if (na < EL.ri_arity) sb_fail("fail to show termination: partial application of the recursive function");
        for (i = 0; i < na; i++) args[i] = rr_go(args[i]);
        {
            E fl = EL.ri_fixed;
            SbNode c;
            for (j = 0; j < EL.ri_i; j++) {
                sb_rd(fl, &c);
                if (args[j] != c.a && meta_inst(args[j]) != c.a) sb_fail("fail to show termination: a fixed argument changes in a recursive call");
                fl = c.b;
            }
        }
        y = meta_inst(args[EL.ri_i]);
        p = search_below(rr_below, meta_inst(lctx_type(rr_below)), EL.ri_motive, y, 0);
        if (p == NONE) el_err_e("fail to show termination: argument is not structurally smaller: ", y);
        return apps(p, na - EL.ri_i - 1, args + EL.ri_i + 1);
    }
    switch (TAG(n)) {
    case T_APP: return mk_app(rr_go(n.a), rr_go(n.b));
    case T_LAM: case T_PI: return mk_bind(TAG(n), BINFO(n), n.c, rr_go(n.a), rr_go(n.b));
    case T_LET: { SbNode lb; sb_rd(n.c, &lb); return mk_let(lb.b, rr_go(n.a), rr_go(n.b), rr_go(lb.a)); }
    case T_PROJ: return mk_proj(n.a, n.b, rr_go(n.c));
    }
    return x;
}
E mt_replace_rec_calls(uint16_t g, E e) BANKED {
    E l;
    SbNode c;
    if (!EL.ri_on) return e;
    if (!st_mentions(e, EL.rec_f)) return e;
    rr_below = NONE;
    for (l = meta_mctx(g); l != NIL; l = c.b) { sb_rd(l, &c); if (lctx_name(c.a) == name_find("_below")) { rr_below = c.a; break; } }
    if (rr_below == NONE) sb_fail("fail to show termination: recursive call outside of the recursion");
    return rr_go(meta_inst(e));
}

static E try_rec_arg(uint16_t full, uint16_t name, uint8_t nx, E *xs, uint8_t i, SbNode *I, uint8_t np, E *params,
                     E R, S vstx, uint8_t nbind) {
    E mot_body, motive, u, brec, below_c, ftype, f, x2, bl, after2[8], R2, ctx, body, F, val, olds[9], news[9], l;
    uint8_t na = nx - i - 1, k, nsub = 0, match_fun;
    if (na > 8) sb_fail("too many arguments");
    uint16_t g, xn;
    SbNode c;
    Syn vs;
    syn_get(vstx, &vs);
    match_fun = vs.k == S_MATCHFUN;
    mot_body = el_mk_binding(na, xs + i + 1, R, T_PI);
    motive = el_mk_binding(1, xs + i, mot_body, T_LAM);
    u = el_sort_level(mot_body);
    brec = mk_const(nm_join_s(I->a, "brecOn", 0), mk_lcons(u, I->b));
    below_c = mk_const(nm_join_s(I->a, "below", 0), mk_lcons(u, I->b));
    ftype = el_mk_binding(nx, xs, R, T_PI);
    f = lctx_add(name, ftype, NONE, BI_DEFAULT);
    EL.rec_name = name; EL.rec_f = f;
    EL.ri_on = 1; EL.ri_i = i; EL.ri_arity = nx; EL.ri_motive = motive;
    EL.ri_fixed = NIL;
    for (k = i; k-- > 0;) EL.ri_fixed = list_cons(xs[k], EL.ri_fixed);
    xn = lctx_name(xs[i]);
    x2 = lctx_add(xn, lctx_type(xs[i]), NONE, BI_DEFAULT);
    bl = lctx_add(name_intern("_below"), mk_app(mk_app(apps(below_c, np, params), motive), x2), NONE, BI_DEFAULT);
    olds[nsub] = xs[i]; news[nsub++] = x2;
    for (k = 0; k < na && k < 8; k++) {
        E a = xs[i + 1 + k];
        E at = fsubst(meta_inst(lctx_type(a)), nsub, olds, news);
        after2[k] = lctx_add(lctx_name(a), at, NONE, lctx_binfo(a));
        olds[nsub] = a; news[nsub++] = after2[k];
    }
    R2 = fsubst(meta_inst(R), nsub, olds, news);
    /* context: locals not in xs, then xs before i, x2, below, after2 */
    ctx = NIL;
    for (l = list_rev(EL.locals); l != NIL; l = c.b) {
        uint8_t inx = 0;
        sb_rd(l, &c);
        for (k = 0; k < nx; k++) if (xs[k] == c.a) inx = 1;
        if (!inx) ctx = list_cons(c.a, ctx);
    }
    for (k = 0; k < i; k++) ctx = list_cons(xs[k], ctx);
    ctx = list_cons(x2, ctx);
    ctx = list_cons(bl, ctx);
    for (k = 0; k < na; k++) ctx = list_cons(after2[k], ctx);
    g = mv_id(meta_new(R2, ctx, MK_SYNTH, 0xFFFF));
    {
        E saved = EL.locals;
        st_set_locals(g);
        if (match_fun) {
            E mv[8];
            uint8_t m = 0;
            for (k = nbind; k < nx; k++) {
                E y = xs[k];
                uint8_t j;
                for (j = 0; j < nsub; j++) if (olds[j] == y) y = news[j];
                mv[m++] = y;
            }
            {
                E vars = NIL;
                for (k = m; k-- > 0;) vars = list_cons(mv[k], vars);
                compile_alts(g, vars, mk_rows(vs.x));
            }
        } else {
            E e = el_elab_check(vstx, R2);
            el_synthesize();
            e = mt_replace_rec_calls(g, meta_inst(e));
            st_close_with(g, e);
        }
        el_synthesize();
        EL.locals = saved;
    }
    EL.rec_name = 0xFFFF; EL.rec_f = NONE; EL.ri_on = 0;
    body = meta_inst(mk_mvar(g));
    {
        E xb[2];
        xb[0] = x2; xb[1] = bl;
        F = el_mk_binding(2, xb, el_mk_binding(na, after2, body, T_LAM), T_LAM);
    }
    val = mk_app(mk_app(mk_app(apps(brec, np, params), motive), xs[i]), F);
    if (st_mentions(val, f)) sb_fail("fail to show termination: recursive call could not be eliminated");
    SS.peq_full = full; SS.peq_name = name; SS.peq_nbind = nbind; SS.peq_on = 1;
    if (i >= nbind) return el_mk_binding(i + 1 - nbind, xs + nbind, val, T_LAM);
    /* fun extra => val mid extra */
    val = apps(val, nbind - i - 1, xs + i + 1);
    val = apps(val, nx - nbind, xs + nbind);
    return el_mk_binding(nx - nbind, xs + nbind, val, T_LAM);
}

E mt_elab_recursive(uint16_t full, uint16_t name, uint8_t nf, const E *fvs, E ty, S vstx) BANKED {
    E xs[10], t = meta_inst(ty), saved = EL.locals;
    uint8_t nx = 0, i, tried = 0;
    Syn vs;
    syn_get(vstx, &vs);
    for (i = 0; i < nf; i++) xs[nx++] = fvs[i];
    if (vs.k == S_MATCHFUN) {
        Syn a0;
        uint8_t npat;
        syn_get(s_head(vs.x), &a0);
        npat = s_len(a0.x);
        for (i = 0; i < npat; i++) {
            SbNode p;
            uint16_t bn;
            t = meta_whnf(t);
            sb_rd(t, &p);
            if (TAG(p) != T_PI) sb_fail("too many patterns");
            bn = p.c;
            if (bn == name_find("a") || bn == name_find("a\xe2\x9c\x9d")) bn = xname(i, 1);
            if (nx >= 10) sb_fail("too many arguments");
            xs[nx] = el_push_local(bn, p.a, NONE, BINFO(p));
            t = inst1(p.b, xs[nx]);
            nx++;
        }
    }
    for (i = 0; i < nx; i++) {
        E xt = meta_whnf(meta_inst(lctx_type(xs[i]))), iargs[8];
        SbNode I;
        Decl ind;
        uint16_t bo, s0;
        uint8_t np = EL.npn, npt = EL.npt;
        volatile E v = NONE;
        sb_rd(app_fn(xt), &I);
        if (TAG(I) != T_CONST) continue;
        bo = nm_join_s(I.a, "brecOn", 0);
        if (bo == 0xFFFF || env_kind(bo) == 0xFF) continue;
        env_find(I.a, &ind);
        if (ind.nindices) continue;
        app_args(xt, iargs, 8);
        s0 = meta_save();
        SB_CATCH_BEGIN
            v = try_rec_arg(full, name, nx, xs, i, &I, ind.nparams, iargs, t, vstx, nf);
        SB_CATCH_ELSE
            v = NONE;
        SB_CATCH_END
        if (v != NONE) { EL.locals = saved; return v; }
        tried = 1;
        meta_restore(s0);
        EL.npn = np; EL.npt = npt;
        EL.rec_name = 0xFFFF; EL.rec_f = NONE; EL.ri_on = 0;
    }
    EL.locals = saved;
    if (tried) sb_fail(sb_errmsg);
    sb_fail("fail to show termination: no argument of an inductive type to recurse on");
    return NONE;
}

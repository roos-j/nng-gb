"""Elaborator: surface syntax -> kernel terms, and commands -> environment."""
from . import level as L
from .expr import *
from .kernel import Env, TypeChecker, KernelError, Decl, get_app_fn_args
from .meta import Meta, ElabError, level_has_mvar
from . import syntax as S

BI = {'default': BI_DEFAULT, 'implicit': BI_IMPLICIT}


class Session:
    """state of a file being elaborated (environment is shared across imports)"""
    def __init__(self, env=None, loader=None):
        self.env = env or Env()
        self.notations = S.Notations()
        self.ns = []                  # namespace stack: (kind, name)
        self.opened = []
        self.universes = []
        self.variables = []           # (name, type stx, bi)
        self.structs = {}             # struct name -> (ctor, [field names])
        self.loader = loader          # name -> source text
        self.imported = set()
        self.messages = []            # (kind, text)
        self.eqns = {}                # def name -> [eq lemma names]
        self.scopes = []              # saved (universes, variables, opened, notations) per section

    # ------------------------------------------------------------ names
    def cur_ns(self):
        return '.'.join(n for k, n in self.ns if k == 'namespace' and n)

    def full(self, n):
        ns = self.cur_ns()
        return ns + '.' + n if ns else n

    def resolve_const(self, n):
        """candidates in order: current namespace prefixes, opened namespaces, root"""
        parts = self.cur_ns().split('.') if self.cur_ns() else []
        for i in range(len(parts), 0, -1):
            c = '.'.join(parts[:i]) + '.' + n
            if c in self.env: return c
        if n in self.env: return n
        for o in reversed(self.opened):
            c = o + '.' + n
            if c in self.env: return c
        if n.startswith('_root_.') and n[7:] in self.env: return n[7:]
        if n in ('true', 'false'): return 'Bool.' + n        # (Lean exports them)
        return None

    def msg(self, kind, text): self.messages.append((kind, text))

    # ------------------------------------------------------------ files
    def run(self, src):
        nt_toks = set(_prescan_notation(src)) | self.notations.tokens() | self._import_tokens(src, set())
        try: toks = S.lex(src, nt_toks)
        except S.ParseError as ex: self.msg('error', 'parse error: %s' % ex); return self.messages
        p = S.Parser(toks, self.notations)
        while not p.at_end():
            start = p.i
            try:
                cmd = p.command()
            except S.Incomplete:
                self.msg('error', 'unexpected end of input'); break
            except S.ParseError as ex:
                self.msg('error', 'parse error: %s' % ex)
                # skip to next command keyword
                p.i = max(p.i, start + 1)
                while not p.at_end() and not (p.peek().k == 'kw' and p.peek().v in S.CMD_START): p.i += 1
                continue
            try:
                self.command(cmd)
            except (ElabError, KernelError) as ex:
                self.msg('error', '%s: %s' % (cmd_name(cmd), ex))
            except RecursionError:
                self.msg('error', '%s: too deep' % cmd_name(cmd))
        return self.messages

    def _import_tokens(self, src, seen):
        """notation tokens declared in (transitively) imported files, so the lexer knows them"""
        import re
        out = set()
        for m in re.finditer(r'^import\s+(\S+)', src, re.M):
            n = m.group(1)
            if n in seen or self.loader is None: continue
            seen.add(n)
            s2 = self.loader(n)
            if s2:
                out |= set(_prescan_notation(s2)) | self._import_tokens(s2, seen)
        return out

    def command(self, cmd):
        from .commands import run_command
        run_command(self, cmd)


def cmd_name(cmd):
    k = cmd[0]
    if k in ('def', 'theorem', 'axiom', 'inductive', 'structure'): return '%s %s' % (k, cmd[1])
    return k


def _prescan_notation(src):
    import re
    return [m.group(1).strip() for m in re.finditer(r'(?:infixl|infixr|infix|prefix)\s*:\s*(?:\d+|max)\s*"([^"]+)"', src)]


# ======================================================================== term elaboration
class Elab:
    def __init__(self, sess, lparams=()):
        self.s = sess
        self.env = sess.env
        self.m = Meta(sess.env, lparams)
        self.lparams = list(lparams)
        self.locals = []              # (name, fvar)
        self.pending_nums = []        # (mvar, n, type)
        self.pending_tacs = []        # (mvar, tactic stx, locals snapshot)
        self.rec_fn = None            # (name, fvar) for recursive definitions
        self.aux_level_params = []

    # ------------------------------------------------------------ helpers
    @property
    def tc(self): return self.m.tc

    def ctx_fvars(self): return [f for _, f in self.locals]

    def push_local(self, name, type, value=None, bi=BI_DEFAULT):
        f = self.tc.mk_local(name, type, value, bi)
        self.locals.append((name, f))
        return f

    def new_mvar(self, type, kind='natural', name=None):
        return self.m.new_mvar(type, self.ctx_fvars(), kind, name)

    def new_type_mvar(self):
        return self.new_mvar(sort(self.m.new_lmvar()))

    def lookup_local(self, n):
        for name, f in reversed(self.locals):
            if name == n: return f
        return None

    def mk_binding(self, fvars, body, k):
        """abstract fvars (with delayed handling of metavariables that may depend on them)"""
        body = self.m.inst(body)
        body = self.elim_mvar_deps(fvars, body)
        r = abstract(body, fvars)
        for i in range(len(fvars) - 1, -1, -1):
            n, t, v, bi = self.tc.lctx[fvars[i].a]
            t = self.elim_mvar_deps(fvars[:i], self.m.inst(t))
            t = abstract(t, fvars[:i])
            if v is not None:
                v = abstract(self.elim_mvar_deps(fvars[:i], self.m.inst(v)), fvars[:i])
                r = let(n, t, v, r)
            else:
                r = mk(k, n, bi, t, r)
        return r

    def elim_mvar_deps(self, fvars, e):
        """replace unassigned ?m whose context contains some of fvars by a delayed ?d deps"""
        if not fvars: return e
        ids = {f.a for f in fvars}
        e = self.m.inst(e)
        direct = []
        find(e, lambda x: (x.k == 'mvar' and x.a not in direct and direct.append(x.a)) and False)
        # also delayed mvars: their own context may mention the fvars
        todo = [i for i in direct if i not in self.m.eassign and any(c.a in ids for c in self.m.mctx(i))]
        if not todo: return e
        sub = {}
        for i in todo:
            d = self.m.mdecls[i]
            ctx = d['ctx']
            deps = [c for c in ctx if c.a in ids]
            base = [c for c in ctx if c.a not in ids]
            t = self.m.inst(d['type'])
            pt = abstract(t, deps)
            for j in range(len(deps) - 1, -1, -1):
                n, ty, _, bi = self.tc.lctx[deps[j].a]
                pt = pi(n, abstract(self.m.inst(ty), deps[:j]), pt, bi)
            nm = self.m.new_mvar(pt, base, d['kind'], d.get('name'))
            self.m.delayed[nm.a] = (deps, mvar(i))
            sub[i] = apps(nm, *deps)
        def go(x):
            if x.k == 'mvar' and x.a in sub: return sub[x.a]
            if x.k == 'mvar' and x.a in self.m.delayed:
                # a delayed mvar mentioning these fvars inside its arguments is handled by abstract
                return None
            return None
        return replace(self.m.inst(e), go)

    def err(self, msg): raise ElabError(msg)

    def show(self, e):
        from .pretty import pp
        return pp(self, self.m.inst(e))

    # ------------------------------------------------------------ levels
    def elab_level(self, l):
        k = l[0]
        if k == 'lnum': return L.of_nat(l[1])
        if k == 'lparam':
            if l[1] not in self.lparams:
                if l[1] in self.s.universes: self.lparams.append(l[1])
                else: self.err('unknown universe level %r' % l[1])
            return L.param(l[1])
        if k == 'lsucc':
            r = self.elab_level(l[1])
            for _ in range(l[2]): r = L.succ(r)
            return r
        if k == 'lmax': return L.lmax(self.elab_level(l[1]), self.elab_level(l[2]))
        if k == 'limax': return L.imax(self.elab_level(l[1]), self.elab_level(l[2]))
        self.err('bad level')

    # ------------------------------------------------------------ main entry
    def elab_type(self, stx):
        e = self.elab(stx, None)
        t = self.m.whnf(self.m.infer(e))
        if t.k == 'sort': return e
        if t.k == 'mvar' or get_app_fn(t).k == 'mvar':
            if self.m.unify(t, sort(self.m.new_lmvar())): return e
        self.err('type expected, got %s' % self.show(e))

    def elab(self, stx, expected):
        k = stx[0]
        f = getattr(self, 'e_' + k, None)
        if f is None: self.err('unsupported syntax: %s' % k)
        return f(stx, expected)

    def check_expected(self, e, expected, stx=None):
        if expected is None: return e
        t = self.m.infer(e)
        if self.m.unify(t, expected): return e
        self.err('type mismatch\n  %s\nhas type\n  %s\nbut is expected to have type\n  %s'
                 % (self.show(e), self.show(t), self.show(expected)))

    def elab_check(self, stx, expected):
        e = self.elab(stx, expected)
        return self.check_expected(e, expected, stx)

    # ------------------------------------------------------------ atoms
    def e_paren(self, stx, expected): return self.elab(stx[1], expected)

    def e_sort(self, stx, expected):
        kind, lvl = stx[1], stx[2]
        if kind == 'Prop': return PROP
        l = self.elab_level(lvl) if lvl is not None else L.ZERO
        if kind == 'Type': return sort(L.succ(l))
        return sort(l)

    def e_hole(self, stx, expected):
        return self.new_mvar(expected if expected is not None else self.new_type_mvar())

    def e_synth_hole(self, stx, expected):
        return self.new_mvar(expected if expected is not None else self.new_type_mvar(), 'synthetic', stx[1])

    def e_num(self, stx, expected):
        n = stx[1]
        if expected is not None:
            r = self.numeral_for(n, expected)
            if r is not None: return r
            t = self.m.inst(expected)
            if get_app_fn(t).k == 'mvar':
                mv = self.new_mvar(expected)
                self.pending_nums.append((mv, n, expected))
                return mv
        return lit(n)

    def numeral_for(self, n, ty):
        t = self.m.inst(ty)
        for _ in range(3):
            h = get_app_fn(t)
            if h.k == 'const':
                if h.a == 'Nat': return lit(n)
                of = h.a + '.ofNat'
                if of in self.env:
                    return app(const(of, [self.m.new_lmvar() for _ in self.env.get(of).lparams]), lit(n))
                t2 = self.m.whnf(t)
                if t2 is t: return None
                t = t2
            else:
                return None
        return None

    def e_sorry(self, stx, expected):
        if expected is None: self.err('sorry: expected type must be known')
        s = self.m.whnf(self.m.infer(expected))
        return app(const('sorryAx', [s.a if s.k == 'sort' else self.m.new_lmvar()]), expected)

    def e_str(self, stx, expected): self.err('string literals are not supported')

    def e_ident(self, stx, expected):
        return self.elab_app(stx, [], expected)

    def e_explicit(self, stx, expected):
        return self.elab_app(stx, [], expected, explicit=True)

    def resolve(self, name, explicit=False):
        """returns (head expr, pending field accesses)"""
        if self.rec_fn is not None and name == self.rec_fn[0]: return self.rec_fn[1], []
        f = self.lookup_local(name)
        if f is not None: return f, []
        c = self.s.resolve_const(name)
        if c is not None: return self.mk_const(c), []
        # dotted: local or constant prefix, then fields
        parts = name.split('.')
        for i in range(len(parts) - 1, 0, -1):
            pre = '.'.join(parts[:i])
            f = self.lookup_local(pre)
            if f is None and self.rec_fn is not None and pre == self.rec_fn[0]: f = self.rec_fn[1]
            if f is None:
                c = self.s.resolve_const(pre)
                if c is not None: f = self.mk_const(c)
            if f is not None: return f, parts[i:]
        self.err('unknown identifier %r' % name)

    def mk_const(self, c):
        d = self.env.get(c)
        return const(c, [self.m.new_lmvar() for _ in d.lparams])

    # ------------------------------------------------------------ application
    def e_app(self, stx, expected):
        return self.elab_app(stx[1], stx[2], expected)

    def elab_app(self, fstx, args, expected, explicit=False):
        fields = []
        if fstx[0] == 'ident':
            f, fields = self.resolve(fstx[1])
        elif fstx[0] == 'explicit':
            f, fields = self.resolve(fstx[1])
            explicit = True
        elif fstx[0] == 'proj':
            f = self.elab(fstx[1], None); fields = [fstx[2]]
        else:
            f = self.elab(fstx, None)
        for fld in fields:
            f = self.elab_field(f, fld)
        return self.apply_args(f, args, expected, explicit)

    def elab_field(self, e, fld):
        """e.fld : projection by index, structure field, or dot notation T.fld"""
        t = self.m.whnf(self.m.infer(e)) if True else None
        t0 = self.m.inst(self.m.infer(e))
        for ty in (t0, t):
            h = get_app_fn(ty)
            if h.k != 'const': continue
            T = h.a
            if isinstance(fld, int):
                if T in self.s.structs:
                    names = self.s.structs[T][1]
                    if 1 <= fld <= len(names): return self.apply_args(self.mk_const(T + '.' + names[fld - 1]), [], None, False, first=e, first_T=T)
                d = self.env.find(T)
                if d is not None and d.kind == 'induct' and len(d.ctors) == 1 and d.nindices == 0:
                    return proj(T, fld - 1, e)
                continue
            c = T + '.' + fld
            if c in self.env:
                return self.apply_args(self.mk_const(c), [], None, False, first=e, first_T=T)
        if isinstance(fld, int): self.err('invalid projection .%d' % fld)
        self.err('invalid field %r: no %r found for %s' % (fld, fld, self.show(t0)))

    def is_postponable(self, stx):
        return stx[0] in ('anon', 'hole', 'synth_hole', 'by', 'num', 'fun', 'match_fun', 'cdot') or \
            (stx[0] == 'paren' and self.is_postponable(stx[1]))

    def apply_args(self, f, args, expected, explicit, first=None, first_T=None):
        ft = self.m.infer(f)
        args = list(args)
        named = {a[1]: a[2] for a in args if a[0] == 'named'}
        args = [a for a in args if a[0] != 'named']
        postponed = []
        used_first = first is None
        while True:
            ft = self.m.inst(ft)
            if ft.k != 'pi':
                w = self.m.whnf(ft)
                if w.k == 'pi': ft = w
                else: break
            dom = ft.c
            if ft.a in named:
                a_stx = named.pop(ft.a)
                a = self.elab_check(a_stx, dom)
                f = app(f, a); ft = inst1(ft.d, a); continue
            if first is not None and not used_first:
                # dot notation: the first explicit argument whose type has head T
                dh = get_app_fn(self.m.whnf(dom)) if True else None
                d0 = get_app_fn(self.m.inst(dom))
                if ft.b == BI_DEFAULT and ((d0.k == 'const' and d0.a == first_T) or (dh.k == 'const' and dh.a == first_T)):
                    a = self.check_expected(first, dom)
                    used_first = True
                    f = app(f, a); ft = inst1(ft.d, a); continue
            if ft.b != BI_DEFAULT and not explicit:
                if not args and expected is None and used_first:
                    pass
                mv = self.new_mvar(dom)
                f = app(f, mv); ft = inst1(ft.d, mv); continue
            if not args:
                if named:
                    mv = self.new_mvar(dom); f = app(f, mv); ft = inst1(ft.d, mv); continue
                if not used_first:
                    mv = self.new_mvar(dom); f = app(f, mv); ft = inst1(ft.d, mv); continue
                break
            a_stx = args.pop(0)
            if self.is_postponable(a_stx):
                mv = self.new_mvar(dom)
                postponed.append((mv, a_stx, dom))
                f = app(f, mv); ft = inst1(ft.d, mv); continue
            a = self.elab_check(a_stx, dom)
            f = app(f, a); ft = inst1(ft.d, a)
        if named:
            self.err('invalid argument name %r' % list(named)[0])
        if args:
            # too many arguments: maybe the result is a function after unfolding
            self.err('function expected: %s has type %s and cannot take more arguments' % (self.show(f), self.show(ft)))
        if not used_first:
            self.err('invalid field notation: no suitable argument')
        if expected is not None:
            self.m.unify(self.m.infer(f), expected)
        for mv, a_stx, dom in postponed:
            a = self.elab_check(a_stx, self.m.inst(dom))
            if not self.m.unify(mv, a):
                self.err('type mismatch in argument %s' % self.show(a))
        return f

    # ------------------------------------------------------------ operators
    def e_binop(self, stx, expected):
        _, tok, a, b = stx
        return self.overloaded([fn for _, _, fn in self.s.notations.infix[tok]], [a, b], expected, tok)

    def e_prefix(self, stx, expected):
        _, tok, a = stx
        return self.overloaded([fn for _, fn in self.s.notations.prefix[tok]], [a], expected, tok)

    def hint(self, stx):
        """the type a term probably has, by its leftmost part that says something: the name of a constant or None"""
        k = stx[0]
        if k == 'binop': return self.hint(stx[2]) or self.hint(stx[3])
        if k in ('paren', 'app'): return self.hint(stx[1])
        if k == 'ascribe': return self.s.resolve_const(stx[2][1]) if stx[2][0] == 'ident' else None
        if k != 'ident': return None
        f = self.lookup_local(stx[1]); t = None
        if f is not None: t = self.m.inst(self.m.infer(f))
        else:
            c = self.s.resolve_const(stx[1])
            if c is not None: t = self.env.get(c).type
        while t is not None and t.k == 'pi': t = t.d
        h = get_app_fn(t) if t is not None else None
        return h.a if h is not None and h.k == 'const' else None

    def overloaded(self, fns, args, expected, tok):
        fns = [f for f in fns if self.s.resolve_const(f) is not None]
        if not fns: self.err('notation %r refers to unknown functions' % tok)
        if len(fns) == 1:
            return self.elab_app(('ident', fns[0]), args, expected)
        h = next((x for x in map(self.hint, args) if x), None)         # the likely one first: nested operators would double the work each time
        if h: fns = sorted(fns, key=lambda f: f.rpartition('.')[0] != h)
        errors = []
        for fn in fns:
            st = self.m.save()
            np, nt = len(self.pending_nums), len(self.pending_tacs)
            try:
                e = self.elab_app(('ident', fn), args, expected)
                if expected is not None: self.check_expected(e, expected)
                # every argument must have elaborated against the chosen function
                return e
            except ElabError as ex:
                errors.append(str(ex))
                self.m.restore(st)
                del self.pending_nums[np:]; del self.pending_tacs[nt:]
        self.err('overloaded %r: no interpretation works:\n' % tok + '\n'.join(errors[:2]))

    # ------------------------------------------------------------ binders
    def elab_binders(self, bs, expected=None):
        """push locals for binder groups; returns fvars"""
        fvs = []
        for names, tstx, bi in bs:
            for n in names:
                if tstx is not None: t = self.elab_type(tstx)
                else: t = self.new_type_mvar()
                fvs.append(self.push_local(n, t, None, BI.get(bi, BI_DEFAULT)))
        return fvs

    def pop_locals(self, n):
        if n: del self.locals[-n:]

    def e_pi(self, stx, expected):
        _, bs, body = stx
        n0 = len(self.locals)
        fvs = self.elab_binders(bs)
        b = self.elab_type(body)
        r = self.mk_binding(fvs, b, 'pi')
        self.pop_locals(len(self.locals) - n0)
        return r

    def e_arrow(self, stx, expected):
        a = self.elab_type(stx[1])
        f = self.push_local('a✝', a)
        b = self.elab_type(stx[2])
        r = self.mk_binding([f], b, 'pi')
        self.pop_locals(1)
        return r

    def e_exists(self, stx, expected):
        _, bs, body = stx
        # ∃ x y, p  ==  Exists (fun x => Exists (fun y => p))
        flat = [(n, t, bi) for names, t, bi in bs for n in names]
        def build(i):
            if i == len(flat): return body
            n, t, bi = flat[i]
            return ('app', ('ident', 'Exists'), [('fun', [([n], t, 'default')], build(i + 1))])
        return self.elab(build(0), expected)

    def e_fun(self, stx, expected):
        _, bs, body = stx
        n0 = len(self.locals)
        fvs = []
        exp = self.m.inst(expected) if expected is not None else None
        for names, tstx, bi in bs:
            for n in names:
                et = None
                if exp is not None:
                    w = exp if exp.k == 'pi' else self.m.whnf(exp)
                    if w.k == 'pi': et = w
                if tstx is not None:
                    t = self.elab_type(tstx)
                    if et is not None and not self.m.unify(t, et.c):
                        self.err('binder type mismatch: %s vs %s' % (self.show(t), self.show(et.c)))
                elif et is not None: t = et.c
                else: t = self.new_type_mvar()
                f = self.push_local(n, t, None, BI.get(bi, BI_DEFAULT) if tstx is not None or et is None else et.b)
                fvs.append(f)
                exp = inst1(et.d, f) if et is not None else None
        b = self.elab_check(body, exp)
        r = self.mk_binding(fvs, b, 'lam')
        self.pop_locals(len(self.locals) - n0)
        return r

    def e_cdot(self, stx, expected): self.err('· is only allowed in tactic blocks')

    # ------------------------------------------------------------ let / have / show / ascription
    def e_let(self, stx, expected):
        _, name, bs, tstx, vstx, body = stx
        val, ty = self.elab_with_binders(bs, tstx, vstx)
        f = self.push_local(name, ty, val)
        b = self.elab_check(body, expected)
        r = self.mk_binding([f], b, 'lam')
        self.pop_locals(1)
        return r

    def e_have(self, stx, expected):
        _, name, bs, tstx, vstx, body = stx
        val, ty = self.elab_with_binders(bs, tstx, vstx)
        f = self.push_local(name, ty)
        b = self.elab_check(body, expected)
        r = self.mk_binding([f], b, 'lam')
        self.pop_locals(1)
        return app(r, val)

    def elab_with_binders(self, bs, tstx, vstx):
        n0 = len(self.locals)
        fvs = self.elab_binders(bs)
        ty = self.elab_type(tstx) if tstx is not None else None
        val = self.elab_check(vstx, ty)
        if ty is None: ty = self.m.infer(val)
        val = self.mk_binding(fvs, val, 'lam'); ty = self.mk_binding(fvs, ty, 'pi')
        self.pop_locals(len(self.locals) - n0)
        return val, ty

    def e_show(self, stx, expected):
        _, tstx, vstx = stx
        ty = self.elab_type(tstx)
        if expected is not None and not self.m.unify(ty, expected):
            self.err('type mismatch: show %s, but expected %s' % (self.show(ty), self.show(expected)))
        if vstx is None: self.err('show needs from or by')
        return self.elab_check(vstx, ty)

    def e_ascribe(self, stx, expected):
        ty = self.elab_type(stx[2])
        e = self.elab_check(stx[1], ty)
        return self.check_expected(e, expected)

    def e_tuple(self, stx, expected):
        es = stx[1]
        r = es[-1]
        for e in reversed(es[:-1]): r = ('app', ('ident', 'Prod.mk'), [e, r])
        return self.elab(r, expected)

    # ------------------------------------------------------------ anonymous constructor
    def e_anon(self, stx, expected):
        if expected is None: self.err('invalid ⟨...⟩ notation, expected type is not known')
        t = self.m.whnf(self.m.inst(expected))
        I, iargs = get_app_fn_args(t)
        if I.k != 'const': self.err('invalid ⟨...⟩ notation, expected type is not an inductive type: %s' % self.show(t))
        d = self.env.find(I.a)
        if d is None or d.kind != 'induct' or len(d.ctors) != 1:
            self.err('invalid ⟨...⟩ notation, %s is not a structure' % I.a)
        c = self.env.get(d.ctors[0])
        args = list(stx[1])
        if len(args) > c.nfields and c.nfields > 0:
            args = args[:c.nfields - 1] + [('anon', args[c.nfields - 1:])]
        if len(args) != c.nfields:
            self.err('invalid ⟨...⟩ notation: %s needs %d arguments' % (c.name, c.nfields))
        f = apps(const(c.name, I.b), *iargs[:d.nparams])
        ft = self.m.infer(f)
        for a_stx in args:
            ft = self.m.whnf(ft)
            a = self.elab_check(a_stx, ft.c)
            f = app(f, a); ft = inst1(ft.d, a)
        return self.check_expected(f, expected)

    # ------------------------------------------------------------ tactic blocks
    def e_by(self, stx, expected):
        if expected is None: self.err('by: expected type must be known')
        mv = self.new_mvar(expected, 'synthetic')
        self.pending_tacs.append((mv, stx[1], list(self.locals)))
        return mv

    def run_pending_tactics(self):
        from .tactic import run_tactic_block
        while self.pending_tacs:
            mv, tac, locs = self.pending_tacs.pop(0)
            if self.m.is_assigned(mv) and self.m.mdecls[mv.a].get('delayed_from') is None and False: continue
            run_tactic_block(self, mv, tac)

    # ------------------------------------------------------------ match
    def e_match(self, stx, expected):
        from .match import elab_match
        return elab_match(self, stx, expected)

    def e_match_fun(self, stx, expected):
        from .match import elab_match_fun
        return elab_match_fun(self, stx, expected)

    def e_proj(self, stx, expected):
        e = self.elab(stx[1], None)
        r = self.elab_field(e, stx[2])
        return self.check_expected(r, expected)

    # ------------------------------------------------------------ finishing
    def synthesize(self, allow_synthetic=False):
        # numerals with unknown type default to Nat
        for mv, n, ty in self.pending_nums:
            r = self.numeral_for(n, ty)
            if r is None:
                if get_app_fn(self.m.inst(ty)).k == 'mvar':
                    self.m.unify(ty, const('Nat')); r = lit(n)
                else: self.err('failed to synthesize numeral %d : %s' % (n, self.show(ty)))
            if not self.m.unify(mv, r): self.err('type mismatch: the numeral %d is not %s' % (n, self.show(mv)))
        self.pending_nums = []
        self.run_pending_tactics()
        self.m.solve_postponed_levels()

    def finalize(self, e, what='term'):
        """instantiate, check for leftover metavariables, turn level mvars into params"""
        e = self.m.inst(e)
        ms = self.m.unassigned_mvars(e)
        if ms:
            d = self.m.mdecls[ms[0]]
            self.err('don\'t know how to synthesize placeholder\ncontext:\n%s⊢ %s'
                     % (self.show_ctx(d['ctx']), self.show(d['type'])))
        return e

    def show_ctx(self, ctx):
        out = ''
        for f in ctx:
            n, t, v, bi = self.tc.lctx[f.a]
            out += '%s : %s\n' % (n, self.show(t))
        return out

    def level_mvars_to_params(self, exprs):
        """remaining universe metavariables become fresh universe parameters u_1, u_2, ..."""
        found = []
        def scan_level(l):
            l = self.m.inst_level(l)
            k = l[0]
            if k == 'lmvar' and l[1] not in found: found.append(l[1])
            elif k == 'succ': scan_level(l[1])
            elif k in ('max', 'imax'): scan_level(l[1]); scan_level(l[2])
        for e in exprs:
            find(self.m.inst(e), lambda x: (x.k == 'sort' and scan_level(x.a)) or
                 (x.k == 'const' and [scan_level(l) for l in x.b] and False))
        i = 1
        for mid in found:
            while 'u_%d' % i in self.lparams: i += 1
            self.lparams.append('u_%d' % i)
            self.m.lassign[mid] = L.param('u_%d' % i)
        return [self.m.inst(e) for e in exprs]

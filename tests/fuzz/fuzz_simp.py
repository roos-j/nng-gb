"""simp on random goals. fuzz_simp.py c SEED N: simp.c (compiled for the host) against simp.py. fuzz_simp.py lean SEED N: simp.py against
real Lean with the original project (NNG_LEAN: a built checkout, lake on the PATH). AC=0..1: how often the theorems for sums are all given.
PACKS=1, 2 or 3 (with c): with the shop's simp packs. ALL=1: simp_all (a state is the hypotheses that are left, then the goal)."""
import json,sys,random,re,subprocess,os; HERE=os.path.dirname(os.path.abspath(__file__)); os.chdir(HERE+'/../..')
from src.reference.engine import simp as SM, replay as RP
from src.reference.engine.eng import *
BIGN=os.environ.get('BIG','1')=='1' and sys.argv[1]=='c'; PK=int(os.environ.get('PACKS','0')); ALLH=os.environ.get('ALL')=='1'; mode_=sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); R=random.Random(seed)
EQS=['add_succ','mul_zero','mul_succ','succ_eq_add_one','succ_add','add_comm','add_assoc','add_right_comm','add_left_comm','mul_one','zero_mul','succ_mul','mul_comm','one_mul','two_mul','mul_add','add_mul','mul_assoc','pow_two','pow_add','mul_pow','zero_pow_succ','pred_succ','is_zero_zero','is_zero_succ','add_sq','one_eq_succ_zero','two_eq_succ_one']
PR=['zero_le','le_refl','zero_ne_one','one_ne_zero','succ_ne_zero','zero_ne_succ','mul_ne_zero','dvd_refl','dvd_zero','dvd_mul_right','le_succ_self','add_left_eq_self','mul_left_ne_zero']
V=[ord(c) for c in 'abc']
def tm(d,vs):
    if d==0 or R.random()<.25: return R.choice([[v] for v in vs]*2+[[ZERO],[NUM0+1],[NUM0+2]]+([num_toks(R.choice([95,96,100,128,999]))] if BIGN else []))
    k=R.choice([ADD]*4+[MUL]*3+[POW,SUCC,SUCC])
    return [k]+(tm(d-1,vs) if k==SUCC else tm(d-1,vs)+tm(R.randint(0,d-1),vs))
def pp(d,vs):
    if d==0 or R.random()<.35:
        x=R.random()
        if x<.05: return [R.choice([TRUE,FALSE])]
        return [R.choice([EQ]*6+[NE]*3+[LE,DVD,LT]*(3 if PK else 1))]+tm(R.randint(0,2),vs)+tm(R.randint(0,2),vs)
    k=R.choice([AND,OR,IMP,'not',EX,ALL])
    if k=='not': return [IMP]+pp(d-1,vs)+[FALSE]
    if k in(EX,ALL):
        v=next(c for c in b'xyzw' if c not in vs); return [k,v]+pp(d-1,vs+[v])
    return [k]+pp(d-1,vs)+pp(d-1,vs)
def lean(e): return re.sub(r'([∃∀])(\w), ',r'\1 \2 : ℕ, ',re.sub(r'(?<![\w])(\d)',r'(\1:ℕ)',show(e)).replace('S ','succ '))
cases=[]
for _ in range(N):
    mode=R.random()
    hyps=[]
    if mode<.35: goal=[EQ]+tm(3,V)+tm(R.randint(0,3),V)
    else: goal=pp(R.randint(0,3),V)
    if len(goal)>30: goal=goal=[EQ]+tm(2,V)+tm(2,V)
    for i in range(R.randint(1,3) if ALLH else R.randint(0,2)): hyps.append(['hkm'[i],pp(R.choice([0,0,1]),V)])
    ls=[]
    for _ in range(R.choice([0,0,1,1,2,3])):
        x=R.random()
        if hyps and x<.35: n=R.choice(hyps)[0]
        elif x<.85: n=R.choice(EQS)
        else: n=R.choice(PR)
        if n not in [l[0] for l in ls]: ls.append((n,R.random()<.12 and n in EQS))
    if R.random()<float(os.environ.get('AC','.2')): ls=[('add_assoc',False),('add_left_comm',False),('add_comm',False)]+([('mul_assoc',False),('mul_left_comm',False),('mul_comm',False)] if 0 else [])
    loc=R.choice(hyps)[0] if hyps and R.random()<.25 else None
    if loc and loc in [l[0] for l in ls]: loc=None
    if ALLH: ls=[]; loc=None
    cases.append((hyps,goal,ls,loc))
src='import Game.Levels.Algorithm\nimport Game.Levels.Power\nimport Game.Levels.Prime\nopen MyNat\nnamespace MyNat\nset_option linter.all false\n'
base=src.count('\n')
for hyps,goal,ls,loc in cases:
    s='simp'+(' ['+', '.join(('← ' if r else '')+n for n,r in ls)+']' if ls else '')+(f' at {loc}' if loc else '')
    if ALLH: s='simp_all'
    src+=f"example (a b c : ℕ) {' '.join(f'({n} : {lean(p)})' for n,p in hyps)} : ({lean(goal)} : Prop) := by first | ({s}; trace_state; sorry) | ({s}; done) | (trace \"FAIL\"; sorry)\n"
LM=dict(RP.LEMMAS)
def ours_of(hyps,goal,ls,loc):
    g=Goal(['a','b','c'],[list(h) for h in hyps],goal)
    if ALLH:
        try: r=SM.tac_simp_all(g,[LM[n].prop for n in SM.MARKED+(SM.MARKED_POW if mode_=='lean' else [])]+SM.pack([n for k in (0,1) if PK>>k&1 for n in SM.PACKS[k]],LM))
        except TacticError as e: return 'fail',str(e)
        return ('solved',None) if not r else ('state',[h[1] for h in r[0].hyps]+[r[0].target])
    try: r=SM.tac_simp(g,[(LM[n].prop if n in LM else dict(hyps)[n],r) for n,r in ls],loc,[LM[n].prop for n in SM.MARKED+(SM.MARKED_POW if mode_=='lean' else [])]+SM.pack([n for k in (0,1) if PK>>k&1 for n in SM.PACKS[k]],LM))
    except TacticError as e: return 'fail',str(e)
    return ('solved',None) if not r else ('state',r[0].hyp(loc)[1] if loc else r[0].target)
if mode_=='c':
    T='/tmp/nng_simp'; os.makedirs(T,exist_ok=True)
    subprocess.run(f'gcc -funsigned-char -w -Itests/fuzz/engine -Isrc/gb -Isrc/gb/generated -O1 -fsanitize=address,undefined -fno-sanitize=alignment -o {T}/simp tests/fuzz/simp/main.c src/gb/simp.c src/gb/engine.c src/gb/util.c src/gb/msgs.c src/gb/generated/data.c',shell=True,check=True)
    LI={n:i for i,(n,_) in enumerate(sorted(RP.LEMMAS.items(),key=lambda kv:(kv[1].intro,kv[0]),reverse=True))}; inp=[]
    for hyps,goal,ls,loc in cases:
        hn=[h[0] for h in hyps]; x=[3,97,98,99,len(hyps)]
        for _,p in hyps: x+=[len(p)]+p
        x+=[len(goal)]+goal+[len(ls)]
        for n,r in ls: x+=[LI[n] if n in LI else 128+hn.index(n),int(r)]
        inp.append(' '.join(map(str,x+[99 if ALLH else 1+hn.index(loc) if loc else 0])))
    P=subprocess.run([T+'/simp',str(PK)],input='\n'.join(inp),capture_output=True,text=True); print(P.stderr[:1500]); out=P.stdout.split('\n'); bad=0; st={'fail':0,'solved':0,'state':0}
    for (hyps,goal,ls,loc),o in zip(cases,out):
        k,v=ours_of(hyps,goal,ls,loc); st[k]+=1
        c=('fail',o[2:]) if o.startswith('E') else ('solved',None) if o=='solved' else ('state',[[int(t) for t in q.split()] for q in (' '+o).split(' 0 ')[:-1]] if ALLH else [int(t) for t in o.split()])
        if c[0]!=k or (k=='state' and c[1]!=v):
            bad+=1
            if bad<9: print(show(goal),[(n,show(p)) for n,p in hyps],ls,loc,'\n   py:',k,([show(q) for q in v] if ALLH else show(v)) if k=='state' else v,'\n   c :',c[0],([show(q) for q in c[1]] if ALLH else show(c[1])) if c[0]=='state' else c[1])
    print(st,'answers',len(out)-1,'different',bad); sys.exit(bad>0 or len(out)-1<N)
fn=f'/tmp/simp_{seed}.lean'; open(fn,'w').write(src)
P=subprocess.run(f'cd $NNG_LEAN && timeout 100 lake env lean --json {fn} 2>&1',shell=True,capture_output=True,text=True).stdout
msg={}
for l in P.split('\n'):
    if not l.startswith('{'): continue
    m=json.loads(l); msg.setdefault(m['pos']['line']-base-1,[]).append(('W ' if m['severity']=='warning' else 'error ' if m['severity']=='error' else '')+m['data'])
def canon(e,env=()):
    e=list(e)
    def go(i,env):
        t=e[i]
        if t==IMP and e[i+1+tlen(e,i+1):][:1]==[FALSE] and e[i+1]==EQ: return ('ne',go(i+2,env),go(i+2+tlen(e,i+2),env))
        if t==NE: return ('ne',go(i+1,env),go(i+1+tlen(e,i+1),env))
        if t in (EX,ALL): return (t,go(i+2,env+(e[i+1],)))
        if isvar(t) and t in env: return ('b',len(env)-1-max(k for k,x in enumerate(env) if x==t))
        return (t,)+tuple(go(c,env) for c in children(e,i))
    return go(0,())
# Lean's output -> tokens
def rd(s):
    s=s.replace('✝','').replace('succ','succ')
    s=re.sub(r'(∀|∃) \((\w(?: \w)*) : ℕ\), ',lambda m:''.join(f'{m[1]} {v}, ' for v in m[2].split()),s)
    s=re.sub(r'(∀|∃) (\w(?: \w)+), ',lambda m:''.join(f'{m[1]} {v}, ' for v in m[2].split()),s)
    return parse_prop(s)
bad=0; st={'solved':0,'fail':0,'state':0,'skip':0}
for i,(hyps,goal,ls,loc) in enumerate(cases):
    m='\n'.join(x for x in msg.get(i,[]) if not x.startswith('W '))
    if ALLH:                                    # the hypotheses that are left in any order, then the goal
        ours,v=ours_of(hyps,goal,ls,loc)
        if ours=='state': ours=sorted(map(str,map(canon,v[:-1])))+[canon(v[-1])]
        if 'FAIL' in m: th='fail'
        elif 'error' in m or 'Tactic' in m or 'unexpected' in m or 'nvalid' in m: st['skip']+=1; continue
        elif not m.strip(): th='solved'
        else:
            L=[x for x in re.sub(r'\n\s+',' ',m).split('\n') if re.match(r'(⊢|[hkm✝ ]+ :) ',x)]
            try: th=sorted(str(canon(rd(x.split(' : ',1)[1]))) for x in L if x[0]!='⊢' for _ in x.split(' : ',1)[0].split())+[canon(rd(next(x for x in L if x[0]=='⊢')[2:]))]
            except Exception as e: st['skip']+=1; print('PARSE',m,e); continue
        st['state' if isinstance(th,list) else th]+=1
        if ours!=th:
            old=sorted(str(canon(p)) for _,p in hyps)+[canon(goal)]
            if ours=='fail' and th==old: continue
            bad+=1
            if bad<=int(os.environ.get('SHOW','14')): print('---',i,src.split('\n')[base+i].split(' := by first')[0][17:]); print('   lean:',m if th!='solved' else 'solved'); print('   ours:',[show(q) for q in v] if isinstance(ours,list) else (ours,v))
        continue
    g=Goal(['a','b','c'],hyps,goal)
    giv=[(LM[n].prop if n in LM else dict(hyps)[n],r) for n,r in ls]
    try:
        r=SM.tac_simp(g,giv,loc,[LM[n].prop for n in SM.MARKED+SM.MARKED_POW])
        ours='solved' if not r else canon(r[0].hyp(loc)[1] if loc else r[0].target)
    except TacticError as e: ours='fail'; why=str(e)
    if 'FAIL' in m: th='fail'
    elif 'error' in m or 'Tactic' in m or 'unexpected' in m or 'nvalid' in m: st['skip']+=1; print('SKIP',m[:200], src.split('\n')[base+i][:200]) if len(sys.argv)>4 else 0; continue
    elif not m.strip(): th='solved'
    else:
        mm=re.sub(r'\n\s+',' ',m)
        want=(loc+' : ') if loc else '⊢ '
        line=next((x for x in mm.split('\n') if x.startswith(want)),None)
        try: th=canon(rd(line[len(want):]))
        except Exception as e: st['skip']+=1; print('PARSE',line,e); continue
    if th=='fail': st['fail']+=1
    elif th=='solved': st['solved']+=1
    else: st['state']+=1
    if ours!=th:
        # only "a ≠ b became ¬ a = b"
        if ours=='fail' and th==canon(dict(hyps)[loc] if loc else goal): continue
        bad+=1
        if bad<=int(os.environ.get('SHOW','14')): print('---',i,src.split('\n')[base+i].split(' := by first')[0][17:],'  ##',src.split('\n')[base+i].split('first | (')[1].split(';')[0]); print('   lean:',m if th!='solved' else 'solved'); print('   ours:',why if ours=='fail' else ours if isinstance(ours,str) else show(r[0].hyp(loc)[1] if loc else r[0].target))
print(st,'different',bad)

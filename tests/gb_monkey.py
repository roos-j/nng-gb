"""Random buttons in random levels: gb_monkey.py SEED SECONDS. After each burst: the state is well formed, the menu looks as it always does, the screen is the
same after it, a draft brings it back, and the stack had 50 bytes left. Not part of the suite. OPTS 2 in debug_at.py is the small font."""
import sys,os,random,time; from paths import ROOT
seed=int(sys.argv[1]); T=float(sys.argv[2]); R=random.Random(seed)
import numpy as np, re
from PIL import Image
REF={}
os.environ['SHOP']='0xFFBF'
from tests.debug_at import *
from tests import drive2
from src.reference.engine.eng import tlen
from tests import gb_draft as D
HEAP=int(re.search(r'([0-9A-F]{8})\s+s__HEAP\b',open('src/gb/nng4.map').read())[1],16)
src=open('src/gb/engine.h').read(); C=lambda n:int(re.search(r'#define '+n+r' (\d+)',src)[1])
ML,MAXH,MAXG,MAXV=map(C,('ML','MAXH','MAXG','MAXV'))
MM=drive2.VW['MM']+1280; t0=time.time(); bugs=0; nlev=0; nchk=0
K=['a']*8+['down']*5+['up']*2+['left','right','right','start','select','b','b']
SIZE=ML+1+MAXV+1+MAXH*(4+ML); WG=int(re.search(r'#define WG_ADDR (\w+)',src)[1],16)
def state(gb):
    m=gb.p.memory; ng=m[MM]; G=[]
    if ng>MAXG: return None,'ng %d'%ng
    for g in range(ng):
        q=list(m[MM+1:MM+1+SIZE]) if g==0 else list(m[0,WG+(g-1)*SIZE:WG+g*SIZE]); t=q[:ML]; nv=q[ML]; vs=q[ML+1:ML+1+MAXV]; nh=q[ML+1+MAXV]; a=ML+2+MAXV; H=[]
        if nv>MAXV or nh>MAXH: return None,'nv/nh %d %d'%(nv,nh)
        for h in range(nh):
            nm=''.join(chr(c) for c in q[a:a+4]).split('\0')[0]; H.append((nm,q[a+4:a+4+ML])); a+=4+ML
        G.append((t,vs[:nv],H))
    return G,None
def inv(gb):
    G,e=state(gb)
    if e: return e
    for t,vs,H in G:
        for nm,x in H+[('goal',t)]:
            try: l=tlen(x,0)
            except Exception as ex: return 'parse %s %s'%(nm,x)
            if l>ML: return 'len %s'%nm
        n=[h[0] for h in H]
        if len(set(n))<len(n) or '' in n: return 'names %s'%n
        if len(set(vs))<len(vs): return 'vars %s'%vs
def pic(gb): gb.p.tick(1,True); return gb.p.screen.ndarray[:,:,0].copy()
def report(gb,what,log,i,op,extra=None):
    global bugs; bugs+=1; print('BUG',what,'seed',seed,'level',i,'opts',op,'log',log[-40:],flush=True); gb.shot(f'/tmp/mk_{seed}_{bugs}.png')
    if extra is not None:
        from PIL import Image; Image.fromarray(extra).resize((320,288),0).save(f'/tmp/mk_{seed}_{bugs}b.png')
while time.time()-t0<T:
    i=R.randrange(103); op=R.choice([0,0,0,8,2,10]); os.environ['OPTS']=str(op)
    drive2.CUR_WORLD[0]=RP.LEVELS[i]['world']; gb=gb_with_progress(i); sp=gb.p.register_file.SP
    for a in range(HEAP,sp-40): gb.p.memory[a]=0xA5
    goto_level(gb,i); nlev+=1; log=[]
    for _ in range(12):
        if gb.p.memory[MM]==0: break
        gb.press('b',30)
    for rnd in range(12):
        for _ in range(R.randrange(4,40)):
            k=R.choice(K); w=R.choice([4,6,10,20,40]); two=R.random()<.1 and R.choice(K); two=two!=k and two; log.append((k,w,two))
            if two: gb.p.button_press(two)          # both in the same frame
            gb.press(k,w)
            if two: gb.p.button_release(two); gb.tick(3)
        gb.tick(240)
        # back to the proof view (small font cannot be read: by the look of the menu instead)
        ok=False
        for _ in range(8):
            t=gb.text()
            if 'A:tactic' in t[16]: ok=True; break
            if any('LEVEL CLEAR' in x or 'WORLD CLEAR' in x or 'PERFECT' in x for x in t): break
            gb.press('b',60)
        if not ok:
            gb.tick(300); t=gb.text()
            if 'A:tactic' not in t[16]: break
        e=inv(gb)
        if e: report(gb,e,log,i,op); break
        gb.press('up',40); gb.tick(30); p=pic(gb); gb.press('start',60); 
        if not any('Restart' in x for x in gb.text()): report(gb,'no menu',log,i,op,p); break
        men=pic(gb)[113:144]
        gb.press('b',60); gb.tick(20); q=pic(gb); nchk+=1
        kk=(op&2,gb.p.memory[D.STEPS]>0); REF.setdefault(kk,men)
        if (REF[kk]!=men).any(): report(gb,'menu looks odd %d'%(REF[kk]!=men).sum(),log,i,op,Image.fromarray and np.pad(men,((113,0),(0,0))))
        d=(p!=q); d[112:128]=False
        if d.any(): report(gb,'redraw %d'%d.sum(),log,i,op,p); 
    # the draft: left and entered again
    if not op&2 and 'A:tactic' in gb.text()[16]:
        a=D.full(gb); D.leave(gb); D.enter(gb); b=D.full(gb)
        if a!=b: report(gb,'draft %s %s'%(a,b),log,i,op)
        nd=globals().get('nd',0)+(a[2]>0)
    lo=next(a for a in range(HEAP,0xE000) if gb.p.memory[a]!=0xA5)-HEAP
    if lo<50: report(gb,'stack %d'%lo,log,i,op)
    gb.p.stop(save=False)
print('levels',nlev,'checks',nchk,'drafts',globals().get('nd',0),'bugs',bugs)

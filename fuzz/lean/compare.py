"""The sandbox's reference (sandbox/) against the real Lean, case by case; prints where one accepts what the other refuses, and different output.
python3 fuzz/lean/compare.py CASES (cases.txt, or what mutate.py makes). LEAN: the program, W: a directory for files, IMP: the sandbox file to import.
What is known and stays: see AGENTS.md. (bash -c 'ulimit -s unlimited; ...')"""
import sys,os,subprocess,concurrent.futures as C,re,io,contextlib
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..')); sys.setrecursionlimit(20000)
from sandbox.run import session
import signal,multiprocessing as MP,time
class TO(BaseException): pass
def onalarm(*a): raise TO()
LEAN=os.environ.get('LEAN','lean'); W=os.environ.get('W','/tmp/leancases')
cases=[c.strip('\n') for c in open(sys.argv[1]).read().split('\n%%\n')]
IMP=os.environ.get('IMP','Nat'); PRE=os.environ.get('PRE','')
def lean(i):
    p=f'{W}/c{i}.lean'; os.makedirs(W,exist_ok=True); open(p,'w').write(PRE+cases[i]+'\n')
    try: r=subprocess.run([LEAN,p],capture_output=True,text=True,timeout=60)
    except subprocess.TimeoutExpired: return ['error: TIMEOUT'],True
    out=[l for l in (r.stdout+r.stderr).split('\n') if l]
    return out, any(re.search(r':\d+:\d+: error',l) for l in out)
def sb(i):
    signal.signal(signal.SIGALRM,onalarm); signal.alarm(int(os.environ.get('TMO','60'))); s=session()
    try: ms=s.run(f'import {IMP}\n'+cases[i])
    except RecursionError: return [('error','RECURSION')],True
    except Exception as e: return [('CRASH',type(e).__name__+str(e))],'CRASH'
    except TO: return [('CRASH','TIMEOUT')],'CRASH'
    finally: signal.alarm(0)
    return ms,any(k=='error' for k,_ in ms)
with C.ThreadPoolExecutor(2) as ex: L=list(ex.map(lean,range(len(cases))))
with MP.Pool(2) as P: res=P.map(sb,range(len(cases)),chunksize=4)
n={}
for i,c in enumerate(cases):
    lo,le=L[i]; so,se=res[i]; tag='CRASH' if se=='CRASH' else 'same' if se==le else 'SANDBOX ACCEPTS' if le else 'sandbox rejects'
    n[tag]=n.get(tag,0)+1
    info=lambda o:[l for l in o if not re.search('warning|linter|Note|error',l)]
    if tag!='same': print('=====',i,tag); print(c); print('  LEAN:',[re.sub(r'^\S*/c\d+\.lean:','',x) for x in lo][:5]); print('  SB  :',[m for m in so if m[0]!='ok'][:3])
    elif any(k=='info' for k,_ in so) or info(lo):
        a=' '.join(t for k,t in so if k=='info').split(); b=re.sub(r'\S*/c\d+\.lean:\S+ info: ?','',' '.join(info(lo))).split()
        if a!=b and not le: print('-----',i,'output'); print(c); print('  LEAN:',' '.join(b)); print('  SB  :',' '.join(a))
print(n)

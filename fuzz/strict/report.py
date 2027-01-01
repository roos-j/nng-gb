"""Names for the addresses in /tmp/san (see make.py)."""
import sys; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__))))); from paths import ROOT
import re,glob,collections
s=open(ROOT + '/gb/nng4.map').read(); T={}
for a,n in set(re.findall(r'([0-9A-F]{8})\s+(\w[\w.]*)',s)):
    v=int(a,16); b,ad=v>>16,v&0xFFFF
    if ad<0x8000 and not n.startswith(('l__','s__')): T.setdefault(b if ad>=0x4000 else 0,[]).append((ad,n))
for b in T: T[b].sort()
def f(b,a):
    c=[x for x in T.get(b if a>=0x4000 else 0,[]) if x[0]<=a]; return '%d:%04x %s+%d'%(b if a>=0x4000 else 0,a,c[-1][1],a-c[-1][0]) if c else '%d:%04x'%(b,a)
K={1:'CARTRAM read while off',2:'CARTRAM write while off',3:'ROM write',4:'VRAM write in mode 3',5:'VRAM read in mode 3',6:'OAM blocked',7:'stack garbage read',8:'echo RAM'}
C=collections.Counter(); X={}
for p in glob.glob('/tmp/san/*'):
    for l in open(p):
        k,b,pc,c,n,ad=l.split(); k,b,pc,c=int(k),int(b),int(pc,16),int(c,16)
        key=(K[k],f(b,pc),f(c>>16,c&0xFFFF) if c else ''); C[key]+=int(n); X[key]=ad
for k,n in sorted(C.items()): print(n,*k,X[k],sep=' | ')

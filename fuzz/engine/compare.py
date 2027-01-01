"""The proof engine on the Game Boy against the same C code on this machine: compare.py SEED N. fuzz.c makes N random states and steps (run.sh must have run once), each is
carried out in the emulator by a call into the ROM, and result and state must be the same. It finds what the compiler for the Game Boy gets wrong."""
import sys,os,re,subprocess,time; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__))))); from paths import ROOT; os.chdir(ROOT)
seed=sys.argv[1]; N=sys.argv[2]; T=os.environ.get('TMPDIR','/tmp')+'/nng_engine_fuzz'
def host():
    s=open(ROOT + '/fuzz/engine/fuzz.c').read()
    i=s.index('static int act('); j=s.index('int main(',i); a=s[i:j]
    def w(m):
        # balanced args
        return m
    out='';k=0
    for m in re.finditer(r'\b([tx]_\w+)\(',a):
        if m.start()<k: continue
        d=1;e=m.end()
        while d: d+={'(':1,')':-1}.get(a[e],0); e+=1
        args=a[m.end():e-1]; parts=[];d=0;c=''
        for ch in args:
            d+={'(':1,')':-1}.get(ch,0)
            if ch==',' and d==0: parts.append(c);c=''
            else: c+=ch
        if c.strip(): parts.append(c)
        out+=a[k:m.start()]+(f'RECB({m[1]},b)' if parts==['b'] else f'REC{len(parts)}({m[1]}'+''.join(','+p for p in parts)+')'); k=e
    a=out+a[k:]
    pre='''static char fn_[24]; static uint8_t an_, av_[3], ab_[60], am_;
#define P_(f,n) strcpy(fn_,#f),an_=n,am_=0
#define REC0(f) (P_(f,0),f())
#define REC1(f,x) (P_(f,1),av_[0]=(x),f(av_[0]))
#define REC2(f,x,y) (P_(f,2),av_[0]=(x),av_[1]=(y),f(av_[0],av_[1]))
#define REC3(f,x,y,z) (P_(f,3),av_[0]=(x),av_[1]=(y),av_[2]=(z),f(av_[0],av_[1],av_[2]))
#define RECB(f,b) (P_(f,0),am_=1,memcpy(ab_,b,60),f(b))
'''
    s=s[:i]+pre+a+s[j:]
    s=s.replace("int r=act(a,seed); State s1=st;","""fn_[0]=0; int r=act(a,seed); State s1=st; if(fn_[0]&&fn_[0]){ static FILE*O; if(!O)O=fopen(getenv("OUT"),"wb"); fwrite(fn_,24,1,O);fputc(an_,O);fwrite(av_,3,1,O);fputc(am_,O);fwrite(ab_,60,1,O);fwrite(&s0.g[0],sizeof(Goal),1,O);fwrite(&t0,sizeof(TermTree),1,O);fputc(r,O);fputc(s1.ng,O);fwrite(&s1.g[0],sizeof(Goal),MAXG,O);} """)
    s=s.replace("bad<12","bad<99999999")
    open(T+'/fz.c','w').write(s)
    G=ROOT + '/gb'; H=ROOT + '/fuzz/engine'
    subprocess.check_call(f'gcc -funsigned-char -w -I{H} -I{G} -O2 -o {T}/fz {T}/fz.c {G}/engine.c {G}/elab.c {G}/util.c {G}/msgs.c {G}/data.c {T}/shopf.c',shell=True)
host()
from gb_draft import *
os.environ['OUT']=T+f'/o{seed}'; subprocess.run([T+'/fz',N,seed],stdout=subprocess.DEVNULL)
D=open(os.environ['OUT'],'rb').read(); os.unlink(os.environ['OUT']); TTS=14*9+1+97; REC=24+1+3+1+60+SIZE+TTS+2+MAXG*SIZE; print(len(D)/REC)
gb,P=start(50); m=gb.p.memory; M0=drive2.VW['MM']; VL=M0+1280+(MAP and (1+SIZE+5))+160; rom=open('gb/nng4.gb','rb').read()
S={}
for a,n in set(re.findall(r'([0-9A-F]{8})\s+(_[tx]_\w+)',MAP)): S[n]=int(a,16)
x=S['_x_rw']; i=re.search(re.escape(bytes([0x1e,x>>16,0x21,x&255,x>>8&255,0xcd]))+b'(..)',rom,re.S); BC=i[1][0]|i[1][1]<<8; print('bcall',hex(BC),hex(VL))
RES=VL+90; BUF=VL+100
import eng
def canon(q):
    nh=q[ML+1+MAXV]; b=ML+2+MAXV; E=lambda e: bytes(e[:tlen(e,0)])
    return (E(q[:ML]),bytes(q[ML+1:ML+1+q[ML]]),tuple((bytes(q[b+(4+ML)*h:b+(4+ML)*h+4]).split(b'\0')[0],E(q[b+(4+ML)*h+4:b+(4+ML)*(h+1)])) for h in range(nh)))
bad=0; t=time.time(); cnt={}; n=len(D)//REC
for k in range(n):
    r=D[k*REC:(k+1)*REC]; fn=r[:24].split(b'\0')[0].decode(); an=r[24]; av=r[25:28]; am=r[28]; ab=r[29:89]; p=89
    g=r[p:p+SIZE]; p+=SIZE; tt=r[p:p+TTS]; p+=TTS; hr,hng=r[p],r[p+1]; p+=2
    ad=S.get('_'+fn[:8]) or next((v for q,v in S.items() if ('_'+fn).startswith(q) and len(q)>=9),None)
    if ad is None: cnt[fn]='?'; continue
    m[M0+1280]=1; m[M0+1281:M0+1281+SIZE]=list(g); m[M0:M0+TTS]=list(tt)
    code=[0xF3,0x31,0xC0,0xDF]
    if am: m[BUF:BUF+60]=list(ab); code+=[0x11,BUF&255,BUF>>8,0xD5]; pop=2
    else:
        for v in reversed(av[:an]): code+=[0x3E,v,0xF5,0x33]
        pop=an
    code+=[0x1E,ad>>16,0x21,ad&255,ad>>8&255,0xCD,BC&255,BC>>8,0xE8,pop,0xEA,RES&255,RES>>8,0x3E,1,0xEA,RES+1&255,RES+1>>8,0x18,0xFE]
    m[VL:VL+len(code)]=code; m[RES+1]=0; gb.p.register_file.PC=VL
    for f in range(4000):
        gb.p.tick(1,False,False)
        if m[RES+1]: break
    else: print('HANG',fn,k); bad+=1; break
    gr=m[RES]; gng=m[M0+1280]; cnt[fn]=cnt.get(fn,0)+1
    if (gr==0)!=(hr==0): why=f'r {hr} {gr}'
    elif hr: continue
    elif gng!=hng: why=f'ng {hng} {gng}'
    else:
        H=[canon(r[p+q*SIZE:p+(q+1)*SIZE]) for q in range(hng)]
        A=[canon(list(m[M0+1281:M0+1281+SIZE]) if not q else list(m[0,WG+(q-1)*SIZE:WG+q*SIZE])) for q in range(gng)]
        if H==A: continue
        why=f'{H}\n   {A}'
    bad+=1
    if bad<12: print('DIFF',k,fn,list(av[:an]),why,'\n   before',canon(g),flush=True)
print(seed,'cases',sum(v for v in cnt.values() if v!='?'),'bad',bad,cnt,round(time.time()-t))

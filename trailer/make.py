"""The trailer: nng-gb-trailer.mp4 (1920 x 1080, 60 pictures per second, 31 seconds) from what record.py has filmed.
python3 -m trailer.make          the film (needs ffmpeg and a TeX with the AMS fonts)
python3 -m trailer.make stills   the still of the trailer's page (docs/poster.png), and the README's pictures of it, the result, the Count and Herr K.
python3 -m trailer.make N ...    only these pictures, side by side in trailer/clips/pictures.png
Everything is drawn in 320 x 180 pixels in the four greys of the game. The music is the title's, 32 bars of 56 pictures; the scenes begin with a bar or half a bar.
When the game has changed: record.py again, then look at the pictures, as the numbers below say where in a recording a scene begins."""
import math, subprocess, sys, wave
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from src.art import island as I, title as AT
from paths import ROOT, tex_font
D = ROOT + '/trailer/clips/'; S = np.array([255, 170, 85, 0], np.uint8); BAR = 56; C = {}
def clip(n):
    if n not in C: C[n] = np.load(f'{D}{n}.npz')['f'].copy()
    return C[n]
clip('temple')[:, 136:144, 152:160] = 255                                      # the mark of the cheat mode
LAND = np.array(I.land().p); ALL = {(i, j): 0 for j in range(-1, I.H + 2) for i in range(-1, 18)}; SKY = S[I.clouds(LAND, {q: I.R for q in ALL})][32:128]
def sky(off): o = int(off) % 96; return np.tile(SKY, (4, 2))[o:o + 180, :320].copy()
def text(s,size,font='cmcsc10',thick=0):
    f=ImageFont.truetype(tex_font(font),size*8)
    l,t,r,b=f.getbbox(s); im=Image.new('L',(r-l+16,size*8*3//2),0); ImageDraw.Draw(im).text((8-l,0),s,255,font=f,stroke_width=thick)
    a=np.array(im); h,w=a.shape[0]//8*8,a.shape[1]//8*8; a=a[:h,:w].reshape(h//8,8,w//8,8).mean((1,3))
    return np.digitize(a,(45,105,165))             # 0..3
# ---- the flight over the island: the game's own clouds (src/art/island.py), place by place
STG=[None]+[I.closure(w) for w in ((),(1,),(1,2),(1,2,4))]
def puffs(k,u):
    """the clouds on the way to stage k, u from 0 to 1; stage 1 is the hero's house, from nothing but clouds"""
    Z=I.cover(STG[k])
    if k==1:
        A={(i,j):math.hypot(I.PUFF(i,j)[0]-I.NODES['home'][0]*8-4,I.PUFF(i,j)[1]-I.NODES['home'][1]*8+12) for j in range(-1,I.H+2) for i in range(-1,18)}; w=.3
    else: A=I.cover(STG[k-1]); w=.4
    gone={q:d for q,d in A.items() if q not in Z}; lo,hi=min(gone.values()),max(gone.values()); t=u*(1+w); out={}
    for q,d in A.items():
        if q not in gone: out[q]=I.R; continue
        v=(t-(d-lo)/(hi-lo))/w; rr=I.R*(1-min(max(v,0),1)**1.3)
        if rr>3: out[q]=rr
    return out
PARTS=[(4,40),(54,38),(106,38),(158,38)]                 # when each place is uncovered, and how long it takes
CAMS=[(0,436),(40,436),(70,372),(92,350),(120,290),(150,262),(188,172),(999,172)]
CLOSE=(214,36)                                           # and then the clouds come back
smooth=lambda x:(lambda x:x*x*(3-2*x))(min(max(x,0),1))
def island(t):
    k,u=1,0.
    for q,(a,d) in enumerate(PARTS):
        if t>=a: k,u=q+1,min((t-a)/d,1)
    for (a,x),(b,y) in zip(CAMS,CAMS[1:]):
        if a<=t<b: cam=int(round(x+(y-x)*smooth((t-a)/(b-a)))); break
    ps=puffs(k,u); v=(t-CLOSE[0])/CLOSE[1]
    if v>0:                                              # from the edge of the clouds inwards, the last ones over the school
        Z=I.cover(STG[4]); op=[q for q in ALL if q not in Z]; edge=[I.PUFF(*q) for q in Z]
        d={q:min(math.hypot(I.PUFF(*q)[0]-x,I.PUFF(*q)[1]-y) for x,y in edge) for q in op} if not ALLD else ALLD; ALLD.update(d); hi=max(d.values())
        for q in op:
            r=I.R*min(max((v*1.4-d[q]/hi)/.4,0),1)**.7
            if r>3: ps[q]=r
    p=S[I.clouds(LAND,ps)]; side=np.tile(SKY,(7,1))[:616]
    return np.concatenate([side[:,224:256],p,side[:,:32]],1)[cam:cam+180].copy()
ALLD={}
title=clip('title'); title[170:,:8,112:]=np.where(title[170:,:8,112:]<0,0,255)
# ---- the last picture: the board and the letters of the game's title (src/art/title.py), and four letters more
AT.CAPS.update({'B':"""###########...
..##.....##..
..##......##.
..##......##.
..##......##.
..##.....##..
..##....##...
..########...
..##.....##..
..##......##.
..##......###
..##......###
..##......##.
..##.....##..
##########...""",'d':"""########....
.##....##...
.##.....##..
.##......##.
.##......##.
.##......##.
.##......##.
.##......##.
.##.....##..
.##....##...
########....""",'o':"""...#####...
..##...##..
.##.....##.
##.......##
##.......##
##.......##
##.......##
##.......##
.##.....##.
..##...##..
...#####...""",'n':"""###....####
.###....##.
.####...#..
.#.##...#..
.#..##..#..
.#..##..#..
.#...##.#..
.#....###..
.#....###..
.#.....##..
###.....#.."""})
for k in 'Bdon':
    r=AT.CAPS[k].split('\n'); w=max(map(len,r)); AT.CAPS[k]='\n'.join(x.ljust(w,'.') for x in r)
EW,EH=196,150
def card():
    p=np.full((EH,EW),0,np.int8); p[0]=p[-1]=3; p[:,0]=p[:,-1]=3; p[2,2:-2]=p[-3,2:-2]=1; p[2:-2,2]=p[2:-2,-3]=1; y=12
    for a,g in ((AT.board(1),12),(AT.caps('Natural'),2),(AT.caps('Number Game'),14),(AT.caps('GB edition'),0)): AT.blit(p,a,EW//2-a.shape[1]//2,y); y+=a.shape[0]+g
    return S[p]
CARD=card()
# ---- the scenes: where the game is (left or right), what it shows, what is said beside it
STATES=[250,380,690,750,1040,1245,1358]
WH=[None]
def prove(t):
    f=clip('mul_assoc')
    if t<8: return f[70]
    if WH[0] is None: WH[0]=next(i for i in range(90,180) if f[i].min()==255)
    i=int(78+(t-8)*1.6)
    if 0<=i-WH[0]<9: return pale(f[WH[0]-1],1+(i-WH[0])//3)       # out of the black in steps, not at once
    return f[i] if t<66 else f[STATES[min(int((t-66)/22.5),6)]]
def perfect(t): return clip('mul_assoc')[int(1502+max(t-4,0)*2.05)]
def person(n,a): return lambda t:clip(n)[min(a+int(max(t-4,0)*1.8),len(clip(n))-1)]
def shop(t): return clip('shop')[int(712+max(t-4,0)*1.9)]
def sbx(t): f=clip('sandbox'); return f[int(90+t*2.8)] if t<66 else f[300] if t<74 else f[len(f)-30]
def temple(t): return clip('temple')[int(252+t)]
Lx,Rx=12,148
SC=[(4*BAR,Rx,prove,('Prove','theorems','in Lean')),(3.5*BAR,Lx,perfect,('Get a','perfect','score')),(2*BAR,Rx,person('count',958),('Meet the','locals')),(2*BAR,Rx,person('herr_k',20),('Meet the','locals')),
    (2*BAR,Rx,person('gregor',20),('Meet the','locals')),(2*BAR,Lx,shop,('Spend your','coins')),(2*BAR,Rx,sbx,('Write your','own Lean')),(4*BAR,Lx,temple,('Reach the','Temple of','Primes'))]
T1=4*BAR; T2=int(8.5*BAR); BD=[T2]
for d,*_ in SC: BD.append(BD[-1]+int(d))
TE=BD[-1]; TOT=TE+160
def pale(g,k): return np.minimum(g.astype(int)+85*k,255).astype(np.uint8) if k else g      # as the game fades
def put(c,a,x,y):
    x,y=int(round(x)),int(round(y)); h,w=a.shape; x0,y0,x1,y1=max(x,0),max(y,0),min(x+w,320),min(y+h,180)
    if x0<x1 and y0<y1: c[y0:y1,x0:x1]=a[y0-y:y1-y,x0-x:x1-x]
def panel(g):
    a=np.full((152,168),85,np.uint8); a[:150,:166]=0; a[1:149,1:165]=255; a[2:148,2:164]=0; a[3:147,3:163]=g; return a
def cap(lines,w=126):
    h=18+20*len(lines) if w==126 else 52; c=np.full((h+2,w+2),85,np.uint8); frame_(c,w,h)
    for i,l in enumerate(lines):
        a=text(l,17,'cmcsc10',6); x=w//2-a.shape[1]//2; y=(7 if w==126 else 5)+(20 if w==126 else 19)*i; d=c[y:y+a.shape[0],x:x+a.shape[1]]; b=a[:d.shape[0]]; m=b>0; d[m]=S[b[m]]
    return c
def frame_(c,w,h):
    c[h:,:2]=c[:2,w:]=85; c[:h,:w]=255; c[0,:w]=c[h-1,:w]=0; c[:h,0]=c[:h,w-1]=0; c[2,2:w-2]=c[h-3,2:w-2]=170; c[2:h-2,2]=c[2:h-2,w-3]=170
def draw(T):
    c=island(T-T1) if T1<=T<T2 else sky((T*.25-4)%96 if T<T1 else (172+(T-T2)*.25)%96)
    if T<T1+6:                                                    # the title; it goes up, the clouds stay
        put(c,panel(title[min(86+T,899)]),77,15-190*smooth((T-T1+26)/30)); return pale(c,max(3-T//4,0))
    if T1<=T<T2:
        t=T-T1; y=smooth((t-44)/18)-smooth((t-194)/18)
        if y>0: put(c,cap(('New worlds','to explore'),176),72,180-57*y)
    if T<T2-8: return c
    j=max([0]+[i for i in range(len(SC)) if T>=BD[i]]); d,side,fn,lines=SC[j]; t=T-BD[j]
    # where the game is: it glides from one side to the other
    x=side
    if j==0 and t<24: x=336+(Rx-336)*smooth((t+8)/32)
    if t<16 and j and SC[j-1][1]!=side: x=SC[j-1][1]+(side-SC[j-1][1])*smooth((t+16)/32)
    if j+1<len(SC) and t>=d-16 and SC[j+1][1]!=side: x=side+(SC[j+1][1]-side)*smooth((t-d+16)/32)
    if j==len(SC)-1: x=side-190*smooth((t-d+20)/30)
    # what is said: out to its edge, the next one in from the other
    def words(l,s,k):                                             # k: 0 at its place, 1 gone
        a=cap(l); w=130+20; put(c,a,(8-w*k) if s==Rx else (184+w*k),90-a.shape[0]//2)
    def after(i): return i+1>=len(SC) or SC[i+1][3]!=lines
    def before(i): return i==0 or SC[i-1][3]!=lines
    k=0
    if before(j): k=1-smooth((t-2)/20)
    if after(j): k=max(k,smooth((t-d+20)/18))
    if k<1: words(lines,side,k)
    if t<0: g=fn(0)
    else: g=fn(t)
    e=min(t if j else 99,(d-1-t) if j+1<len(SC) else 99); q=3 if e<2 else 2 if e<5 else 1 if e<8 else 0
    if T<TE+12: put(c,panel(pale(g,q)),x-3,15)
    if T>=TE-6: put(c,CARD,(320-EW)//2,15+(-EH-20)*(1-smooth((T-TE+6)/32)))
    return c
def sound():
    """the title's music once through, and the chord it comes back to, which fades"""
    SR = 44100; L = TOT * SR // 60; z = np.load(D + 'music.npz'); x = z['s'].astype(float); tl = z['tl']; x = np.interp(np.linspace(0, tl[TOT], L), np.arange(len(x)), x)
    x = x - np.convolve(x, np.ones(1470) / 1470, 'same'); a = 32 * BAR * SR // 60; x[a:] *= np.linspace(1, 0, L - a) ** 1.5; x[:60] *= np.linspace(0, 1, 60); x *= .9 * 32767 / np.abs(x).max()
    with wave.open(D + 'music.wav', 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(x.astype('<i2').tobytes())
def stills():
    a = draw(436); grey = lambda im: im.quantize(4) if im.mode == 'L' else im
    grey(Image.fromarray(a).resize((1280, 720), 0)).save(ROOT + '/docs/poster.png', optimize=True)
    b = np.zeros((146, 162), np.uint8); c = a[14:158, 110:270].copy(); x, y = 60, 84                # as large as the game's screen, with a button to play
    c[y:y + 32, x:x + 42] = 0; c[y + 1:y + 31, x + 1:x + 41] = 255; c[y + 2:y + 30, x + 2:x + 40] = 0
    for i in range(18): c[y + 7 + i // 2:y + 25 - i // 2, x + 13 + i] = 255
    b[1:145, 1:161] = c; grey(Image.fromarray(b).resize((324, 292), 0)).save(ROOT + '/docs/screenshots/trailer.png', optimize=True)
    for (d, _, f, _), n in zip(SC[1:4], ('result', 'dialogue', 'gatekeeper')):                # the last picture of these scenes, as plain screenshots
        b = np.zeros((146, 162), np.uint8); b[1:145, 1:161] = f(int(d) - 1); grey(Image.fromarray(b).resize((324, 292), 0)).save(f'{ROOT}/docs/screenshots/{n}.png', optimize=True)
if __name__ == '__main__':
    if sys.argv[1:] == ['stills']: stills(); sys.exit()
    ns = [int(x) for x in sys.argv[1:]]
    if ns:
        im = Image.new('L', (6 * 324, -(-len(ns) // 6) * 184), 128)
        for i, n in enumerate(ns): im.paste(Image.fromarray(draw(n)), (i % 6 * 324, i // 6 * 184))
        im.save(D + 'pictures.png'); sys.exit()
    sound(); out = ROOT + '/trailer/nng-gb-trailer.mp4'
    p = subprocess.Popen(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'rawvideo', '-pix_fmt', 'gray', '-s', '320x180', '-r', '60', '-i', '-', '-i', D + 'music.wav', '-vf', 'scale=1920:1080:flags=neighbor,format=yuv420p',
                          '-c:v', 'libx264', '-crf', '16', '-preset', 'medium', '-tune', 'animation', '-c:a', 'aac', '-b:a', '160k', '-movflags', '+faststart', out], stdin=subprocess.PIPE)
    for n in range(TOT): p.stdin.write(draw(n).tobytes())
    p.stdin.close(); assert p.wait() == 0; print(out, TOT / 60, 'seconds')

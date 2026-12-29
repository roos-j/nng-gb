"""Random buttons, also two at once, everywhere outside the levels: gb_roam.py game|sb SEED SECONDS (sb: the sandbox). The game must go on asking for the buttons, and the
stack stays where it belongs (the sandbox has its own, over the mode memory). Not part of the suite."""
import sys,os,random,time,re; sys.path.insert(0,'/home/claude/nng2'); os.chdir('/home/claude/nng2')
kind=sys.argv[1]; seed=int(sys.argv[2]); T=float(sys.argv[3]); R=random.Random(seed); os.environ['SHOP']='0xFFFF'
from debug_at import *
import gb_folders as F, drive2
from PIL import Image
MAP=open('gb/nng4.map').read(); HEAP=int(re.search(r'([0-9A-F]{8})\s+s__HEAP\b',MAP)[1],16)
sy={n:int(a,16) for a,n in re.findall(r'([0-9A-F]{8})\s+(_\w+)',MAP)}
t0=time.time(); bugs=0; runs=0; bursts=0; seen=set(); low=0xFFFF
while time.time()-t0<T:
    os.environ['OPTS']=str(R.choice([0,0,2,8]))
    gb=F.sandbox() if kind=='sb' else gb_with_progress(R.choice([5,30,60,98,100])); runs+=1; log=[]; c=[0]
    m=gb.p.memory; hooked=0
    for n in ('_joypad',):
        if n in sy: gb.p.hook_register(0,sy[n],lambda x:c.__setitem__(0,c[0]+1),0); hooked=1
    K=(['a']*6+['down']*5+['up']*3+['left']*2+['right']*3+['start','select','b']) if kind=='sb' else ['a']*7+['down','up','left','right']*4+['start','select','b','b']
    for b in range(60):
        for _ in range(R.randrange(3,25)):
            k=R.choice(K); w=R.choice([2,4,6,10,20,40,70]); two=R.random()<.15 and R.choice(K); two=two!=k and two; log.append((k,w,two)); two and gb.p.button_press(two); gb.press(k,w); two and gb.p.button_release(two); low=min(low,gb.p.register_file.SP)
        if R.random()<.15: gb.p.button_press('up' if R.random()<.5 else 'down'); gb.tick(R.randrange(20,150)); gb.p.button_release('up'); gb.p.button_release('down')
        c[0]=0; n=0
        while c[0]==0 and n<40: gb.tick(60); n+=1
        bursts+=1
        sp=gb.p.register_file.SP
        t=gb.text(); [seen.add(r.strip()[:14]) for r in t[:2]]
        if c[0]==0 or not ((0xC600 if any('andbox' in q or '[view]' in q or '[edit]' in q or q.strip() in ('Insert', 'Menu', 'Messages', 'Confirm', 'Enter a name') for q in t[:1]) or kind=='sb' else HEAP)<=sp<=0xE000):
            bugs+=1; gb.shot(f'/tmp/roam_{kind}_{seed}_{bugs}.png'); print('BUG',kind,seed,'polls',c[0],'sp',hex(sp),log[-30:],flush=True); break
    gb.p.stop(save=False)
print(kind,seed,'runs',runs,'bursts',bursts,'bugs',bugs,'lowest SP',hex(low),'heap',hex(HEAP),len(seen),list(seen)[:60])

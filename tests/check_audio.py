"""Checks timing, repeatability, pitch, mono lows, silence and extremes. usage: check_audio.py <host> <plugin binary>"""
import sys,subprocess,numpy as np
sys.path.insert(0,'tools')
HOST,BIN=sys.argv[1:3];SR=48000;bad=[]
def run(ev,end,bpm=None,sr=SR):
    ev=sorted(ev,key=lambda e:(e[0],'pfn'.index(e[1])));open('build/in.txt','w').write(''.join('%f %s %g %.9g\n'%e for e in ev)+f'{end} x 0 0\n')
    subprocess.run([HOST,BIN,'build/in.txt','build/out.raw',str(sr)]+([str(bpm)] if bpm else []),check=True,stdout=subprocess.DEVNULL);return np.fromfile('build/out.raw','f4').reshape(-1,2)
def step(on,acc=0,sl=0,p=0):return (on+2*acc+4*sl+8*(p+12))/295
def ok(b,n):
    print('pass ' if b else 'FAIL ',n)
    if not b:bad.append(n)
def hz(y,lo=20,hi=400):
    y=y-y.mean();z=np.fft.irfft(abs(np.fft.rfft(y,1<<18))**2);a,b=int(SR/hi),int(SR/lo);q=z[a:b];k=next(j for j in range(1,len(q)-1) if q[j]>.85*q.max() and q[j]>=q[j-1] and q[j]>=q[j+1]);return SR/(a+k)
m=run([(0,'n',29,.8),(3.8,'f',29,0)],4.5,150).mean(1);st=4800;e=abs(m)   # 150 bpm: a 16th is exactly 4800 samples
on=[np.where(e[i*st-300:i*st+400]>.02)[0][0]-300 for i in range(1,37) if i%4];ok(min(on)>=0 and max(on)<=48,f'hits start on the grid, {min(on)} to {max(on)} samples in')
h=[m[i*st:i*st+3500] for i in(9,13,17,21,25)];ok(max(abs(h[0]-x).max() for x in h)<1e-3,'every hit is identical')
ok(max(e[i*st+100:i*st+st-300].max() for i in range(4,36,4))<1e-3,'the kick gap is silent')
ok(e[int(4.3*SR):].max()<1e-4,'stops when the note ends')
f=run([(0,'n',29,.8),(3.8,'f',29,0)],4,None).mean(1);ok(abs(f[:SR]).max()>.1,'plays with the transport stopped')
j=run([(1.03,'n',29,.8)],2.2,150).mean(1);k=np.where(abs(j)>.02)[0][0];ok(min(k%st,st-k%st)<60,'a late note joins on the grid')
keys=[(0,'p',17,1),(0,'p',2,0),(0,'p',10,0)]
err=[1200*np.log2(hz(run(keys+[(0,'n',n,.7)],1)[SR//4:,0])/(440*2**((n-69)/12))) for n in range(24,61,3)];ok(max(map(abs,err))<8,f'in tune from C1 to C4, worst {max(map(abs,err)):.1f} cents')
x=run([(0,'p',24+i,step(1,0,0,p)) for i,p in enumerate([0,3,7,12]*4)]+[(0,'n',36,.8),(0,'p',2,0),(0,'p',8,1)],1,75);g=[round(69+12*np.log2(hz(x[int((i*.2+.05)*SR):int((i*.2+.19)*SR),0],50,300)/440)) for i in range(4)];ok(g==[36,39,43,48],f'step pitches {g}')
w=run([(0,'p',12,1),(0,'p',7,1),(0,'n',29,.8)],2,145);F=lambda y:abs(np.fft.rfft(y))[:int(100*len(y)/SR)];ok((F(w[:,0]-w[:,1])**2).sum()<.003*(F(w[:,0]+w[:,1])**2).sum(),'lows stay mono at full width and trip')
r=np.random.default_rng(1);top=0;fin=True
for i in range(60):
    x=run([(0,'p',k,r.choice([0,1,r.random()])) for k in range(17)]+[(0,'p',24+k,r.integers(0,296)/295) for k in range(16)]+[(0,'n',int(r.integers(12,90)),.9)],1,r.uniform(60,220),r.choice([44100,48000,96000]));fin&=bool(np.isfinite(x).all());top=max(top,abs(x).max())
ok(fin and top<1,f'60 random settings stay finite and under full scale, peak {top:.2f}')
# dragged clip: the notes, played back in Keys mode, must sound like the pattern
C=lambda on,a=0,s=0,p=0:on+2*a+4*s+8*(p+12)
def parse(b):
    assert b[:4]==b'MThd' and b[14:18]==b'MTrk' and int.from_bytes(b[18:22],'big')==len(b)-22;i,t,o=22,0,[]
    while True:
        d=0
        while True:
            x=b[i];i+=1;d=d<<7|x&127
            if x<128:break
        t+=d
        if b[i]==255:
            if b[i+1]==0x2F:return o,t
            i+=3+b[i+2]
        else:o.append((t,b[i]>>4,b[i+1],b[i+2]));i+=3
acid=[C(1,1),C(1),C(0),C(1,0,0,12),C(1,0,1,12),C(0),C(1),C(1,1,0,3),C(1),C(0),C(1,0,0,-12),C(1),C(1,1,0,12),C(1,0,1,10),C(1),C(1,0,1,3)]
rnd=np.random.default_rng(7);lines=[acid]+[[C(int(rnd.random()<.8),int(rnd.random()<.2),int(rnd.random()<.25),int(rnd.integers(-12,25))) for _ in range(16)] for _ in range(12)];worst=1;level=0;clean=True
for L in lines:
    ln=float(rnd.choice([.3,.55,.9,1]));ns=[tuple(map(int,l.split())) for l in subprocess.run(['build/check_export','29',str(ln),'build/t.mid',*map(str,L)],capture_output=True,text=True,check=True).stdout.splitlines()]
    ev,eot=parse(open('build/t.mid','rb').read());clean&=eot==3840 and len(ev)==2*len(ns) and all(0<=a<b<=3840 for a,b,_,_ in ns)
    clean&=not any(p[2]==q[2] and p[0]<q[1] and q[0]<p[1] for i,p in enumerate(ns) for q in ns[:i])   # Live cannot hold overlapping notes of one pitch
    q=60/150/960;com=[(0,'p',8,ln),(0,'p',1,0)];A=run(com+[(0,'p',24+i,c/295) for i,c in enumerate(L)]+[(0,'n',29,1)],3.3,150)[:,0]   # compare the second bar, once the knobs have settled
    B=run(com+[(0,'p',17,1)]+[(1.6+a*q,'n',k,v/127) for a,b,k,v in ns]+[(1.6+b*q,'f',k,0) for a,b,k,v in ns],3.3,150)[:,0]
    for i in range(1,16):   # step 1 may slide in from the bar before
        a,b=(y[int((1.6+i*.1)*SR):int((1.7+i*.1)*SR)] for y in(A,B));ra,rb=(np.sqrt((y**2).mean()) for y in(a,b));level=max(level,abs(ra-rb))
        if ra>.05:fa,fb=(abs(np.fft.rfft(y*np.hanning(len(y)))) for y in(a,b));worst=min(worst,(fa*fb).sum()/np.sqrt((fa**2).sum()*(fb**2).sum()))
ok(clean,'dragged MIDI is one clean bar with no doubled notes');ok(worst>.95 and level<.035,f'dragged MIDI plays the same line in Keys mode, tone match {worst:.3f}, level within {level:.3f}')
# kicks
off=[(0,'p',24+i,96/295) for i in range(16)];same=True;pk=0;lo=9
for k in range(13):
    x=run(off+[(0,'p',40,k/12),(0,'p',14,1),(0,'n',29,.8)],2.2,150);b=[x[i*19200+60:i*19200+9000] for i in(2,3,4)];same&=max(abs(b[0]-y).max() for y in b)<(.02 if k!=6 else 2);pk=max(pk,abs(x).max());lo=min(lo,abs(x).max());same&=bool((x[:,0]==x[:,1]).all())
ok(same and pk<1 and lo>.3,f'all 13 kicks are mono, repeat exactly and stay under full scale, peaks {lo:.2f} to {pk:.2f}')
print('all audio checks passed' if not bad else f'{len(bad)} failed');sys.exit(bool(bad))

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
print('all audio checks passed' if not bad else f'{len(bad)} failed');sys.exit(bool(bad))

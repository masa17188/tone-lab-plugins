"""hard.py rates | same | bad | turn"""
import sys; from pt import *
T=sys.argv[1]; ok=lambda n,c,t='': print(('PASS ' if c else 'FAIL ')+n+(' | '+t if t else ''),flush=True)
def tone(fs,f=440.,sec=3,a=.1): t=np.arange(int(fs*sec))/fs; return np.stack([a*np.sin(2*np.pi*f*t)]*2)
def lines(y,fs,f):  # second half, harmonics relative to the first (dB)
    n=int(fs); v=y[0,-n:]*np.blackman(n); S=np.abs(np.fft.rfft(v)); p=lambda q:S[max(0,int(q)-3):int(q)+4].max() if q<fs/2-5 else 1e-30; b=p(f); h=[db(p(f*k)/b) for k in (2,3,4)]; S2=S.copy()
    for k in range(0,8): S2[max(0,int(f*k)-8):int(f*k)+9]=0
    return h,db(S2.max()/b)
if T=='rates':
    for fs in (44100,48000,88200,96000,176400,192000,352800,384000,768000,32000,22050):
        r=[]
        for k,f in ((0,440.),(1,220.),(2,440.),(7,440.)):
            p=PT(fs,kind=k,amount=4,follow=0); y=p.run(tone(fs,f)); h,o=lines(y,fs,f); r.append(f'{NAMES[k]} H2 {100*10**(h[0]/20):.2f}% H3 {h[1]:.0f} rest {o:.0f}')
        ok(f'{fs} Hz',True,f'delay {p.lat()} = {1000*p.lat()/fs:.2f} ms | '+' ; '.join(r)+f' | {100*p.sec/3:.1f} % of a core')
if T=='same':
    fs=44100; x=music(fs,2.5,2)
    for k in range(8):
        a=PT(fs,kind=k,press=40,third=30,tail=50).run(x,512); p=PT(fs,kind=k,press=40,third=30,tail=50); i=0; o=np.zeros_like(x); g=np.random.default_rng(k)
        while i<x.shape[1]: n=int(min(x.shape[1]-i,g.choice([1,2,7,64,333,1024,4096]))); o[:,i:i+n]=p.run(x[:,i:i+n],n); i+=n
        ok(f'{NAMES[k]}: any block size gives the same bits',np.array_equal(a,o))
    for fs in (44100,48000,96000,192000):
        for k in (0,7):
            x=music(fs,1.,3).astype(np.float32); p=PT(fs,kind=k,amount=0); y=p.run32(x,300); l=p.lat(); ok(f'{fs} Hz {NAMES[k]}: amount 0 = the music bit for bit',np.array_equal(y[:,l:],x[:,:-l]))
            p=PT(fs,kind=k,amount=8,press=50,bypass=1); y=p.run32(x,300); ok(f'{fs} Hz {NAMES[k]}: bypass = the music bit for bit',np.array_equal(y[:,l:],x[:,:-l]))
if T=='bad':
    fs=48000; x=music(fs,3.,4); q=x.copy(); q[0,30000]=np.nan; q[1,40000]=np.inf; q[0,50000:50010]=-np.inf; q[1,60000]=1e30; q[0,70000]=1e300
    for k in range(8):
        p=PT(fs,kind=k,press=60,amount=12); y=p.run(q,480); r=PT(fs,kind=k,press=60,amount=12).run(x,480); w=slice(int(2.6*fs),None); ok(f'{NAMES[k]}: broken numbers do no harm',np.isfinite(y).all() and abs(y).max()<2,f'highest {abs(y).max():.2f}, back to normal within {db(rms((y-r)[:,w])/rms(r[:,w])):.0f} dB')
    p=PT(fs,kind=7,amount=12); y=p.run(np.concatenate([x*8,np.zeros((2,fs*3))],1)); ok('very loud, then silence',np.isfinite(y).all() and abs(y[:,-fs:]).max()==0,f'last second highest {abs(y[:,-fs:]).max():.1e}')
    y=PT(fs,kind=7,amount=12).run(np.ones((2,fs*2))*.5); ok('constant voltage passes',abs(y[:,-1000:]-.5).max()<1e-3,f'{abs(y[:,-1000:]-.5).max():.1e}')
if T=='turn':
    fs=48000; g=np.random.default_rng(8); x=music(fs,24.,5); p=PT(fs); o=np.zeros_like(x); i=0; m=0
    while i<x.shape[1]:
        n=int(min(x.shape[1]-i,g.integers(16,1500))); p.set(kind=int(g.integers(8)),amount=g.uniform(0,12),body=g.uniform(-5,5),third=g.uniform(0,180),follow=g.uniform(-100,100),tail=g.uniform(0,100),press=g.uniform(0,100)*(g.random()<.5),phase=int(g.integers(3)),output=g.uniform(-12,0),only=int(g.random()<.1),bypass=int(g.random()<.1)); o[:,i:i+n]=p.run(x[:,i:i+n],n); i+=n; m+=1
    ok(f'{m} random settings in 24 s',np.isfinite(o).all() and abs(o).max()<=1.35*abs(x).max(),f'highest {abs(o).max():.3f}, music {abs(x).max():.3f}')
    # clicks: a steady tone, every setting switched in the middle; nothing may appear above 6 kHz
    x=tone(fs,330.,1.6); hp=lambda v:np.diff(v,8)
    base=dict(kind=1,amount=6)
    for name,q in dict(kind=dict(kind=7),amount=dict(amount=0),amount2=dict(amount=12),body=dict(body=5),third=dict(third=100),follow=dict(follow=-80),press=dict(press=80),phase=dict(phase=0),phase2=dict(phase=2),output=dict(output=-12),only=dict(only=1),bypass=dict(bypass=1)).items():
        p=PT(fs,**base); a=p.run(x[:,:fs]); p.set(**q); b=p.run(x[:,fs:]); y=np.concatenate([a,b],1)[0]; S=np.array([np.abs(np.fft.rfft(y[j:j+1024]*np.hanning(1024)))[140:].max() for j in range(int(.7*fs),int(1.3*fs),256)])/(.1*256); ok(f'click when switching {name}',db(S.max())<-70,f'above 6.5 kHz at most {db(S.max()):.0f} dB of the tone (steady {db(S[:20].max()):.0f})')

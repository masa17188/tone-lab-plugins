"""hard.py same | off | bad | turn | rates | parts"""
import sys; from ts import *
T=sys.argv[1]; ok=lambda n,c,t='': print(('PASS ' if c else 'FAIL ')+n+(' | '+t if t else ''),flush=True)
if T=='same':
    for fs in (44100,192000):
        x=music(fs,3,2); a=TS(fs,amount=4).run(x,512); p=TS(fs,amount=4); i=0; o=np.zeros_like(x); g=np.random.default_rng(3)
        while i<x.shape[1]: n=int(min(x.shape[1]-i,g.choice([1,2,7,64,333,1024,4096]))); o[:,i:i+n]=p.run(x[:,i:i+n],n); i+=n
        ok(f'{fs} Hz: any block size gives the same bits',np.array_equal(a,o))
        f=x.astype(np.float32); b=TS(fs,amount=4).run(f); ok(f'{fs} Hz: 32 and 64 bits agree',db(abs(b-TS(fs,amount=4).run(f.astype(float))).max())<-130)
        m=TS(fs,1,amount=4).run(x[:1]); s=TS(fs,amount=4).run(np.repeat(x[:1],2,0)); ok(f'{fs} Hz: mono = the same music on both sides',abs(m[0]-s[0]).max()<1e-12)
if T=='off':
    for fs in (44100,48000,96000,192000):
        x=music(fs,3,3).astype(np.float32); p=TS(fs,amount=0); l=p.lat(); y=p.run(x,300); ok(f'{fs} Hz: step 0 = the music bit for bit',np.array_equal(y[:,l:],x[:,:-l]))
        y=TS(fs,amount=5,output=-6,bypass=1).run(x,300); ok(f'{fs} Hz: off = the music bit for bit',np.array_equal(y[:,l:],x[:,:-l]))
        p=TS(fs,amount=5,output=-6); p.run(x,300); p.set(bypass=1); p.run(x,300); y=p.run(x,300); ok(f'{fs} Hz: switched off while playing = the music bit for bit',np.array_equal(y[:,l:],x[:,:-l]))
        x=music(fs,5,3,drums=False).astype(np.float32); u=np.arange(x.shape[1])/fs; v=np.stack([.2*np.sin(2*np.pi*220*u)*np.minimum(1,u/.05)+.1*np.sin(2*np.pi*331*u)*np.minimum(1,u/.05)]*2).astype(np.float32); y=TS(fs,amount=5).run(v); n=int(.5*fs); ok(f'{fs} Hz: held notes, step 5 = the music bit for bit',np.array_equal(y[:,l+n:],v[:,n:-l]))
        a=TS(fs,amount=4).run(x); b=TS(fs,amount=4,only=1).run(x); ok(f'{fs} Hz: music + "only what changes" = the result',db(abs(a[:,l:]-b[:,l:]-x[:,:-l]).max())<-120)
if T=='bad':
    fs=48000; x=music(fs,4,4); q=x.copy(); q[0,30000]=np.nan; q[1,40000]=np.inf; q[0,50000:50010]=-np.inf; q[1,60000]=1e30; q[0,70000]=1e300
    for a in (5,-5):
        y=TS(fs,amount=a).run(q,480); r=TS(fs,amount=a).run(x,480); w=slice(int(2.5*fs),None); ok(f'step {a:+d}: broken numbers do no harm',np.isfinite(y).all() and abs(y[:,w]-r[:,w]).max()<1e-9,f'afterwards {abs(y[:,w]-r[:,w]).max():.0e} from the clean run')
    y=TS(fs,amount=5).run(np.concatenate([x*8,np.zeros((2,fs*2))],1)); ok('very loud, then silence',np.isfinite(y).all() and abs(y[:,-fs:]).max()==0)
    y=TS(fs,amount=5).run(np.ones((2,fs*2))*.5); ok('constant voltage passes',abs(y[:,-fs:]-.5).max()<1e-12)
    u=np.arange(fs*3)/fs; n=(np.random.default_rng(1).normal(size=(2,fs*3))*.05); y=TS(fs,amount=5).run(n); l=TS(fs).lat(); ok('steady noise hardly changes',db(rms(y[:,l+fs:]-n[:,fs:-l])/rms(n))<-25,f'{db(rms(y[:,l+fs:]-n[:,fs:-l])/rms(n)):.0f} dB')
if T=='turn':
    fs=48000; g=np.random.default_rng(8); x=music(fs,24,5); p=TS(fs); o=np.zeros_like(x); i=0; m=0
    while i<x.shape[1]: n=int(min(x.shape[1]-i,g.integers(16,1500))); p.set(amount=g.integers(-5,6),output=g.uniform(-12,0),only=g.random()<.2,bypass=g.random()<.2); o[:,i:i+n]=p.run(x[:,i:i+n],n); i+=n; m+=1
    top=abs(TS(fs,amount=5).run(x)).max(); ok(f'{m} random settings in 24 s',np.isfinite(o).all() and abs(o).max()<=1.05*top,f'highest {abs(o).max():.3f}, steadily at step 5 {top:.3f}, music {abs(x).max():.3f}')
    t=np.arange(int(1.6*fs))/fs; x=np.stack([.1*np.sin(2*np.pi*330*t)]*2)      # clicks: a steady tone, every setting switched in the middle; nothing may appear above 6 kHz
    for name,q in dict(amount=dict(amount=-5),output=dict(output=-12),only=dict(only=1),off=dict(bypass=1)).items():
        p=TS(fs,amount=5,output=0); a=p.run(x[:,:fs]); p.set(**q); y=np.concatenate([a,p.run(x[:,fs:])],1)[0]; S=max(np.abs(np.fft.rfft(y[j:j+1024]*np.hanning(1024)))[140:].max() for j in range(int(.7*fs),len(y)-1024,64)); ok(f'switching {name}: no click',db(S/(.1*256))<-75,f'{db(S/(.1*256)):.0f} dB')
if T=='rates':
    for fs in (1234.5678,8000,22050,32000,44100,48000,88200,96000,176400,192000,352800,384000,768000,1234567.8):
        x=music(fs,2 if fs>400000 else 4) if fs>4000 else np.random.default_rng(1).normal(size=(2,int(8*fs)))*.1; p=TS(fs,amount=3); y=p.run(x,1024); l=p.lat(); q=slice(int(.6*fs),x.shape[1]-l); a=(y[:,l:]-x[:,:x.shape[1]-l])[:,q]; ok(f'{fs:g} Hz',np.isfinite(y).all(),f'delay {l} = {1000*l/fs:.1f} ms | changed {db(rms(a)/rms(x)):.1f} dB of the music | {100*p.sec*fs/x.shape[1]:.1f} % of a core')
if T=='parts':      # what the hits get: kick drum, voice, and what happens between the hits
    fs=48000; x=music(fs,8,6)
    for a in (1,2,3,4,5,-1,-2,-3,-4,-5):
        p=TS(fs,amount=a); y=p.run(x); l=p.lat(); y=y[:,l:]; m=x[:,:y.shape[1]]; r=[]
        for i in range(3,14): j=int((.05+i*.5)*fs); lo=lambda v:np.convolve(v[0,j-480:j+4800],np.hanning(241)/120.5,'same'); r.append(db(abs(lo(y)).max()/abs(lo(m)).max()))
        d=abs(y-m).max(0); e=np.sqrt(np.convolve((m**2).mean(0),np.ones(480)/480,'same'))+1e-9; print(f'step {a:+d}: bass drum {np.median(r):+.1f} dB | time with a change below -60 dB: {100*(d<e*1e-3).mean():.0f} % | exactly the music: {100*(d==0).mean():.0f} %',flush=True)

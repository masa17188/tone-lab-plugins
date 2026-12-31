"""the core against the effect of the Tone Lab (punch.py), synthetic music: same.py <folder of punch.py> <sample rate>"""
import sys; from ts import *; sys.path.insert(0,sys.argv[1]); import punch
fs=int(sys.argv[2]); x=music(fs,6 if fs<100000 else 4)
def old(x,a,blk=0):
    p=punch.Punch(); p.setup(fs); p.on=True; p.q=punch.STEPS[abs(a)]*(1 if a>0 else -1); p.reset(); B=blk or 2048*4//(4 if fs<=48000 else 2 if fs<=96000 else 1); n=x.shape[1]//B*B
    return np.concatenate([p.process(x[:,i:i+B],fs) for i in range(0,n,B)],1),p.lat(fs)
for a in (1,3,5,-3,-5):
    y,l0=old(x,a); c=TS(fs,amount=a); z=c.run(x); l=c.lat(); n=min(y.shape[1]-l0,z.shape[1]-l); m=x[:,:n]; A=y[:,l0:l0+n]-m; C=z[:,l:l+n]-m; q=slice(int(.6*fs),n)
    print(f"{'PASS' if db(rms((A-C)[:,q]))-db(rms(A[:,q]))<-30 else 'FAIL'} {fs} Hz step {a:+d}: what is changed {db(rms(A[:,q])/rms(m[:,q])):.2f} old / {db(rms(C[:,q])/rms(m[:,q])):.2f} new dB of the music, difference {db(rms((A-C)[:,q]))-db(rms(m[:,q])):.0f} dB, largest {db(abs((A-C)[:,q]).max()/abs(m).max()):.0f} dB | delay {1000*l0/fs:.1f} -> {1000*l/fs:.1f} ms | {100*c.sec*fs/x.shape[1]:.2f} % of a core",flush=True)

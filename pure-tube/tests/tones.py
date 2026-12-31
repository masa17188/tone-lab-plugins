"""pure tones: 2nd harmonic in step / always plus, and the strongest line that does not belong there: tones.py <sample rate> <kinds 0-7>"""
import sys; from pt import *
def measure(y,fs,f):
    n=int(fs); v=y[0,-n:]*np.blackman(n); S=np.abs(np.fft.rfft(v)); p=lambda q:S[int(q)-3:int(q)+4].max(); b=p(f); h2=100*p(2*f)/b; S[int(f)-8:int(f)+9]=0; S[int(2*f)-8:int(2*f)+9]=0; k=int(S.argmax()); return h2,db(S[k]/b),k
def tone(fs,f,sec=3,a=.1): t=np.arange(int(fs*sec))/fs; return np.stack([a*np.sin(2*np.pi*f*t)*np.minimum(1,t/.01)]*2)
fs=int(sys.argv[1])
for K in map(int,sys.argv[2].split(',')):
    r=[]
    for f in (131,175,220,277,330,440,554,659,880):
        a=measure(PT(fs,kind=K,follow=0).run(tone(fs,f,1.7)),fs,f); b=measure(PT(fs,kind=K,follow=0,phase=2).run(tone(fs,f,1.7)),fs,f); r.append(f'{f}: {a[0]:.2f}/{b[0]:.2f} rest {a[1]:.0f}@{a[2]}')
    print(f'{fs} {NAMES[K]:8s}'+' | '.join(r),flush=True)

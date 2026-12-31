"""the core (core.dll, built from capi.cpp) from Python, and a synthetic piece of music with drums, bass, plucked strings and a sung voice"""
import ctypes,numpy as np,os,sys
L=ctypes.CDLL(os.path.join(os.path.dirname(os.path.abspath(__file__)),'core.dll')); vp=ctypes.c_void_p; I=ctypes.c_int; F=ctypes.c_double; dp=ctypes.POINTER(F); fp=ctypes.POINTER(ctypes.c_float)
for n,r,a in (('new',vp,[F,I]),('free',None,[vp]),('set',None,[vp,dp]),('reset',None,[vp]),('latency',I,[F]),('lifted',F,[vp,I]),('run',F,[vp,I,dp,dp,I,I]),('run32',F,[vp,I,fp,fp,I,I])): f=getattr(L,'ts_'+n); f.restype=r; f.argtypes=a
KEYS=dict(amount=2,output=0,only=0,bypass=0)
class TS:
    def __init__(s,fs,ch=2,**k): s.fs=fs; s.ch=ch; s.p=L.ts_new(fs,ch); s.k=dict(KEYS); s.set(**k); L.ts_reset(s.p); s.sec=0.
    def set(s,**k): s.k.update(k); v=np.array([float(s.k[i]) for i in KEYS]); L.ts_set(s.p,v.ctypes.data_as(dp))
    def lat(s): return L.ts_latency(s.fs)
    def run(s,x,block=512):
        f=x.dtype==np.float32; x=np.ascontiguousarray(x,np.float32 if f else float); y=np.zeros_like(x); s.sec+=(L.ts_run32 if f else L.ts_run)(s.p,s.ch,x.ctypes.data_as(fp if f else dp),y.ctypes.data_as(fp if f else dp),x.shape[1],block); return y
    def __del__(s): L.ts_free(s.p)
def music(fs,sec=8,seed=1,drums=True,voice=True):
    n=int(fs*sec); g=np.random.default_rng(seed); y=np.zeros((2,n)); top=min(fs*.45,15000)
    def put(at,v,l=1.,r=1.): j=int(at*fs); m=min(len(v),n-j); y[0,j:j+m]+=l*v[:m]; y[1,j:j+m]+=r*v[:m]
    u=np.arange(int(.5*fs))/fs; hiss=lambda s:g.normal(size=len(u))*np.exp(-u/s)
    for i in range(int(sec*2)):
        at=.05+i*.5
        if drums:
            put(at,.35*10**(g.uniform(-4,0)/20)*np.sin(2*np.pi*(52*u+6*(1-np.exp(-u/.02))/2/np.pi*3))*np.exp(-u/.11)*np.minimum(1,u/.0008)+.05*hiss(.004))
            if i%2: put(at,.22*(np.sin(2*np.pi*190*u)*np.exp(-u/.05)+.5*hiss(.06)),.9,1.)
            for q in (0,.25): put(at+q,.05*np.diff(hiss(.03),prepend=0),1.,.6)
        f=[82.4,110.,98.,123.5][i%4]; put(at,.13*np.minimum(1,u/.004)*np.exp(-u/.3)*sum(np.sin(2*np.pi*f*h*u)/h**1.5 for h in range(1,8)))
        f=[330.,440.,392.,494.][(i*3)%4]; put(at+.25,.09*np.minimum(1,u/.002)*np.exp(-u/.18)*sum(np.sin(2*np.pi*f*h*u+h)/h**1.2 for h in range(1,14) if f*h<top),1.,.4)
    if voice:
        t=np.arange(n)/fs; f=220*2**(np.round(3*np.sin(2*np.pi*t/4.1))/12)*(1+.006*np.sin(2*np.pi*5.6*t)); ph=2*np.pi*np.cumsum(f)/fs; e=np.clip(1.5*np.sin(np.pi*((t/.62)%1))**.5,0,1)*(((t/.62)%7)<6); y+=.07*e*sum(np.sin(h*ph)/h**1.1 for h in range(1,24) if 330*h<top)
    return y+g.normal(size=(2,n))*1e-5
db=lambda v:20*np.log10(max(float(v),1e-15)); rms=lambda v:float(np.sqrt(np.mean(np.square(v))))

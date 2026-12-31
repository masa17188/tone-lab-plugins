"""the core (core.dll, built from capi.cpp) from Python, and a synthetic piece of music"""
import ctypes,numpy as np,os,sys
L=ctypes.CDLL(os.path.join(os.path.dirname(os.path.abspath(__file__)),'core.dll')); vp=ctypes.c_void_p; dp=ctypes.POINTER(ctypes.c_double); fp=ctypes.POINTER(ctypes.c_float)
L.pt_new.restype=vp; L.pt_new.argtypes=[ctypes.c_double,ctypes.c_int]; L.pt_set.argtypes=[vp,dp]; L.pt_free.argtypes=[vp]; L.pt_reset.argtypes=[vp]; L.pt_latency.argtypes=[vp]; L.pt_meter.argtypes=[vp]; L.pt_meter.restype=ctypes.c_double
L.pt_run.argtypes=[vp,dp,dp,dp,dp,ctypes.c_int,ctypes.c_int]; L.pt_run.restype=ctypes.c_double; L.pt_run32.argtypes=[vp,fp,fp,fp,fp,ctypes.c_int,ctypes.c_int]
KEYS=dict(kind=0,amount=4,body=0,third=0,follow=50,tail=0,press=0,phase=1,output=0,only=0,bypass=0); NAMES=('female','male','violin','cello','plucked','piano','jazz','all')
class PT:
    def __init__(s,fs,ch=2,**k): s.fs=fs; s.p=L.pt_new(fs,ch); s.k=dict(KEYS); s.set(**k); L.pt_reset(s.p); s.sec=0.
    def set(s,**k): s.k.update(k); v=np.array([float(s.k[i]) for i in KEYS]); L.pt_set(s.p,v.ctypes.data_as(dp))
    def lat(s): return L.pt_latency(s.p)
    def run(s,x,block=512):
        x=np.ascontiguousarray(x,float); y=np.zeros_like(x); s.sec+=L.pt_run(s.p,x[0].ctypes.data_as(dp),x[1].ctypes.data_as(dp),y[0].ctypes.data_as(dp),y[1].ctypes.data_as(dp),x.shape[1],block); return y
    def run32(s,x,block=512):
        x=np.ascontiguousarray(x,np.float32); y=np.zeros_like(x); L.pt_run32(s.p,x[0].ctypes.data_as(fp),x[1].ctypes.data_as(fp),y[0].ctypes.data_as(fp),y[1].ctypes.data_as(fp),x.shape[1],block); return y
    def __del__(s): L.pt_free(s.p)
def music(fs,sec=6,seed=1):
    """a synthetic piece: a melody with vibrato and natural overtones, chords, plucked notes, soft and loud parts, noise"""
    n=int(fs*sec); t=np.arange(n)/fs; g=np.random.default_rng(seed); y=np.zeros((2,n)); M=[262,330,392,440,349,294,523,587,220,247]
    for i in range(int(sec/.5)):
        f=M[g.integers(len(M))]; a=.06*10**(g.uniform(-12,4)/20); s=i*.5; u=t-s; on=(u>0)&(u<.62); e=np.where(on,np.minimum(1,u/.03)*np.minimum(1,(.62-u)/.1),0); ph=2*np.pi*f*(u+.0009*np.sin(2*np.pi*5.5*u)/5.5*3)
        for h in range(1,9): y+=np.array([[1.],[.9]])*a*e*np.sin(h*ph+g.uniform(0,6))/h**1.3
        for f2 in (f/2,f*.749):
            u2=np.maximum(u,0); y+=np.array([[.5],[1.]])*a*.7*np.where(u>0,np.minimum(1,u2/.004)*np.exp(-u2*3.),0)*sum(np.sin(2*np.pi*f2*h*u2+h)/h**1.6 for h in range(1,7))
    return y+g.normal(size=(2,n))*1e-5
db=lambda v:20*np.log10(max(float(v),1e-15)); rms=lambda v:float(np.sqrt(np.mean(np.square(v))))

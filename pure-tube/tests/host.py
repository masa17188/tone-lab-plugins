"""the finished plug-in in a real host (pip install pedalboard numpy) against the core: host.py <sample rate> <PureTube.vst3/Contents/x86_64-win/PureTube.vst3>"""
import sys; from pt import *; from pedalboard import load_plugin
fs=int(sys.argv[1]); F=sys.argv[2]; p=load_plugin(F); ok=lambda n,c,t='': print(('PASS ' if c else 'FAIL ')+f'{fs} Hz: '+n+(' | '+t if t else ''),flush=True)
if fs==44100: print(p.name,'|',p.manufacturer_name,'|',p.version,'|',p.category); print({k:(str(v),v.range[:2] if v.range else None) for k,v in p.parameters.items()})
x=music(fs,3,6).astype(np.float32)
p.made_for='Violin'; p.amount=6.0; p.press=0 if hasattr(p,'press') else None
p(x[:,:fs//5],fs,buffer_size=512,reset=True)
c=PT(fs,kind=2,amount=6); a=c.run32(x,512); l=c.lat()
y=p(x,fs,buffer_size=512,reset=True); n=x.shape[1]-l; q=int(.3*fs)
d=(y[:,:n]-a[:,l:])[:,q:-q]; ok('plugin in a real host = tested core',db(rms(d))-db(rms(x))<-100,f'difference {db(rms(d))-db(rms(x)):.0f} dB, delay taken out by the host: {p.reported_latency_samples if hasattr(p,"reported_latency_samples") else "?"} samples')
p.amount=0.; y=p(x,fs,buffer_size=777,reset=True); d=y[:,q:n-q]-x[:,q:n-q]; ok('amount 0 = music unchanged',abs(d).max()==0,f'largest difference {abs(d).max():.1e}')
p.amount=6.; p.bypass=True; y=p(x,fs,buffer_size=64,reset=True); d=y[:,q:n-q]-x[:,q:n-q]; ok('bypass = music unchanged',abs(d).max()==0,f'{abs(d).max():.1e}'); p.bypass=False
s=p.raw_state; r=load_plugin(F); r.raw_state=s; ok('settings are saved and come back',str(r.made_for)==str(p.made_for) and abs(float(r.amount)-6)<.01,f'{r.made_for}, {r.amount}')
y=p(x[:1],fs,buffer_size=512,reset=True); ok('mono works',y.shape[0]==1 and np.isfinite(y).all())

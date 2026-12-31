"""the finished plug-in in a real host (pip install pedalboard numpy) against the core: host.py <sample rate> <TransientShaping.vst3/Contents/x86_64-win/TransientShaping.vst3>"""
import sys; from ts import *; from pedalboard import load_plugin
fs=int(sys.argv[1]); F=sys.argv[2]; p=load_plugin(F); ok=lambda n,c,t='': print(('PASS ' if c else 'FAIL ')+f'{fs} Hz: '+n+(' | '+t if t else ''),flush=True)
if fs==44100: print(p.name,'|',p.manufacturer_name,'|',p.version,'|',p.category); print({k:(str(v),v.range[:2] if v.range else None) for k,v in p.parameters.items()})
x=music(fs,4,6).astype(np.float32); a0=x.shape[1]
for nm,a in (('Harder 4',4),('Softer 3',-3)):
    p.attacks=nm; p.output_db=-4.; c=TS(fs,amount=a,output=-4); l=c.lat(); z=c.run(x); y=p(x,fs,buffer_size=512,reset=True); n=a0-l; d=y[:,:n]-z[:,l:]
    ok(f'{nm}: plugin in a real host = tested core',abs(d[:,:n-1]).max()<1e-6,f'largest difference {db(abs(d).max()):.0f} dB, delay taken out by the host: {l} samples, it reports {p.reported_latency_samples}')
p.attacks='0'; p.output_db=0.; y=p(x,fs,buffer_size=777,reset=True); n=a0-l; ok('0 = music unchanged',np.array_equal(y[:,:n],x[:,:n]))
p.attacks='Harder 5'; p.output_db=-6.; p.bypass=True; y=p(x,fs,buffer_size=64,reset=True); ok('bypass = music unchanged',np.array_equal(y[:,:n],x[:,:n])); p.bypass=False
s=p.raw_state; r=load_plugin(F); r.raw_state=s; ok('settings are saved and come back',str(r.attacks)=='Harder 5' and abs(float(r.output_db)+6)<.01,f'{r.attacks}, {r.output_db}')
y=p(x[:1],fs,buffer_size=512,reset=True); ok('mono works',y.shape[0]==1 and np.isfinite(y).all())

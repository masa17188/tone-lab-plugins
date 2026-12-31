"""runs a program on its own invisible Windows desktop, so that its windows do not disturb anybody: hidden.py <seconds> <output file> <program> [arguments]"""
import ctypes as C,sys,subprocess,msvcrt; from ctypes import wintypes as W
u=C.WinDLL('user32',use_last_error=True); k=C.WinDLL('kernel32',use_last_error=True); u.CreateDesktopW.restype=C.c_void_p
class SI(C.Structure): _fields_=[('cb',W.DWORD),('r',W.LPWSTR),('desk',W.LPWSTR),('title',W.LPWSTR)]+[(n,W.DWORD) for n in('x','y','w','h','cx','cy','fill','flags')]+[('show',W.WORD),('n2',W.WORD),('p2',C.c_void_p),('i',C.c_void_p),('o',C.c_void_p),('e',C.c_void_p)]
class PI(C.Structure): _fields_=[('p',W.HANDLE),('t',W.HANDLE),('pid',W.DWORD),('tid',W.DWORD)]
name='pt_'+str(k.GetCurrentProcessId()); d=u.CreateDesktopW(name,None,None,0,0x10000000,None); assert d
f=open(sys.argv[2],'wb'); h=msvcrt.get_osfhandle(f.fileno()); k.SetHandleInformation(W.HANDLE(h),1,1); s=SI(); s.cb=C.sizeof(SI); s.desk='winsta0\\'+name; s.flags=0x100; s.o=s.e=h; p=PI()
assert k.CreateProcessW(None,C.create_unicode_buffer(subprocess.list2cmdline(sys.argv[3:])),None,None,True,0x4000,None,None,C.byref(s),C.byref(p)),C.get_last_error()
r=k.WaitForSingleObject(p.p,int(float(sys.argv[1])*1000)); c=W.DWORD()
if r: k.TerminateProcess(p.p,99)
k.GetExitCodeProcess(p.p,C.byref(c)); print('exit',c.value if not r else 'TIME IS UP'); u.CloseDesktop(C.c_void_p(d))

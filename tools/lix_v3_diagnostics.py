"""Volatile V3 RGB benchmark. Close OpenRGB and set hardware Steady first."""
import argparse, ctypes, time, sys, math, json, random

def plan(cur,last):
    diff=[(0xd1,i,c) for i,c in enumerate(cur) if last is None or c!=last[i]]
    for c in dict.fromkeys(cur):
        alt=[(0xd0,1,c)]+[(0xd1,i,x) for i,x in enumerate(cur) if x!=c]
        if len(alt)<len(diff): diff=alt
    return diff

def stats(xs):
    s=sorted(xs)
    return {f'p{p}':round(s[max(0,math.ceil(p*len(s)/100)-1)],3) for p in (50,95,99,100)} if s else {}

def frames(kind,n):
    for j in range(n):
        yield tuple(((j+i*31)%256,(j*3+i*17)%256,(j*7+i*13)%256) for i in range(8)) if kind=='distinct' else tuple(((j+i%3*60)%256,j*3%256,j*7%256) for i in range(8)) if kind=='mixed' else ((j%256,j*3%256,j*7%256),)*8

def selftest():
    rng=random.Random(42)
    for _ in range(20000):
        a=tuple(rng.randrange(5) for i in range(8)); b=tuple(rng.randrange(5) for i in range(8)); out=list(a)
        p=plan(b,a)
        for cmd,i,c in p:
            if cmd==0xd0: out=[c]*8
            else: out[i]=c
        assert tuple(out)==b
        assert len(p)==min(sum(x!=y for x,y in zip(a,b)),min(1+sum(x!=c for x in b) for c in b))
    print('20000 planner tests passed')

def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('--live',action='store_true'); p.add_argument('--selftest',action='store_true'); p.add_argument('--frames',type=int,default=300); p.add_argument('--output',default='lix_diagnostics.json'); a=p.parse_args()
    if a.selftest: selftest(); return
    if not a.live: p.error('Use --selftest or explicitly authorize volatile RGB with --live')
    if sys.platform!='win32' or not 30<=a.frames<=1000: p.error('Windows only; 30–1000 frames')
    import hid
    from ctypes import wintypes as W
    def path(col):
        ds=[d['path'] for d in hid.enumerate(0x3299,0x4e52) if d['usage_page']==0xff00 and col in d['path'].lower() and b'mi_01' in d['path'].lower()]
        if len(ds)!=1: raise RuntimeError('Expected exactly one '+str(col))
        return ds[0]
    def feature(col,request,size):
        h=hid.device(); h.open_path(path(col))
        try:
            if request and h.send_feature_report(request)!=len(request): raise RuntimeError('Short write')
            return bytes(h.get_feature_report(request[0] if request else 4,size)) if size else None
        finally: h.close()
    version=feature(b'col05',bytes([5,1,0,0,0,0]),6)
    if version!=b'\x05\x01DR03': raise RuntimeError('V3 firmware required: '+repr(version))
    def config():
        feature(b'col05',bytes([5,17,0,0,0,0]),0); time.sleep(.15)
        r=feature(b'col03',None,520)
        if len(r)==520 and not any(r[131:]): r=r[:131]
        if len(r)!=131 or r[:3]!=b'\x04\x11\x00' or r[54]!=65: raise RuntimeError('Invalid config')
        return r
    before=config()
    if before[53]!=2: raise RuntimeError('Set hardware Steady mode first')
    k=ctypes.WinDLL('kernel32',use_last_error=True); d=ctypes.WinDLL('hid',use_last_error=True)
    k.CreateFileA.argtypes=[W.LPCSTR,W.DWORD,W.DWORD,ctypes.c_void_p,W.DWORD,W.DWORD,W.HANDLE]; k.CreateFileA.restype=W.HANDLE
    k.CloseHandle.argtypes=[W.HANDLE]; k.CloseHandle.restype=W.BOOL
    d.HidD_SetFeature.argtypes=[W.HANDLE,ctypes.c_void_p,W.ULONG]; d.HidD_SetFeature.restype=ctypes.c_ubyte
    h=k.CreateFileA(path(b'col05'),0xc0000000,3,None,3,0,None)
    if h==ctypes.c_void_p(-1).value: raise ctypes.WinError(ctypes.get_last_error())
    buf=(ctypes.c_ubyte*6)(); results=[]
    def send(cmd,i,c):
        buf[:]=[5,cmd,*c,i]
        if not d.HidD_SetFeature(h,buf,6): raise ctypes.WinError(ctypes.get_last_error())
    try:
        for cap in (30,0):
            for kind in ('uniform','mixed','distinct'):
                last=None; times=[]; gaps=[]; reports=0; overruns=0; start=time.perf_counter(); prev=None; deadline=start
                for cur in frames(kind,a.frames):
                    if cap: time.sleep(max(0,deadline-time.perf_counter()))
                    t=time.perf_counter()
                    if prev is not None: gaps.append((t-prev)*1000)
                    prev=t
                    packets=plan(cur,last)
                    for packet in packets: send(*packet)
                    end=time.perf_counter(); times.append((end-t)*1000); reports+=len(packets); last=cur
                    overruns+=end-t>1/30
                    deadline=max(t+1/30,end)
                elapsed=time.perf_counter()-start
                row=dict(workload=kind,cap=cap,frames=a.frames,fps=round(a.frames/elapsed,2),reports_per_second=round(reports/elapsed,2),reports_per_frame=reports/a.frames,transfer_ms=stats(times),start_interval_ms=stats(gaps),overruns=overruns)
                results.append(row); print(json.dumps(row),flush=True)
    finally:
        try: send(0xd0,1,tuple(before[57:60]))
        finally: k.CloseHandle(h)
    after=config(); unchanged=before[:3]+before[4:]==after[:3]+after[4:]
    with open(a.output,'w') as f: json.dump(dict(results=results,configuration_unchanged=unchanged),f,indent=2)
    print('Configuration unchanged:',unchanged)
if __name__=='__main__': main()

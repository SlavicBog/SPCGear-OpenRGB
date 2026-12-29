"""Windows Raw Input arrival benchmark; no device writes. Move mouse continuously."""
import argparse, ctypes as C, time, json, math, sys, re
from ctypes import wintypes as W

def summarize(ts):
    gaps=[(b-a)*1000 for a,b in zip(ts,ts[1:])]; s=sorted(gaps)
    return dict(reports=len(ts), effective_hz=round((len(ts)-1)/(ts[-1]-ts[0]),2) if len(ts)>1 and ts[-1]>ts[0] else None,
        interval_ms={str(p):round(s[math.ceil(p*len(s)/100)-1],4) for p in (50,95,99,100)} if s else {},
        gaps_over_ms={str(x):sum(g>x for g in gaps) for x in (2,4,8)}, zero_intervals=sum(g==0 for g in gaps))

def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('--label',required=True); p.add_argument('--seconds',type=int,default=30); p.add_argument('--output'); a=p.parse_args()
    if sys.platform!='win32' or not 5<=a.seconds<=300: p.error('Windows only; 5–300 seconds')
    u=C.WinDLL('user32',use_last_error=True)
    class RID(C.Structure):
        _fields_=[('page',W.USHORT),('usage',W.USHORT),('flags',W.DWORD),('target',W.HWND)]
    class Header(C.Structure):
        _fields_=[('type',W.DWORD),('size',W.DWORD),('device',W.HANDLE),('param',W.WPARAM)]
    class Mouse(C.Structure):
        _fields_=[('flags',W.USHORT),('buttons',W.ULONG),('rawbuttons',W.ULONG),('x',W.LONG),('y',W.LONG),('extra',W.ULONG)]
    def bind(name,args,result):
        f=getattr(u,name); f.argtypes=args; f.restype=result; return f
    create=bind('CreateWindowExW',[W.DWORD,W.LPCWSTR,W.LPCWSTR,W.DWORD,C.c_int,C.c_int,C.c_int,C.c_int,W.HWND,W.HMENU,W.HINSTANCE,C.c_void_p],W.HWND)
    reg=bind('RegisterRawInputDevices',[C.POINTER(RID),W.UINT,W.UINT],W.BOOL)
    peek=bind('PeekMessageW',[C.POINTER(W.MSG),W.HWND,W.UINT,W.UINT,W.UINT],W.BOOL)
    dispatch=bind('DispatchMessageW',[C.POINTER(W.MSG)],C.c_ssize_t)
    raw=bind('GetRawInputData',[W.HANDLE,W.UINT,C.c_void_p,C.POINTER(W.UINT),W.UINT],W.UINT)
    info=bind('GetRawInputDeviceInfoW',[W.HANDLE,W.UINT,C.c_void_p,C.POINTER(W.UINT)],W.UINT)
    wait=bind('MsgWaitForMultipleObjectsEx',[W.DWORD,C.c_void_p,W.DWORD,W.DWORD,W.DWORD],W.DWORD)
    destroy=bind('DestroyWindow',[W.HWND],W.BOOL)
    hwnd=create(0,'STATIC','LIX polling',0,0,0,0,0,None,None,None,None)
    if not hwnd: raise C.WinError(C.get_last_error())
    rid=RID(1,2,0x100,hwnd); msg=W.MSG(); cache={}; ts=[]; moving=0; devices=set(); buf=C.create_string_buffer(1024); errors=0
    try:
        if not reg(C.byref(rid),1,C.sizeof(rid)): raise C.WinError(C.get_last_error())
        print('Move LIX+ continuously in circles. Recording starts in 3 seconds.',flush=True)
        start=time.perf_counter()+3; end=start+a.seconds
        while time.perf_counter()<end:
            if not peek(C.byref(msg),None,0,0,1):
                wait(0,None,20,0x04ff,4); continue
            t=time.perf_counter()
            if msg.message==0xff:
                n=W.UINT(len(buf)); got=raw(msg.lParam,0x10000003,buf,C.byref(n),C.sizeof(Header))
                if got==0xffffffff: errors+=1
                elif got>=C.sizeof(Header)+C.sizeof(Mouse):
                    h=Header.from_buffer(buf)
                    if h.type==0 and h.device:
                        if h.device not in cache:
                            size=W.UINT(0); info(h.device,0x20000007,None,C.byref(size)); name=C.create_unicode_buffer(max(1,size.value+1)); result=info(h.device,0x20000007,name,C.byref(size)); cache[h.device]=name.value if result!=0xffffffff else ''
                        name=cache[h.device]
                        if 'vid_3299&pid_4e52' in name.lower() and start<=t<end:
                            devices.add(name); m=Mouse.from_buffer(buf,C.sizeof(Header)); ts.append(t); moving+=bool(m.x or m.y)
            dispatch(C.byref(msg))
    finally:
        reg(C.byref(RID(1,2,1,None)),1,C.sizeof(RID)); destroy(hwnd)
    row=dict(label=a.label,seconds=a.seconds,devices=sorted(devices),movement_reports=moving,read_errors=errors,**summarize(ts))
    row['valid_for_comparison']=len(devices)==1 and moving>=a.seconds*100 and moving>=0.9*len(ts) and errors==0
    out=a.output or 'polling_'+re.sub(r'[^a-zA-Z0-9_-]','_',a.label)+'.json'
    with open(out,'w') as f: json.dump(row,f,indent=2)
    print(json.dumps(row,indent=2)); print('Saved',out)
if __name__=='__main__': main()

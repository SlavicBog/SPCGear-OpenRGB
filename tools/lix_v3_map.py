"""Map V3 RGB records. Dry run by default; requires verified V3 firmware for live use."""
import argparse,time

def packet(index,rgb):
    if not 0<=index<8: raise ValueError(index)
    return bytes((5,0xd1,*rgb,index))
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--live-v3',action='store_true');p.add_argument('--hold',type=float,default=3);a=p.parse_args()
    if not a.live_v3:
        for i in range(8):print(i,packet(i,(255,0,0)).hex(' '))
        return
    from identify import identify
    if identify()!=b"DR03":raise RuntimeError("V3 marker not detected; no RGB commands sent")
    import hid
    def open_col(col):
        paths=[d['path'] for d in hid.enumerate(0x3299,0x4e52) if d['usage_page']==0xff00 and col in d['path'].lower() and b'mi_01' in d['path'].lower()]
        if len(paths)!=1:raise RuntimeError('Expected exactly one matching interface')
        h=hid.device();h.open_path(paths[0]);return h
    def send(h,b):
        if h.send_feature_report(b)!=len(b):raise RuntimeError('Short write')
    def config():
        h=open_col(b'col05')
        try:send(h,bytes((5,0x11,0,0,0,0)))
        finally:h.close()
        time.sleep(.15);h=open_col(b'col03')
        try:r=bytes(h.get_feature_report(4,520))
        finally:h.close()
        if len(r)==520 and not any(r[131:]):r=r[:131]
        if len(r)!=131 or r[:3]!=b'\x04\x11\x00' or r[54]!=0x41:raise RuntimeError('Unexpected configuration')
        return r
    before=config()
    if before[53]!=2:raise RuntimeError('Set Steady mode first')
    h=open_col(b'col05')
    try:
        for i in range(8):
            send(h,bytes((5,0xd0,0,0,0,1)));send(h,packet(i,(255,0,0)));print('Record',i,flush=True);time.sleep(a.hold)
    finally:
        try:send(h,bytes((5,0xd0,*before[57:60],1)))
        finally:h.close()
    after=config();print('Active config unchanged:',before[:3]+before[4:]==after[:3]+after[4:])
if __name__=='__main__':main()

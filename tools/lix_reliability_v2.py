"""Read-only configuration snapshot and comparison for LIX+. No configuration writes."""
import argparse,json,time
from pathlib import Path

def snapshot(path):
    import hid
    def open_col(col):
        matches=[d['path'] for d in hid.enumerate(0x3299,0x4e52) if d['usage_page']==0xff00 and col in d['path'].lower() and b'mi_01' in d['path'].lower()]
        if len(matches)!=1: raise RuntimeError(f'{col}: {len(matches)} matches')
        h=hid.device(); h.open_path(matches[0]); return h
    def read():
        q=open_col(b'col05')
        try:
            if q.send_feature_report(bytes([5,0x11,0,0,0,0]))!=6: raise RuntimeError('Selector failed')
        finally: q.close()
        time.sleep(.15)
        c=open_col(b'col03')
        try: r=bytes(c.get_feature_report(4,520))
        finally: c.close()
        if len(r)==520 and not any(r[131:]): r=r[:131]
        if len(r)!=131 or r[:3]!=bytes([4,17,0]) or r[54]!=65: raise RuntimeError('Unexpected response: '+r.hex())
        return r
    a,b=read(),read()
    if a[:3]+a[4:]!=b[:3]+b[4:]: raise RuntimeError('Repeated reads disagree; no snapshot saved')
    with open(path,'x') as f: json.dump({'report':a.hex(),'repeat':b.hex()},f,indent=2)
    print('Saved',path,'mode',a[53], 'polling:', {1:125,2:250,3:500,4:1000}.get(a[10], 'unknown'), 'Hz; raw:', hex(a[10]))

def diff(paths):
    reports=[bytes.fromhex(json.loads(Path(p).read_text())['report']) for p in paths]
    if any(len(r)!=131 for r in reports): raise ValueError('Invalid snapshot length')
    print('offset decimal/hex | '+' | '.join(map(str,paths)))
    for p,r in zip(paths,reports):
        print(f'{p}: polling byte 0x{r[10]:02X} ({ {1:125,2:250,3:500,4:1000}.get(r[10], "unknown")} Hz), mode {r[53]}')
    changes = 0
    for i,vals in enumerate(zip(*reports)):
        if len(set(vals))>1:
            changes += 1
            print(f'{i:3} / {i:02X} | '+' | '.join(f'{v:02X}' for v in vals)+(' (header)' if i<4 else ''))

    print(f'{changes} differing offsets.' if changes else 'No differences: all 131 bytes identical.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__); s=p.add_subparsers(dest='cmd',required=True)
    a=s.add_parser('snapshot'); a.add_argument('path'); a=s.add_parser('diff'); a.add_argument('paths',nargs='+'); args=p.parse_args()
    if args.cmd=='snapshot': snapshot(args.path)
    else: diff(args.paths)

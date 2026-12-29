"""Read existing version query; no persistent writes. Close other mouse software first."""
import time

def identify():
 import hid
 paths=[d['path'] for d in hid.enumerate(0x3299,0x4e52) if d['usage_page']==0xff00 and b'mi_01' in d['path'].lower() and b'col05' in d['path'].lower()]
 if len(paths)!=1:raise RuntimeError('Expected exactly one LIX+ COL05')
 h=hid.device();h.open_path(paths[0])
 try:
  if h.send_feature_report(bytes((5,1,0,0,0,0)))!=6:raise RuntimeError('Version query failed')
  time.sleep(.15);r=bytes(h.get_feature_report(5,6))
  if len(r)!=6 or r[:2]!=bytes((5,1)):raise RuntimeError('Unexpected version response '+r.hex())
  return r[2:]
 finally:h.close()
if __name__=='__main__':
 v=identify();print('Version:',v.decode('ascii',errors='replace'));print('V3 marker:',v==b'DR03')

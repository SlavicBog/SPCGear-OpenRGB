"""Experimental polling override audit; generates a local candidate, never flashes."""
import argparse, hashlib
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('v3_application',type=Path)
p.add_argument('output_directory',type=Path)
p.add_argument('--experimental',required=True,action='store_true')
a=p.parse_args()
v=a.v3_application.read_bytes()
if len(v)!=61440 or hashlib.sha256(v).hexdigest()!='00e92eb5105a7f24be701093f9c9f64df44bf3530d493178be17ef2b9e988f42':
    p.error('Only original matched V3 application accepted; no output')
out=bytearray(v)
out[0x5ea3:0x5ea5]=bytes.fromhex('80 11')
assert [i for i,(x,y) in enumerate(zip(v,out)) if x!=y]==[0x5ea3,0x5ea4]
a.output_directory.mkdir(exist_ok=False)
(a.output_directory/'v4_candidate_app.bin').write_bytes(out)
(a.output_directory/'v3_rollback_app.bin').write_bytes(v)
print('UNTESTED candidate, not recommended for flashing:',hashlib.sha256(out).hexdigest())

"""Private-dump offline checks: python test_patch.py STOCK_FULL V2_FULL V3_APP"""
from pathlib import Path
import sys
import random
from patch_dr03 import patch, APP_SIZE, normalized, HASHES
from lix_v3_emulator import run
from frame_plan import plan

stock, v2, expected = (Path(p).read_bytes() for p in sys.argv[1:])
rom, kind = patch(v2)
assert kind == 'v2' and rom[:APP_SIZE] == expected
assert patch(stock)[1] == 'stock'
assert normalized(patch(stock)[0]) == HASHES['v3']
for off in (0x8400, 0x8500, 0x85ff):
    changed = bytearray(stock)
    changed[off] ^= 0xff
    assert patch(changed)[0][off] == changed[off]
for bad in (stock[:-1], rom, bytes(65536), bytes([stock[0]^1])+stock[1:]):
    try:
        patch(bad)
    except ValueError:
        pass
    else:
        raise AssertionError('Unsupported input accepted')
print('Exact matched V3 application reproduced; stock route, settings and rejection checks passed')
rng=random.Random(818); count=0
for bank in range(4):
 for index in range(256):
  for mode in (2,6):
   a=rng.randrange(256); state=(a,(bank<<3)|(a.bit_count()&1),rng.randrange(65536),tuple(rng.randrange(256) for _ in range(8)),0x98)
   rgb=(11,22,33);pc,s,w,peak=run(rom,state,[5,0xd1,*rgb,index],mode,{0x3315,0x3469});assert pc==0x3469 and s==state and peak-state[-1]==8
   assert w==({0x405+4*index+j:c for j,c in enumerate(rgb)} if index<8 and mode==2 else {});count+=1
   pc,s,w,peak=run(rom,state,[5,0xd0,*rgb,1],mode,{0x3315,0x3469});assert pc==0x3469 and s==state
   assert w==({0x405+4*i+j:c for i in range(8) for j,c in enumerate(rgb)} if mode==2 else {});count+=1
   for report in ([5,0x11,0,0,0,0],[5,0x75,0,0,0,0],[4,0xd1,0,0,0,0]):
    assert run(rom,state,report,mode,{0x3315,0x3469})[:3]==run(stock,state,report,mode,{0x3315,0x3469})[:3];count+=1
print('Instruction cases passed:',count)
for _ in range(5000):
 palette=[tuple(rng.randrange(256) for _ in range(3)) for _ in range(4)];old=tuple(rng.choice(palette) for _ in range(8));new=tuple(rng.choice(palette) for _ in range(8));current=list(old)
 packets=plan(old,new);assert len(packets)<=sum(a!=b for a,b in zip(old,new))
 for p in packets:
  if p[1]==0xd0:current=[tuple(p[2:5])]*8
  else:current[p[5]]=tuple(p[2:5])
 assert tuple(current)==new
print('Frame planner cases passed: 5000')

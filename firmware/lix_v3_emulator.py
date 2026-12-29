"""Limited 8051 instruction emulator for the V818 hook; no hardware access."""
from pathlib import Path
import random, sys, hashlib

def run(rom, state, report, mode, stops):
 a,p,d,r,sp=state; r=list(r); x={0x47a:5,0x47b:0,0x43a:mode}; x.update({0x500+i:v for i,v in enumerate(report)}); stack={}; pc=0x3312; peak=sp; writes={}
 def get(n): return {0xe0:a,0xd0:p,0x82:d&255,0x83:d>>8}[n]
 def push(v):
  nonlocal sp,peak
  sp+=1; assert sp<=255; stack[sp]=v; peak=max(peak,sp)
 def pop():
  nonlocal sp
  v=stack.pop(sp); sp-=1; return v
 for _ in range(2000):
  if pc in stops: return pc,(a,p,d,tuple(r),sp),writes,peak
  op=rom[pc]; pc+=1
  def byte():
   nonlocal pc
   v=rom[pc]; pc+=1; return v
  def setd(n,v):
   nonlocal a,p,d
   if n==0xe0:a=v
   elif n==0xd0:p=v
   elif n==0x82:d=(d&0xff00)|v
   elif n==0x83:d=(d&255)|(v<<8)
   else:raise ValueError(n)
  if op in (2,0x12):
   dest=byte()*256+byte()
   if op==0x12:push(pc&255);push(pc>>8)
   pc=dest
  elif op==0x22: hi=pop();pc=hi*256+pop()
  elif op==0x90:d=byte()*256+byte()
  elif op==0xe0:a=x.get(d,0)
  elif op==0xf0:x[d]=a;writes[d]=a
  elif op==0xa3:d=(d+1)&65535
  elif op==0xc0:push(get(byte()))
  elif op==0xd0:setd(byte(),pop())
  elif op==0xf5:setd(byte(),a)
  elif 0x88<=op<=0x8f:setd(byte(),r[op-0x88])
  elif 0xe8<=op<=0xef:a=r[op-0xe8]
  elif 0xf8<=op<=0xff:r[op-0xf8]=a
  elif 8<=op<=15:r[op-8]=(r[op-8]+1)&255
  elif op==0xe4:a=0
  elif op==0x54:a &= byte()
  elif op==0x75:
   n=byte();setd(n,byte())
  elif op==0x70:
   rel=byte()
   if a:pc+=rel if rel<128 else rel-256
  elif op==0xb4:
   v=byte();rel=byte();p=(p&127)|(128 if a<v else 0)
   if a!=v:pc+=rel if rel<128 else rel-256
  elif op in (0x25,0x24,0x34):
   v=get(byte()) if op==0x25 else byte(); s=a+v+((p>>7) if op==0x34 else 0); p=(p&~0xc4)|(128 if s>255 else 0)|(64 if (a&15)+(v&15)+((p>>7) if op==0x34 else 0)>15 else 0)|(4 if (~(a^v)&(a^s)&128) else 0);a=s&255
  else:raise ValueError(hex(pc-1),hex(op))
  p=(p&254)|(a.bit_count()&1)
 raise RuntimeError('instruction limit')


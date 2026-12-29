"""Experimental indexed RGB extension; build from known V2 full dump or supplied fresh stock dump."""
import lix_direct_patch_v2 as v

def payload():
 c=bytearray(v.code); base=v.BASE
 c[39]=len(c)-40
 # A holds command, DPTR points at command byte. Unknown commands resume stock.
 c.extend(bytes.fromhex('b4 d1 00'))
 c[-1]=(v.labels['normal']-len(c))&255
 c.extend(bytes.fromhex('a3 e0 ff a3 e0 fd a3 e0 fb a3 e0 fe 54 f8 70 00'))
 invalid=len(c)-1
 c.extend(bytes.fromhex('90 04 3a e0 b4 02 00')); wrong=len(c)-1
 # DPTR = 0405 + 4*index; index <=7, no overflow.
 c.extend(bytes.fromhex('ee 25 e0 25 e0 24 05 f5 82 75 83 04 ef f0 a3 ed f0 a3 eb f0'))
 end=len(c); c.extend(bytes((2,(base+v.labels['done'])>>8,(base+v.labels['done'])&255)))
 for pos in (invalid,wrong): c[pos]=end-pos-1
 return bytes(c)


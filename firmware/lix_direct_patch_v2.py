"""Offline experimental V818 patch. NOT validated for flashing."""
EXPECTED='d98e627d9882cc5a7cfde0e9e441ee90661bbdfcbea0e83ba434f0502686005b'
HOOK=0x3312; BASE=0x7000
code=bytearray(); labels={}; fix=[]
def emit(s): code.extend(bytes.fromhex(s))
def label(n): labels[n]=len(code)
def branch(s,n):
    emit(s); fix.append((len(code),n)); code.append(0)
# Save ACC, PSW, DPTR; save working registers through ACC (bank independent).
emit('c0 e0 c0 d0 c0 82 c0 83')
for r in (3,5,6,7): emit(f'{0xe8+r:02x} c0 e0')
# Original dispatcher already checks six-byte transfer length.
emit('90 04 7a e0 fe a3 e0 f5 82 8e 83 e0')
branch('b4 05','normal')
emit('a3 e0'); branch('b4 d0','normal')
emit('a3 e0 ff a3 e0 fd a3 e0 fb a3 e0')
branch('b4 01','done')
emit('90 04 3a e0'); branch('b4 02','done')
emit('12 67 ee')
def restore():
    for r in (7,6,5,3): emit(f'd0 e0 {0xf8+r:02x}')
    emit('d0 83 d0 82 d0 d0 d0 e0')
label('done'); restore(); emit('02 34 69')
label('normal'); restore(); emit('90 04 7a 02 33 15')
for pos,n in fix:
    delta=labels[n]-pos-1
    assert -128<=delta<=127
    code[pos]=delta&255


"""Host-side packet planner; no USB access. Cache only after successful sends."""
def plan(previous, target):
    target=tuple(tuple(c) for c in target)
    if len(target)!=8 or any(len(c)!=3 or any(not isinstance(v,int) or not 0<=v<=255 for v in c) for c in target):raise ValueError('Expected eight RGB triples')
    if previous==target:return []
    direct=[bytes((5,0xd1,*c,i)) for i,c in enumerate(target) if previous is None or previous[i]!=c]
    # Uniform fill followed by exceptions can be cheaper than indexed writes.
    for base in dict.fromkeys(target):
        candidate=[bytes((5,0xd0,*base,1))]+[bytes((5,0xd1,*c,i)) for i,c in enumerate(target) if c!=base]
        if len(candidate)<len(direct):direct=candidate
    return direct

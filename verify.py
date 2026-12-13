"""Independent exhaustive verifier. Bit i represents wire i, 0 is the minimum."""
import sys
from pathlib import Path
import re
def readnet(s):
    return [tuple(map(int, m)) for m in re.findall(r'\(\s*(\d+)\s*,\s*(\d+)\s*\)',s)]
def step(x,a,b):
    return x ^ ((1<<a)|(1<<b)) if (x>>a)&1 and not (x>>b)&1 else x
def sort(x,net):
    for a,b in net: x=step(x,a,b)
    return x
def target(x,n):
    return (1<<n)-(1<<(n-x.bit_count()))
def check(n,net):
    if not net or not all(0<=a<b<n for a,b in net):
        raise ValueError('require a nonempty list with 0 <= a < b < n')
    depth=[0]*n
    for a,b in net:depth[a]=depth[b]=max(depth[a],depth[b])+1
    errors=[]
    for x in range(1<<n):
        y=sort(x,net)
        if y!=target(x,n):errors.append((x,y))
    print(f'n={n} size={len(net)} depth={max(depth)} checked={1<<n} errors={len(errors)}')
    for x,y in errors[:8]:
        show=lambda v:format(v,f'0{n}b')[::-1]
        print(show(x),'->',show(y),'expected',show(target(x,n)), 'mask',x)
    return errors


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("Usage: python3 verify.py n network.txt")
    sys.exit(bool(check(int(sys.argv[1]), readnet(Path(sys.argv[2]).read_text()))))

"""Enumerate all minimum 8-input circuits with a distinguished ordered input pair."""
from ast import literal_eval
from collections import Counter
from itertools import product,permutations
import sys
def name(events,n=8):
    depth=[0]*n;key=[]
    for i,j in events:
        d=depth[i]=depth[j]=max(depth[i],depth[j])+1
        key.append((d,i,j))
    return tuple((a,b) for t,a,b in sorted(key))
def relabel(w,perm):
    p=list(perm)
    t=[]
    for x,y in w:
        if p[x]>p[y]:p[x],p[y]=p[y],p[x]
        t.append((p[x],p[y]))
    return name(t)
def verify(w):
    a=[sum(1<<i for i in range(256)if i>>j&1)for j in range(8)]
    for i,j in w:a[i],a[j]=a[i]&a[j],a[i]|a[j]
    assert all(not(a[j]&~a[j+1])for j in range(7))
    return w
def variants(w):
    assert w[:4]==[(0,1),(2,3),(4,5),(6,7)]
    for x,y in product(range(4),repeat=2):
        # Assigned outer inputs at 0 and 1 are companions of the
        # first/second distinguished input if these are on distinct pairs.
        p=[-1]*8;p[2*x]=6;p[2*y+int(y==x)]=7
        h=0
        if x!=y:p[2*x+1]=0;p[2*y+1]=1;h=2
        rem=[i for i in range(4)if i!=x and i!=y]
        out=[]
        for t in permutations(rem):
            for i,j in enumerate(t):
                p[2*j]=h+2*i;p[2*j+1]=h+2*i+1
            out.append(relabel(w,p))
        yield min(out)
pair=6,7
def features(v):
    r=v.count(pair)
    a=len([1 for i,j in v if i<6 and j>=6])
    return (r, v[0]!=pair and next(e for e in v if e[1]>=6)==pair,19-r-a,a)
def allarms(src):
    return sorted({verify(t)for line in src for t in variants(literal_eval(line))})
if __name__=='__main__':
    arms=allarms(sys.stdin)
    print(len(arms),Counter(map(features,arms)),file=sys.stderr)
    for a in arms:print(a)

"""Check a lower-bound proof using only previously certified inequalities.

Each record is an integer bound followed by the sorted list of distinct masks.
No claim is accepted on the strength of a digest or a search program exit code.
"""
import gzip
from functools import lru_cache
from itertools import combinations
from pathlib import Path
import sys
from verify import readnet, sort

MASK=(1<<64)-1
def mix(w):
    x=(0x9e3779b97f4a7c15*(w+1))&MASK
    return ((x^(x>>31))*0x94d049bb133111eb)&MASK
HASH=[mix(i) for i in range(15)]
BITS=[tuple(i for i in range(x.bit_length()) if x>>i&1) for x in range(16384)]

def normalize(X):
    # This only permutes the wires and possibly complements all bits.
    n=max(X).bit_length()
    full=(1<<n)-1
    balance=sum((w*2<n)-(w*2>n) for w in map(int.bit_count,X))
    if balance<0 or (balance==0 and 2*sum(map(int.bit_count,X))>n*len(X)):
        X=[full^x for x in X]
    degrees=[0]*n
    sig=[0]*n
    for x in X:
        h=HASH[x.bit_count()]
        for j in BITS[x]:
            degrees[j]+=1
            sig[j]+=h
    order=sorted(range(n),key=lambda j:(degrees[j],sig[j]&MASK))
    perm=[0]*n
    for j,a in enumerate(order):
        perm[a]=1<<j
    return tuple(sorted(sum(perm[i] for i in BITS[x]) for x in X))

def rank(X):
    first={}
    basis={}
    for x in X:
        d=x^first.setdefault(x.bit_count(),x)
        while d:
            i=d.bit_length()
            if i not in basis:
                basis[i]=d
                break
            d^=basis[i]
    return len(basis)

def tree_possible(leaves,lower,budget,allowed):
    # Test binary trees by their height budgets. Unary steps may be
    # suppressed except that one extra step is necessary for a forbidden
    # sibling pair. Children here are sets, not positions in a given tree.
    @lru_cache(None)
    def fit(group,height):
        if any(lower[i]>height for i in group):return False
        if len(group)==1:return True
        if len(group)==2:
            a,b=group
            if max(lower[a],lower[b])>=height:return False
            return allowed(a,b) or min(lower[a],lower[b])+2<=height
        others=group[1:]
        for m in range(1,1<<len(others)):
            a=tuple(i for j,i in enumerate(others) if m>>j&1)
            b=tuple(i for i in group if i not in a)
            if fit(a,height-1) and fit(b,height-1):return True
        return False
    return not leaves or fit(tuple(leaves),budget)

def certify(X,b,known):
    if b<=rank(X):return 'rank'
    n=X[-1].bit_length()
    full=X[-1]
    def lookup(rows):
        return known.get(normalize(rows),0)
    columns=[0]*n
    for k,x in enumerate(X):
        for i in BITS[x]:
            columns[i]|=1<<k
    pairs=[(i,j) for i,j in combinations(range(n),2)
           if columns[i]&~columns[j] and columns[j]&~columns[i]]
    if not pairs:raise ValueError('chain needs no gates')
    if b==1:return 'incomparable'
    for d in range(1,n):
        if all(not (x&((1<<d)-1)) or x>>d==full>>d for x in X):
            lo={x&((1<<d)-1) for x in X}
            hi={x>>d for x in X}
            if lookup(lo)+lookup(hi)>=b:return 'split'
    budget=b-1
    trees=[]
    for val in (0,1):
        levels={}
        for j in range(n):
            if ((0 if val else full)^(1<<j)) not in X:continue
            rows={(x&((1<<j)-1))|((x>>(j+1))<<j)
                  for x in X if (x>>j)&1==val}
            rows.update((0,full>>1))
            levels[j]=lookup(rows)
        weights=[0 if j not in levels else 1<<levels[j] for j in range(n)]
        total=sum(weights)
        if total>1<<budget:return 'Kraft'
        trees.append((levels,weights,total))
    @lru_cache(None)
    def allowed(i,j):
        if (i,j) not in pairs:return False
        for _,weights,total in trees:
            # Account for the merged path, including a unary step.
            rest=total-weights[i]-weights[j]
            if rest+2*max(weights[i],weights[j])>1<<budget:return False
        mask=(1<<i)|(1<<j)
        child={x^mask if x&mask==1<<i else x for x in X}
        return lookup(child)<budget
    for levels,_,_ in trees:
        if not tree_possible(list(levels),levels,budget,allowed):return 'tree'
    if all(not allowed(i,j) for i,j in pairs):return 'branch'
    raise ValueError(f'insufficient evidence for {b} on {X}')

def check(path,net,n,q,need):
    if not 0<=q<=len(net) or not 2<=n<=14:raise ValueError('invalid prefix')
    known={}
    counts={}
    opener=gzip.open if str(path).endswith('.gz') else open
    with opener(path,'rt') as f:
        for line,record in enumerate(f,1):
            b,*rows=map(int,record.split())
            X=tuple(rows)
            if (not X or X[0]!=0 or X[-1]<1 or X[-1]>=1<<n or X[-1]&(X[-1]+1)
                or tuple(sorted(set(X)))!=X or b<0 or b>63):
                raise ValueError(f'invalid claim at line {line}')
            reason=certify(X,b,known)
            counts[reason]=counts.get(reason,0)+1
            known[X]=b
    root=normalize({sort(x,net[:q]) for x in range(1<<n)})
    got=known.get(root,0)
    if got<need:raise ValueError(f'only certified {got}, expected {need}')
    print(f'{path}  {len(known)} states, {q} + at least {got} = at least {q+got}',counts,flush=True)

if __name__=='__main__':
    path,seed,n,q,need=sys.argv[1:]
    check(path,readnet(Path(seed).read_text()),int(n),int(q),int(need))

"""Filter tight transitions by forward and backward reachability of single types."""
from check import FOLDER, rules, fixed, require

def label(x):
    return ''.join(map(str, x))

def trim(seed, edges):
    seen = set(seed)
    while True:
        before = len(seen)
        for x, y, u, v in edges:
            if x in seen and y in seen:
                seen.update((u, v))
        if len(seen) == before:
            return seen

def main():
    with (FOLDER/'7.txt').open(encoding='ascii') as stream:
        n, fee, total, count, size = map(int, next(stream).split())
        phi = {tuple(w): z for *w, z in [list(map(int, line.split())) for line in stream]}
    require((n, total) == (7, 15*fee), 'not the seven-input equality case')
    tight = [(a,b,u,v) for a,b,u,v in rules(n,phi) if phi[u]+phi[v]-phi[a]-phi[b]==fee]
    forward = trim([(1,1,1,1)], tight)
    backward = trim([fixed(n,i) for i in range(1,n+1)], [(u,v,x,y) for x,y,u,v in tight])
    possible = forward & backward
    good = [e for e in tight if set(e)<=possible]
    print('tight', len(tight), 'individually reachable', len(good))
    def dual(t):
        a,b,p,q=t
        return b,a,q,p
    for x,y,u,v in good:
        a,b=sorted((dual(x),dual(y)))
        require((a,b,dual(v),dual(u)) in good, 'missing reflection')
        print(label(x),label(y),'->',label(u),label(v))

if __name__=='__main__':
    main()

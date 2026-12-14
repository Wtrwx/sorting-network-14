"""Check the packing potentials with exact integers and no external packages."""
from collections import Counter, defaultdict
from fractions import Fraction
from itertools import combinations, combinations_with_replacement
from pathlib import Path
import sys

FOLDER = Path(__file__).parent / 'tables'


def require(test, msg):
    if not test:
        raise ValueError(msg)


def fixed(n, rank):
    b = n + 1 - rank
    return rank, b, n // rank, n // b


def types(n):
    for a in range(1, n + 1):
        for b in range(1, n + 2 - a):
            if a + b == n + 1:
                yield fixed(n, a)
            else:
                for p in range(1, 1 + min(b, n // a)):
                    for q in range(1, 1 + min(a, n // b)):
                        yield a, b, p, q


def certificates(n, a, p, c, u):
    """Maps the size of an intersection certificate to guaranteed packing
    sizes for union and intersection, respectively."""
    options = []
    for r in range(max(a, c), 1 + min(a + c, n)):
        # Two wires cannot both be true on a singleton.
        if a == c == 1 and r == 1:
            continue
        if r == a + c:
            if a*p + c*u > n:
                continue
            small = p + u if a == c else p if a < c else u
            large = min(p, u)
        else:
            small = max(p, u) if a == c else p if a < c else u
            large = 1
        options.append((r, small, large))
    return options


def rules(n, vocabulary):
    movable = sorted(s for s in vocabulary if s[0] + s[1] <= n)
    for x, y in combinations_with_replacement(movable, 2):
        a, b, p, q = x
        c, d, u, v = y
        if max(a + d, b + c) > n:
            continue
        e, h = min(a, c), min(b, d)
        for r, pu, pi in certificates(n, a, p, c, u):
            for s, qi, qu in certificates(n, b, q, d, v):
                if max(e+s, r+h, r+s-1) > n+1:
                    continue
                low, high = (e, s, pu, qu), (r, h, pi, qi)
                if pu > s or qi > r:
                    continue
                if e+s == n+1:
                    low = fixed(n, e)
                if r+h == n+1:
                    high = fixed(n, r)
                if (x, y) == (low, high) or (x, y) == (high, low):
                    continue
                require(low in vocabulary and high in vocabulary, 'unknown result')
                yield x, y, low, high


def equality_case(n, tight, total_steps):
    frontier = {((1, 1, 1, 1),) * n}
    finish = tuple(fixed(n, rank) for rank in range(1, n+1))
    sizes = []
    for t in range(total_steps):
        sizes.append(len(frontier))
        nxt = set()
        for state in frontier:
            for x, y in set(combinations(state, 2)):
                if (x, y) not in tight:
                    continue
                others = list(state)
                others.remove(x)
                others.remove(y)
                for low, high in tight[x, y]:
                    nxt.add(tuple(sorted(others + [low, high])))
        frontier = nxt
    return finish not in frontier, sizes


def verify(n):
    vocab = set(types(n))
    with (FOLDER / f'{n}.txt').open(encoding='ascii') as f:
        m, fee, amount, count, transitions = map(int, next(f).split())
        require((m, count) == (n, len(vocab)) and fee > 0, 'bad header')
        phi = {}
        for line in f:
            a, b, p, q, w = map(int, line.split())
            key = a, b, p, q
            require(key in vocab and key not in phi, 'bad key')
            phi[key] = w
    require(phi.keys() == vocab, 'incomplete potential')
    value = sum(phi[fixed(n, i)] for i in range(1, n+1)) - n*phi[1,1,1,1]
    require(value == amount, 'endpoint mismatch')
    tight = defaultdict(list)
    checked = 0
    for x, y, low, high in rules(n, vocab):
        cost = phi[low] + phi[high] - phi[x] - phi[y]
        require(cost <= fee, (x, y, low, high, cost))
        checked += 1
        if cost == fee:
            tight[x, y].append((low, high))
    require(checked == transitions, 'transition count mismatch')
    bound = (value + fee - 1) // fee
    if n == 7:
        require(value == bound * fee, 'nonintegral value')
        excluded, states = equality_case(n, tight, bound)
        require(excluded, 'reachable final state')
        print('  equality state counts', *states, 'total', sum(states))
        bound += 1
    print(n, 'types', count, 'rules', checked, 'tight', sum(map(len, tight.values())),
          'value', Fraction(value, fee), 'bound', bound, flush=True)
    return bound


if __name__ == '__main__':
    for width in map(int, sys.argv[1:] or range(3, 15)):
        verify(width)

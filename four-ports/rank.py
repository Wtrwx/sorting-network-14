"""Sharp examples for the overlap lower bound, on at most six wires.

For k marked high wires and m free wires, the k-th largest wire is
required to offer a mark at d ports on the reference input. The all-one
input must lose a mark at each of these ports and finish sorted.
"""
from functools import cache
from itertools import combinations

COLUMNS = [sum(1 << x for x in range(64) if x >> i & 1) for i in range(6)]
PAIRS = list(combinations(range(6), 2))


def gate(x, i, j):
    return x ^ (1 << i | 1 << j) if x >> i & 1 and not x >> j & 1 else x


@cache
def ordinary_cost(s):
    """Minimum ordinary cost up to a fixed output permutation."""
    best = 100
    for i, j in PAIRS:
        u = s & COLUMNS[i] & ~COLUMNS[j]
        if u and s & COLUMNS[j] & ~COLUMNS[i]:
            diff = (1 << j) - (1 << i)
            best = min(best, 1 + ordinary_cost((s ^ u) | (u << diff)))
    return best if best < 100 else 0


def is_sorted(x, n):
    return x == (1 << n) - (1 << (n - x.bit_count()))


def solve(n, k, d):
    m = n - k
    ref = (1 << n) - (1 << m)
    start = [ref | z for z in range(1 << m)] + [0, 1 << (n - 1)]
    s = sum(1 << x for x in set(start))
    minimum = ordinary_cost(s)
    # Explicit small sorting networks on the m free wires.
    adj = {1: [], 2: [(0, 1)], 3: [(0, 1), (1, 2), (0, 1)],
           4: [(0, 1), (2, 3), (0, 2), (1, 3), (1, 2)]}
    program = adj[m]
    assert len(program) == minimum
    special = (1 << n) - 1
    for x in start:
        for i, j in program:
            x = gate(x, i, j)
        assert is_sorted(x, n)
        for t in range(d):
            if x == ref:
                assert x >> m & 1
            x = gate(x, t, m)
            assert is_sorted(x, n)
    for t in range(d):
        assert special >> m & 1 and ref >> m & 1
        special = gate(special ^ (1 << m), t, m)
    assert special.bit_count() == n - d and is_sorted(special, n)
    charge = d + min(k, n - d) - k
    assert minimum + charge == len(program) + d
    print(n, k, d, minimum, charge, minimum + charge)


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Enable assertions")
    print("n k d ordinary extra exact")
    for n in range(3, 7):
        for k in range(2, n):
            for d in range(1, n - k + 1):
                solve(n, k, d)

"""Independent certificate check using explicit wire edits, no reverse propagation."""

from pathlib import Path
from functools import cache
from collections import Counter
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from verify import readnet, step, sort, target, check


def strength(v, n):
    # A mask marks the low inputs, so the Boolean comparator sends a marked
    # bit to the left. For each output of a gate simulate removing one mark.
    m = 1 << n
    on = [0] * (n + len(v) * 2)
    bad = on.copy()
    for x in range(1, m):
        y = x
        point = [(x, i, 0) for i in range(n)]
        for t, (i, j) in enumerate(v, 1):
            y = step(y, j, i)
            point.extend(((y, i, t), (y, j, t)))
        assert y == (1 << x.bit_count()) - 1
        for p, (u, i, t) in enumerate(point):
            if (u >> i) & 1:
                on[p] |= 1 << x
                h = u ^ (1 << i)
                for a, b in v[t:]:
                    h = step(h, b, a)
                if h != y >> 1:
                    bad[p] |= 1 << x

    @cache
    def label(x):
        if not x:
            return 0
        subs = [0]
        u = x
        while u:
            subs.append(u)
            u = (u - 1) & x
        cube = sum(1 << b for b in subs)
        return min(
            1 + max(label(a) for a in subs if not (c >> a & 1))
            for c, f in zip(on, bad)
            if c >> x & 1 and not (f & cube)
        )

    return label(m - 1)


def audit():
    base = Path(__file__).parent
    hist = Counter()
    s = 0
    for l in (base / "cores7.txt").read_text().splitlines():
        n, v = l.split(maxsplit=1)
        w = readnet(v)
        r = strength(w, 7)
        assert r >= 6
        hist[len(w), r] += 1
        s += int(n)
    print("minor representatives", hist, "total", s)
    assert sum(hist.values()) == 226 and s == 125774

    assert hist == {(16, 6): 42, (17, 6): 184}
    a = [(0, 1), (0, 2), (1, 2)]
    b = [(0, 1), (1, 2), (0, 1)]
    assert (strength(a, 3), strength(b, 3)) == (3, 2)
    assert not check(4, [(0, 1), (0, 2), (0, 3)] + [(i+1, j+1) for i, j in a])
    assert not check(4, [(0, 3), (1, 2), (0, 1), (2, 3), (1, 2)])
    print("Three-wire example verified. First-contact bounds are 3 and 2.")


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Run without -O")
    audit()

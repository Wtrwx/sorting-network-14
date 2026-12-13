"""Canonical DAG via reverse topological elimination. Successor input ports are unordered."""

import sys
from pathlib import Path
from collections import Counter
from functools import lru_cache

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from verify import readnet


def canonical(v, n):
    l = list(range(n))
    node = []
    for i, (a, b) in enumerate(reversed(v)):
        node.append((l[a], l[b]))
        l[a] = l[b] = n + i

    def rec(rem, r):
        if not rem:
            return ()
        best = (100, 100)
        opts = []
        for i in rem:
            a, b = node[i]
            if r[a] == -1 or r[b] == -1:
                continue
            u = r[a], r[b]
            if u < best:
                best = u
                opts = []
            if u == best:
                opts.append(i)
        nxt = n + len(node) - len(rem)
        out = []
        for i in opts:
            r[n + i] = nxt
            out.append(rec(rem - {i}, r))
            r[n + i] = -1
        return (best,) + min(out)

    return rec(set(range(len(node))), list(range(n)) + [-1] * len(node))


def reduce(path):
    bins = Counter()
    rep = {}
    for l in open(path):
        freq, word = l.split(maxsplit=1)
        v = readnet(word)
        key = canonical(v, 7)
        bins[key] += int(freq)
        rep[key] = min(rep.get(key, word), word)
    print(len(bins), sum(bins.values()), Counter(map(len, bins)), file=sys.stderr)
    for k, c in bins.most_common():
        print(c, rep[k].strip())


if __name__ == "__main__":
    reduce(sys.argv[1])

"""Check first port times on the output of make ports.

This check uses no prices, simulated opponent schedules or pair permutations.
Each integer column stores all 128 possible subsets of seven input labels.
"""
from collections import Counter
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1] / "build" / "ports"
CASES = "13 15 23 26 33 35 45 46 53 55 63 66 73 75".split()
TREE = [(0, 1), (2, 3), (4, 5), (0, 2), (4, 6), (0, 4)]
PAIR = re.compile(r"\((\d+),(-?\d+)\)")
LABELS = range(7)
COLUMNS = [sum(1 << a for a in range(128) if a >> i & 1) for i in LABELS]
LARGE = sum(1 << a for a in range(128) if 3 <= a.bit_count() <= 6)
ALL = (1 << 7) - 1


def programs(kind):
    for suffix in CASES:
        with (ROOT / f"{kind}_{suffix}").open() as source:
            for line in source:
                pairs = PAIR.findall(line)
                assert line.strip() == "[" + ",".join(f"({i},{j})" for i, j in pairs) + "]"
                gates = [(int(i), int(j)) for i, j in pairs]
                if kind == "pure":
                    gates = TREE + [(i + 1, j + 1 if j >= 0 else -1) for i, j in gates]
                assert len(gates) == 23 and sum(j == -1 for _, j in gates) == 3
                assert all(0 <= i < 7 and (j == -1 or i < j < 7) for i, j in gates)
                yield gates


def failure_rows(columns):
    result = 0
    for a, b in zip(columns, columns[1:]):
        result |= a & ~b
    return result


def profile(gates):
    cols = COLUMNS.copy()
    times = [0] * 7
    allowed = []
    for index, (i, j) in enumerate(gates):
        if j >= 0:
            cols[i], cols[j] = cols[i] & cols[j], cols[i] | cols[j]
            continue

        t = len(allowed) + 1
        for k in LABELS:
            if not times[k] and (cols[i] >> (1 << k)) & 1:
                times[k] = t

        # With at least three marks this port must be live, by saturation.
        assert cols[i] & LARGE == LARGE
        after = cols.copy()
        after[i] = 0
        for u, v in gates[index + 1:]:
            if v >= 0:
                after[u], after[v] = after[u] & after[v], after[u] | after[v]
        bad = LARGE & failure_rows(after)
        # A label can be the forbidden partner iff it belongs to every bad row.
        allowed.append(sum(1 << k for k in LABELS if not bad & ~COLUMNS[k]))

    assert failure_rows(cols) == 0
    if 0 in times:
        return ("missing", ())
    if allowed[0] | allowed[1] | allowed[2] != ALL:
        return ("uncovered", ())
    assert allowed.count(0) == 2 and ALL in allowed, (allowed, times)
    assert len(set(times)) >= 2, (allowed, times)
    return (str(allowed.index(ALL) + 1), tuple(sorted(set(times))))


def main():
    if not __debug__:
        raise RuntimeError("Run without -O to enable all checks")
    counts = Counter()
    for kind, expected in (("pure", 129254), ("extra", 297975)):
        group = Counter(profile(net) for net in programs(kind))
        assert group.total() == expected
        counts.update(group)
        print(kind, group.total())
    print("required_time offered_times count")
    for (required, offered), count in sorted(counts.items()):
        print(required, ",".join(map(str, offered)) or "-", count)
    retained = sum(n for (key, _), n in counts.items() if key.isdigit())
    print("total", counts.total(), "rejected", counts.total() - retained, "retained", retained)
    assert retained == 111884


if __name__ == "__main__":
    main()

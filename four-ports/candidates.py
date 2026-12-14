"""Exhaustive 14-wire bit-parallel replay of the logged candidates."""
from ast import literal_eval
from itertools import permutations
from pathlib import Path

LOGS = Path(__file__).resolve().parent / "logs"
TREE = [(0, 1), (2, 3), (4, 5), (0, 2), (4, 6), (0, 4)]
# Bit x in column j equals bit j in binary input x.
ALL = (1 << 16384) - 1
INPUTS = [ALL // ((1 << (1 << j)) + 1) << (1 << j) for j in range(14)]


def suffix(left, right):
    assert len(left) == 16 and len(right) == 19
    result = TREE + [(13 - j, 13 - i) for i, j in TREE]
    u, v = iter(left), iter(right)
    for _ in range(4):
        for a, b in u:
            if b < 0:
                break
            result.append((a + 1, b + 1))
        for c, d in v:
            if d < 0:
                break
            result.append((12 - d, 12 - c))
        assert b == d == -1
        result.append((a + 1, 12 - c))
    result.extend((a + 1, b + 1) for a, b in u)
    result.extend((12 - d, 12 - c) for c, d in v)
    assert len(result) == 43 and all(0 <= i < j < 14 for i, j in result)
    return result


def errors(edges):
    bits = INPUTS.copy()
    for i, j in edges:
        bits[i], bits[j] = bits[i] & bits[j], bits[i] | bits[j]
    bad = 0
    for i in range(13):
        bad |= bits[i] & ~bits[i + 1]
    return bad.bit_count()


def main():
    left = {}
    for line in (LOGS / "sample-left.txt").read_text().splitlines():
        row, program = line.split()
        left[int(row)] = literal_eval(program)
    best = {}
    trials = 0
    valid = 0
    for line in (LOGS / "joint.log").read_text().splitlines():
        if not line.startswith("tested "):
            continue
        words = line.split()
        number = int(words[1])
        tail = suffix(left[number], literal_eval(words[-1]))
        minimum = 16385
        for perm in permutations(range(7)):
            prefix = [(i, 13 - p) for i, p in enumerate(perm)]
            count = errors(prefix + tail)
            minimum = min(minimum, count)
            valid += count == 0
            trials += 1
        best[number] = min(best.get(number, 16385), minimum)
        assert best[number] == int(words[9])
        print("left", number, "depth", words[3], "min_errors", minimum)
    assert valid == 0 and trials == 17 * 5040
    assert min(best.values()) == errors(literal_eval((LOGS / "failed50.txt").read_text())) == 141
    print("total", trials, "binary_cases", trials * 16384, "valid", valid)


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Enable assertions")
    main()

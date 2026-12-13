"""Verify 13-input samples in parallel over truth table columns."""

from pathlib import Path
import gzip, sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from verify import readnet


def verify(path, k, num):
    init = [sum(1 << j for j in range(8192) if (j >> i) & 1) for i in range(13)]
    count = 0
    with gzip.open(path, "rt") as f:
        for line in f:
            v = readnet(line)
            assert len(v) == k
            y = init.copy()
            for i, j in v:
                assert 0 <= i < j < 13
                y[i], y[j] = y[i] & y[j], y[i] | y[j]
            assert all(a & ~b == 0 for a, b in zip(y, y[1:]))
            count += 1
    assert count == num
    print("size", k, "samples", count, "rows per sample", 8192, "errors", 0)


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Run without -O")
    base = Path(__file__).parent
    verify(base / "sample13.txt.gz", 45, 62887)
    verify(base / "sample46.txt.gz", 46, 42357)

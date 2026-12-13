"""Compare the published p009 with the local certificate and its 51-gate witness.

Pass prefix-optimality-335.zip as an argument. The archive is read as data only.
"""
from hashlib import sha256
import json
from pathlib import Path
import sys
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from check_proof import check as certify
from verify import check, readnet, sort

ARCHIVE_HASH = "385455e6e2f7743a70cdb3ff29248b600e3e36489de1935b6e4f06fbf5dbf826"


def main(archive):
    if not __debug__:
        raise RuntimeError("Run without -O to enable all checks")
    assert sha256(archive.read_bytes()).hexdigest() == ARCHIVE_HASH
    with ZipFile(archive) as z:
        scan = json.loads(z.read("prefix-scan.json"))
        open_cases = json.loads(z.read("remaining-classes.json"))
    case, = (p for p in scan["prefixes"] if p["id"] == "p009")
    entry, = (p for p in open_cases["unresolved"] if p["id"] == "p009")
    assert entry["covered_ids"] == ["p009"]
    assert entry["tail_budget"] == 24 and entry["prefix_gates"] == 26
    print("p009 listed as unresolved, covered_ids", entry["covered_ids"])

    prefix = [tuple(pair) for pair in case["prefix"]]
    net = readnet((ROOT / "seeds/14_51_10.txt").read_text())
    assert net[:26] == prefix and len(net) == 51
    support = {sort(x, prefix) for x in range(1 << 14)}
    assert len(support) == case["support_size"] == entry["states"] == 187
    print("exact ordered prefix match", len(prefix), "support", len(support))
    errors = check(14, net)
    assert not errors
    proof = ROOT / "proofs/prefix26.gz"
    print("certificate sha256", sha256(proof.read_bytes()).hexdigest())
    certify(proof, prefix, 14, 26, 25)


if __name__ == "__main__":
    main(Path(sys.argv[1]))

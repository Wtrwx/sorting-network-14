"""Rebuild all three independent checks, with no network or third-party modules."""
import argparse
import concurrent.futures
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
ROOTS_DIGEST = "ed2ad57bcdbb7c6758126bdbbc9455dd91eedbca71e7dd494786fb4c2ebcdb47"
LEFT_DIGEST = "2d09089099ca2173609b88aad28b70cc7f4cba60568778afa3eaa5ec4df05d54"


def run(folder, jobs):
    roots = HERE / "roots.txt"
    digest = hashlib.sha256(roots.read_bytes()).hexdigest()
    if digest != ROOTS_DIGEST:
        raise ValueError("Unexpected roots.txt hash " + digest)
    print("Root file verified", digest, flush=True)
    binaries = {}
    for stem in ["independent_left", "interfaces", "audit"]:
        out = folder / stem
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-O3",
                        str(HERE / (stem + ".cpp")), "-o", str(out)], check=True)
        binaries[stem] = str(out)
    records = folder / "records"
    with records.open("wb") as dst:
        subprocess.run([binaries["independent_left"]], stdout=dst, check=True)
    with records.open("rb") as src:
        digest = hashlib.sha256(src.read()).hexdigest()
    if digest != LEFT_DIGEST:
        raise ValueError("Unexpected left enumeration hash " + digest)
    print("Left enumeration verified", digest, flush=True)
    with records.open("rb") as src:
        subprocess.run([binaries["interfaces"], str(roots)], stdin=src, check=True)

    def check_part(index):
        with roots.open("rb") as src:
            result = subprocess.run([binaries["audit"], str(index), str(jobs)],
                                    stdin=src, stdout=subprocess.PIPE, check=True)
        lines = result.stdout.decode("ascii").splitlines()
        print("Partition", index, "checked", len(lines), "roots", flush=True)
        return lines

    checked = {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        for lines in pool.map(check_part, range(jobs)):
            for line in lines:
                number, verdict, nodes = line.split()
                key = int(number)
                if key in checked or verdict != "UNSAT" or int(nodes) < 1:
                    raise ValueError(line)
                checked[key] = int(nodes)
    if set(checked) != set(range(275)):
        raise ValueError("Incomplete partition")
    result = "".join(f"{i} UNSAT {checked[i]}\n" for i in sorted(checked))
    if result != (HERE / "logs" / "audit.log").read_text():
        raise ValueError("Recalculated counts differ from the reference audit")
    print("All 275 roots excluded in", sum(checked.values()), "states")
    print("Excluded 50-comparator sorters with 14 inputs, seven initial pairs, no unary contacts, "
          "extreme height <= 4, four crossings, 18 + 21 internal gates.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-j", "--jobs", type=int, default=1, choices=range(1, 17))
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="sort14-") as temp:
        run(Path(temp), args.jobs)

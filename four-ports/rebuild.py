"""Optional reconstruction of roots.txt from the discovery groups.

The independent verifier never imports this script or uses the hints.
"""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

src = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="sorting-discovery-") as temp:
    run = Path(temp)
    work = run / "build/r4"
    work.mkdir(parents=True)
    (run / "build/r3").mkdir()
    shutil.copyfile(src / "hints/tail", work / "tail.txt")
    for name in ("generate", "partition", "trace", "tail", "pack"):
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-O3",
                        str(src / (name + ".cpp")), "-o", str(work / ("bin-" + name))], check=True)

    def step(program, target, source=None, *args):
        with (work / target).open("wb") as out:
            with open(work / source if source else os.devnull, "rb") as data:
                subprocess.run([str(work / ("bin-" + program)), *args], cwd=run, stdin=data,
                               stdout=out, check=True)

    step("generate", "../r3/causal18")
    step("partition", "database", "../r3/causal18")
    step("trace", "sub", "database")
    step("tail", "exact", "database")
    step("trace", "exsub", "exact")
    step("pack", "reconstructed", None, *(str(src / "hints" / x) for x in
                                         ("twelve", "base", "s-traces")))
    if (work / "reconstructed").read_bytes() != (src / "roots.txt").read_bytes():
        raise ValueError("Root reconstruction differs. Verify the published roots independently.")
    print("Reconstructed all 275 roots byte for byte")

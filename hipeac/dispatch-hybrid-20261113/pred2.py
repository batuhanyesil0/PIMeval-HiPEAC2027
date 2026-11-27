#!/usr/bin/env python3
"""Deney 5b: dispatch predictor accuracy (stats runs) and timing (probe vs gshare), same binary."""
import csv, os, random, re, subprocess, sys, time, statistics as st
ROOT = os.path.expanduser("~/PIMeval-HIPEAC-deney5"); OUT = sys.argv[1]; REPS = int(sys.argv[2])
BENCHES = [
    ("hdc", "hdc.out", "-d 2048 -R 1024 -Q 1024"), ("gemm", "gemm.out", "-r 4096 -d 1024 -z 512"),
    ("kmeans", "km.out", "-p 4000000 -k 10 -d 4 -r 5"), ("knn", "knn.out", "-n 4000000 -m 100 -d 4 -k 5"),
    ("radix-sort", "radix-sort.out", "-n 4000000 -v f"), ("linear-regression", "lr.out", "-l 100000000"),
    ("gemv", "gemv.out", "-r 4194304 -d 64"), ("histogram", "hist.out", ""),
    ("triangle-count", "tc.out", "-i ../Dataset/v18772_symetric"), ("axpy", "axpy.out", "-l 600000000"),
    ("vec-add", "vec-add.out", "-l 800000000"), ("prefix-sum", "prefix-sum.out", "-l 40000000"),
    ("brightness", "brightness.out", ""), ("aes", "aes.out", ""),
]
def run(name, binary, args, mode, stats):
    env = {k: v for k, v in os.environ.items() if not k.startswith("PIMEVAL_")}
    env["PIMEVAL_DISPATCH"] = mode
    if stats: env["PIMEVAL_DISPATCH_STATS"] = "1"
    t0 = time.perf_counter()
    p = subprocess.run(["./" + binary] + args.split(), cwd=os.path.join(ROOT, "PIMbench", name, "PIM"), env=env, capture_output=True, text=True)
    return time.perf_counter() - t0, p
# --- accuracy
acc = csv.writer(open(os.path.join(OUT, "accuracy.csv"), "w", newline=""))
keys = ["cmds", "measured", "long", "cold", "acted_wrong", "acted_wrong_clear", "bimodal_wrong", "bimodal_wrong_clear", "gshare_wrong", "gshare_wrong_clear"]
acc.writerow(["bench", "mode"] + keys)
for name, binary, args in BENCHES:
    for mode in ("probe", "hybrid", "gshare"):
        _, p = run(name, binary, args, mode, True)
        m = re.search(r"PIM-Dispatch: (.*)", p.stderr)
        d = dict(kv.split("=") for kv in m.group(1).split()) if m else {}
        acc.writerow([name, mode] + [d.get(k, "") for k in keys]); print("ACC", name, mode, p.returncode, m.group(1) if m else "NO STATS LINE", flush=True)
# --- timing
tw = csv.writer(open(os.path.join(OUT, "timing.csv"), "w", newline="")); tw.writerow(["rep", "bench", "mode", "wall_s", "exit"])
rng = random.Random(20261113)
for rep in range(REPS + 1):  # rep 0 = warm-up
    order = [b for b in BENCHES if b[0] != "aes"]; rng.shuffle(order)
    for name, binary, args in order:
        modes = ["probe", "hybrid", "gshare"]; rng.shuffle(modes)
        for mode in modes:
            wall, p = run(name, binary, args, mode, False)
            tw.writerow([rep, name, mode, f"{wall:.4f}", p.returncode]); print("TIME", rep, name, mode, f"{wall:.3f}", p.returncode, flush=True)
print("DONE")

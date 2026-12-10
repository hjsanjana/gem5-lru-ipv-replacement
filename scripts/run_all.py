#!/usr/bin/env python3
"""Run every benchmark under every policy and collect L2 statistics."""
import argparse
import csv
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BENCH = ["loop", "scan_hot", "random", "skewed", "chase", "window", "matmul", "stencil"]
POLICIES = ["lru", "random", "treeplru", "ipv-paper", "ipv-lip", "ipv-zeros"]
STATS = {
    "instructions": r"^simInsts\s+(\d+)",
    "cycles": r"^system\.cpu\.numCycles\s+(\d+)",
    "l2_accesses": r"^system\.l2\.overallAccesses::total\s+(\d+)",
    "l2_misses": r"^system\.l2\.overallMisses::total\s+(\d+)",
}


def one(a, job):
    bench, policy = job
    out = os.path.join(ROOT, "build", "m5out", f"{bench}-{policy}")
    os.makedirs(out, exist_ok=True)
    binary = os.path.join(ROOT, "build", "bench", bench)
    p = subprocess.run([a.gem5, f"--outdir={out}", os.path.join(ROOT, "configs", "run_se.py"),
                        "--binary", binary, "--policy", policy],
                       capture_output=True, text=True)
    if p.returncode:
        sys.exit(f"{bench}/{policy} failed:\n{p.stdout[-1500:]}\n{p.stderr[-1500:]}")
    stats = open(os.path.join(out, "stats.txt")).read()
    row = {"benchmark": bench, "policy": policy}
    for key, rx in STATS.items():
        m = re.search(rx, stats, re.M)
        if not m:
            sys.exit(f"{bench}/{policy}: no {key} in stats.txt")
        row[key] = int(m.group(1))
    row["checksum"] = re.search(r"checksum (\d+)", p.stdout).group(1)
    print(f"{bench:9s} {policy:10s} misses {row['l2_misses']:>9d}  cycles {row['cycles']:>11d}", flush=True)
    return row


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--gem5", required=True)
    ap.add_argument("--jobs", type=int, default=4)
    a = ap.parse_args()
    jobs = [(b, p) for b in BENCH for p in POLICIES]
    with ThreadPoolExecutor(a.jobs) as ex:
        rows = list(ex.map(lambda j: one(a, j), jobs))
    os.makedirs(os.path.join(ROOT, "results"), exist_ok=True)
    with open(os.path.join(ROOT, "results", "results.csv"), "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0]))
        w.writeheader()
        w.writerows(rows)

    # integrity checks: the policy must not change what the program computes,
    # and an all-zero vector must behave exactly like gem5's own LRU
    by = {(r["benchmark"], r["policy"]): r for r in rows}
    bad = []
    for b in BENCH:
        if len({by[b, p]["checksum"] for p in POLICIES}) != 1:
            bad.append(f"{b}: checksum differs between policies")
        for k in ("l2_accesses", "l2_misses", "cycles"):
            if by[b, "lru"][k] != by[b, "ipv-zeros"][k]:
                bad.append(f"{b}: {k} lru={by[b, 'lru'][k]} ipv-zeros={by[b, 'ipv-zeros'][k]}")
    if bad:
        sys.exit("FAILED:\n  " + "\n  ".join(bad))
    print(f"all-zero IPV matches gem5 LRU exactly on all {len(BENCH)} benchmarks")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""results/results.csv -> results/summary.md and results/speedup.png"""
import csv
import math
import os

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt   # noqa: E402

D = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "results")
rows = list(csv.DictReader(open(os.path.join(D, "results.csv"))))
by = {(r["benchmark"], r["policy"]): r for r in rows}
bench = list(dict.fromkeys(r["benchmark"] for r in rows))
shown = [("lru", "LRU"), ("random", "Random"), ("treeplru", "Tree PLRU"),
         ("ipv-paper", "LRU-IPV (paper)"), ("ipv-lip", "LRU insertion")]
miss = lambda b, p: int(by[b, p]["l2_misses"]) / int(by[b, p]["l2_accesses"])
mpki = lambda b, p: 1000 * int(by[b, p]["l2_misses"]) / int(by[b, p]["instructions"])
speed = lambda b, p: int(by[b, "lru"]["cycles"]) / int(by[b, p]["cycles"])
geo = lambda v: math.exp(sum(map(math.log, v)) / len(v))

L = ["gem5 X86 syscall emulation, TimingSimpleCPU, 32 KiB L1s, 256 KiB 16-way L2.\n"]
head = "| benchmark | " + " | ".join(n for _, n in shown) + " |"
rule = "|---|" + "---:|" * len(shown)
L += ["### Speed relative to LRU (higher is better)\n", head, rule]
for b in bench:
    L.append(f"| {b} | " + " | ".join(f"{speed(b, p):.3f}" for p, _ in shown) + " |")
L.append("| **geometric mean** | " + " | ".join(f"**{geo([speed(b, p) for b in bench]):.3f}**" for p, _ in shown) + " |")
L += ["\n### L2 miss rate\n", head, rule]
for b in bench:
    L.append(f"| {b} | " + " | ".join(f"{100 * miss(b, p):.1f}%" for p, _ in shown) + " |")
L += ["\n### L2 misses per thousand instructions\n", head, rule]
for b in bench:
    L.append(f"| {b} | " + " | ".join(f"{mpki(b, p):.2f}" for p, _ in shown) + " |")
L += ["\n### Run sizes\n", "| benchmark | instructions | L2 accesses (LRU) |", "|---|---:|---:|"]
for b in bench:
    L.append(f"| {b} | {int(by[b, 'lru']['instructions']):,} | {int(by[b, 'lru']['l2_accesses']):,} |")
open(os.path.join(D, "summary.md"), "w").write("\n".join(L) + "\n")

fig, ax = plt.subplots(figsize=(11, 4.4))
series = shown[1:]
w = 0.8 / len(series)
colors = ["#b9bec6", "#8b8f98", "#2f7fb5", "#e0883a"]
labels = bench + ["geomean"]
for i, ((p, name), c) in enumerate(zip(series, colors)):
    v = [speed(b, p) for b in bench] + [geo([speed(b, p) for b in bench])]
    ax.bar([x + (i - (len(series) - 1) / 2) * w for x in range(len(labels))], v, w, label=name, color=c)
ax.axhline(1, color="black", lw=1, ls="--")
ax.set_xticks(range(len(labels)))
ax.set_xticklabels(labels)
ax.set_ylabel("speed relative to LRU")
ax.legend(fontsize=9, ncol=4, frameon=False)
ax.spines[["top", "right"]].set_visible(False)
lo = min(speed(b, p) for b in bench for p, _ in series)
hi = max(speed(b, p) for b in bench for p, _ in series)
ax.set_ylim(min(0.9, lo - 0.05), hi * 1.12)
fig.tight_layout()
fig.savefig(os.path.join(D, "speedup.png"), dpi=140)
print("\n".join(L))

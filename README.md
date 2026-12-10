# LRU-IPV cache replacement in gem5

[![ci](https://github.com/hjsanjana/gem5-lru-ipv-replacement/actions/workflows/ci.yml/badge.svg)](https://github.com/hjsanjana/gem5-lru-ipv-replacement/actions/workflows/ci.yml)

A cache replacement policy added to [gem5](https://www.gem5.org/) as an external
plugin (no patches to gem5 itself) and benchmarked against gem5's own LRU,
Random and tree PLRU on the L2 cache.

The policy is the insertion/promotion vector (IPV) idea from D. A. Jiménez,
[*Insertion and Promotion for Tree-Based PseudoLRU Last-Level
Caches*](https://people.engr.tamu.edu/djimenez/pdfs/p284-jimenez.pdf),
MICRO-46, 2013, applied to a true-LRU recency stack.

## The idea

LRU always does the same two things: a new block goes to the top of the recency
stack, and so does a block that is hit. That fails when a program loops over
slightly more data than the cache holds, because every block is evicted just
before it is needed again.

LRU-IPV makes both decisions programmable. For a *k*-way cache, a vector `V` of
*k*+1 numbers says where blocks go (position 0 is the safest, position *k*−1 is
evicted next):

| entry | meaning |
|---|---|
| `V[i]`, i < k | a block hit at position *i* moves to position `V[i]` |
| `V[k]` | an incoming block is placed at position `V[k]` |

The vector the paper evolved for 16 ways, used here unchanged:

```
position   0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15 | insert
V          0  0  1  0  3  0  1  2  1  0  5  1  0  0  1 11 |   13
```

A new block enters at position 13, close to eviction, and has to be reused to
earn a better place. A block rescued from the very bottom only climbs to 11.

Two other vectors give textbook policies, and both are run here:

- all zeros is plain **LRU**
- `0 ... 0 | 15` is **LRU insertion** (new blocks go to the bottom)

## How it fits into gem5

```mermaid
flowchart LR
    B[benchmark binary] --> CPU[X86 TimingSimpleCPU]
    CPU --> L1[L1 I and D<br/>32 KiB, 8-way]
    L1 --> L2[L2<br/>256 KiB, 16-way]
    L2 --> M[DDR3-1600]
    L2 -. replacement_policy .-> P
    subgraph P[gem5_extras, built with EXTRAS=]
        PY[LRUIPV.py<br/>parameters] --> RP[lru_ipv_rp.cc<br/>gem5 interface]
        RP --> ST[ipv_stack.hh<br/>one recency stack per set]
    end
```

| gem5 calls | the plugin does |
|---|---|
| `reset()` on a fill | places the block at `V[k]` |
| `touch()` on a hit | moves the block from position *i* to `V[i]` |
| `getVictim()` | picks an empty way, else the deepest block in the stack |
| `invalidate()` | sends the way to the bottom of the stack |

The stack logic in [`ipv_stack.hh`](gem5_extras/ipv_stack.hh) has no gem5
dependency, so it can be tested in seconds without building the simulator.

## Results

gem5 v26.0.0.0, syscall emulation, from the CI run of this repository.
Speed is LRU cycles divided by the policy's cycles, so above 1.0 is faster than
LRU.

![speed relative to LRU](results/speedup.png)

| benchmark | what it does | Random | Tree PLRU | **LRU-IPV** | LRU insertion |
|---|---|---:|---:|---:|---:|
| loop | cyclic walk, 1.25× the cache | 1.809 | 1.013 | **1.882** | 1.612 |
| scan_hot | hot set interrupted by long scans | 1.041 | 1.005 | **1.242** | 1.208 |
| random | uniform random, 2× the cache | 1.000 | 1.000 | **1.003** | 1.015 |
| skewed | 80% of accesses to 1/16 of the data | 0.961 | 0.992 | **1.022** | 1.063 |
| chase | pointer chase, 1.5× the cache | 1.505 | 1.000 | **1.505** | 1.954 |
| window | working set that keeps moving | 0.893 | 0.969 | **0.992** | 0.699 |
| matmul | 200×200 matrix multiply | 1.324 | 1.035 | **1.224** | 1.406 |
| stencil | 5-point stencil, grid 2× the cache | 1.029 | 1.026 | **1.037** | 1.123 |
| **geometric mean** | | 1.162 | 1.005 | **1.208** | 1.208 |

L2 miss rates for the cases that show the most:

| benchmark | LRU | Random | **LRU-IPV** | LRU insertion |
|---|---:|---:|---:|---:|
| loop | 100.0% | 42.2% | **39.0%** | 51.3% |
| scan_hot | 79.4% | 74.6% | **56.7%** | 59.9% |
| matmul | 99.9% | 39.2% | **57.1%** | 32.6% |
| window | 17.0% | 27.8% | **17.8%** | 58.2% |

Full tables, including misses per thousand instructions, are in
[`results/summary.md`](results/summary.md); raw counters are in
[`results/results.csv`](results/results.csv).

### Reading the numbers

- **LRU-IPV is faster than LRU on 7 of 8 benchmarks**, by 20.8% in geometric
  mean. The one loss is `window`, by 0.8%.
- **It ties with plain LRU insertion on the mean, but is much safer.** LRU
  insertion beats the paper's vector on five of the eight, then runs 30%
  slower than LRU on `window`, where its miss rate goes from 17% to 58%. The
  paper's vector gets the same average without that failure.
- **It does not always win.** Random replacement beats it on `matmul`
  (1.324 against 1.224), and the two are level on `chase`.
- **`random` barely moves**, as expected: no policy can predict uniform random
  accesses.
- The 20.8% is **not** comparable to the paper's figures. These kernels were
  written to stress replacement, and several of them are close to LRU's worst
  case. The paper reports 3.1% over LRU on SPEC CPU 2006 for its true-LRU
  version.

## How it is checked

1. **Unit tests** ([`tests/test_ipv_stack.cpp`](tests/test_ipv_stack.cpp)):
   the worked examples from the paper, random operations compared against a
   second, deliberately naive list-based implementation, and the all-zero vector
   compared against LRU. 3,399,974 checks.
2. **Exact match with gem5's LRU.** With an all-zero vector the plugin must give
   the same L2 accesses, misses *and cycle count* as gem5's built-in `LRURP`. It
   does on all 8 benchmarks.
3. **Same program output under every policy.** Each benchmark prints a checksum,
   which must not depend on the replacement policy.

CI fails if 2 or 3 does not hold.

## Running it

Unit tests only (any C++17 compiler):

```bash
mkdir -p build && c++ -std=c++17 -O2 -Igem5_extras tests/test_ipv_stack.cpp -o build/test_ipv && build/test_ipv
```

The full benchmark needs Linux and a gem5 build, which took about an hour on a
GitHub Actions runner. The package list is in
[`.github/workflows/ci.yml`](.github/workflows/ci.yml).

```bash
git clone --depth 1 --branch v26.0.0.0 https://github.com/gem5/gem5.git ../gem5
```

```bash
(cd ../gem5 && scons build/X86/gem5.opt EXTRAS="$OLDPWD/gem5_extras" -j"$(nproc)")
```

```bash
make -C benchmarks
```

```bash
python3 scripts/run_all.py --gem5 ../gem5/build/X86/gem5.opt
```

```bash
python3 scripts/report.py
```

To use the policy in your own gem5 config:

```python
system.l2.replacement_policy = LRUIPVRP()                    # paper's 16-way vector
system.l2.replacement_policy = LRUIPVRP(ipv=[0]*8 + [7])     # your own, here for 8 ways
```

## Layout

```
gem5_extras/   the plugin: recency stack, gem5 policy class, Python params, SConscript
tests/         unit tests for the recency stack
benchmarks/    eight memory kernels in one C file
configs/       gem5 system configuration
scripts/       run every benchmark and policy, then build tables and the plot
results/       numbers and plot from CI
```

## Limitations

- Small synthetic kernels, not SPEC. They show *how* the policies differ, not
  what a real workload would gain.
- The cache is 256 KiB so that runs stay short; the paper uses a 4 MB last-level
  cache.
- An in-order, one-access-at-a-time CPU model, with no prefetcher. Cycle
  differences would be smaller on an out-of-order core that hides some misses.
- The vector was evolved by the paper's authors for SPEC and was not re-tuned
  for these benchmarks.
- Only the true-LRU form is implemented. The paper's main contribution also
  applies IPVs to tree PLRU and picks between several vectors with set dueling;
  neither is here.

## License

MIT

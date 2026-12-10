gem5 X86 syscall emulation, TimingSimpleCPU, 32 KiB L1s, 256 KiB 16-way L2.

### Speed relative to LRU (higher is better)

| benchmark | LRU | Random | Tree PLRU | LRU-IPV (paper) | LRU insertion |
|---|---:|---:|---:|---:|---:|
| loop | 1.000 | 1.809 | 1.013 | 1.882 | 1.612 |
| scan_hot | 1.000 | 1.041 | 1.005 | 1.242 | 1.208 |
| random | 1.000 | 1.000 | 1.000 | 1.003 | 1.015 |
| skewed | 1.000 | 0.961 | 0.992 | 1.022 | 1.063 |
| chase | 1.000 | 1.505 | 1.000 | 1.505 | 1.954 |
| window | 1.000 | 0.893 | 0.969 | 0.992 | 0.699 |
| matmul | 1.000 | 1.324 | 1.035 | 1.224 | 1.406 |
| stencil | 1.000 | 1.029 | 1.026 | 1.037 | 1.123 |
| **geometric mean** | **1.000** | **1.162** | **1.005** | **1.208** | **1.208** |

### L2 miss rate

| benchmark | LRU | Random | Tree PLRU | LRU-IPV (paper) | LRU insertion |
|---|---:|---:|---:|---:|---:|
| loop | 100.0% | 42.2% | 100.0% | 39.0% | 51.3% |
| scan_hot | 79.4% | 74.6% | 79.4% | 56.7% | 59.9% |
| random | 53.6% | 53.5% | 53.6% | 53.2% | 52.0% |
| skewed | 45.5% | 51.4% | 46.6% | 42.3% | 36.8% |
| chase | 100.0% | 59.6% | 99.8% | 59.9% | 41.3% |
| window | 17.0% | 27.8% | 19.8% | 17.8% | 58.2% |
| matmul | 99.9% | 39.2% | 91.4% | 57.1% | 32.6% |
| stencil | 100.0% | 98.2% | 100.0% | 97.8% | 79.1% |

### L2 misses per thousand instructions

| benchmark | LRU | Random | Tree PLRU | LRU-IPV (paper) | LRU insertion |
|---|---:|---:|---:|---:|---:|
| loop | 138.95 | 58.63 | 138.95 | 54.16 | 71.32 |
| scan_hot | 58.53 | 54.97 | 58.54 | 41.77 | 44.14 |
| random | 26.27 | 26.20 | 26.27 | 26.08 | 25.45 |
| skewed | 9.92 | 11.22 | 10.17 | 9.22 | 8.03 |
| chase | 183.70 | 109.55 | 183.35 | 109.99 | 75.82 |
| window | 5.45 | 8.89 | 6.34 | 5.70 | 18.60 |
| matmul | 30.80 | 12.09 | 28.18 | 17.62 | 10.06 |
| stencil | 18.35 | 18.03 | 18.35 | 17.94 | 14.51 |

### Run sizes

| benchmark | instructions | L2 accesses (LRU) |
|---|---:|---:|
| loop | 4,432,935 | 615,995 |
| scan_hot | 10,412,540 | 767,783 |
| random | 13,431,431 | 657,954 |
| skewed | 29,531,432 | 644,329 |
| chase | 3,855,386 | 708,473 |
| window | 18,341,160 | 586,683 |
| matmul | 33,138,704 | 1,021,785 |
| stencil | 11,205,180 | 205,621 |

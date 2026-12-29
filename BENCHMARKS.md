# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)

## Fixed work against upstream mVMC 1.5.0

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [352c08781e](https://github.com/cohsh/mVMC/commit/352c08781e872ba348e450469a1796d8d277518f) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-standard-1590f385a7684c6d.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.578× | 14.773 | 9.3638 | 11.53 | 11.44 | +0.7% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.334× | 0.51479 | 0.22053 | 296.68 | 61.38 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.174× | 0.091406 | 0.077859 | 11.49 | 11.49 | +0.1% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.048× | 1.6904 | 1.6125 | 11.58 | 11.56 | +0.2% | 5.0132e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.004× | 0.017489 | 0.017412 | 11.47 | 11.44 | +0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.000× | 0.021266 | 0.021266 | 11.50 | 11.49 | +0.1% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [352c08781e](https://github.com/cohsh/mVMC/commit/352c08781e872ba348e450469a1796d8d277518f) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-large-9d94ee3fac4e3ffe.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 1.939× | 6.0047 | 3.0965 | 2796.42 | 467.20 | +83.3% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | — | — | — | — | — | — | — | 3 × 128 | 1 × 1 | Not comparable |
| Hubbard 8×8 fixed state | 1.559× | 1.0098 | 0.64781 | 12.61 | 12.52 | +0.7% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 0.998× | 0.043407 | 0.043482 | 11.53 | 11.39 | +1.2% | Identical | 1 input | 1 × 1 | Within budget |

Upstream coverage for [352c08781e](https://github.com/cohsh/mVMC/commit/352c08781e872ba348e450469a1796d8d277518f) — smoke (not measured), large (incomplete), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [352c08781e](https://github.com/cohsh/mVMC/commit/352c08781e872ba348e450469a1796d8d277518f) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-standard-1590f385a7684c6d.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.017489 ± 0.00035517 | 0.017412 ± 0.00011988 | +0.3% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 14.773 ± 0.0063089 | 9.3638 ± 0.017325 | +0.7% | Within budget | Within budget |
| Hubbard 6×6 input | 0.021266 ± 0.00012916 | 0.021266 ± 0.00012271 | +0.1% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.51479 ± 0.00026799 | 0.22053 ± 0.00059981 | +79.3% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.091406 ± 0.00039539 | 0.077859 ± 0.00024232 | +0.1% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.6904 ± 0.0082604 | 1.6125 ± 0.014173 | +0.2% | Within budget | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [352c08781e](https://github.com/cohsh/mVMC/commit/352c08781e872ba348e450469a1796d8d277518f) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-large-9d94ee3fac4e3ffe.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.043407 ± 0.00018441 | 0.043482 ± 0.00042179 | +1.2% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 6.0047 ± 0.016406 | 3.0965 ± 0.0031376 | +83.3% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | — | — | — | Not comparable | Not comparable |
| Hubbard 8×8 fixed state | 1.0098 ± 0.0015047 | 0.64781 ± 0.00078877 | +0.7% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [352c08781e](https://github.com/cohsh/mVMC/commit/352c08781e872ba348e450469a1796d8d277518f) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-standard-1590f385a7684c6d.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.6904 → 1.6125 | 0.63195 → 0.60282 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.6904 → 1.6125 | 0.0021803 → 0.0020798 | — | — |

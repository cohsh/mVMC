# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)

## Fixed work against upstream mVMC 1.5.0

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [6fa02d8670](https://github.com/cohsh/mVMC/commit/6fa02d8670bd32beb07dd29aafe0ed42712d1d36) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-896336d195ecb6a8.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.482× | 17.927 | 12.097 | 21.20 | 18.65 | +12.0% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.986× | 0.51356 | 0.17197 | 308.60 | 72.31 | +76.6% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.175× | 0.10635 | 0.090499 | 21.48 | 20.35 | +5.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.039× | 1.4632 | 1.4077 | 18.53 | 17.47 | +5.7% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 0.981× | 0.0089161 | 0.0090889 | 12.70 | 12.67 | +0.2% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 0.959× | 0.01478 | 0.015407 | 12.58 | 12.72 | -1.1% | Identical | 1 input | 1 × 1 | Inconclusive |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [6fa02d8670](https://github.com/cohsh/mVMC/commit/6fa02d8670bd32beb07dd29aafe0ed42712d1d36) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-ed9e0c37df09e6b7.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 2.641× | 6.1608 | 2.3327 | 2808.70 | 478.57 | +83.0% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.352× | 2.8286 | 2.0918 | 35.42 | 33.72 | +4.8% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.639× | 1.2803 | 0.78094 | 28.87 | 27.56 | +4.5% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 0.997× | 0.035545 | 0.035634 | 12.62 | 12.68 | -0.5% | Identical | 1 input | 1 × 1 | Inconclusive |

Upstream coverage for [6fa02d8670](https://github.com/cohsh/mVMC/commit/6fa02d8670bd32beb07dd29aafe0ed42712d1d36) — smoke (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [6fa02d8670](https://github.com/cohsh/mVMC/commit/6fa02d8670bd32beb07dd29aafe0ed42712d1d36) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-896336d195ecb6a8.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0089161 ± 0.00011557 | 0.0090889 ± 0.00013809 | +0.2% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.927 ± 0.026927 | 12.097 ± 0.034478 | +12.0% | Within budget | Within budget |
| Hubbard 6×6 input | 0.01478 ± 0.00030904 | 0.015407 ± 0.00047767 | -1.1% | Inconclusive | Within budget |
| Hubbard 6×6 direct SR | 0.51356 ± 0.0008823 | 0.17197 ± 0.00044663 | +76.6% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.10635 ± 0.00039191 | 0.090499 ± 0.00042335 | +5.3% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.4632 ± 0.0051062 | 1.4077 ± 0.0052371 | +5.7% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [6fa02d8670](https://github.com/cohsh/mVMC/commit/6fa02d8670bd32beb07dd29aafe0ed42712d1d36) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-ed9e0c37df09e6b7.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.035545 ± 7.4326e-05 | 0.035634 ± 0.00030856 | -0.5% | Inconclusive | Within budget |
| Hubbard 8×8 direct SR | 6.1608 ± 0.0017604 | 2.3327 ± 0.0045102 | +83.0% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 2.8286 ± 0.0077016 | 2.0918 ± 0.0043417 | +4.8% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 1.2803 ± 0.0029076 | 0.78094 ± 0.0017995 | +4.5% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [6fa02d8670](https://github.com/cohsh/mVMC/commit/6fa02d8670bd32beb07dd29aafe0ed42712d1d36) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-896336d195ecb6a8.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.4632 → 1.4077 | 0.54701 → 0.52623 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.4632 → 1.4077 | 0.0018873 → 0.0018156 | — | — |

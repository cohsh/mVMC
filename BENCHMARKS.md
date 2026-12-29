# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)

## Fixed work against upstream mVMC 1.5.0

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [78596335d8](https://github.com/cohsh/mVMC/commit/78596335d88135ae50c23f3c2c849c7cdd86aa00) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-standard-e8364b54261ef5d8.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.449× | 17.91 | 12.357 | 21.30 | 18.60 | +12.7% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 3.002× | 0.51108 | 0.17022 | 308.67 | 72.50 | +76.5% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.169× | 0.11375 | 0.097307 | 21.48 | 20.36 | +5.2% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.023× | 2.279 | 2.2284 | 19.94 | 17.53 | +12.1% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.052× | 0.0099535 | 0.0094592 | 12.61 | 12.60 | +0.1% | Identical | 1 input | 1 × 1 | Inconclusive |
| Hubbard 6×6 input | 0.808× | 0.016854 | 0.020848 | 12.75 | 12.66 | +0.7% | Identical | 1 input | 1 × 1 | Inconclusive |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [78596335d8](https://github.com/cohsh/mVMC/commit/78596335d88135ae50c23f3c2c849c7cdd86aa00) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-large-e3f04491533b427f.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 2.673× | 6.251 | 2.3387 | 2808.49 | 478.59 | +83.0% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.347× | 2.8382 | 2.1073 | 35.49 | 34.06 | +4.0% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.595× | 1.2869 | 0.80669 | 28.79 | 28.28 | +1.8% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 0.999× | 0.035623 | 0.035659 | 12.74 | 12.64 | +0.8% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF · All site pairs, 64 momenta. Elapsed time for 12 concurrent chains on distinct cores. Layout and peak RSS are per process.

**Spin-Correlations 2.0.0** · Requested on fork **green-products** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [78596335d8](https://github.com/cohsh/mVMC/commit/78596335d88135ae50c23f3c2c849c7cdd86aa00) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-spin-correlations-238551a6db762fae.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Heisenberg-8×8 fixed state | 13.092× | 121.35 | 9.2684 | 25.45 | 24.94 | +2.0% | 1.9326e-11 | 12 × 64 × 32 | 1 × 1 | Within budget |
| Heisenberg-8×8 input | 0.987× | 0.031299 | 0.031714 | 12.70 | 12.71 | -0.0% | Identical | 1 input | 1 × 1 | Within budget |

[Experimental options](benchmarks/README.md#isolate-an-experimental-algorithm) apply only to eligible cases. Unmarked tables use defaults. Coverage counts default runs only.

Upstream coverage for [78596335d8](https://github.com/cohsh/mVMC/commit/78596335d88135ae50c23f3c2c849c7cdd86aa00) — smoke (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [78596335d8](https://github.com/cohsh/mVMC/commit/78596335d88135ae50c23f3c2c849c7cdd86aa00) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-standard-e8364b54261ef5d8.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0099535 ± 0.00036469 | 0.0094592 ± 0.00015242 | +0.1% | Inconclusive | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.91 ± 0.029889 | 12.357 ± 0.047553 | +12.7% | Within budget | Within budget |
| Hubbard 6×6 input | 0.016854 ± 0.002105 | 0.020848 ± 0.002516 | +0.7% | Inconclusive | Within budget |
| Hubbard 6×6 direct SR | 0.51108 ± 0.0025766 | 0.17022 ± 0.0032009 | +76.5% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.11375 ± 0.0026103 | 0.097307 ± 0.0018041 | +5.2% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 2.279 ± 0.39557 | 2.2284 ± 0.26713 | +12.1% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [78596335d8](https://github.com/cohsh/mVMC/commit/78596335d88135ae50c23f3c2c849c7cdd86aa00) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-large-e3f04491533b427f.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.035623 ± 8.9292e-05 | 0.035659 ± 0.00012233 | +0.8% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 6.251 ± 0.0097402 | 2.3387 ± 0.0034064 | +83.0% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 2.8382 ± 0.0038031 | 2.1073 ± 0.0039567 | +4.0% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 1.2869 ± 0.0049699 | 0.80669 ± 0.0045053 | +1.8% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF · All site pairs, 64 momenta. Elapsed time for 12 concurrent chains on distinct cores. Layout and peak RSS are per process.

**Spin-Correlations 2.0.0** · Requested on fork **green-products** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [78596335d8](https://github.com/cohsh/mVMC/commit/78596335d88135ae50c23f3c2c849c7cdd86aa00) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-spin-correlations-238551a6db762fae.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Heisenberg-8×8 input | 0.031299 ± 0.00034693 | 0.031714 ± 0.00028753 | -0.0% | Within budget | Within budget |
| Heisenberg-8×8 fixed state | 121.35 ± 0.16756 | 9.2684 ± 0.43739 | +2.0% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [78596335d8](https://github.com/cohsh/mVMC/commit/78596335d88135ae50c23f3c2c849c7cdd86aa00) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-standard-e8364b54261ef5d8.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 2.279 → 2.2284 | 0.85196 → 0.83307 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 2.279 → 2.2284 | 0.0029394 → 0.0028742 | — | — |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF · All site pairs, 64 momenta. Elapsed time for 12 concurrent chains on distinct cores. Layout and peak RSS are per process.

**Spin-Correlations 2.0.0** · Requested on fork **green-products** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [78596335d8](https://github.com/cohsh/mVMC/commit/78596335d88135ae50c23f3c2c849c7cdd86aa00) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-spin-correlations-238551a6db762fae.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Heisenberg-8×8 fixed state · Total energy | 0.8 | 0.034459 → 0.034459 | 121.35 → 9.2684 | 0.22514 → 0.017197 | 0.62719 | 613.61 |
| Heisenberg-8×8 fixed state · Spin structure factor | 0.05 | 0.0032603 → 0.0032603 | 121.35 → 9.2684 | 0.51595 → 0.039408 | 0.58828 | 640.97 |

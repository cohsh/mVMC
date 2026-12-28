# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)

## Fixed work against upstream mVMC 1.5.0

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ef58ea00f1](https://github.com/cohsh/mVMC/commit/ef58ea00f133cfde7444d83cdf53c829b134443f) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-a05153f2789cdbb3.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.146× | 17.898 | 15.614 | 21.22 | 18.38 | +13.4% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 3.177× | 0.49203 | 0.15488 | 308.46 | 74.74 | +75.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.115× | 0.10613 | 0.095199 | 21.47 | 20.21 | +5.9% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.035× | 1.4536 | 1.4043 | 19.91 | 17.46 | +12.3% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.001× | 0.0094267 | 0.0094181 | 12.74 | 12.69 | +0.4% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.066× | 0.016212 | 0.015213 | 12.65 | 12.68 | -0.2% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ef58ea00f1](https://github.com/cohsh/mVMC/commit/ef58ea00f133cfde7444d83cdf53c829b134443f) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-cf9f96147e571419.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 2.643× | 6.2573 | 2.3676 | 2808.61 | 478.49 | +83.0% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.065× | 2.843 | 2.6686 | 35.50 | 33.94 | +4.4% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.334× | 1.2718 | 0.95349 | 28.79 | 27.57 | +4.2% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 0.995× | 0.035338 | 0.035499 | 12.72 | 12.66 | +0.5% | Identical | 1 input | 1 × 1 | Within budget |

Upstream coverage for [ef58ea00f1](https://github.com/cohsh/mVMC/commit/ef58ea00f133cfde7444d83cdf53c829b134443f) — smoke (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ef58ea00f1](https://github.com/cohsh/mVMC/commit/ef58ea00f133cfde7444d83cdf53c829b134443f) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-a05153f2789cdbb3.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0094267 ± 0.00011868 | 0.0094181 ± 6.1996e-05 | +0.4% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.898 ± 0.053462 | 15.614 ± 0.038558 | +13.4% | Within budget | Within budget |
| Hubbard 6×6 input | 0.016212 ± 0.00075845 | 0.015213 ± 0.00050083 | -0.2% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.49203 ± 0.000654 | 0.15488 ± 0.0012052 | +75.8% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.10613 ± 0.00030156 | 0.095199 ± 0.00043689 | +5.9% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.4536 ± 0.0041055 | 1.4043 ± 0.0070284 | +12.3% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ef58ea00f1](https://github.com/cohsh/mVMC/commit/ef58ea00f133cfde7444d83cdf53c829b134443f) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-cf9f96147e571419.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.035338 ± 4.7615e-05 | 0.035499 ± 0.00017152 | +0.5% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 6.2573 ± 0.0059815 | 2.3676 ± 0.0047015 | +83.0% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 2.843 ± 0.010552 | 2.6686 ± 0.0024624 | +4.4% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 1.2718 ± 0.001389 | 0.95349 ± 0.00053176 | +4.2% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ef58ea00f1](https://github.com/cohsh/mVMC/commit/ef58ea00f133cfde7444d83cdf53c829b134443f) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-a05153f2789cdbb3.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.4536 → 1.4043 | 0.54341 → 0.52497 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.4536 → 1.4043 | 0.0018749 → 0.0018112 | — | — |

# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)

## Fixed work against upstream mVMC 1.5.0

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ce9b62173a](https://github.com/cohsh/mVMC/commit/ce9b62173a61c8da7a00db80c1618dbd979303dd) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-954618764cd6e0a4.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.471× | 17.918 | 12.181 | 21.18 | 18.70 | +11.7% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 3.183× | 0.49022 | 0.15402 | 308.46 | 74.65 | +75.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.173× | 0.10521 | 0.089713 | 21.57 | 20.39 | +5.5% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.040× | 1.47 | 1.4134 | 19.90 | 17.48 | +12.2% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Inconclusive |
| Hubbard 4×2 input | 1.015× | 0.0093671 | 0.0092262 | 12.69 | 12.61 | +0.6% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.017× | 0.014692 | 0.014449 | 12.68 | 12.68 | +0.0% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ce9b62173a](https://github.com/cohsh/mVMC/commit/ce9b62173a61c8da7a00db80c1618dbd979303dd) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-a015541fafb65927.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 2.548× | 6.414 | 2.5173 | 2808.68 | 478.82 | +83.0% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.361× | 2.9311 | 2.1538 | 35.34 | 33.73 | +4.5% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.639× | 1.2747 | 0.77757 | 28.74 | 27.52 | +4.3% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.012× | 0.035865 | 0.035425 | 12.71 | 12.71 | +0.0% | Identical | 1 input | 1 × 1 | Within budget |

Upstream coverage for [ce9b62173a](https://github.com/cohsh/mVMC/commit/ce9b62173a61c8da7a00db80c1618dbd979303dd) — smoke (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ce9b62173a](https://github.com/cohsh/mVMC/commit/ce9b62173a61c8da7a00db80c1618dbd979303dd) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-954618764cd6e0a4.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0093671 ± 0.00020793 | 0.0092262 ± 6.8477e-05 | +0.6% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.918 ± 0.033762 | 12.181 ± 0.017656 | +11.7% | Within budget | Within budget |
| Hubbard 6×6 input | 0.014692 ± 0.00010394 | 0.014449 ± 0.00015141 | +0.0% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.49022 ± 0.00018419 | 0.15402 ± 0.00030947 | +75.8% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.10521 ± 0.0004528 | 0.089713 ± 0.00030336 | +5.5% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.47 ± 0.022034 | 1.4134 ± 0.04529 | +12.2% | Inconclusive | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ce9b62173a](https://github.com/cohsh/mVMC/commit/ce9b62173a61c8da7a00db80c1618dbd979303dd) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-a015541fafb65927.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.035865 ± 0.00038063 | 0.035425 ± 0.00015156 | +0.0% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 6.414 ± 0.0011565 | 2.5173 ± 0.0020425 | +83.0% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 2.9311 ± 0.0034945 | 2.1538 ± 0.00084267 | +4.5% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 1.2747 ± 0.0016593 | 0.77757 ± 0.0025909 | +4.3% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ce9b62173a](https://github.com/cohsh/mVMC/commit/ce9b62173a61c8da7a00db80c1618dbd979303dd) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-954618764cd6e0a4.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.47 → 1.4134 | 0.54955 → 0.52837 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.47 → 1.4134 | 0.001896 → 0.001823 | — | — |

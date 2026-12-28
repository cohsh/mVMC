# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)

## Fixed work against upstream mVMC 1.5.0

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **stream-fixed** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [7e9f3dbdc3](https://github.com/cohsh/mVMC/commit/7e9f3dbdc3de9e036ebb0b64df7c9c97c3ddab02) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-aff88399febfb667.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.467× | 17.97 | 12.245 | 21.65 | 18.68 | +13.7% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 3.020× | 0.46892 | 0.15529 | 308.45 | 73.91 | +76.0% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.191× | 0.10858 | 0.091164 | 21.51 | 20.39 | +5.2% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.085× | 2.1562 | 1.9873 | 19.85 | 17.46 | +12.0% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.003× | 0.0099008 | 0.0098748 | 12.59 | 12.72 | -1.1% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.028× | 0.016931 | 0.016474 | 12.66 | 12.72 | -0.5% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · Requested on fork **stream-fixed** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [7e9f3dbdc3](https://github.com/cohsh/mVMC/commit/7e9f3dbdc3de9e036ebb0b64df7c9c97c3ddab02) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-cc6e818c3a61da7b.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 2.526× | 6.4464 | 2.5525 | 2808.74 | 478.67 | +83.0% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.369× | 2.9508 | 2.1556 | 35.39 | 33.98 | +4.0% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.707× | 1.2734 | 0.74602 | 28.83 | 22.98 | +20.3% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 0.989× | 0.035851 | 0.036244 | 12.57 | 12.69 | -0.9% | Identical | 1 input | 1 × 1 | Within budget |

[Experimental options](benchmarks/README.md#isolate-an-experimental-algorithm) apply only to eligible cases. Unmarked tables use defaults. Coverage counts default runs only.

Upstream coverage for [7e9f3dbdc3](https://github.com/cohsh/mVMC/commit/7e9f3dbdc3de9e036ebb0b64df7c9c97c3ddab02) — smoke (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **stream-fixed** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [7e9f3dbdc3](https://github.com/cohsh/mVMC/commit/7e9f3dbdc3de9e036ebb0b64df7c9c97c3ddab02) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-aff88399febfb667.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0099008 ± 0.00067947 | 0.0098748 ± 0.00073652 | -1.1% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.97 ± 0.039346 | 12.245 ± 0.043986 | +13.7% | Within budget | Within budget |
| Hubbard 6×6 input | 0.016931 ± 0.00054794 | 0.016474 ± 0.00053057 | -0.5% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.46892 ± 0.0023746 | 0.15529 ± 0.0016087 | +76.0% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.10858 ± 0.00086826 | 0.091164 ± 0.001422 | +5.2% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 2.1562 ± 0.17606 | 1.9873 ± 0.20603 | +12.0% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · Requested on fork **stream-fixed** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [7e9f3dbdc3](https://github.com/cohsh/mVMC/commit/7e9f3dbdc3de9e036ebb0b64df7c9c97c3ddab02) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-cc6e818c3a61da7b.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.035851 ± 1.1296e-05 | 0.036244 ± 0.00035488 | -0.9% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 6.4464 ± 0.0024424 | 2.5525 ± 0.00067626 | +83.0% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 2.9508 ± 0.014277 | 2.1556 ± 0.0054592 | +4.0% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 1.2734 ± 0.0010996 | 0.74602 ± 0.0013743 | +20.3% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **stream-fixed** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [7e9f3dbdc3](https://github.com/cohsh/mVMC/commit/7e9f3dbdc3de9e036ebb0b64df7c9c97c3ddab02) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-aff88399febfb667.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 2.1562 → 1.9873 | 0.80608 → 0.74293 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 2.1562 → 1.9873 | 0.0027811 → 0.0025632 | — | — |

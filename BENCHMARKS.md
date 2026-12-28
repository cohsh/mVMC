# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)

## Fixed work against upstream mVMC 1.5.0

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **cg-panels, reuse, small-skew, spin, sr-auto-direct, stream** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [de7fd0df98](https://github.com/cohsh/mVMC/commit/de7fd0df988df1e40c8383aad16c42c2fe370eae) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-b6c613407812871d.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 3.615× | 17.902 | 4.9522 | 21.66 | 19.45 | +10.2% | 1.0093e-10 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 9.471× | 0.44041 | 0.0465 | 311.52 | 22.53 | +92.8% | 4.7294e-11 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.104× | 0.10495 | 0.095048 | 21.38 | 20.25 | +5.3% | 0 | 3 × 32 | 1 × 1 | Inconclusive |
| Hubbard 4×2 fixed state | 1.270× | 1.4774 | 1.1635 | 19.90 | 18.56 | +6.7% | 5.4001e-13 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.018× | 0.0096599 | 0.0094922 | 12.74 | 12.61 | +1.1% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.009× | 0.014556 | 0.014421 | 12.63 | 12.64 | -0.1% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · Requested on fork **cg-panels, reuse, small-skew, spin, sr-auto-direct, stream** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [de7fd0df98](https://github.com/cohsh/mVMC/commit/de7fd0df988df1e40c8383aad16c42c2fe370eae) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-902c78605a1db9fb.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 16.344× | 4.8473 | 0.29658 | 2809.54 | 40.75 | +98.5% | 4.9477e-10 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.319× | 2.931 | 2.2213 | 35.30 | 32.63 | +7.5% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.344× | 1.2727 | 0.94666 | 28.84 | 27.56 | +4.4% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 0.997× | 0.036481 | 0.036582 | 12.66 | 12.68 | -0.1% | Identical | 1 input | 1 × 1 | Within budget |

[Experimental options](benchmarks/README.md#isolate-an-experimental-algorithm) apply only to eligible cases. Unmarked tables use defaults. Coverage counts default runs only.

Upstream coverage for [de7fd0df98](https://github.com/cohsh/mVMC/commit/de7fd0df988df1e40c8383aad16c42c2fe370eae) — smoke (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **cg-panels, reuse, small-skew, spin, sr-auto-direct, stream** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [de7fd0df98](https://github.com/cohsh/mVMC/commit/de7fd0df988df1e40c8383aad16c42c2fe370eae) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-b6c613407812871d.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0096599 ± 0.00018126 | 0.0094922 ± 0.00032706 | +1.1% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.902 ± 0.076035 | 4.9522 ± 0.0091808 | +10.2% | Within budget | Within budget |
| Hubbard 6×6 input | 0.014556 ± 0.00029817 | 0.014421 ± 0.00012215 | -0.1% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.44041 ± 0.00060651 | 0.0465 ± 0.00068707 | +92.8% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.10495 ± 0.00029964 | 0.095048 ± 0.00083449 | +5.3% | Inconclusive | Within budget |
| Hubbard 4×2 fixed state | 1.4774 ± 0.0038746 | 1.1635 ± 0.0021849 | +6.7% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · Requested on fork **cg-panels, reuse, small-skew, spin, sr-auto-direct, stream** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [de7fd0df98](https://github.com/cohsh/mVMC/commit/de7fd0df988df1e40c8383aad16c42c2fe370eae) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-902c78605a1db9fb.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.036481 ± 0.00041649 | 0.036582 ± 0.00013737 | -0.1% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 4.8473 ± 0.00075767 | 0.29658 ± 0.0015414 | +98.5% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 2.931 ± 0.0073619 | 2.2213 ± 0.0008994 | +7.5% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 1.2727 ± 0.0036014 | 0.94666 ± 0.0023826 | +4.4% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **cg-panels, reuse, small-skew, spin, sr-auto-direct, stream** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [de7fd0df98](https://github.com/cohsh/mVMC/commit/de7fd0df988df1e40c8383aad16c42c2fe370eae) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-b6c613407812871d.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.4774 → 1.1635 | 0.55232 → 0.43496 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.4774 → 1.1635 | 0.0019056 → 0.0015007 | — | — |

# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [History](#measurement-history)

## Fixed work against upstream mVMC 1.5.0

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [683c814e84](https://github.com/cohsh/mVMC/commit/683c814e847032e0268451b77ffad0edc8452cd4) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-211faadda110f30c.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 0.978× | 17.913 | 18.318 | 21.37 | 18.73 | +12.3% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.787× | 0.43906 | 0.15754 | 309.92 | 73.91 | +76.2% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.049× | 0.10541 | 0.10052 | 21.46 | 20.40 | +5.0% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 0.995× | 1.3926 | 1.3995 | 19.91 | 17.46 | +12.3% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.004× | 0.0095993 | 0.0095646 | 12.55 | 12.68 | -1.0% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.003× | 0.014717 | 0.014667 | 12.64 | 12.80 | -1.2% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **reuse, spin, stream** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [683c814e84](https://github.com/cohsh/mVMC/commit/683c814e847032e0268451b77ffad0edc8452cd4) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-983e54039414b1f3.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 2.192× | 17.927 | 8.1765 | 21.75 | 19.14 | +12.0% | 7.8347e-10 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.861× | 0.4382 | 0.15314 | 310.21 | 73.88 | +76.2% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.046× | 0.10515 | 0.10049 | 21.43 | 20.20 | +5.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.146× | 1.3888 | 1.2118 | 19.89 | 18.62 | +6.4% | 4.5475e-13 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.023× | 0.0095984 | 0.0093825 | 12.76 | 12.62 | +1.1% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.002× | 0.014623 | 0.014595 | 12.63 | 12.63 | +0.0% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · Requested on fork **reuse, spin** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ca4904bc01](https://github.com/cohsh/mVMC/commit/ca4904bc012e3ec542805b8f18edf2318bbdd18e) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-a6fe3faf9e049adb.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 2.183× | 17.931 | 8.2127 | 21.77 | 19.96 | +8.3% | 7.8347e-10 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.777× | 0.43958 | 0.15827 | 310.05 | 74.19 | +76.1% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.004× | 0.10562 | 0.10519 | 21.47 | 20.49 | +4.6% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.145× | 1.4156 | 1.2361 | 19.87 | 18.63 | +6.2% | 4.5475e-13 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 0.990× | 0.009249 | 0.0093434 | 12.67 | 12.64 | +0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 0.998× | 0.014661 | 0.014688 | 12.69 | 12.69 | -0.0% | Identical | 1 input | 1 × 1 | Inconclusive |

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [9c6382807b](https://github.com/cohsh/mVMC/commit/9c6382807b37e12bff225e2de3e0526f4a64d86f) · [Environment](docs/data/environments/env-92016029d9dda7ad48437d99.json) · [Data](docs/data/2026-12-28-standard-4849868cee778aa4.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.058× | 14.781 | 13.973 | 11.37 | 11.34 | +0.3% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.296× | 0.51496 | 0.2243 | 296.73 | 61.35 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.022× | 0.091805 | 0.089812 | 11.29 | 11.38 | -0.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.012× | 1.7174 | 1.6977 | 11.43 | 11.46 | -0.3% | 0 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 0.980× | 0.017225 | 0.017572 | 11.31 | 11.34 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.001× | 0.02159 | 0.021561 | 11.33 | 11.37 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |

[Experimental options](benchmarks/README.md#isolate-an-experimental-algorithm) apply only to eligible cases. Unmarked tables use defaults. Coverage counts default runs only.

Upstream coverage for [683c814e84](https://github.com/cohsh/mVMC/commit/683c814e847032e0268451b77ffad0edc8452cd4) — smoke (not measured), large (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [683c814e84](https://github.com/cohsh/mVMC/commit/683c814e847032e0268451b77ffad0edc8452cd4) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-211faadda110f30c.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0095993 ± 0.00032047 | 0.0095646 ± 0.00012505 | -1.0% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.913 ± 0.043018 | 18.318 ± 0.045782 | +12.3% | Within budget | Within budget |
| Hubbard 6×6 input | 0.014717 ± 5.7613e-05 | 0.014667 ± 8.3259e-05 | -1.2% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.43906 ± 0.00075949 | 0.15754 ± 0.00059972 | +76.2% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.10541 ± 0.00014889 | 0.10052 ± 0.00024277 | +5.0% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.3926 ± 0.0080173 | 1.3995 ± 0.018732 | +12.3% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **reuse, spin, stream** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [683c814e84](https://github.com/cohsh/mVMC/commit/683c814e847032e0268451b77ffad0edc8452cd4) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-983e54039414b1f3.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0095984 ± 6.1097e-05 | 0.0093825 ± 0.00021694 | +1.1% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.927 ± 0.07039 | 8.1765 ± 0.013577 | +12.0% | Within budget | Within budget |
| Hubbard 6×6 input | 0.014623 ± 7.5664e-05 | 0.014595 ± 4.3733e-05 | +0.0% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.4382 ± 9.4199e-05 | 0.15314 ± 0.00058472 | +76.2% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.10515 ± 0.0002734 | 0.10049 ± 0.00037418 | +5.8% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.3888 ± 0.0044867 | 1.2118 ± 0.01526 | +6.4% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · Requested on fork **reuse, spin** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ca4904bc01](https://github.com/cohsh/mVMC/commit/ca4904bc012e3ec542805b8f18edf2318bbdd18e) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-a6fe3faf9e049adb.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.009249 ± 0.00015306 | 0.0093434 ± 0.00011054 | +0.3% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.931 ± 0.022436 | 8.2127 ± 0.029382 | +8.3% | Within budget | Within budget |
| Hubbard 6×6 input | 0.014661 ± 0.00012486 | 0.014688 ± 0.00012685 | -0.0% | Inconclusive | Within budget |
| Hubbard 6×6 direct SR | 0.43958 ± 0.00042161 | 0.15827 ± 0.00059721 | +76.1% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.10562 ± 0.00017983 | 0.10519 ± 0.00020433 | +4.6% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.4156 ± 0.0073557 | 1.2361 ± 0.01663 | +6.2% | Within budget | Within budget |

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [9c6382807b](https://github.com/cohsh/mVMC/commit/9c6382807b37e12bff225e2de3e0526f4a64d86f) · [Environment](docs/data/environments/env-92016029d9dda7ad48437d99.json) · [Data](docs/data/2026-12-28-standard-4849868cee778aa4.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.017225 ± 0.00018273 | 0.017572 ± 0.00023979 | -0.3% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 14.781 ± 0.020369 | 13.973 ± 0.014472 | +0.3% | Within budget | Within budget |
| Hubbard 6×6 input | 0.02159 ± 0.00016354 | 0.021561 ± 6.9681e-05 | -0.3% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.51496 ± 0.00017006 | 0.2243 ± 0.00032992 | +79.3% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.091805 ± 0.00023707 | 0.089812 ± 6.7738e-05 | -0.8% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.7174 ± 0.0090483 | 1.6977 ± 0.009425 | -0.3% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [683c814e84](https://github.com/cohsh/mVMC/commit/683c814e847032e0268451b77ffad0edc8452cd4) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-211faadda110f30c.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.3926 → 1.3995 | 0.52062 → 0.5232 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.3926 → 1.3995 | 0.0017962 → 0.0018051 | — | — |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **reuse, spin, stream** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [683c814e84](https://github.com/cohsh/mVMC/commit/683c814e847032e0268451b77ffad0edc8452cd4) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-983e54039414b1f3.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.3888 → 1.2118 | 0.51919 → 0.453 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.3888 → 1.2118 | 0.0017913 → 0.0015629 | — | — |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · Requested on fork **reuse, spin** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ca4904bc01](https://github.com/cohsh/mVMC/commit/ca4904bc012e3ec542805b8f18edf2318bbdd18e) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-a6fe3faf9e049adb.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.4156 → 1.2361 | 0.52921 → 0.46209 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.4156 → 1.2361 | 0.0018258 → 0.0015943 | — | — |

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [9c6382807b](https://github.com/cohsh/mVMC/commit/9c6382807b37e12bff225e2de3e0526f4a64d86f) · [Environment](docs/data/environments/env-92016029d9dda7ad48437d99.json) · [Data](docs/data/2026-12-28-standard-4849868cee778aa4.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.7174 → 1.6977 | 0.64204 → 0.63465 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.7174 → 1.6977 | 0.0022151 → 0.0021896 | — | — |

## Measurement history

- [2026-12-28T07:16:14Z · standard 2.0.0 · upstream · Requested on fork **reuse, spin, stream** · fbe4d1daeb → 683c814e84](docs/data/2026-12-28-standard-983e54039414b1f3.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T07:10:55Z · standard 2.0.0 · upstream · fbe4d1daeb → 683c814e84](docs/data/2026-12-28-standard-211faadda110f30c.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T05:47:16Z · standard 2.0.0 · upstream · Requested on fork **reuse, spin** · fbe4d1daeb → ca4904bc01](docs/data/2026-12-28-standard-a6fe3faf9e049adb.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T05:42:58Z · standard 2.0.0 · upstream · fbe4d1daeb → ca4904bc01](docs/data/2026-12-28-standard-2ad234c32c247f55.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T03:11:16Z · standard 2.0.0 · upstream · fbe4d1daeb → 3ded840562](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T02:47:25Z · standard 2.0.0 · upstream · fbe4d1daeb → 9c6382807b](docs/data/2026-12-28-standard-4849868cee778aa4.json) · [AMD EPYC 7763](docs/data/environments/env-92016029d9dda7ad48437d99.json) — Inconclusive
- [2026-12-28T02:42:05Z · standard 1.0.0 · upstream · fbe4d1daeb → 9c6382807b](docs/data/2026-12-28-standard-fa551035bce7eeb0.json) · [AMD EPYC 7763](docs/data/environments/env-92016029d9dda7ad48437d99.json) — Not comparable
- [2026-12-28T02:23:43Z · smoke 1.0.0 · stable · 17be5b8b3a → 9c6382807b](docs/data/2026-12-28-smoke-bc858348bb2975bf.json) · [AMD EPYC 7763](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) — Inconclusive
- [2026-12-28T02:06:50Z · standard 1.0.0 · upstream · fbe4d1daeb → 17be5b8b3a](docs/data/2026-12-28-standard-5c6014956a33cec4.json) · [AMD EPYC 7763](docs/data/environments/env-92016029d9dda7ad48437d99.json) — Not comparable

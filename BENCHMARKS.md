# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [History](#measurement-history)

## Fixed work against upstream mVMC 1.5.0

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-4e492d24d41b52ae.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 0.974× | 17.953 | 18.441 | 21.59 | 18.81 | +12.9% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.828× | 0.44178 | 0.15621 | 310.17 | 73.96 | +76.2% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.036× | 0.10566 | 0.10196 | 21.44 | 20.46 | +4.6% | 0 | 3 × 32 | 1 × 1 | Inconclusive |
| Hubbard 4×2 fixed state | 1.012× | 1.409 | 1.3918 | 19.90 | 17.48 | +12.2% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.000× | 0.0091592 | 0.0091637 | 12.67 | 12.63 | +0.3% | Identical | 1 input | 1 × 1 | Inconclusive |
| Hubbard 6×6 input | 0.988× | 0.014672 | 0.014853 | 12.78 | 12.64 | +1.1% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-34b039538b7baf3e.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 0.973× | 17.939 | 18.438 | 21.21 | 18.71 | +11.8% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 9.304× | 0.44025 | 0.047317 | 310.17 | 22.71 | +92.7% | 4.7294e-11 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.049× | 0.1051 | 0.10021 | 21.59 | 20.41 | +5.5% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.021× | 1.4532 | 1.4228 | 19.95 | 17.49 | +12.3% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Inconclusive |
| Hubbard 4×2 input | 1.008× | 0.0091912 | 0.0091199 | 12.77 | 12.68 | +0.7% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.012× | 0.014464 | 0.014292 | 12.70 | 12.69 | +0.0% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-4c08e3cef6a80e2b.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 2.291× | 4.8404 | 2.1131 | 2809.63 | 480.15 | +82.9% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.042× | 2.9232 | 2.8066 | 35.15 | 33.95 | +3.4% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.325× | 1.2722 | 0.96036 | 28.82 | 27.43 | +4.8% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 0.999× | 0.0356 | 0.035622 | 12.75 | 12.69 | +0.5% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-301999384ff64b33.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 15.782× | 4.8384 | 0.30657 | 2809.65 | 41.27 | +98.5% | 4.9477e-10 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.041× | 2.9228 | 2.8067 | 35.23 | 34.05 | +3.3% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.323× | 1.2711 | 0.9608 | 28.90 | 27.50 | +4.8% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.004× | 0.035603 | 0.035454 | 12.70 | 12.70 | -0.0% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · Requested on fork **reuse, spin, stream** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [683c814e84](https://github.com/cohsh/mVMC/commit/683c814e847032e0268451b77ffad0edc8452cd4) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-983e54039414b1f3.json)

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

Upstream coverage for [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) — smoke (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-4e492d24d41b52ae.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0091592 ± 6.8562e-05 | 0.0091637 ± 0.00021087 | +0.3% | Inconclusive | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.953 ± 0.010808 | 18.441 ± 0.074 | +12.9% | Within budget | Within budget |
| Hubbard 6×6 input | 0.014672 ± 0.00019851 | 0.014853 ± 0.00034843 | +1.1% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.44178 ± 0.00056417 | 0.15621 ± 0.00035422 | +76.2% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.10566 ± 0.00034944 | 0.10196 ± 0.0011639 | +4.6% | Inconclusive | Within budget |
| Hubbard 4×2 fixed state | 1.409 ± 0.0050102 | 1.3918 ± 0.0055925 | +12.2% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-34b039538b7baf3e.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0091912 ± 0.00023435 | 0.0091199 ± 0.00016932 | +0.7% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.939 ± 0.039161 | 18.438 ± 0.050271 | +11.8% | Within budget | Within budget |
| Hubbard 6×6 input | 0.014464 ± 4.9295e-05 | 0.014292 ± 0.00010109 | +0.0% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.44025 ± 8.5904e-05 | 0.047317 ± 0.00034232 | +92.7% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.1051 ± 0.00013091 | 0.10021 ± 0.00014041 | +5.5% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.4532 ± 0.049084 | 1.4228 ± 0.029978 | +12.3% | Inconclusive | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-4c08e3cef6a80e2b.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.0356 ± 6.7692e-05 | 0.035622 ± 0.00011777 | +0.5% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 4.8404 ± 0.0016349 | 2.1131 ± 0.0034525 | +82.9% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 2.9232 ± 0.0023058 | 2.8066 ± 0.00086979 | +3.4% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 1.2722 ± 0.00067526 | 0.96036 ± 0.0014299 | +4.8% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-301999384ff64b33.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.035603 ± 3.0437e-05 | 0.035454 ± 0.00012696 | -0.0% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 4.8384 ± 0.00084811 | 0.30657 ± 0.00062541 | +98.5% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 2.9228 ± 0.001181 | 2.8067 ± 0.0016889 | +3.3% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 1.2711 ± 0.00070209 | 0.9608 ± 0.0011731 | +4.8% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · Requested on fork **reuse, spin, stream** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [683c814e84](https://github.com/cohsh/mVMC/commit/683c814e847032e0268451b77ffad0edc8452cd4) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-983e54039414b1f3.json) · Linux 4.18.0, x86_64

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

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-4e492d24d41b52ae.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.409 → 1.3918 | 0.52674 → 0.52031 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.409 → 1.3918 | 0.0018173 → 0.0017951 | — | — |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-34b039538b7baf3e.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.4532 → 1.4228 | 0.54325 → 0.53191 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.4532 → 1.4228 | 0.0018743 → 0.0018352 | — | — |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · Requested on fork **reuse, spin, stream** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [683c814e84](https://github.com/cohsh/mVMC/commit/683c814e847032e0268451b77ffad0edc8452cd4) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-983e54039414b1f3.json) · Linux 4.18.0, x86_64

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

- [2026-12-28T08:15:52Z · large 2.0.0 · upstream · Requested on fork **sr-auto-direct** · fbe4d1daeb → bb5a3c17fe](docs/data/2026-12-28-large-301999384ff64b33.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T08:14:08Z · large 2.0.0 · upstream · fbe4d1daeb → bb5a3c17fe](docs/data/2026-12-28-large-4c08e3cef6a80e2b.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T08:11:14Z · standard 2.0.0 · upstream · Requested on fork **sr-auto-direct** · fbe4d1daeb → bb5a3c17fe](docs/data/2026-12-28-standard-34b039538b7baf3e.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T08:04:40Z · standard 2.0.0 · upstream · fbe4d1daeb → bb5a3c17fe](docs/data/2026-12-28-standard-4e492d24d41b52ae.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T07:16:14Z · standard 2.0.0 · upstream · Requested on fork **reuse, spin, stream** · fbe4d1daeb → 683c814e84](docs/data/2026-12-28-standard-983e54039414b1f3.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T07:10:55Z · standard 2.0.0 · upstream · fbe4d1daeb → 683c814e84](docs/data/2026-12-28-standard-211faadda110f30c.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T05:47:16Z · standard 2.0.0 · upstream · Requested on fork **reuse, spin** · fbe4d1daeb → ca4904bc01](docs/data/2026-12-28-standard-a6fe3faf9e049adb.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T05:42:58Z · standard 2.0.0 · upstream · fbe4d1daeb → ca4904bc01](docs/data/2026-12-28-standard-2ad234c32c247f55.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T03:11:16Z · standard 2.0.0 · upstream · fbe4d1daeb → 3ded840562](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T02:47:25Z · standard 2.0.0 · upstream · fbe4d1daeb → 9c6382807b](docs/data/2026-12-28-standard-4849868cee778aa4.json) · [AMD EPYC 7763](docs/data/environments/env-92016029d9dda7ad48437d99.json) — Inconclusive
- [2026-12-28T02:42:05Z · standard 1.0.0 · upstream · fbe4d1daeb → 9c6382807b](docs/data/2026-12-28-standard-fa551035bce7eeb0.json) · [AMD EPYC 7763](docs/data/environments/env-92016029d9dda7ad48437d99.json) — Not comparable
- [2026-12-28T02:23:43Z · smoke 1.0.0 · stable · 17be5b8b3a → 9c6382807b](docs/data/2026-12-28-smoke-bc858348bb2975bf.json) · [AMD EPYC 7763](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) — Inconclusive
- [2026-12-28T02:06:50Z · standard 1.0.0 · upstream · fbe4d1daeb → 17be5b8b3a](docs/data/2026-12-28-standard-5c6014956a33cec4.json) · [AMD EPYC 7763](docs/data/environments/env-92016029d9dda7ad48437d99.json) — Not comparable

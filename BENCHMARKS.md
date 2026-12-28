# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)

## Fixed work against upstream mVMC 1.5.0

### Intel Xeon Gold 6338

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

**Large 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-301999384ff64b33.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 15.782× | 4.8384 | 0.30657 | 2809.65 | 41.27 | +98.5% | 4.9477e-10 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.041× | 2.9228 | 2.8067 | 35.23 | 34.05 | +3.3% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.323× | 1.2711 | 0.9608 | 28.90 | 27.50 | +4.8% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.004× | 0.035603 | 0.035454 | 12.70 | 12.70 | -0.0% | Identical | 1 input | 1 × 1 | Within budget |

[Experimental options](benchmarks/README.md#isolate-an-experimental-algorithm) apply only to eligible cases. Unmarked tables use defaults. Coverage counts default runs only.

Upstream coverage for [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) — smoke (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### Intel Xeon Gold 6338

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

**Large 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-301999384ff64b33.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.035603 ± 3.0437e-05 | 0.035454 ± 0.00012696 | -0.0% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 4.8384 ± 0.00084811 | 0.30657 ± 0.00062541 | +98.5% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 2.9228 ± 0.001181 | 2.8067 ± 0.0016889 | +3.3% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 1.2711 ± 0.00070209 | 0.9608 ± 0.0011731 | +4.8% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-34b039538b7baf3e.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.4532 → 1.4228 | 0.54325 → 0.53191 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.4532 → 1.4228 | 0.0018743 → 0.0018352 | — | — |

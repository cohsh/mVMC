# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)

## Fixed work against upstream mVMC 1.5.0

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [41e50565fe](https://github.com/cohsh/mVMC/commit/41e50565fe0df3ab73566787962859ff9c4300b0) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-cc01c07c9ebe4511.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 0.975× | 17.955 | 18.421 | 21.61 | 18.57 | +14.1% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 9.413× | 0.44025 | 0.046768 | 310.79 | 22.70 | +92.7% | 4.7294e-11 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.050× | 0.10506 | 0.10009 | 21.43 | 20.48 | +4.4% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.010× | 1.4124 | 1.3984 | 19.90 | 17.55 | +11.8% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.002× | 0.0092878 | 0.0092676 | 12.71 | 12.70 | +0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.012× | 0.014373 | 0.014201 | 12.71 | 12.67 | +0.4% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [41e50565fe](https://github.com/cohsh/mVMC/commit/41e50565fe0df3ab73566787962859ff9c4300b0) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-6ea21debd549322e.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 13.628× | 4.8749 | 0.3577 | 2809.48 | 41.17 | +98.5% | 4.9477e-10 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.040× | 2.9702 | 2.8559 | 35.27 | 33.99 | +3.6% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.305× | 1.2964 | 0.99345 | 28.83 | 27.60 | +4.3% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.010× | 0.050015 | 0.04952 | 12.69 | 12.73 | -0.4% | Identical | 1 input | 1 × 1 | Inconclusive |

[Experimental options](benchmarks/README.md#isolate-an-experimental-algorithm) apply only to eligible cases. Unmarked tables use defaults. Coverage counts default runs only.

Upstream coverage for [41e50565fe](https://github.com/cohsh/mVMC/commit/41e50565fe0df3ab73566787962859ff9c4300b0) — smoke (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [41e50565fe](https://github.com/cohsh/mVMC/commit/41e50565fe0df3ab73566787962859ff9c4300b0) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-cc01c07c9ebe4511.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0092878 ± 9.5575e-05 | 0.0092676 ± 0.00013344 | +0.1% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.955 ± 0.040513 | 18.421 ± 0.032267 | +14.1% | Within budget | Within budget |
| Hubbard 6×6 input | 0.014373 ± 7.1203e-05 | 0.014201 ± 0.00011269 | +0.4% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.44025 ± 0.00055449 | 0.046768 ± 0.00028137 | +92.7% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.10506 ± 0.00015418 | 0.10009 ± 7.8238e-05 | +4.4% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.4124 ± 0.0072017 | 1.3984 ± 0.005759 | +11.8% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [41e50565fe](https://github.com/cohsh/mVMC/commit/41e50565fe0df3ab73566787962859ff9c4300b0) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-large-6ea21debd549322e.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.050015 ± 0.014658 | 0.04952 ± 0.0099769 | -0.4% | Inconclusive | Within budget |
| Hubbard 8×8 direct SR | 4.8749 ± 0.033056 | 0.3577 ± 0.036425 | +98.5% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 2.9702 ± 0.024288 | 2.8559 ± 0.012788 | +3.6% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 1.2964 ± 0.01133 | 0.99345 ± 0.014332 | +4.3% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [41e50565fe](https://github.com/cohsh/mVMC/commit/41e50565fe0df3ab73566787962859ff9c4300b0) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-cc01c07c9ebe4511.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.4124 → 1.3984 | 0.52799 → 0.52277 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.4124 → 1.3984 | 0.0018217 → 0.0018036 | — | — |

# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [History](#measurement-history)

## Fixed work against upstream mVMC 1.5.0

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [3ded840562](https://github.com/cohsh/mVMC/commit/3ded840562f755dfd3f6366295567ce493ab35a1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-8dca1e41d686e54d.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization | 0.985× | 17.953 | 18.219 | 21.60 | 18.38 | +14.9% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.757× | 0.44028 | 0.15969 | 311.29 | 73.90 | +76.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 0.967× | 0.11624 | 0.12026 | 21.50 | 20.45 | +4.9% | 0 | 3 × 32 | 1 × 1 | Inconclusive |
| Hubbard 4×2 fixed state | 1.134× | 1.7219 | 1.5184 | 19.88 | 17.63 | +11.3% | 0 | 12 × 32 × 32 | 1 × 1 | Inconclusive |
| Hubbard 4×2 input | 1.057× | 0.010733 | 0.010152 | 12.74 | 12.69 | +0.4% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 0.998× | 0.014389 | 0.014419 | 12.71 | 12.70 | +0.1% | Identical | 1 input | 1 × 1 | Within budget |

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [9c6382807b](https://github.com/cohsh/mVMC/commit/9c6382807b37e12bff225e2de3e0526f4a64d86f) · [Environment](docs/data/environments/env-92016029d9dda7ad48437d99.json) · [Data](docs/data/2026-12-28-standard-4849868cee778aa4.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization | 1.058× | 14.781 | 13.973 | 11.37 | 11.34 | +0.3% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.296× | 0.51496 | 0.2243 | 296.73 | 61.35 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.022× | 0.091805 | 0.089812 | 11.29 | 11.38 | -0.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.012× | 1.7174 | 1.6977 | 11.43 | 11.46 | -0.3% | 0 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 0.980× | 0.017225 | 0.017572 | 11.31 | 11.34 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.001× | 0.02159 | 0.021561 | 11.33 | 11.37 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |

Upstream coverage for [f5217b47f7](https://github.com/cohsh/mVMC/commit/f5217b47f7910f06baa155143686e53f0b1f9c6f) — standard (not measured), smoke (not measured), large (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [3ded840562](https://github.com/cohsh/mVMC/commit/3ded840562f755dfd3f6366295567ce493ab35a1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.010733 ± 0.00046944 | 0.010152 ± 0.00024632 | +0.4% | Within budget | Within budget |
| Hubbard 4×2 optimization | 17.953 ± 0.041159 | 18.219 ± 0.057659 | +14.9% | Within budget | Within budget |
| Hubbard 6×6 input | 0.014389 ± 2.9515e-05 | 0.014419 ± 7.1809e-05 | +0.1% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.44028 ± 0.00024204 | 0.15969 ± 0.00047653 | +76.3% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.11624 ± 0.011271 | 0.12026 ± 0.014677 | +4.9% | Inconclusive | Within budget |
| Hubbard 4×2 fixed state | 1.7219 ± 0.33777 | 1.5184 ± 0.11214 | +11.3% | Inconclusive | Within budget |

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [9c6382807b](https://github.com/cohsh/mVMC/commit/9c6382807b37e12bff225e2de3e0526f4a64d86f) · [Environment](docs/data/environments/env-92016029d9dda7ad48437d99.json) · [Data](docs/data/2026-12-28-standard-4849868cee778aa4.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.017225 ± 0.00018273 | 0.017572 ± 0.00023979 | -0.3% | Within budget | Within budget |
| Hubbard 4×2 optimization | 14.781 ± 0.020369 | 13.973 ± 0.014472 | +0.3% | Within budget | Within budget |
| Hubbard 6×6 input | 0.02159 ± 0.00016354 | 0.021561 ± 6.9681e-05 | -0.3% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.51496 ± 0.00017006 | 0.2243 ± 0.00032992 | +79.3% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.091805 ± 0.00023707 | 0.089812 ± 6.7738e-05 | -0.8% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.7174 ± 0.0090483 | 1.6977 ± 0.009425 | -0.3% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [3ded840562](https://github.com/cohsh/mVMC/commit/3ded840562f755dfd3f6366295567ce493ab35a1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.7219 → 1.5184 | 0.64371 → 0.56764 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.7219 → 1.5184 | 0.0022209 → 0.0019584 | — | — |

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

- [2026-12-28T03:11:16Z · standard 2.0.0 · upstream · fbe4d1daeb → 3ded840562](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · [Intel Xeon Gold 6338](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T02:47:25Z · standard 2.0.0 · upstream · fbe4d1daeb → 9c6382807b](docs/data/2026-12-28-standard-4849868cee778aa4.json) · [AMD EPYC 7763](docs/data/environments/env-92016029d9dda7ad48437d99.json) — Inconclusive
- [2026-12-28T02:42:05Z · standard 1.0.0 · upstream · fbe4d1daeb → 9c6382807b](docs/data/2026-12-28-standard-fa551035bce7eeb0.json) · [AMD EPYC 7763](docs/data/environments/env-92016029d9dda7ad48437d99.json) — Not comparable
- [2026-12-28T02:23:43Z · smoke 1.0.0 · stable · 17be5b8b3a → 9c6382807b](docs/data/2026-12-28-smoke-bc858348bb2975bf.json) · [AMD EPYC 7763](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) — Inconclusive
- [2026-12-28T02:06:50Z · standard 1.0.0 · upstream · fbe4d1daeb → 17be5b8b3a](docs/data/2026-12-28-standard-5c6014956a33cec4.json) · [AMD EPYC 7763](docs/data/environments/env-92016029d9dda7ad48437d99.json) — Not comparable

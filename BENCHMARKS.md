# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [History](#measurement-history)

## Fixed work against upstream mVMC 1.5.0

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [9c6382807b](https://github.com/cohsh/mVMC/commit/9c6382807b37e12bff225e2de3e0526f4a64d86f) · AMD EPYC 7763 64-Core Processor · GNU 10.3.0 · Block update build OFF · [Environment](docs/data/environments/env-92016029d9dda7ad48437d99.json) · [Data](docs/data/2026-12-28-standard-4849868cee778aa4.json)

| Case | Speedup | Base s | Fork s | Base MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization | 1.058× | 14.781 | 13.973 | 11.37 | 11.34 | +0.3% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.296× | 0.51496 | 0.2243 | 296.73 | 61.35 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.022× | 0.091805 | 0.089812 | 11.29 | 11.38 | -0.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.012× | 1.7174 | 1.6977 | 11.43 | 11.46 | -0.3% | 0 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 0.980× | 0.017225 | 0.017572 | 11.31 | 11.34 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.001× | 0.02159 | 0.021561 | 11.33 | 11.37 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |

Upstream coverage for this revision — smoke (not measured), large (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. Both binaries ran in alternating order. Times are medians. Speedup is base time divided by fork time. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

The table includes input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

**Standard · [upstream](docs/data/2026-12-28-standard-4849868cee778aa4.json)** (2026-12-28 UTC). 128 cores, 2 sockets, 257228 MiB, Linux 4.18.0, x86_64. C GNU 10.3.0, CXX GNU 10.3.0, Fortran GNU 10.3.0. BLAS OpenBLAS 0.3.15, LAPACK OpenBLAS 0.3.15, OPENMP GNU OpenMP unknown, PFAPACK PFAPACK unknown.

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| [Hubbard 4×2 input](docs/data/2026-12-28-standard-4849868cee778aa4.json) · upstream · 92016029 | 0.017225 ± 0.00018273 | 0.017572 ± 0.00023979 | -0.3% | Within budget | Within budget |
| [Hubbard 4×2 optimization](docs/data/2026-12-28-standard-4849868cee778aa4.json) · upstream · 92016029 | 14.781 ± 0.020369 | 13.973 ± 0.014472 | +0.3% | Within budget | Within budget |
| [Hubbard 6×6 input](docs/data/2026-12-28-standard-4849868cee778aa4.json) · upstream · 92016029 | 0.02159 ± 0.00016354 | 0.021561 ± 6.9681e-05 | -0.3% | Within budget | Within budget |
| [Hubbard 6×6 direct SR](docs/data/2026-12-28-standard-4849868cee778aa4.json) · upstream · 92016029 | 0.51496 ± 0.00017006 | 0.2243 ± 0.00032992 | +79.3% | Within budget | Within budget |
| [Hubbard 6×6 SR-CG](docs/data/2026-12-28-standard-4849868cee778aa4.json) · upstream · 92016029 | 0.091805 ± 0.00023707 | 0.089812 ± 6.7738e-05 | -0.8% | Within budget | Within budget |
| [Hubbard 4×2 fixed state](docs/data/2026-12-28-standard-4849868cee778aa4.json) · upstream · 92016029 | 1.7174 ± 0.0090483 | 1.6977 ± 0.009425 | -0.3% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| [Hubbard 4×2 fixed state](docs/data/2026-12-28-standard-4849868cee778aa4.json) · upstream · 92016029 · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| [Hubbard 4×2 fixed state](docs/data/2026-12-28-standard-4849868cee778aa4.json) · upstream · 92016029 · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| [Hubbard 4×2 fixed state](docs/data/2026-12-28-standard-4849868cee778aa4.json) · upstream · 92016029 · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.7174 → 1.6977 | 0.64204 → 0.63465 | 0.52879 | 343.71 |
| [Hubbard 4×2 fixed state](docs/data/2026-12-28-standard-4849868cee778aa4.json) · upstream · 92016029 · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.7174 → 1.6977 | 0.0022151 → 0.0021896 | — | — |

## Measurement history

- [2026-12-28T02:47:25Z · standard 2.0.0 · upstream · fbe4d1daeb → 9c6382807b](docs/data/2026-12-28-standard-4849868cee778aa4.json) — Inconclusive
- [2026-12-28T02:42:05Z · standard 1.0.0 · upstream · fbe4d1daeb → 9c6382807b](docs/data/2026-12-28-standard-fa551035bce7eeb0.json) — Not comparable
- [2026-12-28T02:23:43Z · smoke 1.0.0 · stable · 17be5b8b3a → 9c6382807b](docs/data/2026-12-28-smoke-bc858348bb2975bf.json) — Inconclusive
- [2026-12-28T02:06:50Z · standard 1.0.0 · upstream · fbe4d1daeb → 17be5b8b3a](docs/data/2026-12-28-standard-5c6014956a33cec4.json) — Not comparable

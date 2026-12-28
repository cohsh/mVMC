# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [History](#measurement-history)

## Fixed work against upstream mVMC 1.5.0

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [3ded840562](https://github.com/cohsh/mVMC/commit/3ded840562f755dfd3f6366295567ce493ab35a1) · Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz · GNU 8.5.0 · Block update build OFF · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-28-standard-8dca1e41d686e54d.json)

| Case | Speedup | Base s | Fork s | Base MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization | 0.985× | 17.953 | 18.219 | 21.60 | 18.38 | +14.9% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.757× | 0.44028 | 0.15969 | 311.29 | 73.90 | +76.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 0.967× | 0.11624 | 0.12026 | 21.50 | 20.45 | +4.9% | 0 | 3 × 32 | 1 × 1 | Inconclusive |
| Hubbard 4×2 fixed state | 1.134× | 1.7219 | 1.5184 | 19.88 | 17.63 | +11.3% | 0 | 12 × 32 × 32 | 1 × 1 | Inconclusive |
| Hubbard 4×2 input | 1.057× | 0.010733 | 0.010152 | 12.74 | 12.69 | +0.4% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 0.998× | 0.014389 | 0.014419 | 12.71 | 12.70 | +0.1% | Identical | 1 input | 1 × 1 | Within budget |

Upstream coverage for this revision — smoke (not measured), large (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. Both binaries ran in alternating order. Times are medians. Speedup is base time divided by fork time. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

The table includes input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

**Standard · [upstream](docs/data/2026-12-28-standard-8dca1e41d686e54d.json)** (2026-12-28 UTC). 64 cores, 2 sockets, 128509 MiB, Linux 4.18.0, x86_64. C GNU 8.5.0, CXX GNU 8.5.0, Fortran GNU 8.5.0. BLAS (MKL) unknown, GMP 6.1.2, LAPACK (MKL) unknown, MKL unknown, MPFR 3.1.6, OPENMP (GNU OpenMP) 8.5.0, PFAPACK unknown.

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| [Hubbard 4×2 input](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · upstream · b0380bb2 | 0.010733 ± 0.00046944 | 0.010152 ± 0.00024632 | +0.4% | Within budget | Within budget |
| [Hubbard 4×2 optimization](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · upstream · b0380bb2 | 17.953 ± 0.041159 | 18.219 ± 0.057659 | +14.9% | Within budget | Within budget |
| [Hubbard 6×6 input](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · upstream · b0380bb2 | 0.014389 ± 2.9515e-05 | 0.014419 ± 7.1809e-05 | +0.1% | Within budget | Within budget |
| [Hubbard 6×6 direct SR](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · upstream · b0380bb2 | 0.44028 ± 0.00024204 | 0.15969 ± 0.00047653 | +76.3% | Within budget | Within budget |
| [Hubbard 6×6 SR-CG](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · upstream · b0380bb2 | 0.11624 ± 0.011271 | 0.12026 ± 0.014677 | +4.9% | Inconclusive | Within budget |
| [Hubbard 4×2 fixed state](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · upstream · b0380bb2 | 1.7219 ± 0.33777 | 1.5184 ± 0.11214 | +11.3% | Inconclusive | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| [Hubbard 4×2 fixed state](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · upstream · b0380bb2 · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| [Hubbard 4×2 fixed state](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · upstream · b0380bb2 · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| [Hubbard 4×2 fixed state](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · upstream · b0380bb2 · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.7219 → 1.5184 | 0.64371 → 0.56764 | 0.52879 | 343.71 |
| [Hubbard 4×2 fixed state](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · upstream · b0380bb2 · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.7219 → 1.5184 | 0.0022209 → 0.0019584 | — | — |

## Measurement history

- [2026-12-28T03:11:16Z · standard 2.0.0 · upstream · fbe4d1daeb → 3ded840562](docs/data/2026-12-28-standard-8dca1e41d686e54d.json) · [Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz](docs/data/environments/env-b0380bb2457155cb747fab4f.json) — Inconclusive
- [2026-12-28T02:47:25Z · standard 2.0.0 · upstream · fbe4d1daeb → 9c6382807b](docs/data/2026-12-28-standard-4849868cee778aa4.json) · [AMD EPYC 7763 64-Core Processor](docs/data/environments/env-92016029d9dda7ad48437d99.json) — Inconclusive
- [2026-12-28T02:42:05Z · standard 1.0.0 · upstream · fbe4d1daeb → 9c6382807b](docs/data/2026-12-28-standard-fa551035bce7eeb0.json) · [AMD EPYC 7763 64-Core Processor](docs/data/environments/env-92016029d9dda7ad48437d99.json) — Not comparable
- [2026-12-28T02:23:43Z · smoke 1.0.0 · stable · 17be5b8b3a → 9c6382807b](docs/data/2026-12-28-smoke-bc858348bb2975bf.json) · [AMD EPYC 7763 64-Core Processor](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) — Inconclusive
- [2026-12-28T02:06:50Z · standard 1.0.0 · upstream · fbe4d1daeb → 17be5b8b3a](docs/data/2026-12-28-standard-5c6014956a33cec4.json) · [AMD EPYC 7763 64-Core Processor](docs/data/environments/env-92016029d9dda7ad48437d99.json) — Not comparable

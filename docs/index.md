---
layout: null
title: mVMC benchmark results
---
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>mVMC benchmark results</title>
<style>
body { max-width: 78rem; margin: 1rem auto; padding: 0 1rem; background: white; color: black; font: 16px/1.5 system-ui, sans-serif }
h2 { font-size: 1.2rem; margin: 1em 0 .4em }
table { display: block; overflow-x: auto; border-collapse: collapse; font-variant-numeric: tabular-nums }
td, th { border: 1px solid #aaa; padding: .3em .55em; white-space: nowrap }
</style>

## Benchmark results

Unofficial C fork of [mVMC](https://github.com/issp-center-dev/mVMC). [Repository](https://github.com/cohsh/mVMC) · [Conditions and history](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md) · [Reproduction](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md)

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [9c6382807b](https://github.com/cohsh/mVMC/commit/9c6382807b37e12bff225e2de3e0526f4a64d86f) · AMD EPYC 7763 64-Core Processor · GNU 10.3.0 · Block update build OFF · [Environment](data/environments/env-92016029d9dda7ad48437d99.json) · [Data](data/2026-12-28-standard-4849868cee778aa4.json)

| Case | Speedup | Base s | Fork s | Base MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization | 1.058× | 14.781 | 13.973 | 11.37 | 11.34 | +0.3% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.296× | 0.51496 | 0.2243 | 296.73 | 61.35 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.022× | 0.091805 | 0.089812 | 11.29 | 11.38 | -0.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.012× | 1.7174 | 1.6977 | 11.43 | 11.46 | -0.3% | 0 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 0.980× | 0.017225 | 0.017572 | 11.31 | 11.34 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.001× | 0.02159 | 0.021561 | 11.33 | 11.37 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |

Upstream coverage for this revision — smoke (not measured), large (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. Both binaries ran in alternating order. Times are medians. Speedup is base time divided by fork time. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md#time-to-precision) for independent replicas.

## Key changes from upstream

- Real stochastic reconfiguration (SR) uses real moments throughout matrix assembly, reducing [workspace memory](https://github.com/cohsh/mVMC/blob/develop/src/mVMC/setmemory.c). See the [fixed-work comparison](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md).
- MPI ranks retain only their assigned samples in canonical runs without BackFlow or Lanczos corrections.
- Ordinary fixed-spin sampling and SR with antiparallel pairs retain configurations with [singular projection components](https://github.com/cohsh/mVMC/blob/develop/skills/mvmc-validation/references/dimer.md) when the total amplitude is nonzero. This path excludes BackFlow and Lanczos.
- Shared real and complex Pfaffian row updates fix an Intel oneAPI crash for general orbitals. Rebuilds rescale uniformly tiny complex matrices and reject nonfinite inverses.
- Log-domain Metropolis decisions avoid overflow. Ordinary measurements and SR reject incomplete batches before reporting observables or solving the system.
- Direct Green functions preserve spin labels, including allowed products of opposite spin flips at fixed spin projection.
- Stabilized Lanczos estimators work with either block-update build setting. Selective repair uses immediate inverse updates.
- [Research tools](https://github.com/cohsh/mVMC/blob/develop/skills/README.md) check inputs and restarts, diagnose SR and sampling, extract correlations and compare costs at a specified statistical precision.
- [Versioned benchmarks](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md) compare the C solver directly with upstream mVMC 1.5.0. Daily checks can reuse a stored control. Published comparisons measure both revisions together.

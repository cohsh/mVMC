---
layout: null
title: mVMC benchmark results
---
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>mVMC benchmark results</title>
<style>
body { max-width: 82rem; margin: 1rem auto; padding: 0 1rem; background: white; color: black; font: 16px/1.5 system-ui, sans-serif }
h2 { font-size: 1.2rem; margin: 1em 0 .4em }
h3 { font-size: 1.05rem; margin: 1em 0 .3em }
p { margin: .45em 0 }
.timing { overflow-x: auto; margin: .5em 0 }
.timing svg { display: block; font: 14px system-ui, sans-serif; font-variant-numeric: tabular-nums }
table { display: block; overflow-x: auto; border-collapse: collapse; font-variant-numeric: tabular-nums }
td, th { border: 1px solid #aaa; padding: .3em; white-space: nowrap }
</style>

## Benchmark results

Unofficial C fork of [mVMC](https://github.com/issp-center-dev/mVMC). [Repository](https://github.com/cohsh/mVMC) · [Conditions and history](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md) · [Reproduction](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md)

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [352c08781e](https://github.com/cohsh/mVMC/commit/352c08781e872ba348e450469a1796d8d277518f) · [Environment](data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](data/2026-12-29-standard-1590f385a7684c6d.json)

<div class="timing"><svg xmlns="http://www.w3.org/2000/svg" role="img" width="819" height="336" viewBox="0 0 819 336">
<title>Fixed work in seconds on equal logarithmic axes</title>
<desc>Below the diagonal the fork is faster. Numbers identify table rows. Only comparable fixed-work times are plotted.</desc>
<line x1="75.47" y1="16.00" x2="75.47" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="272.53" x2="332.00" y2="272.53" stroke="#ccc" stroke-dasharray="none"/>
<text x="75.47" y="298.00" text-anchor="middle">0.01</text>
<text x="61.00" y="276.53" text-anchor="end">0.01</text>
<line x1="137.74" y1="16.00" x2="137.74" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="210.26" x2="332.00" y2="210.26" stroke="#ccc" stroke-dasharray="none"/>
<text x="137.74" y="298.00" text-anchor="middle">0.1</text>
<text x="61.00" y="214.26" text-anchor="end">0.1</text>
<line x1="200.00" y1="16.00" x2="200.00" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="148.00" x2="332.00" y2="148.00" stroke="#ccc" stroke-dasharray="none"/>
<text x="200.00" y="298.00" text-anchor="middle">1</text>
<text x="61.00" y="152.00" text-anchor="end">1</text>
<line x1="262.26" y1="16.00" x2="262.26" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="85.74" x2="332.00" y2="85.74" stroke="#ccc" stroke-dasharray="none"/>
<text x="262.26" y="298.00" text-anchor="middle">10</text>
<text x="61.00" y="89.74" text-anchor="end">10</text>
<line x1="324.53" y1="16.00" x2="324.53" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="23.47" x2="332.00" y2="23.47" stroke="#ccc" stroke-dasharray="none"/>
<text x="324.53" y="298.00" text-anchor="middle">100</text>
<text x="61.00" y="27.47" text-anchor="end">100</text>
<line x1="68.00" y1="16.00" x2="68.00" y2="280.00" stroke="black" stroke-dasharray="none"/>
<line x1="68.00" y1="280.00" x2="332.00" y2="280.00" stroke="black" stroke-dasharray="none"/>
<text x="200.00" y="323.00" text-anchor="middle">Upstream mVMC 1.5.0 (s)</text>
<text x="14.00" y="148.00" text-anchor="middle" transform="rotate(-90 14 148)">Fork (s)</text>
<line x1="68.00" y1="280.00" x2="332.00" y2="16.00" stroke="#555" stroke-dasharray="none"/>
<text x="338.00" y="20.00" text-anchor="start">1×</text>
<line x1="86.74" y1="280.00" x2="332.00" y2="34.74" stroke="#555" stroke-dasharray="6 3"/>
<text x="338.00" y="38.74" text-anchor="start">2×</text>
<line x1="111.52" y1="280.00" x2="332.00" y2="59.52" stroke="#555" stroke-dasharray="3 3"/>
<text x="338.00" y="63.52" text-anchor="start">5×</text>
<line x1="130.26" y1="280.00" x2="332.00" y2="78.26" stroke="#555" stroke-dasharray="1 3"/>
<text x="338.00" y="82.26" text-anchor="start">10×</text>
<line x1="272.82" y1="87.51" x2="272.82" y2="74.51" stroke="#777" stroke-dasharray="none"/>
<text x="272.82" y="78.51" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="272.82" cy="87.51" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 1.578×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">1.578×</text>
<line x1="182.05" y1="188.88" x2="182.05" y2="175.88" stroke="#777" stroke-dasharray="none"/>
<text x="182.05" y="179.88" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="182.05" cy="188.88" r="3.5"><title>Hubbard 6×6 direct SR 2.334×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">2.334×</text>
<line x1="135.31" y1="217.03" x2="135.31" y2="204.03" stroke="#777" stroke-dasharray="none"/>
<text x="135.31" y="208.03" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="135.31" cy="217.03" r="3.5"><title>Hubbard 6×6 SR-CG 1.174×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 6×6 SR-CG</text>
<text x="811.00" y="89.00" text-anchor="end">1.174×</text>
<line x1="214.20" y1="135.08" x2="214.20" y2="122.08" stroke="#777" stroke-dasharray="none"/>
<text x="214.20" y="126.08" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="214.20" cy="135.08" r="3.5"><title>Hubbard 4×2 fixed state 1.048×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 4×2 fixed state</text>
<text x="811.00" y="112.00" text-anchor="end">1.048×</text>
<line x1="90.59" y1="257.53" x2="90.59" y2="270.53" stroke="#777" stroke-dasharray="none"/>
<text x="90.59" y="274.53" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="90.59" cy="257.53" r="3.5"><title>Hubbard 4×2 input 1.004×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 4×2 input</text>
<text x="811.00" y="135.00" text-anchor="end">1.004×</text>
<line x1="95.88" y1="252.13" x2="95.88" y2="239.13" stroke="#777" stroke-dasharray="none"/>
<text x="95.88" y="243.13" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="95.88" cy="252.13" r="3.5"><title>Hubbard 6×6 input 1.000×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard 6×6 input</text>
<text x="811.00" y="158.00" text-anchor="end">1.000×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.578× | 14.773 | 9.3638 | 11.53 | 11.44 | +0.7% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.334× | 0.51479 | 0.22053 | 296.68 | 61.38 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.174× | 0.091406 | 0.077859 | 11.49 | 11.49 | +0.1% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.048× | 1.6904 | 1.6125 | 11.58 | 11.56 | +0.2% | 5.0132e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.004× | 0.017489 | 0.017412 | 11.47 | 11.44 | +0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.000× | 0.021266 | 0.021266 | 11.50 | 11.49 | +0.1% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [352c08781e](https://github.com/cohsh/mVMC/commit/352c08781e872ba348e450469a1796d8d277518f) · [Environment](data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](data/2026-12-29-large-9d94ee3fac4e3ffe.json)

<div class="timing"><svg xmlns="http://www.w3.org/2000/svg" role="img" width="768" height="336" viewBox="0 0 768 336">
<title>Fixed work in seconds on equal logarithmic axes</title>
<desc>Below the diagonal the fork is faster. Numbers identify table rows. Only comparable fixed-work times are plotted.</desc>
<line x1="77.78" y1="16.00" x2="77.78" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="270.22" x2="332.00" y2="270.22" stroke="#ccc" stroke-dasharray="none"/>
<text x="77.78" y="298.00" text-anchor="middle">0.01</text>
<text x="61.00" y="274.22" text-anchor="end">0.01</text>
<line x1="159.26" y1="16.00" x2="159.26" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="188.74" x2="332.00" y2="188.74" stroke="#ccc" stroke-dasharray="none"/>
<text x="159.26" y="298.00" text-anchor="middle">0.1</text>
<text x="61.00" y="192.74" text-anchor="end">0.1</text>
<line x1="240.74" y1="16.00" x2="240.74" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="107.26" x2="332.00" y2="107.26" stroke="#ccc" stroke-dasharray="none"/>
<text x="240.74" y="298.00" text-anchor="middle">1</text>
<text x="61.00" y="111.26" text-anchor="end">1</text>
<line x1="322.22" y1="16.00" x2="322.22" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="25.78" x2="332.00" y2="25.78" stroke="#ccc" stroke-dasharray="none"/>
<text x="322.22" y="298.00" text-anchor="middle">10</text>
<text x="61.00" y="29.78" text-anchor="end">10</text>
<line x1="68.00" y1="16.00" x2="68.00" y2="280.00" stroke="black" stroke-dasharray="none"/>
<line x1="68.00" y1="280.00" x2="332.00" y2="280.00" stroke="black" stroke-dasharray="none"/>
<text x="200.00" y="323.00" text-anchor="middle">Upstream mVMC 1.5.0 (s)</text>
<text x="14.00" y="148.00" text-anchor="middle" transform="rotate(-90 14 148)">Fork (s)</text>
<line x1="68.00" y1="280.00" x2="332.00" y2="16.00" stroke="#555" stroke-dasharray="none"/>
<text x="338.00" y="20.00" text-anchor="start">1×</text>
<line x1="92.53" y1="280.00" x2="332.00" y2="40.53" stroke="#555" stroke-dasharray="6 3"/>
<text x="338.00" y="44.53" text-anchor="start">2×</text>
<line x1="124.95" y1="280.00" x2="332.00" y2="72.95" stroke="#555" stroke-dasharray="3 3"/>
<text x="338.00" y="76.95" text-anchor="start">5×</text>
<line x1="149.48" y1="280.00" x2="332.00" y2="97.48" stroke="#555" stroke-dasharray="1 3"/>
<text x="338.00" y="101.48" text-anchor="start">10×</text>
<line x1="304.17" y1="67.26" x2="304.17" y2="54.26" stroke="#777" stroke-dasharray="none"/>
<text x="304.17" y="58.26" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="304.17" cy="67.26" r="3.5"><title>Hubbard 8×8 direct SR 1.939×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 8×8 direct SR</text>
<text x="760.00" y="43.00" text-anchor="end">1.939×</text>
<line x1="241.09" y1="122.62" x2="241.09" y2="109.62" stroke="#777" stroke-dasharray="none"/>
<text x="241.09" y="113.62" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="241.09" cy="122.62" r="3.5"><title>Hubbard 8×8 fixed state 1.559×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 8×8 fixed state</text>
<text x="760.00" y="66.00" text-anchor="end">1.559×</text>
<line x1="129.73" y1="218.21" x2="129.73" y2="205.21" stroke="#777" stroke-dasharray="none"/>
<text x="129.73" y="209.21" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="129.73" cy="218.21" r="3.5"><title>Hubbard 8×8 input 0.998×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 8×8 input</text>
<text x="760.00" y="89.00" text-anchor="end">0.998×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="760.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 1.939× | 6.0047 | 3.0965 | 2796.42 | 467.20 | +83.3% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | — | — | — | — | — | — | — | 3 × 128 | 1 × 1 | Not comparable |
| Hubbard 8×8 fixed state | 1.559× | 1.0098 | 0.64781 | 12.61 | 12.52 | +0.7% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 0.998× | 0.043407 | 0.043482 | 11.53 | 11.39 | +1.2% | Identical | 1 input | 1 × 1 | Within budget |

Upstream coverage for [352c08781e](https://github.com/cohsh/mVMC/commit/352c08781e872ba348e450469a1796d8d277518f) — smoke (not measured), large (incomplete), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md#time-to-precision) for independent replicas.

## Key changes from upstream

- For fixed real states, [`green-products`](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#all-site-spin-correlations) reuses matrix products across two-body Green functions. Measuring all spin pairs on an [8×8 Heisenberg lattice](data/2026-12-29-spin-correlations-238551a6db762fae.json) took 9.27 s versus 121.35 s upstream (13.09×). Both runs met the energy and staggered structure factor precision targets with 12 concurrent chains. [Enabling this option alone](data/2026-12-29-spin-correlations-4cd269ab3da31ab7.json) gave 2.33× on the same fork binary.
- Real stochastic reconfiguration (SR) uses real moments throughout matrix assembly, reducing [workspace memory](https://github.com/cohsh/mVMC/blob/develop/src/mVMC/setmemory.c). See the [fixed-work comparison](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md).
- For balanced antiparallel pairs, [optional spin compression](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#discrete-spin-projection) preserves the input quadrature moments.
- [Streaming](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#streaming-diagnostics) keeps two configurations in unblocked serial real calculations. For fixed states, `checked-fixed` can refine a sampled inverse and check the signed Pfaffian before reuse. In the [8×8 Hubbard comparison](data/2026-12-28-large-ad3b2632dc45a3fb.json), the fork with this option took 0.706 s versus 1.272 s upstream for the same work. See also the [default run](data/2026-12-28-large-a015541fafb65927.json).
- [Optional charge inversion](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#charge-inversion-at-half-filling) exchanges empty and doubly occupied sites in half-filled real measurements. It reduced the scatter of density estimates across 12 chains in the 8×8 example. The upstream sampler missed the precision target, leaving the time ratio unresolved.
- [Sample-space SR](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#stored-sr-columns) supports real and complex canonical states with stored derivatives and one chain per rank. The fork with `sr-auto-direct` took 0.233 s and 41.4 MiB for [three serial 8×8 Hubbard steps](data/2026-12-29-large-4eb985d14db1ecf4.json), versus 4.862 s and 2,809.6 MiB upstream. This measures fixed work. See the [default run](data/2026-12-29-large-979d99db167986b7.json) and [precision study](https://github.com/cohsh/mVMC/blob/develop/benchmarks/SAMPLE_SR.md).
- For SR-CG, `MVMC_SR_SOLVER=auto` weighs sample and parameter dimensions, local memory, collective communication and the CG iteration limit. One rank factors the reduced matrix. [Serial and MPI tests](https://github.com/cohsh/mVMC/blob/develop/test/python/runtest_nsrcg_nstore.py) check updates against direct SR and verify retries after residual rejection.
- Fixed-spin single-electron proposals and real transfer energies [sum only affected correlation terms](https://github.com/cohsh/mVMC/blob/develop/src/mVMC/projection.c) in index order for large tables without doublon–holon factors. Only accepted moves update the chain. See the [full recount test](https://github.com/cohsh/mVMC/blob/develop/test/projection_update_unit.c) and [fixed-state timings](data/2026-12-28-large-3da7ba6b5b86ffca.json).
- [Paired pivots](https://github.com/cohsh/mVMC/blob/develop/src/mVMC/include/small_skew.h) can compute the Pfaffian and inverse together for real spin-major matrices up to order eight. The [cofactor tests](https://github.com/cohsh/mVMC/blob/develop/test/full_skew_recovery_unit.c) check signs, both inverse products and fallback to the full factorization. See the [incremental comparison](data/2026-12-28-standard-2c19dd0254e18877.json) and [combined options against upstream](data/2026-12-28-standard-dde38c5a1b6e8e1c.json).
- [Single-rank SR-CG](https://github.com/cohsh/mVMC/blob/develop/src/mVMC/stcopt_cg_impl.c) writes covariance products directly to the output vector. Eligible [large serial real solves](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#isolate-an-experimental-algorithm) reuse eight derivative columns at a time and check the residual at full width. See the [comparison with the prior default](data/2026-12-28-large-2ab6f66749675851.json) and [upstream comparison](data/2026-12-28-large-3da7ba6b5b86ffca.json). Check iteration counts when changing BLAS libraries.
- [Real canonical rebuilds](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#isolate-an-experimental-algorithm) can use a half-size determinant when both occupied same-spin blocks vanish exactly. Singular and ill-conditioned blocks retain the full skew treatment.
- MPI ranks retain only their assigned samples in canonical runs without BackFlow or Lanczos corrections.
- Ordinary fixed-spin sampling and SR with antiparallel pairs retain configurations with [singular projection components](https://github.com/cohsh/mVMC/blob/develop/skills/mvmc-validation/references/dimer.md) when the total amplitude is nonzero. This path excludes BackFlow and Lanczos.
- Accepted single-electron moves accumulate up to four inverse rows at a time in the original order. Full skew factorizations gather only the upper triangle. On an EPYC 7763, fixed-state 8×8 Hubbard measurements showed a [1.028× speedup over the preceding version](data/2026-12-29-large-27be02620bd8bd29.json) and [1.559× over upstream](data/2026-12-29-large-9d94ee3fac4e3ffe.json) at fixed work. Two bins from one seed cannot establish time to equal precision.
- Shared real and complex Pfaffian row updates fix an Intel oneAPI crash for general orbitals. Rebuilds rescale uniformly tiny complex matrices and reject nonfinite inverses.
- Log-domain Metropolis decisions avoid overflow. Ordinary measurements and SR reject incomplete batches before reporting observables or solving the system.
- Direct Green functions preserve spin labels, including paired spin flips at fixed spin projection. Ordinary real measurements with real projection weights and fixed-spin real SR without optimized translations can use the real inverse directly.
- Stabilized Lanczos estimators work with either block-update build setting. Selective repair uses immediate inverse updates.
- [Research tools](https://github.com/cohsh/mVMC/blob/develop/skills/README.md) check inputs and restarts, diagnose SR and sampling, extract correlations and compare costs at a specified statistical precision.
- [Versioned benchmarks](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md) compare the C solver directly with upstream mVMC 1.5.0. Daily checks can reuse a stored control. Published comparisons measure both revisions together.

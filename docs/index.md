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

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ce9b62173a](https://github.com/cohsh/mVMC/commit/ce9b62173a61c8da7a00db80c1618dbd979303dd) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-28-standard-954618764cd6e0a4.json)

<div class="timing"><svg xmlns="http://www.w3.org/2000/svg" role="img" width="819" height="336" viewBox="0 0 819 336">
<title>Fixed work in seconds on equal logarithmic axes</title>
<desc>Below the diagonal the fork is faster. Numbers identify table rows. Only comparable fixed-work times are plotted.</desc>
<line x1="74.05" y1="16.00" x2="74.05" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="273.95" x2="332.00" y2="273.95" stroke="#ccc" stroke-dasharray="none"/>
<text x="74.05" y="298.00" text-anchor="middle">0.001</text>
<text x="61.00" y="277.95" text-anchor="end">0.001</text>
<line x1="124.43" y1="16.00" x2="124.43" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="223.57" x2="332.00" y2="223.57" stroke="#ccc" stroke-dasharray="none"/>
<text x="124.43" y="298.00" text-anchor="middle">0.01</text>
<text x="61.00" y="227.57" text-anchor="end">0.01</text>
<line x1="174.81" y1="16.00" x2="174.81" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="173.19" x2="332.00" y2="173.19" stroke="#ccc" stroke-dasharray="none"/>
<text x="174.81" y="298.00" text-anchor="middle">0.1</text>
<text x="61.00" y="177.19" text-anchor="end">0.1</text>
<line x1="225.19" y1="16.00" x2="225.19" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="122.81" x2="332.00" y2="122.81" stroke="#ccc" stroke-dasharray="none"/>
<text x="225.19" y="298.00" text-anchor="middle">1</text>
<text x="61.00" y="126.81" text-anchor="end">1</text>
<line x1="275.57" y1="16.00" x2="275.57" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="72.43" x2="332.00" y2="72.43" stroke="#ccc" stroke-dasharray="none"/>
<text x="275.57" y="298.00" text-anchor="middle">10</text>
<text x="61.00" y="76.43" text-anchor="end">10</text>
<line x1="325.95" y1="16.00" x2="325.95" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="22.05" x2="332.00" y2="22.05" stroke="#ccc" stroke-dasharray="none"/>
<text x="325.95" y="298.00" text-anchor="middle">100</text>
<text x="61.00" y="26.05" text-anchor="end">100</text>
<line x1="68.00" y1="16.00" x2="68.00" y2="280.00" stroke="black" stroke-dasharray="none"/>
<line x1="68.00" y1="280.00" x2="332.00" y2="280.00" stroke="black" stroke-dasharray="none"/>
<text x="200.00" y="323.00" text-anchor="middle">Upstream mVMC 1.5.0 (s)</text>
<text x="14.00" y="148.00" text-anchor="middle" transform="rotate(-90 14 148)">Fork (s)</text>
<line x1="68.00" y1="280.00" x2="332.00" y2="16.00" stroke="#555" stroke-dasharray="none"/>
<text x="338.00" y="20.00" text-anchor="start">1×</text>
<line x1="83.17" y1="280.00" x2="332.00" y2="31.17" stroke="#555" stroke-dasharray="6 3"/>
<text x="338.00" y="35.17" text-anchor="start">2×</text>
<line x1="103.22" y1="280.00" x2="332.00" y2="51.22" stroke="#555" stroke-dasharray="3 3"/>
<text x="338.00" y="55.22" text-anchor="start">5×</text>
<line x1="118.38" y1="280.00" x2="332.00" y2="66.38" stroke="#555" stroke-dasharray="1 3"/>
<text x="338.00" y="70.38" text-anchor="start">10×</text>
<line x1="288.33" y1="68.11" x2="288.33" y2="55.11" stroke="#777" stroke-dasharray="none"/>
<text x="288.33" y="59.11" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="288.33" cy="68.11" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 1.471×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">1.471×</text>
<line x1="209.59" y1="163.74" x2="209.59" y2="150.74" stroke="#777" stroke-dasharray="none"/>
<text x="209.59" y="154.74" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="209.59" cy="163.74" r="3.5"><title>Hubbard 6×6 direct SR 3.183×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">3.183×</text>
<line x1="175.92" y1="175.57" x2="175.92" y2="162.57" stroke="#777" stroke-dasharray="none"/>
<text x="175.92" y="166.57" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="175.92" cy="175.57" r="3.5"><title>Hubbard 6×6 SR-CG 1.173×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 6×6 SR-CG</text>
<text x="811.00" y="89.00" text-anchor="end">1.173×</text>
<line x1="233.62" y1="115.24" x2="233.62" y2="102.24" stroke="#777" stroke-dasharray="none"/>
<text x="233.62" y="106.24" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="233.62" cy="115.24" r="3.5"><title>Hubbard 4×2 fixed state 1.040×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 4×2 fixed state</text>
<text x="811.00" y="112.00" text-anchor="end">1.040×</text>
<line x1="123.00" y1="225.33" x2="123.00" y2="238.33" stroke="#777" stroke-dasharray="none"/>
<text x="123.00" y="242.33" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="123.00" cy="225.33" r="3.5"><title>Hubbard 4×2 input 1.015×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 4×2 input</text>
<text x="811.00" y="135.00" text-anchor="end">1.015×</text>
<line x1="132.85" y1="215.52" x2="132.85" y2="202.52" stroke="#777" stroke-dasharray="none"/>
<text x="132.85" y="206.52" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="132.85" cy="215.52" r="3.5"><title>Hubbard 6×6 input 1.017×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard 6×6 input</text>
<text x="811.00" y="158.00" text-anchor="end">1.017×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.471× | 17.918 | 12.181 | 21.18 | 18.70 | +11.7% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 3.183× | 0.49022 | 0.15402 | 308.46 | 74.65 | +75.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.173× | 0.10521 | 0.089713 | 21.57 | 20.39 | +5.5% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.040× | 1.47 | 1.4134 | 19.90 | 17.48 | +12.2% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Inconclusive |
| Hubbard 4×2 input | 1.015× | 0.0093671 | 0.0092262 | 12.69 | 12.61 | +0.6% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.017× | 0.014692 | 0.014449 | 12.68 | 12.68 | +0.0% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ce9b62173a](https://github.com/cohsh/mVMC/commit/ce9b62173a61c8da7a00db80c1618dbd979303dd) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-28-large-a015541fafb65927.json)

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
<line x1="306.51" y1="74.59" x2="306.51" y2="61.59" stroke="#777" stroke-dasharray="none"/>
<text x="306.51" y="65.59" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="306.51" cy="74.59" r="3.5"><title>Hubbard 8×8 direct SR 2.548×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 8×8 direct SR</text>
<text x="760.00" y="43.00" text-anchor="end">2.548×</text>
<line x1="278.80" y1="80.11" x2="278.80" y2="67.11" stroke="#777" stroke-dasharray="none"/>
<text x="278.80" y="71.11" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="278.80" cy="80.11" r="3.5"><title>Hubbard 8×8 SR-CG 1.361×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 8×8 SR-CG</text>
<text x="760.00" y="66.00" text-anchor="end">1.361×</text>
<line x1="249.33" y1="116.16" x2="249.33" y2="103.16" stroke="#777" stroke-dasharray="none"/>
<text x="249.33" y="107.16" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="249.33" cy="116.16" r="3.5"><title>Hubbard 8×8 fixed state 1.639×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 8×8 fixed state</text>
<text x="760.00" y="89.00" text-anchor="end">1.639×</text>
<line x1="122.97" y1="225.46" x2="122.97" y2="212.46" stroke="#777" stroke-dasharray="none"/>
<text x="122.97" y="216.46" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="122.97" cy="225.46" r="3.5"><title>Hubbard 8×8 input 1.012×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 8×8 input</text>
<text x="760.00" y="112.00" text-anchor="end">1.012×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="760.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 2.548× | 6.414 | 2.5173 | 2808.68 | 478.82 | +83.0% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.361× | 2.9311 | 2.1538 | 35.34 | 33.73 | +4.5% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.639× | 1.2747 | 0.77757 | 28.74 | 27.52 | +4.3% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.012× | 0.035865 | 0.035425 | 12.71 | 12.71 | +0.0% | Identical | 1 input | 1 × 1 | Within budget |

Upstream coverage for [ce9b62173a](https://github.com/cohsh/mVMC/commit/ce9b62173a61c8da7a00db80c1618dbd979303dd) — smoke (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md#time-to-precision) for independent replicas.

## Key changes from upstream

- Real stochastic reconfiguration (SR) uses real moments throughout matrix assembly, reducing [workspace memory](https://github.com/cohsh/mVMC/blob/develop/src/mVMC/setmemory.c). See the [fixed-work comparison](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md).
- For balanced antiparallel pairs, [optional spin compression](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#discrete-spin-projection) preserves the input quadrature moments.
- [Streaming](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#streaming-diagnostics) keeps two configurations in unblocked serial real calculations. For fixed states, `checked-fixed` can refine a sampled inverse and check the signed Pfaffian before reuse. In the [8×8 Hubbard comparison](data/2026-12-28-large-ad3b2632dc45a3fb.json), the fork with this option took 0.706 s versus 1.272 s upstream for the same work. See also the [default run](data/2026-12-28-large-a015541fafb65927.json).
- [Optional charge inversion](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#charge-inversion-at-half-filling) exchanges empty and doubly occupied sites in half-filled real measurements. It reduced the scatter of density estimates across 12 chains in the 8×8 example. The upstream sampler missed the precision target, leaving the time ratio unresolved.
- [Sample-space SR](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#stored-sr-columns) can now use the original direct inputs. For real single-rank runs with stored derivatives and at least twice as many active directions as samples, `sr-auto-direct` checks the original equation and retries rejected steps with dense SR. See [trajectory and precision checks](https://github.com/cohsh/mVMC/blob/develop/benchmarks/SAMPLE_SR.md) and the [combined large run](data/2026-12-28-large-4280f7a005e22648.json).
- For real [SR-CG with independent MPI chains](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#stored-sr-columns), the optional sample-space solver partitions parameter rows and keeps all cross-chain correlations. It checks the original equation and retries with CG if needed. See the [distributed update comparison](https://github.com/cohsh/mVMC/blob/develop/test/python/runtest_nsrcg_nstore.py).
- Fixed-spin single-electron proposals and real transfer energies [sum only affected correlation terms](https://github.com/cohsh/mVMC/blob/develop/src/mVMC/projection.c) in index order for large tables without doublon–holon factors. Only accepted moves update the chain. See the [full recount test](https://github.com/cohsh/mVMC/blob/develop/test/projection_update_unit.c) and [fixed-state timings](data/2026-12-28-large-3da7ba6b5b86ffca.json).
- [Paired pivots](https://github.com/cohsh/mVMC/blob/develop/src/mVMC/include/small_skew.h) can compute the Pfaffian and inverse together for real spin-major matrices up to order eight. The [cofactor tests](https://github.com/cohsh/mVMC/blob/develop/test/full_skew_recovery_unit.c) check signs, both inverse products and fallback to the full factorization. See the [incremental comparison](data/2026-12-28-standard-2c19dd0254e18877.json) and [combined options against upstream](data/2026-12-28-standard-dde38c5a1b6e8e1c.json).
- [Single-rank SR-CG](https://github.com/cohsh/mVMC/blob/develop/src/mVMC/stcopt_cg_impl.c) writes covariance products directly to the output vector. Eligible [large serial real solves](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#isolate-an-experimental-algorithm) reuse eight derivative columns at a time and check the residual at full width. See the [comparison with the prior default](data/2026-12-28-large-2ab6f66749675851.json) and [upstream comparison](data/2026-12-28-large-3da7ba6b5b86ffca.json). Check iteration counts when changing BLAS libraries.
- [Real canonical rebuilds](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#isolate-an-experimental-algorithm) can use a half-size determinant when both occupied same-spin blocks vanish exactly. Singular and ill-conditioned blocks retain the full skew treatment.
- MPI ranks retain only their assigned samples in canonical runs without BackFlow or Lanczos corrections.
- Ordinary fixed-spin sampling and SR with antiparallel pairs retain configurations with [singular projection components](https://github.com/cohsh/mVMC/blob/develop/skills/mvmc-validation/references/dimer.md) when the total amplitude is nonzero. This path excludes BackFlow and Lanczos.
- Shared real and complex Pfaffian row updates fix an Intel oneAPI crash for general orbitals. Rebuilds rescale uniformly tiny complex matrices and reject nonfinite inverses.
- Log-domain Metropolis decisions avoid overflow. Ordinary measurements and SR reject incomplete batches before reporting observables or solving the system.
- Direct Green functions preserve spin labels, including paired spin flips at fixed spin projection. Ordinary real measurements with real projection weights and fixed-spin real SR without optimized translations can use the real inverse directly.
- Stabilized Lanczos estimators work with either block-update build setting. Selective repair uses immediate inverse updates.
- [Research tools](https://github.com/cohsh/mVMC/blob/develop/skills/README.md) check inputs and restarts, diagnose SR and sampling, extract correlations and compare costs at a specified statistical precision.
- [Versioned benchmarks](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md) compare the C solver directly with upstream mVMC 1.5.0. Daily checks can reuse a stored control. Published comparisons measure both revisions together.

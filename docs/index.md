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

**Standard 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [41e50565fe](https://github.com/cohsh/mVMC/commit/41e50565fe0df3ab73566787962859ff9c4300b0) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-28-standard-cc01c07c9ebe4511.json)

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
<line x1="288.38" y1="59.06" x2="288.38" y2="46.06" stroke="#777" stroke-dasharray="none"/>
<text x="288.38" y="50.06" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="288.38" cy="59.06" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 0.975×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">0.975×</text>
<line x1="207.24" y1="189.82" x2="207.24" y2="176.82" stroke="#777" stroke-dasharray="none"/>
<text x="207.24" y="180.82" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="207.24" cy="189.82" r="3.5"><title>Hubbard 6×6 direct SR 9.413×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">9.413×</text>
<line x1="175.89" y1="173.17" x2="175.89" y2="160.17" stroke="#777" stroke-dasharray="none"/>
<text x="175.89" y="164.17" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="175.89" cy="173.17" r="3.5"><title>Hubbard 6×6 SR-CG 1.050×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 6×6 SR-CG</text>
<text x="811.00" y="89.00" text-anchor="end">1.050×</text>
<line x1="232.75" y1="115.47" x2="232.75" y2="102.47" stroke="#777" stroke-dasharray="none"/>
<text x="232.75" y="106.47" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="232.75" cy="115.47" r="3.5"><title>Hubbard 4×2 fixed state 1.010×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 4×2 fixed state</text>
<text x="811.00" y="112.00" text-anchor="end">1.010×</text>
<line x1="122.81" y1="225.24" x2="122.81" y2="238.24" stroke="#777" stroke-dasharray="none"/>
<text x="122.81" y="242.24" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="122.81" cy="225.24" r="3.5"><title>Hubbard 4×2 input 1.002×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 4×2 input</text>
<text x="811.00" y="135.00" text-anchor="end">1.002×</text>
<line x1="132.36" y1="215.90" x2="132.36" y2="202.90" stroke="#777" stroke-dasharray="none"/>
<text x="132.36" y="206.90" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="132.36" cy="215.90" r="3.5"><title>Hubbard 6×6 input 1.012×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard 6×6 input</text>
<text x="811.00" y="158.00" text-anchor="end">1.012×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 0.975× | 17.955 | 18.421 | 21.61 | 18.57 | +14.1% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 9.413× | 0.44025 | 0.046768 | 310.79 | 22.70 | +92.7% | 4.7294e-11 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.050× | 0.10506 | 0.10009 | 21.43 | 20.48 | +4.4% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.010× | 1.4124 | 1.3984 | 19.90 | 17.55 | +11.8% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.002× | 0.0092878 | 0.0092676 | 12.71 | 12.70 | +0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.012× | 0.014373 | 0.014201 | 12.71 | 12.67 | +0.4% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [41e50565fe](https://github.com/cohsh/mVMC/commit/41e50565fe0df3ab73566787962859ff9c4300b0) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-28-large-6ea21debd549322e.json)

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
<line x1="296.80" y1="143.64" x2="296.80" y2="130.64" stroke="#777" stroke-dasharray="none"/>
<text x="296.80" y="134.64" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="296.80" cy="143.64" r="3.5"><title>Hubbard 8×8 direct SR 13.628×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 8×8 direct SR</text>
<text x="760.00" y="43.00" text-anchor="end">13.628×</text>
<line x1="279.26" y1="70.12" x2="279.26" y2="57.12" stroke="#777" stroke-dasharray="none"/>
<text x="279.26" y="61.12" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="279.26" cy="70.12" r="3.5"><title>Hubbard 8×8 SR-CG 1.040×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 8×8 SR-CG</text>
<text x="760.00" y="66.00" text-anchor="end">1.040×</text>
<line x1="249.93" y1="107.49" x2="249.93" y2="94.49" stroke="#777" stroke-dasharray="none"/>
<text x="249.93" y="98.49" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="249.93" cy="107.49" r="3.5"><title>Hubbard 8×8 fixed state 1.305×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 8×8 fixed state</text>
<text x="760.00" y="89.00" text-anchor="end">1.305×</text>
<line x1="134.74" y1="213.61" x2="134.74" y2="200.61" stroke="#777" stroke-dasharray="none"/>
<text x="134.74" y="204.61" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="134.74" cy="213.61" r="3.5"><title>Hubbard 8×8 input 1.010×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 8×8 input</text>
<text x="760.00" y="112.00" text-anchor="end">1.010×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="760.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 13.628× | 4.8749 | 0.3577 | 2809.48 | 41.17 | +98.5% | 4.9477e-10 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.040× | 2.9702 | 2.8559 | 35.27 | 33.99 | +3.6% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.305× | 1.2964 | 0.99345 | 28.83 | 27.60 | +4.3% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.010× | 0.050015 | 0.04952 | 12.69 | 12.73 | -0.4% | Identical | 1 input | 1 × 1 | Inconclusive |

[Experimental options](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#isolate-an-experimental-algorithm) apply only to eligible cases. Unmarked tables use defaults. Coverage counts default runs only.

Upstream coverage for [41e50565fe](https://github.com/cohsh/mVMC/commit/41e50565fe0df3ab73566787962859ff9c4300b0) — smoke (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md#time-to-precision) for independent replicas.

## Key changes from upstream

- Real stochastic reconfiguration (SR) uses real moments throughout matrix assembly, reducing [workspace memory](https://github.com/cohsh/mVMC/blob/develop/src/mVMC/setmemory.c). See the [fixed-work comparison](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md).
- For balanced antiparallel pairs, [optional spin compression](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#discrete-spin-projection) preserves the input quadrature moments.
- [Streaming real SR](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#streaming-diagnostics) retains at most two configurations and shares fully rebuilt sampler matrices. Serial runs can also reuse consecutive identical states. Every visit still contributes to SR.
- [Sample-space SR](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#stored-sr-columns) can now use the original direct inputs. For real single-rank runs with stored derivatives and at least twice as many active directions as samples, `sr-auto-direct` checks the original equation and retries rejected steps with dense SR. See [trajectory and precision checks](https://github.com/cohsh/mVMC/blob/develop/benchmarks/SAMPLE_SR.md).
- Real fixed-spin transfer energies [sum changed correlation factors](https://github.com/cohsh/mVMC/blob/develop/src/mVMC/projection.c) in index order for large parameter tables without doublon–holon factors. A [five-site regression](https://github.com/cohsh/mVMC/blob/develop/test/projection_update_unit.c) checks each legal hop against a full recount.
- [Real canonical rebuilds](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#isolate-an-experimental-algorithm) can use a half-size determinant when both occupied same-spin blocks vanish exactly. Singular and ill-conditioned blocks retain the full skew treatment.
- MPI ranks retain only their assigned samples in canonical runs without BackFlow or Lanczos corrections.
- Ordinary fixed-spin sampling and SR with antiparallel pairs retain configurations with [singular projection components](https://github.com/cohsh/mVMC/blob/develop/skills/mvmc-validation/references/dimer.md) when the total amplitude is nonzero. This path excludes BackFlow and Lanczos.
- Shared real and complex Pfaffian row updates fix an Intel oneAPI crash for general orbitals. Rebuilds rescale uniformly tiny complex matrices and reject nonfinite inverses.
- Log-domain Metropolis decisions avoid overflow. Ordinary measurements and SR reject incomplete batches before reporting observables or solving the system.
- Direct Green functions preserve spin labels, including paired spin flips at fixed spin projection. Ordinary real measurements with real projection weights avoid the complex inverse copy.
- Stabilized Lanczos estimators work with either block-update build setting. Selective repair uses immediate inverse updates.
- [Research tools](https://github.com/cohsh/mVMC/blob/develop/skills/README.md) check inputs and restarts, diagnose SR and sampling, extract correlations and compare costs at a specified statistical precision.
- [Versioned benchmarks](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md) compare the C solver directly with upstream mVMC 1.5.0. Daily checks can reuse a stored control. Published comparisons measure both revisions together.

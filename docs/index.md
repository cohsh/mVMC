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

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [78596335d8](https://github.com/cohsh/mVMC/commit/78596335d88135ae50c23f3c2c849c7cdd86aa00) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-29-standard-e8364b54261ef5d8.json)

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
<line x1="288.32" y1="67.80" x2="288.32" y2="54.80" stroke="#777" stroke-dasharray="none"/>
<text x="288.32" y="58.80" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="288.32" cy="67.80" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 1.449×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">1.449×</text>
<line x1="210.50" y1="161.55" x2="210.50" y2="148.55" stroke="#777" stroke-dasharray="none"/>
<text x="210.50" y="152.55" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="210.50" cy="161.55" r="3.5"><title>Hubbard 6×6 direct SR 3.002×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">3.002×</text>
<line x1="177.63" y1="173.79" x2="177.63" y2="160.79" stroke="#777" stroke-dasharray="none"/>
<text x="177.63" y="164.79" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="177.63" cy="173.79" r="3.5"><title>Hubbard 6×6 SR-CG 1.169×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 6×6 SR-CG</text>
<text x="811.00" y="89.00" text-anchor="end">1.169×</text>
<line x1="243.21" y1="105.28" x2="243.21" y2="92.28" stroke="#777" stroke-dasharray="none"/>
<text x="243.21" y="96.28" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="243.21" cy="105.28" r="3.5"><title>Hubbard 4×2 fixed state 1.023×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 4×2 fixed state</text>
<text x="811.00" y="112.00" text-anchor="end">1.023×</text>
<line x1="124.33" y1="224.79" x2="124.33" y2="237.79" stroke="#777" stroke-dasharray="none"/>
<text x="124.33" y="241.79" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="124.33" cy="224.79" r="3.5"><title>Hubbard 4×2 input 1.052×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 4×2 input</text>
<text x="811.00" y="135.00" text-anchor="end">1.052×</text>
<line x1="135.85" y1="207.50" x2="135.85" y2="194.50" stroke="#777" stroke-dasharray="none"/>
<text x="135.85" y="198.50" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="135.85" cy="207.50" r="3.5"><title>Hubbard 6×6 input 0.808×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard 6×6 input</text>
<text x="811.00" y="158.00" text-anchor="end">0.808×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.449× | 17.91 | 12.357 | 21.30 | 18.60 | +12.7% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 3.002× | 0.51108 | 0.17022 | 308.67 | 72.50 | +76.5% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.169× | 0.11375 | 0.097307 | 21.48 | 20.36 | +5.2% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.023× | 2.279 | 2.2284 | 19.94 | 17.53 | +12.1% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.052× | 0.0099535 | 0.0094592 | 12.61 | 12.60 | +0.1% | Identical | 1 input | 1 × 1 | Inconclusive |
| Hubbard 6×6 input | 0.808× | 0.016854 | 0.020848 | 12.75 | 12.66 | +0.7% | Identical | 1 input | 1 × 1 | Inconclusive |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [78596335d8](https://github.com/cohsh/mVMC/commit/78596335d88135ae50c23f3c2c849c7cdd86aa00) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-29-large-e3f04491533b427f.json)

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
<line x1="305.60" y1="77.19" x2="305.60" y2="64.19" stroke="#777" stroke-dasharray="none"/>
<text x="305.60" y="68.19" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="305.60" cy="77.19" r="3.5"><title>Hubbard 8×8 direct SR 2.673×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 8×8 direct SR</text>
<text x="760.00" y="43.00" text-anchor="end">2.673×</text>
<line x1="277.66" y1="80.88" x2="277.66" y2="67.88" stroke="#777" stroke-dasharray="none"/>
<text x="277.66" y="71.88" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="277.66" cy="80.88" r="3.5"><title>Hubbard 8×8 SR-CG 1.347×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 8×8 SR-CG</text>
<text x="760.00" y="66.00" text-anchor="end">1.347×</text>
<line x1="249.67" y1="114.86" x2="249.67" y2="101.86" stroke="#777" stroke-dasharray="none"/>
<text x="249.67" y="105.86" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="249.67" cy="114.86" r="3.5"><title>Hubbard 8×8 fixed state 1.595×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 8×8 fixed state</text>
<text x="760.00" y="89.00" text-anchor="end">1.595×</text>
<line x1="122.73" y1="225.23" x2="122.73" y2="212.23" stroke="#777" stroke-dasharray="none"/>
<text x="122.73" y="216.23" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="122.73" cy="225.23" r="3.5"><title>Hubbard 8×8 input 0.999×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 8×8 input</text>
<text x="760.00" y="112.00" text-anchor="end">0.999×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="760.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 2.673× | 6.251 | 2.3387 | 2808.49 | 478.59 | +83.0% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.347× | 2.8382 | 2.1073 | 35.49 | 34.06 | +4.0% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.595× | 1.2869 | 0.80669 | 28.79 | 28.28 | +1.8% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 0.999× | 0.035623 | 0.035659 | 12.74 | 12.64 | +0.8% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF · All site pairs, 64 momenta. Elapsed time for 12 concurrent chains on distinct cores. Layout and peak RSS are per process.

**Spin-Correlations 2.0.0** · Requested on fork **green-products** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [78596335d8](https://github.com/cohsh/mVMC/commit/78596335d88135ae50c23f3c2c849c7cdd86aa00) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-29-spin-correlations-238551a6db762fae.json)

<div class="timing"><svg xmlns="http://www.w3.org/2000/svg" role="img" width="768" height="336" viewBox="0 0 768 336">
<title>Fixed work in seconds on equal logarithmic axes</title>
<desc>Below the diagonal the fork is faster. Numbers identify table rows. Only comparable fixed-work times are plotted.</desc>
<line x1="74.05" y1="16.00" x2="74.05" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="273.95" x2="332.00" y2="273.95" stroke="#ccc" stroke-dasharray="none"/>
<text x="74.05" y="298.00" text-anchor="middle">0.01</text>
<text x="61.00" y="277.95" text-anchor="end">0.01</text>
<line x1="124.43" y1="16.00" x2="124.43" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="223.57" x2="332.00" y2="223.57" stroke="#ccc" stroke-dasharray="none"/>
<text x="124.43" y="298.00" text-anchor="middle">0.1</text>
<text x="61.00" y="227.57" text-anchor="end">0.1</text>
<line x1="174.81" y1="16.00" x2="174.81" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="173.19" x2="332.00" y2="173.19" stroke="#ccc" stroke-dasharray="none"/>
<text x="174.81" y="298.00" text-anchor="middle">1</text>
<text x="61.00" y="177.19" text-anchor="end">1</text>
<line x1="225.19" y1="16.00" x2="225.19" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="122.81" x2="332.00" y2="122.81" stroke="#ccc" stroke-dasharray="none"/>
<text x="225.19" y="298.00" text-anchor="middle">10</text>
<text x="61.00" y="126.81" text-anchor="end">10</text>
<line x1="275.57" y1="16.00" x2="275.57" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="72.43" x2="332.00" y2="72.43" stroke="#ccc" stroke-dasharray="none"/>
<text x="275.57" y="298.00" text-anchor="middle">100</text>
<text x="61.00" y="76.43" text-anchor="end">100</text>
<line x1="325.95" y1="16.00" x2="325.95" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="22.05" x2="332.00" y2="22.05" stroke="#ccc" stroke-dasharray="none"/>
<text x="325.95" y="298.00" text-anchor="middle">1000</text>
<text x="61.00" y="26.05" text-anchor="end">1000</text>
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
<line x1="279.81" y1="124.47" x2="279.81" y2="111.47" stroke="#777" stroke-dasharray="none"/>
<text x="279.81" y="115.47" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="279.81" cy="124.47" r="3.5"><title>Heisenberg-8×8 fixed state 13.092×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Heisenberg-8×8 fixed state</text>
<text x="760.00" y="43.00" text-anchor="end">13.092×</text>
<line x1="99.01" y1="248.70" x2="99.01" y2="235.70" stroke="#777" stroke-dasharray="none"/>
<text x="99.01" y="239.70" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="99.01" cy="248.70" r="3.5"><title>Heisenberg-8×8 input 0.987×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Heisenberg-8×8 input</text>
<text x="760.00" y="66.00" text-anchor="end">0.987×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="760.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Heisenberg-8×8 fixed state | 13.092× | 121.35 | 9.2684 | 25.45 | 24.94 | +2.0% | 1.9326e-11 | 12 × 64 × 32 | 1 × 1 | Within budget |
| Heisenberg-8×8 input | 0.987× | 0.031299 | 0.031714 | 12.70 | 12.71 | -0.0% | Identical | 1 input | 1 × 1 | Within budget |

[Experimental options](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#isolate-an-experimental-algorithm) apply only to eligible cases. Unmarked tables use defaults. Coverage counts default runs only.

Upstream coverage for [78596335d8](https://github.com/cohsh/mVMC/commit/78596335d88135ae50c23f3c2c849c7cdd86aa00) — smoke (not measured), scaling (not measured).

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
- Shared real and complex Pfaffian row updates fix an Intel oneAPI crash for general orbitals. Rebuilds rescale uniformly tiny complex matrices and reject nonfinite inverses.
- Log-domain Metropolis decisions avoid overflow. Ordinary measurements and SR reject incomplete batches before reporting observables or solving the system.
- Direct Green functions preserve spin labels, including paired spin flips at fixed spin projection. Ordinary real measurements with real projection weights and fixed-spin real SR without optimized translations can use the real inverse directly.
- Stabilized Lanczos estimators work with either block-update build setting. Selective repair uses immediate inverse updates.
- [Research tools](https://github.com/cohsh/mVMC/blob/develop/skills/README.md) check inputs and restarts, diagnose SR and sampling, extract correlations and compare costs at a specified statistical precision.
- [Versioned benchmarks](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md) compare the C solver directly with upstream mVMC 1.5.0. Daily checks can reuse a stored control. Published comparisons measure both revisions together.

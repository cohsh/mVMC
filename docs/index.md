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

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [36f8998bc2](https://github.com/cohsh/mVMC/commit/36f8998bc23f3e18e743934484afeba1c16c0da1) · [Environment](data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](data/2026-12-29-standard-09b3f9cf5c4d8a81.json)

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
<line x1="272.78" y1="87.51" x2="272.78" y2="74.51" stroke="#777" stroke-dasharray="none"/>
<text x="272.78" y="78.51" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="272.78" cy="87.51" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 1.576×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">1.576×</text>
<line x1="182.13" y1="188.68" x2="182.13" y2="175.68" stroke="#777" stroke-dasharray="none"/>
<text x="182.13" y="179.68" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="182.13" cy="188.68" r="3.5"><title>Hubbard 6×6 direct SR 2.325×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">2.325×</text>
<line x1="135.55" y1="216.64" x2="135.55" y2="203.64" stroke="#777" stroke-dasharray="none"/>
<text x="135.55" y="207.64" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="135.55" cy="216.64" r="3.5"><title>Hubbard 6×6 SR-CG 1.168×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 6×6 SR-CG</text>
<text x="811.00" y="89.00" text-anchor="end">1.168×</text>
<line x1="214.09" y1="135.21" x2="214.09" y2="122.21" stroke="#777" stroke-dasharray="none"/>
<text x="214.09" y="126.21" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="214.09" cy="135.21" r="3.5"><title>Hubbard 4×2 fixed state 1.049×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 4×2 fixed state</text>
<text x="811.00" y="112.00" text-anchor="end">1.049×</text>
<line x1="90.83" y1="256.46" x2="90.83" y2="269.46" stroke="#777" stroke-dasharray="none"/>
<text x="90.83" y="273.46" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="90.83" cy="256.46" r="3.5"><title>Hubbard 4×2 input 0.974×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 4×2 input</text>
<text x="811.00" y="135.00" text-anchor="end">0.974×</text>
<line x1="96.51" y1="251.51" x2="96.51" y2="238.51" stroke="#777" stroke-dasharray="none"/>
<text x="96.51" y="242.51" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="96.51" cy="251.51" r="3.5"><title>Hubbard 6×6 input 1.001×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard 6×6 input</text>
<text x="811.00" y="158.00" text-anchor="end">1.001×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.576× | 14.752 | 9.3633 | 11.53 | 11.43 | +0.9% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.325× | 0.51638 | 0.22214 | 296.80 | 61.38 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.168× | 0.092231 | 0.078997 | 11.38 | 11.46 | -0.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.049× | 1.6841 | 1.6049 | 11.60 | 11.62 | -0.2% | 5.0132e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 0.974× | 0.017645 | 0.018117 | 11.47 | 11.43 | +0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.001× | 0.021771 | 0.021757 | 11.45 | 11.42 | +0.3% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [36f8998bc2](https://github.com/cohsh/mVMC/commit/36f8998bc23f3e18e743934484afeba1c16c0da1) · [Environment](data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](data/2026-12-29-large-e70ece8fd1ecb35c.json)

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
<line x1="304.13" y1="67.25" x2="304.13" y2="54.25" stroke="#777" stroke-dasharray="none"/>
<text x="304.13" y="58.25" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="304.13" cy="67.25" r="3.5"><title>Hubbard 8×8 direct SR 1.936×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 8×8 direct SR</text>
<text x="760.00" y="43.00" text-anchor="end">1.936×</text>
<line x1="241.02" y1="122.71" x2="241.02" y2="109.71" stroke="#777" stroke-dasharray="none"/>
<text x="241.02" y="113.71" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="241.02" cy="122.71" r="3.5"><title>Hubbard 8×8 fixed state 1.560×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 8×8 fixed state</text>
<text x="760.00" y="66.00" text-anchor="end">1.560×</text>
<line x1="129.61" y1="218.45" x2="129.61" y2="205.45" stroke="#777" stroke-dasharray="none"/>
<text x="129.61" y="209.45" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="129.61" cy="218.45" r="3.5"><title>Hubbard 8×8 input 1.002×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 8×8 input</text>
<text x="760.00" y="89.00" text-anchor="end">1.002×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="760.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 1.936× | 5.9978 | 3.0974 | 2796.51 | 467.17 | +83.3% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | — | — | — | — | — | — | — | 3 × 128 | 1 × 1 | Not comparable |
| Hubbard 8×8 fixed state | 1.560× | 1.0079 | 0.64623 | 12.52 | 12.52 | -0.0% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.002× | 0.043266 | 0.043188 | 11.38 | 11.49 | -0.9% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Models 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [36f8998bc2](https://github.com/cohsh/mVMC/commit/36f8998bc23f3e18e743934484afeba1c16c0da1) · [Environment](data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](data/2026-12-29-models-19dd4835c7fe1e6b.json)

<div class="timing"><svg xmlns="http://www.w3.org/2000/svg" role="img" width="837" height="836" viewBox="0 0 837 836">
<title>Fixed work in seconds on equal logarithmic axes</title>
<desc>Below the diagonal the fork is faster. Numbers identify table rows. Only comparable fixed-work times are plotted.</desc>
<line x1="82.14" y1="16.00" x2="82.14" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="265.86" x2="332.00" y2="265.86" stroke="#ccc" stroke-dasharray="none"/>
<text x="82.14" y="298.00" text-anchor="middle">0.01</text>
<text x="61.00" y="269.86" text-anchor="end">0.01</text>
<line x1="200.00" y1="16.00" x2="200.00" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="148.00" x2="332.00" y2="148.00" stroke="#ccc" stroke-dasharray="none"/>
<text x="200.00" y="298.00" text-anchor="middle">0.1</text>
<text x="61.00" y="152.00" text-anchor="end">0.1</text>
<line x1="317.86" y1="16.00" x2="317.86" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="30.14" x2="332.00" y2="30.14" stroke="#ccc" stroke-dasharray="none"/>
<text x="317.86" y="298.00" text-anchor="middle">1</text>
<text x="61.00" y="34.14" text-anchor="end">1</text>
<line x1="68.00" y1="16.00" x2="68.00" y2="280.00" stroke="black" stroke-dasharray="none"/>
<line x1="68.00" y1="280.00" x2="332.00" y2="280.00" stroke="black" stroke-dasharray="none"/>
<text x="200.00" y="323.00" text-anchor="middle">Upstream mVMC 1.5.0 (s)</text>
<text x="14.00" y="148.00" text-anchor="middle" transform="rotate(-90 14 148)">Fork (s)</text>
<line x1="68.00" y1="280.00" x2="332.00" y2="16.00" stroke="#555" stroke-dasharray="none"/>
<text x="338.00" y="20.00" text-anchor="start">1×</text>
<line x1="103.48" y1="280.00" x2="332.00" y2="51.48" stroke="#555" stroke-dasharray="6 3"/>
<text x="338.00" y="55.48" text-anchor="start">2×</text>
<line x1="150.38" y1="280.00" x2="332.00" y2="98.38" stroke="#555" stroke-dasharray="3 3"/>
<text x="338.00" y="102.38" text-anchor="start">5×</text>
<line x1="185.86" y1="280.00" x2="332.00" y2="133.86" stroke="#555" stroke-dasharray="1 3"/>
<text x="338.00" y="137.86" text-anchor="start">10×</text>
<line x1="226.93" y1="134.90" x2="226.93" y2="159.90" stroke="#777" stroke-dasharray="none"/>
<text x="226.93" y="163.90" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="226.93" cy="134.90" r="3.5"><title>Square Hubbard 6×6, half filled 1.310×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Square Hubbard 6×6, half filled</text>
<text x="829.00" y="43.00" text-anchor="end">1.310×</text>
<line x1="222.45" y1="140.06" x2="197.45" y2="115.06" stroke="#777" stroke-dasharray="none"/>
<text x="197.45" y="119.06" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="222.45" cy="140.06" r="3.5"><title>Square Hubbard 6×6, four holes 1.328×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Square Hubbard 6×6, four holes</text>
<text x="829.00" y="66.00" text-anchor="end">1.328×</text>
<line x1="226.67" y1="134.61" x2="251.67" y2="134.61" stroke="#777" stroke-dasharray="none"/>
<text x="251.67" y="138.61" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="226.67" cy="134.61" r="3.5"><title>Attractive Hubbard 6×6 1.296×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Attractive Hubbard 6×6</text>
<text x="829.00" y="89.00" text-anchor="end">1.296×</text>
<line x1="227.00" y1="134.18" x2="252.00" y2="159.18" stroke="#777" stroke-dasharray="none"/>
<text x="252.00" y="163.18" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="227.00" cy="134.18" r="3.5"><title>Extended Hubbard 6×6 1.294×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Extended Hubbard 6×6</text>
<text x="829.00" y="112.00" text-anchor="end">1.294×</text>
<line x1="232.10" y1="130.21" x2="232.10" y2="93.21" stroke="#777" stroke-dasharray="none"/>
<text x="232.10" y="97.21" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="232.10" cy="130.21" r="3.5"><title>Triangular Hubbard 6×6 1.323×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Triangular Hubbard 6×6</text>
<text x="829.00" y="135.00" text-anchor="end">1.323×</text>
<line x1="215.10" y1="144.35" x2="202.10" y2="131.35" stroke="#777" stroke-dasharray="none"/>
<text x="202.10" y="135.35" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="215.10" cy="144.35" r="3.5"><title>Honeycomb Hubbard 4×4, 32 sites 1.251×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Honeycomb Hubbard 4×4, 32 sites</text>
<text x="829.00" y="158.00" text-anchor="end">1.251×</text>
<line x1="212.63" y1="146.25" x2="212.63" y2="183.25" stroke="#777" stroke-dasharray="none"/>
<text x="212.63" y="187.25" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">7</text>
<circle cx="212.63" cy="146.25" r="3.5"><title>Hubbard chain, 32 sites 1.237×</title></circle>
<text x="399.00" y="181.00" text-anchor="end">7</text>
<text x="412.00" y="181.00" text-anchor="start">Hubbard chain, 32 sites</text>
<text x="829.00" y="181.00" text-anchor="end">1.237×</text>
<line x1="266.10" y1="88.09" x2="266.10" y2="75.09" stroke="#777" stroke-dasharray="none"/>
<text x="266.10" y="79.09" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">8</text>
<circle cx="266.10" cy="88.09" r="3.5"><title>Twisted Hubbard 6×6 1.129×</title></circle>
<text x="399.00" y="204.00" text-anchor="end">8</text>
<text x="412.00" y="204.00" text-anchor="start">Twisted Hubbard 6×6</text>
<text x="829.00" y="204.00" text-anchor="end">1.129×</text>
<line x1="313.45" y1="38.16" x2="313.45" y2="25.16" stroke="#777" stroke-dasharray="none"/>
<text x="313.45" y="29.16" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">9</text>
<circle cx="313.45" cy="38.16" r="3.5"><title>Square Kondo lattice 6×6 1.073×</title></circle>
<text x="399.00" y="227.00" text-anchor="end">9</text>
<text x="412.00" y="227.00" text-anchor="start">Square Kondo lattice 6×6</text>
<text x="829.00" y="227.00" text-anchor="end">1.073×</text>
<line x1="256.03" y1="93.81" x2="243.03" y2="80.81" stroke="#777" stroke-dasharray="none"/>
<text x="243.03" y="84.81" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">10</text>
<circle cx="256.03" cy="93.81" r="3.5"><title>Square J1–J2 Heisenberg 6×6 1.036×</title></circle>
<text x="399.00" y="250.00" text-anchor="end">10</text>
<text x="412.00" y="250.00" text-anchor="start">Square J1–J2 Heisenberg 6×6</text>
<text x="829.00" y="250.00" text-anchor="end">1.036×</text>
<line x1="252.35" y1="97.88" x2="265.35" y2="110.88" stroke="#777" stroke-dasharray="none"/>
<text x="265.35" y="114.88" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">11</text>
<circle cx="252.35" cy="97.88" r="3.5"><title>Triangular Heisenberg 6×6 1.044×</title></circle>
<text x="399.00" y="273.00" text-anchor="end">11</text>
<text x="412.00" y="273.00" text-anchor="start">Triangular Heisenberg 6×6</text>
<text x="829.00" y="273.00" text-anchor="end">1.044×</text>
<line x1="229.67" y1="122.26" x2="204.67" y2="97.26" stroke="#777" stroke-dasharray="none"/>
<text x="204.67" y="101.26" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">12</text>
<circle cx="229.67" cy="122.26" r="3.5"><title>Kagome Heisenberg, 30 sites 1.080×</title></circle>
<text x="399.00" y="296.00" text-anchor="end">12</text>
<text x="412.00" y="296.00" text-anchor="start">Kagome Heisenberg, 30 sites</text>
<text x="829.00" y="296.00" text-anchor="end">1.080×</text>
<line x1="231.70" y1="120.53" x2="194.70" y2="83.53" stroke="#777" stroke-dasharray="none"/>
<text x="194.70" y="87.53" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">13</text>
<circle cx="231.70" cy="120.53" r="3.5"><title>Heisenberg chain, 32 sites 1.086×</title></circle>
<text x="399.00" y="319.00" text-anchor="end">13</text>
<text x="412.00" y="319.00" text-anchor="start">Heisenberg chain, 32 sites</text>
<text x="829.00" y="319.00" text-anchor="end">1.086×</text>
<line x1="235.59" y1="116.04" x2="272.59" y2="153.04" stroke="#777" stroke-dasharray="none"/>
<text x="272.59" y="157.04" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">14</text>
<circle cx="235.59" cy="116.04" r="3.5"><title>Majumdar–Ghosh chain, 32 sites 1.074×</title></circle>
<text x="399.00" y="342.00" text-anchor="end">14</text>
<text x="412.00" y="342.00" text-anchor="start">Majumdar–Ghosh chain, 32 sites</text>
<text x="829.00" y="342.00" text-anchor="end">1.074×</text>
<line x1="190.91" y1="165.29" x2="177.91" y2="152.29" stroke="#777" stroke-dasharray="none"/>
<text x="177.91" y="156.29" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">15</text>
<circle cx="190.91" cy="165.29" r="3.5"><title>XXZ chain, 32 sites 1.174×</title></circle>
<text x="399.00" y="365.00" text-anchor="end">15</text>
<text x="412.00" y="365.00" text-anchor="start">XXZ chain, 32 sites</text>
<text x="829.00" y="365.00" text-anchor="end">1.174×</text>
<line x1="204.24" y1="144.09" x2="179.24" y2="119.09" stroke="#777" stroke-dasharray="none"/>
<text x="179.24" y="123.09" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">16</text>
<circle cx="204.24" cy="144.09" r="3.5"><title>Honeycomb Kitaev, 12 sites 1.006×</title></circle>
<text x="399.00" y="388.00" text-anchor="end">16</text>
<text x="412.00" y="388.00" text-anchor="start">Honeycomb Kitaev, 12 sites</text>
<text x="829.00" y="388.00" text-anchor="end">1.006×</text>
<line x1="175.30" y1="176.16" x2="188.30" y2="189.16" stroke="#777" stroke-dasharray="none"/>
<text x="188.30" y="193.16" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">17</text>
<circle cx="175.30" cy="176.16" r="3.5"><title>Transverse-field Ising, 16 sites 1.070×</title></circle>
<text x="399.00" y="411.00" text-anchor="end">17</text>
<text x="412.00" y="411.00" text-anchor="start">Transverse-field Ising, 16 sites</text>
<text x="829.00" y="411.00" text-anchor="end">1.070×</text>
<line x1="122.73" y1="226.30" x2="122.73" y2="201.30" stroke="#777" stroke-dasharray="none"/>
<text x="122.73" y="205.30" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">18</text>
<circle cx="122.73" cy="226.30" r="3.5"><title>Square Hubbard 6×6, half filled input 1.020×</title></circle>
<text x="399.00" y="434.00" text-anchor="end">18</text>
<text x="412.00" y="434.00" text-anchor="start">Square Hubbard 6×6, half filled input</text>
<text x="829.00" y="434.00" text-anchor="end">1.020×</text>
<line x1="122.50" y1="225.22" x2="122.50" y2="250.22" stroke="#777" stroke-dasharray="none"/>
<text x="122.50" y="254.22" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">19</text>
<circle cx="122.50" cy="225.22" r="3.5"><title>Square Hubbard 6×6, four holes input 0.994×</title></circle>
<text x="399.00" y="457.00" text-anchor="end">19</text>
<text x="412.00" y="457.00" text-anchor="start">Square Hubbard 6×6, four holes input</text>
<text x="829.00" y="457.00" text-anchor="end">0.994×</text>
<line x1="122.07" y1="226.11" x2="97.07" y2="226.11" stroke="#777" stroke-dasharray="none"/>
<text x="97.07" y="230.11" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">20</text>
<circle cx="122.07" cy="226.11" r="3.5"><title>Attractive Hubbard 6×6 input 1.003×</title></circle>
<text x="399.00" y="480.00" text-anchor="end">20</text>
<text x="412.00" y="480.00" text-anchor="start">Attractive Hubbard 6×6 input</text>
<text x="829.00" y="480.00" text-anchor="end">1.003×</text>
<line x1="123.51" y1="224.76" x2="148.51" y2="224.76" stroke="#777" stroke-dasharray="none"/>
<text x="148.51" y="228.76" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">21</text>
<circle cx="123.51" cy="224.76" r="3.5"><title>Extended Hubbard 6×6 input 1.005×</title></circle>
<text x="399.00" y="503.00" text-anchor="end">21</text>
<text x="412.00" y="503.00" text-anchor="start">Extended Hubbard 6×6 input</text>
<text x="829.00" y="503.00" text-anchor="end">1.005×</text>
<line x1="123.61" y1="224.46" x2="98.61" y2="199.46" stroke="#777" stroke-dasharray="none"/>
<text x="98.61" y="203.46" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">22</text>
<circle cx="123.61" cy="224.46" r="3.5"><title>Triangular Hubbard 6×6 input 1.001×</title></circle>
<text x="399.00" y="526.00" text-anchor="end">22</text>
<text x="412.00" y="526.00" text-anchor="start">Triangular Hubbard 6×6 input</text>
<text x="829.00" y="526.00" text-anchor="end">1.001×</text>
<line x1="119.72" y1="227.58" x2="144.72" y2="252.58" stroke="#777" stroke-dasharray="none"/>
<text x="144.72" y="256.58" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">23</text>
<circle cx="119.72" cy="227.58" r="3.5"><title>Honeycomb Hubbard 4×4, 32 sites input 0.986×</title></circle>
<text x="399.00" y="549.00" text-anchor="end">23</text>
<text x="412.00" y="549.00" text-anchor="start">Honeycomb Hubbard 4×4, 32 sites input</text>
<text x="829.00" y="549.00" text-anchor="end">0.986×</text>
<line x1="119.02" y1="229.08" x2="144.02" y2="204.08" stroke="#777" stroke-dasharray="none"/>
<text x="144.02" y="208.08" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">24</text>
<circle cx="119.02" cy="229.08" r="3.5"><title>Hubbard chain, 32 sites input 1.002×</title></circle>
<text x="399.00" y="572.00" text-anchor="end">24</text>
<text x="412.00" y="572.00" text-anchor="start">Hubbard chain, 32 sites input</text>
<text x="829.00" y="572.00" text-anchor="end">1.002×</text>
<line x1="122.58" y1="226.21" x2="97.58" y2="251.21" stroke="#777" stroke-dasharray="none"/>
<text x="97.58" y="255.21" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">25</text>
<circle cx="122.58" cy="226.21" r="3.5"><title>Twisted Hubbard 6×6 input 1.016×</title></circle>
<text x="399.00" y="595.00" text-anchor="end">25</text>
<text x="412.00" y="595.00" text-anchor="start">Twisted Hubbard 6×6 input</text>
<text x="829.00" y="595.00" text-anchor="end">1.016×</text>
<line x1="161.15" y1="187.22" x2="148.15" y2="174.22" stroke="#777" stroke-dasharray="none"/>
<text x="148.15" y="178.22" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">26</text>
<circle cx="161.15" cy="187.22" r="3.5"><title>Square Kondo lattice 6×6 input 1.007×</title></circle>
<text x="399.00" y="618.00" text-anchor="end">26</text>
<text x="412.00" y="618.00" text-anchor="start">Square Kondo lattice 6×6 input</text>
<text x="829.00" y="618.00" text-anchor="end">1.007×</text>
<line x1="125.66" y1="221.68" x2="125.66" y2="184.68" stroke="#777" stroke-dasharray="none"/>
<text x="125.66" y="188.68" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">27</text>
<circle cx="125.66" cy="221.68" r="3.5"><title>Square J1–J2 Heisenberg 6×6 input 0.987×</title></circle>
<text x="399.00" y="641.00" text-anchor="end">27</text>
<text x="412.00" y="641.00" text-anchor="start">Square J1–J2 Heisenberg 6×6 input</text>
<text x="829.00" y="641.00" text-anchor="end">0.987×</text>
<line x1="126.51" y1="221.35" x2="89.51" y2="184.35" stroke="#777" stroke-dasharray="none"/>
<text x="89.51" y="188.35" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">28</text>
<circle cx="126.51" cy="221.35" r="3.5"><title>Triangular Heisenberg 6×6 input 0.997×</title></circle>
<text x="399.00" y="664.00" text-anchor="end">28</text>
<text x="412.00" y="664.00" text-anchor="start">Triangular Heisenberg 6×6 input</text>
<text x="829.00" y="664.00" text-anchor="end">0.997×</text>
<line x1="119.62" y1="229.14" x2="119.62" y2="266.14" stroke="#777" stroke-dasharray="none"/>
<text x="119.62" y="270.14" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">29</text>
<circle cx="119.62" cy="229.14" r="3.5"><title>Kagome Heisenberg, 30 sites input 1.015×</title></circle>
<text x="399.00" y="687.00" text-anchor="end">29</text>
<text x="412.00" y="687.00" text-anchor="start">Kagome Heisenberg, 30 sites input</text>
<text x="829.00" y="687.00" text-anchor="end">1.015×</text>
<line x1="119.88" y1="228.07" x2="156.88" y2="265.07" stroke="#777" stroke-dasharray="none"/>
<text x="156.88" y="269.07" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">30</text>
<circle cx="119.88" cy="228.07" r="3.5"><title>Heisenberg chain, 32 sites input 0.999×</title></circle>
<text x="399.00" y="710.00" text-anchor="end">30</text>
<text x="412.00" y="710.00" text-anchor="start">Heisenberg chain, 32 sites input</text>
<text x="829.00" y="710.00" text-anchor="end">0.999×</text>
<line x1="121.27" y1="227.74" x2="84.27" y2="264.74" stroke="#777" stroke-dasharray="none"/>
<text x="84.27" y="268.74" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">31</text>
<circle cx="121.27" cy="227.74" r="3.5"><title>Majumdar–Ghosh chain, 32 sites input 1.020×</title></circle>
<text x="399.00" y="733.00" text-anchor="end">31</text>
<text x="412.00" y="733.00" text-anchor="start">Majumdar–Ghosh chain, 32 sites input</text>
<text x="829.00" y="733.00" text-anchor="end">1.020×</text>
<line x1="120.01" y1="227.58" x2="169.01" y2="227.58" stroke="#777" stroke-dasharray="none"/>
<text x="169.01" y="231.58" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">32</text>
<circle cx="120.01" cy="227.58" r="3.5"><title>XXZ chain, 32 sites input 0.992×</title></circle>
<text x="399.00" y="756.00" text-anchor="end">32</text>
<text x="412.00" y="756.00" text-anchor="start">XXZ chain, 32 sites input</text>
<text x="829.00" y="756.00" text-anchor="end">0.992×</text>
<line x1="118.59" y1="228.85" x2="118.59" y2="167.85" stroke="#777" stroke-dasharray="none"/>
<text x="118.59" y="171.85" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">33</text>
<circle cx="118.59" cy="228.85" r="3.5"><title>Honeycomb Kitaev, 12 sites input 0.989×</title></circle>
<text x="399.00" y="779.00" text-anchor="end">33</text>
<text x="412.00" y="779.00" text-anchor="start">Honeycomb Kitaev, 12 sites input</text>
<text x="829.00" y="779.00" text-anchor="end">0.989×</text>
<line x1="119.28" y1="230.17" x2="192.28" y2="230.17" stroke="#777" stroke-dasharray="none"/>
<text x="192.28" y="234.17" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">34</text>
<circle cx="119.28" cy="230.17" r="3.5"><title>Transverse-field Ising, 16 sites input 1.029×</title></circle>
<text x="399.00" y="802.00" text-anchor="end">34</text>
<text x="412.00" y="802.00" text-anchor="start">Transverse-field Ising, 16 sites input</text>
<text x="829.00" y="802.00" text-anchor="end">1.029×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="829.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Square Hubbard 6×6, half filled | 1.310× | 0.16924 | 0.12916 | 11.48 | 11.51 | -0.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Hubbard 6×6, four holes | 1.328× | 0.15506 | 0.11678 | 11.47 | 11.46 | +0.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Attractive Hubbard 6×6 | 1.296× | 0.1684 | 0.12989 | 11.49 | 11.42 | +0.6% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Extended Hubbard 6×6 | 1.294× | 0.16947 | 0.131 | 11.47 | 11.51 | -0.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 | 1.323× | 0.18722 | 0.14155 | 11.46 | 11.42 | +0.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Hubbard 4×4, 32 sites | 1.251× | 0.13431 | 0.1074 | 11.41 | 11.49 | -0.7% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Hubbard chain, 32 sites | 1.237× | 0.12799 | 0.10349 | 11.50 | 11.38 | +1.0% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 | 1.129× | 0.3638 | 0.32234 | 11.48 | 11.44 | +0.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 | 1.073× | 0.91756 | 0.8551 | 11.46 | 11.49 | -0.2% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square J1–J2 Heisenberg 6×6 | 1.036× | 0.2988 | 0.28828 | 11.50 | 11.53 | -0.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Triangular Heisenberg 6×6 | 1.044× | 0.2781 | 0.26626 | 11.46 | 11.42 | +0.4% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites | 1.080× | 0.17855 | 0.16536 | 11.49 | 11.48 | +0.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Heisenberg chain, 32 sites | 1.086× | 0.18578 | 0.17102 | 11.51 | 11.35 | +1.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Majumdar–Ghosh chain, 32 sites | 1.074× | 0.20045 | 0.1867 | 11.42 | 11.49 | -0.6% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| XXZ chain, 32 sites | 1.174× | 0.083722 | 0.071332 | 11.46 | 11.46 | +0.0% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites | 1.006× | 0.10863 | 0.10793 | 11.49 | 11.42 | +0.6% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Transverse-field Ising, 16 sites | 1.070× | 0.061721 | 0.057682 | 11.50 | 11.49 | +0.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Hubbard 6×6, half filled input | 1.020× | 0.0221 | 0.021657 | 11.43 | 11.47 | -0.4% | Identical | 1 input | 1 × 1 | Inconclusive |
| Square Hubbard 6×6, four holes input | 0.994× | 0.021998 | 0.02212 | 11.40 | 11.48 | -0.7% | Identical | 1 input | 1 × 1 | Inconclusive |
| Attractive Hubbard 6×6 input | 1.003× | 0.021816 | 0.021741 | 11.38 | 11.48 | -0.9% | Identical | 1 input | 1 × 1 | Within budget |
| Extended Hubbard 6×6 input | 1.005× | 0.022436 | 0.022322 | 11.51 | 11.50 | +0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 input | 1.001× | 0.02248 | 0.022451 | 11.41 | 11.47 | -0.5% | Identical | 1 input | 1 × 1 | Within budget |
| Honeycomb Hubbard 4×4, 32 sites input | 0.986× | 0.020836 | 0.021125 | 11.41 | 11.49 | -0.8% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard chain, 32 sites input | 1.002× | 0.020556 | 0.020513 | 11.50 | 11.51 | -0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 input | 1.016× | 0.022034 | 0.021696 | 11.41 | 11.47 | -0.5% | Identical | 1 input | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 input | 1.007× | 0.04681 | 0.046474 | 11.50 | 11.45 | +0.4% | Identical | 1 input | 1 × 1 | Within budget |
| Square J1–J2 Heisenberg 6×6 input | 0.987× | 0.023402 | 0.023705 | 11.46 | 11.47 | -0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Triangular Heisenberg 6×6 input | 0.997× | 0.023792 | 0.023859 | 11.32 | 11.50 | -1.6% | Identical | 1 input | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites input | 1.015× | 0.020796 | 0.020492 | 11.46 | 11.39 | +0.6% | Identical | 1 input | 1 × 1 | Within budget |
| Heisenberg chain, 32 sites input | 0.999× | 0.020901 | 0.020921 | 11.43 | 11.48 | -0.5% | Identical | 1 input | 1 × 1 | Within budget |
| Majumdar–Ghosh chain, 32 sites input | 1.020× | 0.021477 | 0.021058 | 11.42 | 11.49 | -0.6% | Identical | 1 input | 1 × 1 | Within budget |
| XXZ chain, 32 sites input | 0.992× | 0.020955 | 0.021125 | 11.38 | 11.48 | -0.9% | Identical | 1 input | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites input | 0.989× | 0.020381 | 0.020607 | 11.46 | 11.46 | -0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Transverse-field Ising, 16 sites input | 1.029× | 0.020658 | 0.020081 | 11.45 | 11.39 | +0.5% | Identical | 1 input | 1 × 1 | Within budget |

Upstream coverage for [36f8998bc2](https://github.com/cohsh/mVMC/commit/36f8998bc23f3e18e743934484afeba1c16c0da1) — smoke (not measured), large (incomplete), scaling (not measured).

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
- [Versioned benchmarks](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md) compare the C solver directly with upstream mVMC 1.5.0. The [model suite](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#model-coverage) checks 17 fixed-state workloads across Hubbard, Kondo and spin systems. Daily checks can reuse a stored control. Published comparisons measure both revisions together.

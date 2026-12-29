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

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](data/2026-12-29-standard-d0a59961036f9a6a.json)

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
<line x1="271.31" y1="88.57" x2="271.31" y2="75.57" stroke="#777" stroke-dasharray="none"/>
<text x="271.31" y="79.57" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="271.31" cy="88.57" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 1.552×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">1.552×</text>
<line x1="181.57" y1="189.17" x2="181.57" y2="176.17" stroke="#777" stroke-dasharray="none"/>
<text x="181.57" y="180.17" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="181.57" cy="189.17" r="3.5"><title>Hubbard 6×6 direct SR 2.319×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">2.319×</text>
<line x1="135.03" y1="217.06" x2="135.03" y2="204.06" stroke="#777" stroke-dasharray="none"/>
<text x="135.03" y="208.06" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="135.03" cy="217.06" r="3.5"><title>Hubbard 6×6 SR-CG 1.163×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 6×6 SR-CG</text>
<text x="811.00" y="89.00" text-anchor="end">1.163×</text>
<line x1="213.98" y1="135.20" x2="213.98" y2="122.20" stroke="#777" stroke-dasharray="none"/>
<text x="213.98" y="126.20" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="213.98" cy="135.20" r="3.5"><title>Hubbard 4×2 fixed state 1.044×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 4×2 fixed state</text>
<text x="811.00" y="112.00" text-anchor="end">1.044×</text>
<line x1="90.57" y1="257.71" x2="90.57" y2="270.71" stroke="#777" stroke-dasharray="none"/>
<text x="90.57" y="274.71" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="90.57" cy="257.71" r="3.5"><title>Hubbard 4×2 input 1.010×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 4×2 input</text>
<text x="811.00" y="135.00" text-anchor="end">1.010×</text>
<line x1="96.07" y1="251.99" x2="96.07" y2="238.99" stroke="#777" stroke-dasharray="none"/>
<text x="96.07" y="242.99" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="96.07" cy="251.99" r="3.5"><title>Hubbard 6×6 input 1.002×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard 6×6 input</text>
<text x="811.00" y="158.00" text-anchor="end">1.002×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.552× | 13.972 | 9.0041 | 11.38 | 11.45 | -0.6% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.319× | 0.50591 | 0.21819 | 296.79 | 61.31 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.163× | 0.090481 | 0.077784 | 11.41 | 11.49 | -0.7% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.044× | 1.6767 | 1.6055 | 11.57 | 11.56 | +0.1% | 5.0132e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.010× | 0.017475 | 0.017296 | 11.46 | 11.42 | +0.3% | Identical | 1 input | 1 × 1 | Inconclusive |
| Hubbard 6×6 input | 1.002× | 0.021422 | 0.02137 | 11.45 | 11.42 | +0.3% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](data/2026-12-29-smoke-f8acca4b31b44baf.json)

<div class="timing"><svg xmlns="http://www.w3.org/2000/svg" role="img" width="768" height="336" viewBox="0 0 768 336">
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
<line x1="271.28" y1="83.46" x2="271.28" y2="96.46" stroke="#777" stroke-dasharray="none"/>
<text x="271.28" y="100.46" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="271.28" cy="83.46" r="3.5"><title>Hubbard dimer regular 1.141×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard dimer regular</text>
<text x="760.00" y="43.00" text-anchor="end">1.141×</text>
<line x1="271.58" y1="81.33" x2="271.58" y2="68.33" stroke="#777" stroke-dasharray="none"/>
<text x="271.58" y="72.33" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="271.58" cy="81.33" r="3.5"><title>Hubbard dimer complex 1.101×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard dimer complex</text>
<text x="760.00" y="66.00" text-anchor="end">1.101×</text>
<line x1="162.60" y1="192.08" x2="162.60" y2="179.08" stroke="#777" stroke-dasharray="none"/>
<text x="162.60" y="183.08" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="162.60" cy="192.08" r="3.5"><title>Heisenberg-4×4 1.140×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Heisenberg-4×4</text>
<text x="760.00" y="89.00" text-anchor="end">1.140×</text>
<line x1="141.68" y1="209.25" x2="141.68" y2="222.25" stroke="#777" stroke-dasharray="none"/>
<text x="141.68" y="226.25" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="141.68" cy="209.25" r="3.5"><title>Kondo-chain-4 1.059×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Kondo-chain-4</text>
<text x="760.00" y="112.00" text-anchor="end">1.059×</text>
<line x1="154.28" y1="193.36" x2="141.28" y2="180.36" stroke="#777" stroke-dasharray="none"/>
<text x="141.28" y="184.36" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="154.28" cy="193.36" r="3.5"><title>Hubbard BackFlow complex 0.993×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard BackFlow complex</text>
<text x="760.00" y="135.00" text-anchor="end">0.993×</text>
<line x1="181.44" y1="170.49" x2="181.44" y2="157.49" stroke="#777" stroke-dasharray="none"/>
<text x="181.44" y="161.49" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="181.44" cy="170.49" r="3.5"><title>Hubbard Lanczos 1.080×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard Lanczos</text>
<text x="760.00" y="158.00" text-anchor="end">1.080×</text>
<line x1="117.37" y1="230.68" x2="117.37" y2="217.68" stroke="#777" stroke-dasharray="none"/>
<text x="117.37" y="221.68" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">7</text>
<circle cx="117.37" cy="230.68" r="3.5"><title>Heisenberg-4×4 input 1.001×</title></circle>
<text x="399.00" y="181.00" text-anchor="end">7</text>
<text x="412.00" y="181.00" text-anchor="start">Heisenberg-4×4 input</text>
<text x="760.00" y="181.00" text-anchor="end">1.001×</text>
<line x1="115.68" y1="232.60" x2="115.68" y2="245.60" stroke="#777" stroke-dasharray="none"/>
<text x="115.68" y="249.60" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">8</text>
<circle cx="115.68" cy="232.60" r="3.5"><title>Kondo-chain-4 input 1.005×</title></circle>
<text x="399.00" y="204.00" text-anchor="end">8</text>
<text x="412.00" y="204.00" text-anchor="start">Kondo-chain-4 input</text>
<text x="760.00" y="204.00" text-anchor="end">1.005×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="760.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard dimer regular | 1.141× | 0.40249 | 0.35284 | 11.54 | 11.57 | -0.3% | 0 | 12 × 1 × 2048 | 1 × 1 | Within budget |
| Hubbard dimer singular | — | — | — | — | — | — | — | 12 × 1 × 2048 | 1 × 1 | Not comparable |
| Hubbard dimer complex | 1.101× | 0.40494 | 0.36788 | 11.57 | 11.57 | -0.0% | 0 | 12 × 1 × 2048 | 1 × 1 | Within budget |
| Hubbard dimer complex singular | — | — | — | — | — | — | — | 12 × 1 × 2048 | 1 × 1 | Not comparable |
| Heisenberg-4×4 | 1.140× | 0.048159 | 0.042262 | 11.49 | 11.45 | +0.3% | 0 | 1 × 1 × 256 | 1 × 1 | Within budget |
| Kondo-chain-4 | 1.059× | 0.032003 | 0.030223 | 11.41 | 11.49 | -0.7% | 0 | 1 × 1 × 256 | 1 × 1 | Within budget |
| Hubbard BackFlow complex | 0.993× | 0.040935 | 0.041223 | 11.48 | 11.44 | +0.4% | 0 | 1 × 1 × 256 | 1 × 1 | Within budget |
| Hubbard Lanczos | 1.080× | 0.069589 | 0.06444 | 11.47 | 11.45 | +0.2% | 0 | 1 × 1 × 512 | 1 × 1 | Within budget |
| Heisenberg-4×4 input | 1.001× | 0.019902 | 0.019883 | 11.39 | 11.49 | -0.9% | Identical | 1 input | 1 × 1 | Within budget |
| Kondo-chain-4 input | 1.005× | 0.019254 | 0.019151 | 11.41 | 11.46 | -0.4% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](data/2026-12-29-large-eb027530d31c8aa6.json)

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
<line x1="303.56" y1="67.62" x2="303.56" y2="54.62" stroke="#777" stroke-dasharray="none"/>
<text x="303.56" y="58.62" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="303.56" cy="67.62" r="3.5"><title>Hubbard 8×8 direct SR 1.925×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 8×8 direct SR</text>
<text x="760.00" y="43.00" text-anchor="end">1.925×</text>
<line x1="240.49" y1="123.91" x2="240.49" y2="110.91" stroke="#777" stroke-dasharray="none"/>
<text x="240.49" y="114.91" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="240.49" cy="123.91" r="3.5"><title>Hubbard 8×8 fixed state 1.589×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 8×8 fixed state</text>
<text x="760.00" y="66.00" text-anchor="end">1.589×</text>
<line x1="128.81" y1="218.98" x2="128.81" y2="205.98" stroke="#777" stroke-dasharray="none"/>
<text x="128.81" y="209.98" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="128.81" cy="218.98" r="3.5"><title>Hubbard 8×8 input 0.994×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 8×8 input</text>
<text x="760.00" y="89.00" text-anchor="end">0.994×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="760.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 1.925× | 5.9018 | 3.0652 | 2796.48 | 467.18 | +83.3% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | — | — | — | — | — | — | — | 3 × 128 | 1 × 1 | Not comparable |
| Hubbard 8×8 fixed state | 1.589× | 0.99281 | 0.62475 | 12.60 | 12.56 | +0.3% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 0.994× | 0.042302 | 0.042543 | 11.42 | 11.37 | +0.5% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Models 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](data/2026-12-29-models-054a1056da388430.json)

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
<line x1="226.64" y1="134.68" x2="226.64" y2="159.68" stroke="#777" stroke-dasharray="none"/>
<text x="226.64" y="163.68" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="226.64" cy="134.68" r="3.5"><title>Square Hubbard 6×6, half filled 1.297×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Square Hubbard 6×6, half filled</text>
<text x="829.00" y="43.00" text-anchor="end">1.297×</text>
<line x1="222.16" y1="140.14" x2="197.16" y2="115.14" stroke="#777" stroke-dasharray="none"/>
<text x="197.16" y="119.14" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="222.16" cy="140.14" r="3.5"><title>Square Hubbard 6×6, four holes 1.322×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Square Hubbard 6×6, four holes</text>
<text x="829.00" y="66.00" text-anchor="end">1.322×</text>
<line x1="226.70" y1="134.90" x2="251.70" y2="134.90" stroke="#777" stroke-dasharray="none"/>
<text x="251.70" y="138.90" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="226.70" cy="134.90" r="3.5"><title>Attractive Hubbard 6×6 1.304×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Attractive Hubbard 6×6</text>
<text x="829.00" y="89.00" text-anchor="end">1.304×</text>
<line x1="226.73" y1="134.75" x2="251.73" y2="159.75" stroke="#777" stroke-dasharray="none"/>
<text x="251.73" y="163.75" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="226.73" cy="134.75" r="3.5"><title>Extended Hubbard 6×6 1.301×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Extended Hubbard 6×6</text>
<text x="829.00" y="112.00" text-anchor="end">1.301×</text>
<line x1="232.09" y1="130.80" x2="232.09" y2="93.80" stroke="#777" stroke-dasharray="none"/>
<text x="232.09" y="97.80" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="232.09" cy="130.80" r="3.5"><title>Triangular Hubbard 6×6 1.337×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Triangular Hubbard 6×6</text>
<text x="829.00" y="135.00" text-anchor="end">1.337×</text>
<line x1="215.02" y1="144.23" x2="202.02" y2="131.23" stroke="#777" stroke-dasharray="none"/>
<text x="202.02" y="135.23" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="215.02" cy="144.23" r="3.5"><title>Honeycomb Hubbard 4×4, 32 sites 1.246×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Honeycomb Hubbard 4×4, 32 sites</text>
<text x="829.00" y="158.00" text-anchor="end">1.246×</text>
<line x1="212.41" y1="146.58" x2="212.41" y2="183.58" stroke="#777" stroke-dasharray="none"/>
<text x="212.41" y="187.58" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">7</text>
<circle cx="212.41" cy="146.58" r="3.5"><title>Hubbard chain, 32 sites 1.240×</title></circle>
<text x="399.00" y="181.00" text-anchor="end">7</text>
<text x="412.00" y="181.00" text-anchor="start">Hubbard chain, 32 sites</text>
<text x="829.00" y="181.00" text-anchor="end">1.240×</text>
<line x1="266.04" y1="88.26" x2="266.04" y2="75.26" stroke="#777" stroke-dasharray="none"/>
<text x="266.04" y="79.26" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">8</text>
<circle cx="266.04" cy="88.26" r="3.5"><title>Twisted Hubbard 6×6 1.131×</title></circle>
<text x="399.00" y="204.00" text-anchor="end">8</text>
<text x="412.00" y="204.00" text-anchor="start">Twisted Hubbard 6×6</text>
<text x="829.00" y="204.00" text-anchor="end">1.131×</text>
<line x1="313.45" y1="38.16" x2="313.45" y2="25.16" stroke="#777" stroke-dasharray="none"/>
<text x="313.45" y="29.16" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">9</text>
<circle cx="313.45" cy="38.16" r="3.5"><title>Square Kondo lattice 6×6 1.073×</title></circle>
<text x="399.00" y="227.00" text-anchor="end">9</text>
<text x="412.00" y="227.00" text-anchor="start">Square Kondo lattice 6×6</text>
<text x="829.00" y="227.00" text-anchor="end">1.073×</text>
<line x1="256.01" y1="93.91" x2="243.01" y2="80.91" stroke="#777" stroke-dasharray="none"/>
<text x="243.01" y="84.91" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">10</text>
<circle cx="256.01" cy="93.91" r="3.5"><title>Square J1–J2 Heisenberg 6×6 1.038×</title></circle>
<text x="399.00" y="250.00" text-anchor="end">10</text>
<text x="412.00" y="250.00" text-anchor="start">Square J1–J2 Heisenberg 6×6</text>
<text x="829.00" y="250.00" text-anchor="end">1.038×</text>
<line x1="252.46" y1="97.83" x2="265.46" y2="110.83" stroke="#777" stroke-dasharray="none"/>
<text x="265.46" y="114.83" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">11</text>
<circle cx="252.46" cy="97.83" r="3.5"><title>Triangular Heisenberg 6×6 1.046×</title></circle>
<text x="399.00" y="273.00" text-anchor="end">11</text>
<text x="412.00" y="273.00" text-anchor="start">Triangular Heisenberg 6×6</text>
<text x="829.00" y="273.00" text-anchor="end">1.046×</text>
<line x1="229.82" y1="121.69" x2="204.82" y2="96.69" stroke="#777" stroke-dasharray="none"/>
<text x="204.82" y="100.69" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">12</text>
<circle cx="229.82" cy="121.69" r="3.5"><title>Kagome Heisenberg, 30 sites 1.071×</title></circle>
<text x="399.00" y="296.00" text-anchor="end">12</text>
<text x="412.00" y="296.00" text-anchor="start">Kagome Heisenberg, 30 sites</text>
<text x="829.00" y="296.00" text-anchor="end">1.071×</text>
<line x1="231.92" y1="120.04" x2="194.92" y2="83.04" stroke="#777" stroke-dasharray="none"/>
<text x="194.92" y="87.04" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">13</text>
<circle cx="231.92" cy="120.04" r="3.5"><title>Heisenberg chain, 32 sites 1.080×</title></circle>
<text x="399.00" y="319.00" text-anchor="end">13</text>
<text x="412.00" y="319.00" text-anchor="start">Heisenberg chain, 32 sites</text>
<text x="829.00" y="319.00" text-anchor="end">1.080×</text>
<line x1="235.83" y1="115.81" x2="272.83" y2="152.81" stroke="#777" stroke-dasharray="none"/>
<text x="272.83" y="156.81" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">14</text>
<circle cx="235.83" cy="115.81" r="3.5"><title>Majumdar–Ghosh chain, 32 sites 1.074×</title></circle>
<text x="399.00" y="342.00" text-anchor="end">14</text>
<text x="412.00" y="342.00" text-anchor="start">Majumdar–Ghosh chain, 32 sites</text>
<text x="829.00" y="342.00" text-anchor="end">1.074×</text>
<line x1="190.70" y1="164.85" x2="177.70" y2="151.85" stroke="#777" stroke-dasharray="none"/>
<text x="177.70" y="155.85" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">15</text>
<circle cx="190.70" cy="164.85" r="3.5"><title>XXZ chain, 32 sites 1.159×</title></circle>
<text x="399.00" y="365.00" text-anchor="end">15</text>
<text x="412.00" y="365.00" text-anchor="start">XXZ chain, 32 sites</text>
<text x="829.00" y="365.00" text-anchor="end">1.159×</text>
<line x1="204.38" y1="143.74" x2="167.38" y2="106.74" stroke="#777" stroke-dasharray="none"/>
<text x="167.38" y="110.74" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">16</text>
<circle cx="204.38" cy="143.74" r="3.5"><title>Honeycomb Kitaev, 12 sites 1.002×</title></circle>
<text x="399.00" y="388.00" text-anchor="end">16</text>
<text x="412.00" y="388.00" text-anchor="start">Honeycomb Kitaev, 12 sites</text>
<text x="829.00" y="388.00" text-anchor="end">1.002×</text>
<line x1="175.23" y1="175.89" x2="188.23" y2="188.89" stroke="#777" stroke-dasharray="none"/>
<text x="188.23" y="192.89" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">17</text>
<circle cx="175.23" cy="175.89" r="3.5"><title>Transverse-field Ising, 16 sites 1.063×</title></circle>
<text x="399.00" y="411.00" text-anchor="end">17</text>
<text x="412.00" y="411.00" text-anchor="start">Transverse-field Ising, 16 sites</text>
<text x="829.00" y="411.00" text-anchor="end">1.063×</text>
<line x1="121.87" y1="226.90" x2="121.87" y2="201.90" stroke="#777" stroke-dasharray="none"/>
<text x="121.87" y="205.90" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">18</text>
<circle cx="121.87" cy="226.90" r="3.5"><title>Square Hubbard 6×6, half filled input 1.015×</title></circle>
<text x="399.00" y="434.00" text-anchor="end">18</text>
<text x="412.00" y="434.00" text-anchor="start">Square Hubbard 6×6, half filled input</text>
<text x="829.00" y="434.00" text-anchor="end">1.015×</text>
<line x1="120.93" y1="226.68" x2="120.93" y2="251.68" stroke="#777" stroke-dasharray="none"/>
<text x="120.93" y="255.68" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">19</text>
<circle cx="120.93" cy="226.68" r="3.5"><title>Square Hubbard 6×6, four holes input 0.992×</title></circle>
<text x="399.00" y="457.00" text-anchor="end">19</text>
<text x="412.00" y="457.00" text-anchor="start">Square Hubbard 6×6, four holes input</text>
<text x="829.00" y="457.00" text-anchor="end">0.992×</text>
<line x1="121.03" y1="227.03" x2="96.03" y2="227.03" stroke="#777" stroke-dasharray="none"/>
<text x="96.03" y="231.03" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">20</text>
<circle cx="121.03" cy="227.03" r="3.5"><title>Attractive Hubbard 6×6 input 1.001×</title></circle>
<text x="399.00" y="480.00" text-anchor="end">20</text>
<text x="412.00" y="480.00" text-anchor="start">Attractive Hubbard 6×6 input</text>
<text x="829.00" y="480.00" text-anchor="end">1.001×</text>
<line x1="122.56" y1="225.23" x2="147.56" y2="225.23" stroke="#777" stroke-dasharray="none"/>
<text x="147.56" y="229.23" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">21</text>
<circle cx="122.56" cy="225.23" r="3.5"><title>Extended Hubbard 6×6 input 0.996×</title></circle>
<text x="399.00" y="503.00" text-anchor="end">21</text>
<text x="412.00" y="503.00" text-anchor="start">Extended Hubbard 6×6 input</text>
<text x="829.00" y="503.00" text-anchor="end">0.996×</text>
<line x1="121.44" y1="226.20" x2="96.44" y2="201.20" stroke="#777" stroke-dasharray="none"/>
<text x="96.44" y="205.20" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">22</text>
<circle cx="121.44" cy="226.20" r="3.5"><title>Triangular Hubbard 6×6 input 0.993×</title></circle>
<text x="399.00" y="526.00" text-anchor="end">22</text>
<text x="412.00" y="526.00" text-anchor="start">Triangular Hubbard 6×6 input</text>
<text x="829.00" y="526.00" text-anchor="end">0.993×</text>
<line x1="115.99" y1="232.37" x2="140.99" y2="257.37" stroke="#777" stroke-dasharray="none"/>
<text x="140.99" y="261.37" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">23</text>
<circle cx="115.99" cy="232.37" r="3.5"><title>Honeycomb Hubbard 4×4, 32 sites input 1.007×</title></circle>
<text x="399.00" y="549.00" text-anchor="end">23</text>
<text x="412.00" y="549.00" text-anchor="start">Honeycomb Hubbard 4×4, 32 sites input</text>
<text x="829.00" y="549.00" text-anchor="end">1.007×</text>
<line x1="117.53" y1="231.58" x2="142.53" y2="206.58" stroke="#777" stroke-dasharray="none"/>
<text x="142.53" y="210.58" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">24</text>
<circle cx="117.53" cy="231.58" r="3.5"><title>Hubbard chain, 32 sites input 1.022×</title></circle>
<text x="399.00" y="572.00" text-anchor="end">24</text>
<text x="412.00" y="572.00" text-anchor="start">Hubbard chain, 32 sites input</text>
<text x="829.00" y="572.00" text-anchor="end">1.022×</text>
<line x1="121.13" y1="226.44" x2="96.13" y2="251.44" stroke="#777" stroke-dasharray="none"/>
<text x="96.13" y="255.44" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">25</text>
<circle cx="121.13" cy="226.44" r="3.5"><title>Twisted Hubbard 6×6 input 0.992×</title></circle>
<text x="399.00" y="595.00" text-anchor="end">25</text>
<text x="412.00" y="595.00" text-anchor="start">Twisted Hubbard 6×6 input</text>
<text x="829.00" y="595.00" text-anchor="end">0.992×</text>
<line x1="160.86" y1="186.77" x2="160.86" y2="199.77" stroke="#777" stroke-dasharray="none"/>
<text x="160.86" y="203.77" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">26</text>
<circle cx="160.86" cy="186.77" r="3.5"><title>Square Kondo lattice 6×6 input 0.993×</title></circle>
<text x="399.00" y="618.00" text-anchor="end">26</text>
<text x="412.00" y="618.00" text-anchor="start">Square Kondo lattice 6×6 input</text>
<text x="829.00" y="618.00" text-anchor="end">0.993×</text>
<line x1="125.40" y1="222.56" x2="125.40" y2="185.56" stroke="#777" stroke-dasharray="none"/>
<text x="125.40" y="189.56" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">27</text>
<circle cx="125.40" cy="222.56" r="3.5"><title>Square J1–J2 Heisenberg 6×6 input 0.999×</title></circle>
<text x="399.00" y="641.00" text-anchor="end">27</text>
<text x="412.00" y="641.00" text-anchor="start">Square J1–J2 Heisenberg 6×6 input</text>
<text x="829.00" y="641.00" text-anchor="end">0.999×</text>
<line x1="127.30" y1="219.95" x2="152.30" y2="244.95" stroke="#777" stroke-dasharray="none"/>
<text x="152.30" y="248.95" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">28</text>
<circle cx="127.30" cy="219.95" r="3.5"><title>Triangular Heisenberg 6×6 input 0.986×</title></circle>
<text x="399.00" y="664.00" text-anchor="end">28</text>
<text x="412.00" y="664.00" text-anchor="start">Triangular Heisenberg 6×6 input</text>
<text x="829.00" y="664.00" text-anchor="end">0.986×</text>
<line x1="121.01" y1="227.96" x2="121.01" y2="264.96" stroke="#777" stroke-dasharray="none"/>
<text x="121.01" y="268.96" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">29</text>
<circle cx="121.01" cy="227.96" r="3.5"><title>Kagome Heisenberg, 30 sites input 1.019×</title></circle>
<text x="399.00" y="687.00" text-anchor="end">29</text>
<text x="412.00" y="687.00" text-anchor="start">Kagome Heisenberg, 30 sites input</text>
<text x="829.00" y="687.00" text-anchor="end">1.019×</text>
<line x1="120.99" y1="225.97" x2="83.99" y2="188.97" stroke="#777" stroke-dasharray="none"/>
<text x="83.99" y="192.97" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">30</text>
<circle cx="120.99" cy="225.97" r="3.5"><title>Heisenberg chain, 32 sites input 0.980×</title></circle>
<text x="399.00" y="710.00" text-anchor="end">30</text>
<text x="412.00" y="710.00" text-anchor="start">Heisenberg chain, 32 sites input</text>
<text x="829.00" y="710.00" text-anchor="end">0.980×</text>
<line x1="121.84" y1="226.74" x2="84.84" y2="263.74" stroke="#777" stroke-dasharray="none"/>
<text x="84.84" y="267.74" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">31</text>
<circle cx="121.84" cy="226.74" r="3.5"><title>Majumdar–Ghosh chain, 32 sites input 1.011×</title></circle>
<text x="399.00" y="733.00" text-anchor="end">31</text>
<text x="412.00" y="733.00" text-anchor="start">Majumdar–Ghosh chain, 32 sites input</text>
<text x="829.00" y="733.00" text-anchor="end">1.011×</text>
<line x1="121.36" y1="226.23" x2="170.36" y2="226.23" stroke="#777" stroke-dasharray="none"/>
<text x="170.36" y="230.23" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">32</text>
<circle cx="121.36" cy="226.23" r="3.5"><title>XXZ chain, 32 sites input 0.992×</title></circle>
<text x="399.00" y="756.00" text-anchor="end">32</text>
<text x="412.00" y="756.00" text-anchor="start">XXZ chain, 32 sites input</text>
<text x="829.00" y="756.00" text-anchor="end">0.992×</text>
<line x1="120.06" y1="228.09" x2="120.06" y2="167.09" stroke="#777" stroke-dasharray="none"/>
<text x="120.06" y="171.09" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">33</text>
<circle cx="120.06" cy="228.09" r="3.5"><title>Honeycomb Kitaev, 12 sites input 1.003×</title></circle>
<text x="399.00" y="779.00" text-anchor="end">33</text>
<text x="412.00" y="779.00" text-anchor="start">Honeycomb Kitaev, 12 sites input</text>
<text x="829.00" y="779.00" text-anchor="end">1.003×</text>
<line x1="118.74" y1="229.10" x2="191.74" y2="229.10" stroke="#777" stroke-dasharray="none"/>
<text x="191.74" y="233.10" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">34</text>
<circle cx="118.74" cy="229.10" r="3.5"><title>Transverse-field Ising, 16 sites input 0.997×</title></circle>
<text x="399.00" y="802.00" text-anchor="end">34</text>
<text x="412.00" y="802.00" text-anchor="start">Transverse-field Ising, 16 sites input</text>
<text x="829.00" y="802.00" text-anchor="end">0.997×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="829.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Square Hubbard 6×6, half filled | 1.297× | 0.16829 | 0.12973 | 11.50 | 11.47 | +0.2% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Hubbard 6×6, four holes | 1.322× | 0.15417 | 0.1166 | 11.46 | 11.41 | +0.4% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Attractive Hubbard 6×6 | 1.304× | 0.16849 | 0.12918 | 11.40 | 11.46 | -0.6% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Extended Hubbard 6×6 | 1.301× | 0.16857 | 0.12955 | 11.45 | 11.48 | -0.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 | 1.337× | 0.18718 | 0.13995 | 11.46 | 11.40 | +0.5% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Hubbard 4×4, 32 sites | 1.246× | 0.13412 | 0.10764 | 11.47 | 11.46 | +0.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Hubbard chain, 32 sites | 1.240× | 0.12744 | 0.10281 | 11.40 | 11.48 | -0.7% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 | 1.131× | 0.36337 | 0.32129 | 11.45 | 11.48 | -0.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 | 1.073× | 0.91742 | 0.85509 | 11.40 | 11.39 | +0.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square J1–J2 Heisenberg 6×6 | 1.038× | 0.29872 | 0.2877 | 11.41 | 11.48 | -0.6% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Triangular Heisenberg 6×6 | 1.046× | 0.27871 | 0.26649 | 11.47 | 11.44 | +0.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites | 1.071× | 0.17907 | 0.16719 | 11.49 | 11.45 | +0.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Heisenberg chain, 32 sites | 1.080× | 0.18656 | 0.17268 | 11.47 | 11.46 | +0.2% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Majumdar–Ghosh chain, 32 sites | 1.074× | 0.20138 | 0.18754 | 11.46 | 11.48 | -0.2% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| XXZ chain, 32 sites | 1.159× | 0.083393 | 0.071953 | 11.41 | 11.42 | -0.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites | 1.002× | 0.10892 | 0.10868 | 11.47 | 11.44 | +0.2% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Transverse-field Ising, 16 sites | 1.063× | 0.061631 | 0.057991 | 11.47 | 11.46 | +0.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Hubbard 6×6, half filled input | 1.015× | 0.021729 | 0.021406 | 11.42 | 11.46 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Square Hubbard 6×6, four holes input | 0.992× | 0.021335 | 0.021501 | 11.44 | 11.35 | +0.8% | Identical | 1 input | 1 × 1 | Within budget |
| Attractive Hubbard 6×6 input | 1.001× | 0.021377 | 0.021353 | 11.45 | 11.43 | +0.2% | Identical | 1 input | 1 × 1 | Within budget |
| Extended Hubbard 6×6 input | 0.996× | 0.022025 | 0.022116 | 11.45 | 11.46 | -0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 input | 0.993× | 0.021551 | 0.021703 | 11.48 | 11.36 | +1.0% | Identical | 1 input | 1 × 1 | Within budget |
| Honeycomb Hubbard 4×4, 32 sites input | 1.007× | 0.019374 | 0.019236 | 11.42 | 11.43 | -0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard chain, 32 sites input | 1.022× | 0.019964 | 0.019538 | 11.45 | 11.39 | +0.5% | Identical | 1 input | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 input | 0.992× | 0.021421 | 0.021599 | 11.46 | 11.37 | +0.8% | Identical | 1 input | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 input | 0.993× | 0.046552 | 0.046886 | 11.49 | 11.51 | -0.2% | Identical | 1 input | 1 × 1 | Within budget |
| Square J1–J2 Heisenberg 6×6 input | 0.999× | 0.023282 | 0.023303 | 11.40 | 11.45 | -0.4% | Identical | 1 input | 1 × 1 | Within budget |
| Triangular Heisenberg 6×6 input | 0.986× | 0.024165 | 0.024519 | 11.44 | 11.47 | -0.2% | Identical | 1 input | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites input | 1.019× | 0.021368 | 0.020968 | 11.42 | 11.47 | -0.5% | Identical | 1 input | 1 × 1 | Within budget |
| Heisenberg chain, 32 sites input | 0.980× | 0.021362 | 0.0218 | 11.43 | 11.46 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Majumdar–Ghosh chain, 32 sites input | 1.011× | 0.021719 | 0.021473 | 11.41 | 11.35 | +0.5% | Identical | 1 input | 1 × 1 | Within budget |
| XXZ chain, 32 sites input | 0.992× | 0.021516 | 0.021689 | 11.42 | 11.33 | +0.8% | Identical | 1 input | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites input | 1.003× | 0.020976 | 0.020914 | 11.45 | 11.40 | +0.4% | Identical | 1 input | 1 × 1 | Within budget |
| Transverse-field Ising, 16 sites input | 0.997× | 0.02044 | 0.020505 | 11.40 | 11.49 | -0.8% | Identical | 1 input | 1 × 1 | Within budget |

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-29-standard-6097fffe3dc66738.json)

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
<line x1="288.36" y1="68.29" x2="288.36" y2="55.29" stroke="#777" stroke-dasharray="none"/>
<text x="288.36" y="59.29" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="288.36" cy="68.29" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 1.485×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">1.485×</text>
<line x1="207.31" y1="163.95" x2="207.31" y2="150.95" stroke="#777" stroke-dasharray="none"/>
<text x="207.31" y="154.95" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="207.31" cy="163.95" r="3.5"><title>Hubbard 6×6 direct SR 2.895×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">2.895×</text>
<line x1="175.86" y1="175.73" x2="175.86" y2="162.73" stroke="#777" stroke-dasharray="none"/>
<text x="175.86" y="166.73" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="175.86" cy="175.73" r="3.5"><title>Hubbard 6×6 SR-CG 1.178×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 6×6 SR-CG</text>
<text x="811.00" y="89.00" text-anchor="end">1.178×</text>
<line x1="232.50" y1="116.36" x2="232.50" y2="103.36" stroke="#777" stroke-dasharray="none"/>
<text x="232.50" y="107.36" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="232.50" cy="116.36" r="3.5"><title>Hubbard 4×2 fixed state 1.040×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 4×2 fixed state</text>
<text x="811.00" y="112.00" text-anchor="end">1.040×</text>
<line x1="123.31" y1="225.40" x2="123.31" y2="238.40" stroke="#777" stroke-dasharray="none"/>
<text x="123.31" y="242.40" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="123.31" cy="225.40" r="3.5"><title>Hubbard 4×2 input 1.033×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 4×2 input</text>
<text x="811.00" y="135.00" text-anchor="end">1.033×</text>
<line x1="132.19" y1="215.87" x2="132.19" y2="202.87" stroke="#777" stroke-dasharray="none"/>
<text x="132.19" y="206.87" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="132.19" cy="215.87" r="3.5"><title>Hubbard 6×6 input 1.003×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard 6×6 input</text>
<text x="811.00" y="158.00" text-anchor="end">1.003×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.485× | 17.94 | 12.081 | 21.45 | 18.70 | +12.8% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.895× | 0.44169 | 0.15258 | 309.97 | 73.80 | +76.2% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.178× | 0.10492 | 0.089041 | 21.46 | 20.42 | +4.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.040× | 1.3965 | 1.3427 | 19.93 | 17.54 | +12.0% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.033× | 0.0095016 | 0.0092005 | 12.77 | 12.70 | +0.5% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.003× | 0.014257 | 0.014221 | 12.71 | 12.69 | +0.2% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-29-smoke-7f4c2624ef688a0e.json)

<div class="timing"><svg xmlns="http://www.w3.org/2000/svg" role="img" width="768" height="336" viewBox="0 0 768 336">
<title>Fixed work in seconds on equal logarithmic axes</title>
<desc>Below the diagonal the fork is faster. Numbers identify table rows. Only comparable fixed-work times are plotted.</desc>
<line x1="77.78" y1="16.00" x2="77.78" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="270.22" x2="332.00" y2="270.22" stroke="#ccc" stroke-dasharray="none"/>
<text x="77.78" y="298.00" text-anchor="middle">0.001</text>
<text x="61.00" y="274.22" text-anchor="end">0.001</text>
<line x1="159.26" y1="16.00" x2="159.26" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="188.74" x2="332.00" y2="188.74" stroke="#ccc" stroke-dasharray="none"/>
<text x="159.26" y="298.00" text-anchor="middle">0.01</text>
<text x="61.00" y="192.74" text-anchor="end">0.01</text>
<line x1="240.74" y1="16.00" x2="240.74" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="107.26" x2="332.00" y2="107.26" stroke="#ccc" stroke-dasharray="none"/>
<text x="240.74" y="298.00" text-anchor="middle">0.1</text>
<text x="61.00" y="111.26" text-anchor="end">0.1</text>
<line x1="322.22" y1="16.00" x2="322.22" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="25.78" x2="332.00" y2="25.78" stroke="#ccc" stroke-dasharray="none"/>
<text x="322.22" y="298.00" text-anchor="middle">1</text>
<text x="61.00" y="29.78" text-anchor="end">1</text>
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
<line x1="282.26" y1="70.52" x2="282.26" y2="83.52" stroke="#777" stroke-dasharray="none"/>
<text x="282.26" y="87.52" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="282.26" cy="70.52" r="3.5"><title>Hubbard dimer regular 1.145×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard dimer regular</text>
<text x="760.00" y="43.00" text-anchor="end">1.145×</text>
<line x1="289.58" y1="60.89" x2="289.58" y2="47.89" stroke="#777" stroke-dasharray="none"/>
<text x="289.58" y="51.89" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="289.58" cy="60.89" r="3.5"><title>Hubbard dimer complex 1.072×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard dimer complex</text>
<text x="760.00" y="66.00" text-anchor="end">1.072×</text>
<line x1="221.53" y1="133.99" x2="208.53" y2="120.99" stroke="#777" stroke-dasharray="none"/>
<text x="208.53" y="124.99" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="221.53" cy="133.99" r="3.5"><title>Heisenberg-4×4 1.237×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Heisenberg-4×4</text>
<text x="760.00" y="89.00" text-anchor="end">1.237×</text>
<line x1="203.97" y1="148.45" x2="203.97" y2="161.45" stroke="#777" stroke-dasharray="none"/>
<text x="203.97" y="165.45" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="203.97" cy="148.45" r="3.5"><title>Kondo-chain-4 1.133×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Kondo-chain-4</text>
<text x="760.00" y="112.00" text-anchor="end">1.133×</text>
<line x1="208.58" y1="139.56" x2="183.58" y2="139.56" stroke="#777" stroke-dasharray="none"/>
<text x="183.58" y="143.56" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="208.58" cy="139.56" r="3.5"><title>Hubbard BackFlow complex 1.004×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard BackFlow complex</text>
<text x="760.00" y="135.00" text-anchor="end">1.004×</text>
<line x1="231.44" y1="119.09" x2="231.44" y2="106.09" stroke="#777" stroke-dasharray="none"/>
<text x="231.44" y="110.09" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="231.44" cy="119.09" r="3.5"><title>Hubbard Lanczos 1.074×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard Lanczos</text>
<text x="760.00" y="158.00" text-anchor="end">1.074×</text>
<line x1="162.74" y1="185.89" x2="162.74" y2="172.89" stroke="#777" stroke-dasharray="none"/>
<text x="162.74" y="176.89" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">7</text>
<circle cx="162.74" cy="185.89" r="3.5"><title>Heisenberg-4×4 input 1.018×</title></circle>
<text x="399.00" y="181.00" text-anchor="end">7</text>
<text x="412.00" y="181.00" text-anchor="start">Heisenberg-4×4 input</text>
<text x="760.00" y="181.00" text-anchor="end">1.018×</text>
<line x1="158.60" y1="189.48" x2="158.60" y2="202.48" stroke="#777" stroke-dasharray="none"/>
<text x="158.60" y="206.48" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">8</text>
<circle cx="158.60" cy="189.48" r="3.5"><title>Kondo-chain-4 input 1.002×</title></circle>
<text x="399.00" y="204.00" text-anchor="end">8</text>
<text x="412.00" y="204.00" text-anchor="start">Kondo-chain-4 input</text>
<text x="760.00" y="204.00" text-anchor="end">1.002×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="760.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard dimer regular | 1.145× | 0.32331 | 0.2824 | 19.68 | 17.22 | +12.5% | 0 | 12 × 1 × 2048 | 1 × 1 | Within budget |
| Hubbard dimer singular | — | — | — | — | — | — | — | 12 × 1 × 2048 | 1 × 1 | Not comparable |
| Hubbard dimer complex | 1.072× | 0.39757 | 0.3707 | 19.17 | 19.28 | -0.6% | 0 | 12 × 1 × 2048 | 1 × 1 | Within budget |
| Hubbard dimer complex singular | — | — | — | — | — | — | — | 12 × 1 × 2048 | 1 × 1 | Not comparable |
| Heisenberg-4×4 | 1.237× | 0.058102 | 0.046979 | 20.15 | 19.50 | +3.2% | 0 | 1 × 1 × 256 | 1 × 1 | Within budget |
| Kondo-chain-4 | 1.133× | 0.03538 | 0.031223 | 19.52 | 17.46 | +10.5% | 0 | 1 × 1 × 256 | 1 × 1 | Within budget |
| Hubbard BackFlow complex | 1.004× | 0.040301 | 0.040139 | 15.87 | 15.84 | +0.2% | 0 | 1 × 1 × 256 | 1 × 1 | Within budget |
| Hubbard Lanczos | 1.074× | 0.07689 | 0.071584 | 19.32 | 17.53 | +9.3% | 0 | 1 × 1 × 512 | 1 × 1 | Within budget |
| Heisenberg-4×4 input | 1.018× | 0.011033 | 0.010838 | 12.63 | 12.73 | -0.8% | Identical | 1 input | 1 × 1 | Within budget |
| Kondo-chain-4 input | 1.002× | 0.0098142 | 0.0097937 | 12.62 | 12.64 | -0.2% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-29-large-874450ba35446f62.json)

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
<line x1="296.56" y1="82.12" x2="296.56" y2="95.12" stroke="#777" stroke-dasharray="none"/>
<text x="296.56" y="99.12" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="296.56" cy="82.12" r="3.5"><title>Hubbard 8×8 direct SR 2.379×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 8×8 direct SR</text>
<text x="760.00" y="43.00" text-anchor="end">2.379×</text>
<line x1="278.69" y1="80.34" x2="278.69" y2="67.34" stroke="#777" stroke-dasharray="none"/>
<text x="278.69" y="71.34" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="278.69" cy="80.34" r="3.5"><title>Hubbard 8×8 SR-CG 1.366×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 8×8 SR-CG</text>
<text x="760.00" y="66.00" text-anchor="end">1.366×</text>
<line x1="249.24" y1="117.66" x2="249.24" y2="104.66" stroke="#777" stroke-dasharray="none"/>
<text x="249.24" y="108.66" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="249.24" cy="117.66" r="3.5"><title>Hubbard 8×8 fixed state 1.706×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 8×8 fixed state</text>
<text x="760.00" y="89.00" text-anchor="end">1.706×</text>
<line x1="122.50" y1="225.67" x2="122.50" y2="212.67" stroke="#777" stroke-dasharray="none"/>
<text x="122.50" y="216.67" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="122.50" cy="225.67" r="3.5"><title>Hubbard 8×8 input 1.005×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 8×8 input</text>
<text x="760.00" y="112.00" text-anchor="end">1.005×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="760.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 2.379× | 4.8421 | 2.035 | 2809.72 | 480.04 | +82.9% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.366× | 2.9226 | 2.14 | 35.31 | 33.76 | +4.4% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.706× | 1.2716 | 0.74531 | 28.75 | 28.23 | +1.8% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.005× | 0.035389 | 0.035222 | 12.65 | 12.67 | -0.2% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Models 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-29-models-70b4f5bc3758473b.json)

<div class="timing"><svg xmlns="http://www.w3.org/2000/svg" role="img" width="837" height="836" viewBox="0 0 837 836">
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
<line x1="183.04" y1="175.51" x2="183.04" y2="200.51" stroke="#777" stroke-dasharray="none"/>
<text x="183.04" y="204.51" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="183.04" cy="175.51" r="3.5"><title>Square Hubbard 6×6, half filled 1.347×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Square Hubbard 6×6, half filled</text>
<text x="829.00" y="43.00" text-anchor="end">1.347×</text>
<line x1="180.91" y1="178.10" x2="155.91" y2="153.10" stroke="#777" stroke-dasharray="none"/>
<text x="155.91" y="157.10" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="180.91" cy="178.10" r="3.5"><title>Square Hubbard 6×6, four holes 1.365×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Square Hubbard 6×6, four holes</text>
<text x="829.00" y="66.00" text-anchor="end">1.365×</text>
<line x1="184.11" y1="173.89" x2="209.11" y2="173.89" stroke="#777" stroke-dasharray="none"/>
<text x="209.11" y="177.89" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="184.11" cy="173.89" r="3.5"><title>Attractive Hubbard 6×6 1.327×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Attractive Hubbard 6×6</text>
<text x="829.00" y="89.00" text-anchor="end">1.327×</text>
<line x1="184.60" y1="173.47" x2="209.60" y2="198.47" stroke="#777" stroke-dasharray="none"/>
<text x="209.60" y="202.47" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="184.60" cy="173.47" r="3.5"><title>Extended Hubbard 6×6 1.329×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Extended Hubbard 6×6</text>
<text x="829.00" y="112.00" text-anchor="end">1.329×</text>
<line x1="188.46" y1="170.98" x2="151.46" y2="170.98" stroke="#777" stroke-dasharray="none"/>
<text x="151.46" y="174.98" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="188.46" cy="170.98" r="3.5"><title>Triangular Hubbard 6×6 1.382×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Triangular Hubbard 6×6</text>
<text x="829.00" y="135.00" text-anchor="end">1.382×</text>
<line x1="174.65" y1="180.65" x2="174.65" y2="143.65" stroke="#777" stroke-dasharray="none"/>
<text x="174.65" y="147.65" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="174.65" cy="180.65" r="3.5"><title>Honeycomb Hubbard 4×4, 32 sites 1.229×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Honeycomb Hubbard 4×4, 32 sites</text>
<text x="829.00" y="158.00" text-anchor="end">1.229×</text>
<line x1="173.17" y1="182.79" x2="173.17" y2="219.79" stroke="#777" stroke-dasharray="none"/>
<text x="173.17" y="223.79" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">7</text>
<circle cx="173.17" cy="182.79" r="3.5"><title>Hubbard chain, 32 sites 1.252×</title></circle>
<text x="399.00" y="181.00" text-anchor="end">7</text>
<text x="412.00" y="181.00" text-anchor="start">Hubbard chain, 32 sites</text>
<text x="829.00" y="181.00" text-anchor="end">1.252×</text>
<line x1="220.85" y1="130.05" x2="220.85" y2="117.05" stroke="#777" stroke-dasharray="none"/>
<text x="220.85" y="121.05" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">8</text>
<circle cx="220.85" cy="130.05" r="3.5"><title>Twisted Hubbard 6×6 1.085×</title></circle>
<text x="399.00" y="204.00" text-anchor="end">8</text>
<text x="412.00" y="204.00" text-anchor="start">Twisted Hubbard 6×6</text>
<text x="829.00" y="204.00" text-anchor="end">1.085×</text>
<line x1="247.52" y1="104.66" x2="247.52" y2="91.66" stroke="#777" stroke-dasharray="none"/>
<text x="247.52" y="95.66" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">9</text>
<circle cx="247.52" cy="104.66" r="3.5"><title>Square Kondo lattice 6×6 1.125×</title></circle>
<text x="399.00" y="227.00" text-anchor="end">9</text>
<text x="412.00" y="227.00" text-anchor="start">Square Kondo lattice 6×6</text>
<text x="829.00" y="227.00" text-anchor="end">1.125×</text>
<line x1="206.16" y1="144.74" x2="193.16" y2="131.74" stroke="#777" stroke-dasharray="none"/>
<text x="193.16" y="135.74" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">10</text>
<circle cx="206.16" cy="144.74" r="3.5"><title>Square J1–J2 Heisenberg 6×6 1.086×</title></circle>
<text x="399.00" y="250.00" text-anchor="end">10</text>
<text x="412.00" y="250.00" text-anchor="start">Square J1–J2 Heisenberg 6×6</text>
<text x="829.00" y="250.00" text-anchor="end">1.086×</text>
<line x1="203.59" y1="147.24" x2="216.59" y2="160.24" stroke="#777" stroke-dasharray="none"/>
<text x="216.59" y="164.24" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">11</text>
<circle cx="203.59" cy="147.24" r="3.5"><title>Triangular Heisenberg 6×6 1.083×</title></circle>
<text x="399.00" y="273.00" text-anchor="end">11</text>
<text x="412.00" y="273.00" text-anchor="start">Triangular Heisenberg 6×6</text>
<text x="829.00" y="273.00" text-anchor="end">1.083×</text>
<line x1="186.56" y1="165.35" x2="149.56" y2="128.35" stroke="#777" stroke-dasharray="none"/>
<text x="149.56" y="132.35" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">12</text>
<circle cx="186.56" cy="165.35" r="3.5"><title>Kagome Heisenberg, 30 sites 1.117×</title></circle>
<text x="399.00" y="296.00" text-anchor="end">12</text>
<text x="412.00" y="296.00" text-anchor="start">Kagome Heisenberg, 30 sites</text>
<text x="829.00" y="296.00" text-anchor="end">1.117×</text>
<line x1="189.73" y1="162.00" x2="189.73" y2="113.00" stroke="#777" stroke-dasharray="none"/>
<text x="189.73" y="117.00" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">13</text>
<circle cx="189.73" cy="162.00" r="3.5"><title>Heisenberg chain, 32 sites 1.111×</title></circle>
<text x="399.00" y="319.00" text-anchor="end">13</text>
<text x="412.00" y="319.00" text-anchor="start">Heisenberg chain, 32 sites</text>
<text x="829.00" y="319.00" text-anchor="end">1.111×</text>
<line x1="192.56" y1="159.41" x2="229.56" y2="196.41" stroke="#777" stroke-dasharray="none"/>
<text x="229.56" y="200.41" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">14</text>
<circle cx="192.56" cy="159.41" r="3.5"><title>Majumdar–Ghosh chain, 32 sites 1.119×</title></circle>
<text x="399.00" y="342.00" text-anchor="end">14</text>
<text x="412.00" y="342.00" text-anchor="start">Majumdar–Ghosh chain, 32 sites</text>
<text x="829.00" y="342.00" text-anchor="end">1.119×</text>
<line x1="157.19" y1="196.66" x2="144.19" y2="183.66" stroke="#777" stroke-dasharray="none"/>
<text x="144.19" y="187.66" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">15</text>
<circle cx="157.19" cy="196.66" r="3.5"><title>XXZ chain, 32 sites 1.180×</title></circle>
<text x="399.00" y="365.00" text-anchor="end">15</text>
<text x="412.00" y="365.00" text-anchor="start">XXZ chain, 32 sites</text>
<text x="829.00" y="365.00" text-anchor="end">1.180×</text>
<line x1="182.18" y1="166.15" x2="133.18" y2="166.15" stroke="#777" stroke-dasharray="none"/>
<text x="133.18" y="170.15" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">16</text>
<circle cx="182.18" cy="166.15" r="3.5"><title>Honeycomb Kitaev, 12 sites 1.009×</title></circle>
<text x="399.00" y="388.00" text-anchor="end">16</text>
<text x="412.00" y="388.00" text-anchor="start">Honeycomb Kitaev, 12 sites</text>
<text x="829.00" y="388.00" text-anchor="end">1.009×</text>
<line x1="153.73" y1="195.72" x2="153.73" y2="208.72" stroke="#777" stroke-dasharray="none"/>
<text x="153.73" y="212.72" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">17</text>
<circle cx="153.73" cy="195.72" r="3.5"><title>Transverse-field Ising, 16 sites 1.042×</title></circle>
<text x="399.00" y="411.00" text-anchor="end">17</text>
<text x="412.00" y="411.00" text-anchor="start">Transverse-field Ising, 16 sites</text>
<text x="829.00" y="411.00" text-anchor="end">1.042×</text>
<line x1="90.56" y1="257.39" x2="90.56" y2="232.39" stroke="#777" stroke-dasharray="none"/>
<text x="90.56" y="236.39" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">18</text>
<circle cx="90.56" cy="257.39" r="3.5"><title>Square Hubbard 6×6, half filled input 0.999×</title></circle>
<text x="399.00" y="434.00" text-anchor="end">18</text>
<text x="412.00" y="434.00" text-anchor="start">Square Hubbard 6×6, half filled input</text>
<text x="829.00" y="434.00" text-anchor="end">0.999×</text>
<line x1="90.67" y1="257.37" x2="115.67" y2="257.37" stroke="#777" stroke-dasharray="none"/>
<text x="115.67" y="261.37" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">19</text>
<circle cx="90.67" cy="257.37" r="3.5"><title>Square Hubbard 6×6, four holes input 1.001×</title></circle>
<text x="399.00" y="457.00" text-anchor="end">19</text>
<text x="412.00" y="457.00" text-anchor="start">Square Hubbard 6×6, four holes input</text>
<text x="829.00" y="457.00" text-anchor="end">1.001×</text>
<line x1="90.68" y1="257.35" x2="90.68" y2="220.35" stroke="#777" stroke-dasharray="none"/>
<text x="90.68" y="224.35" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">20</text>
<circle cx="90.68" cy="257.35" r="3.5"><title>Attractive Hubbard 6×6 input 1.001×</title></circle>
<text x="399.00" y="480.00" text-anchor="end">20</text>
<text x="412.00" y="480.00" text-anchor="start">Attractive Hubbard 6×6 input</text>
<text x="829.00" y="480.00" text-anchor="end">1.001×</text>
<line x1="91.45" y1="256.36" x2="91.45" y2="207.36" stroke="#777" stroke-dasharray="none"/>
<text x="91.45" y="211.36" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">21</text>
<circle cx="91.45" cy="256.36" r="3.5"><title>Extended Hubbard 6×6 input 0.995×</title></circle>
<text x="399.00" y="503.00" text-anchor="end">21</text>
<text x="412.00" y="503.00" text-anchor="start">Extended Hubbard 6×6 input</text>
<text x="829.00" y="503.00" text-anchor="end">0.995×</text>
<line x1="92.97" y1="255.39" x2="141.97" y2="255.39" stroke="#777" stroke-dasharray="none"/>
<text x="141.97" y="259.39" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">22</text>
<circle cx="92.97" cy="255.39" r="3.5"><title>Triangular Hubbard 6×6 input 1.010×</title></circle>
<text x="399.00" y="526.00" text-anchor="end">22</text>
<text x="412.00" y="526.00" text-anchor="start">Triangular Hubbard 6×6 input</text>
<text x="829.00" y="526.00" text-anchor="end">1.010×</text>
<line x1="86.59" y1="261.25" x2="111.59" y2="236.25" stroke="#777" stroke-dasharray="none"/>
<text x="111.59" y="240.25" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">23</text>
<circle cx="86.59" cy="261.25" r="3.5"><title>Honeycomb Hubbard 4×4, 32 sites input 0.995×</title></circle>
<text x="399.00" y="549.00" text-anchor="end">23</text>
<text x="412.00" y="549.00" text-anchor="start">Honeycomb Hubbard 4×4, 32 sites input</text>
<text x="829.00" y="549.00" text-anchor="end">0.995×</text>
<line x1="84.66" y1="262.61" x2="84.66" y2="189.61" stroke="#777" stroke-dasharray="none"/>
<text x="84.66" y="193.61" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">24</text>
<circle cx="84.66" cy="262.61" r="3.5"><title>Hubbard chain, 32 sites input 0.979×</title></circle>
<text x="399.00" y="572.00" text-anchor="end">24</text>
<text x="412.00" y="572.00" text-anchor="start">Hubbard chain, 32 sites input</text>
<text x="829.00" y="572.00" text-anchor="end">0.979×</text>
<line x1="90.27" y1="257.41" x2="163.27" y2="257.41" stroke="#777" stroke-dasharray="none"/>
<text x="163.27" y="261.41" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">25</text>
<circle cx="90.27" cy="257.41" r="3.5"><title>Twisted Hubbard 6×6 input 0.991×</title></circle>
<text x="399.00" y="595.00" text-anchor="end">25</text>
<text x="412.00" y="595.00" text-anchor="start">Twisted Hubbard 6×6 input</text>
<text x="829.00" y="595.00" text-anchor="end">0.991×</text>
<line x1="125.15" y1="222.86" x2="125.15" y2="209.86" stroke="#777" stroke-dasharray="none"/>
<text x="125.15" y="213.86" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">26</text>
<circle cx="125.15" cy="222.86" r="3.5"><title>Square Kondo lattice 6×6 input 1.000×</title></circle>
<text x="399.00" y="618.00" text-anchor="end">26</text>
<text x="412.00" y="618.00" text-anchor="start">Square Kondo lattice 6×6 input</text>
<text x="829.00" y="618.00" text-anchor="end">1.000×</text>
<line x1="91.49" y1="256.53" x2="91.49" y2="171.53" stroke="#777" stroke-dasharray="none"/>
<text x="91.49" y="175.53" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">27</text>
<circle cx="91.49" cy="256.53" r="3.5"><title>Square J1–J2 Heisenberg 6×6 input 1.000×</title></circle>
<text x="399.00" y="641.00" text-anchor="end">27</text>
<text x="412.00" y="641.00" text-anchor="start">Square J1–J2 Heisenberg 6×6 input</text>
<text x="829.00" y="641.00" text-anchor="end">1.000×</text>
<line x1="93.49" y1="254.12" x2="93.49" y2="157.12" stroke="#777" stroke-dasharray="none"/>
<text x="93.49" y="161.12" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">28</text>
<circle cx="93.49" cy="254.12" r="3.5"><title>Triangular Heisenberg 6×6 input 0.989×</title></circle>
<text x="399.00" y="664.00" text-anchor="end">28</text>
<text x="412.00" y="664.00" text-anchor="start">Triangular Heisenberg 6×6 input</text>
<text x="829.00" y="664.00" text-anchor="end">0.989×</text>
<line x1="85.03" y1="263.03" x2="182.03" y2="263.03" stroke="#777" stroke-dasharray="none"/>
<text x="182.03" y="267.03" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">29</text>
<circle cx="85.03" cy="263.03" r="3.5"><title>Kagome Heisenberg, 30 sites input 1.002×</title></circle>
<text x="399.00" y="687.00" text-anchor="end">29</text>
<text x="412.00" y="687.00" text-anchor="start">Kagome Heisenberg, 30 sites input</text>
<text x="829.00" y="687.00" text-anchor="end">1.002×</text>
<line x1="87.06" y1="261.59" x2="87.06" y2="140.59" stroke="#777" stroke-dasharray="none"/>
<text x="87.06" y="144.59" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">30</text>
<circle cx="87.06" cy="261.59" r="3.5"><title>Heisenberg chain, 32 sites input 1.019×</title></circle>
<text x="399.00" y="710.00" text-anchor="end">30</text>
<text x="412.00" y="710.00" text-anchor="start">Heisenberg chain, 32 sites input</text>
<text x="829.00" y="710.00" text-anchor="end">1.019×</text>
<line x1="87.15" y1="260.86" x2="208.15" y2="260.86" stroke="#777" stroke-dasharray="none"/>
<text x="208.15" y="264.86" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">31</text>
<circle cx="87.15" cy="260.86" r="3.5"><title>Majumdar–Ghosh chain, 32 sites input 1.000×</title></circle>
<text x="399.00" y="733.00" text-anchor="end">31</text>
<text x="412.00" y="733.00" text-anchor="start">Majumdar–Ghosh chain, 32 sites input</text>
<text x="829.00" y="733.00" text-anchor="end">1.000×</text>
<line x1="87.01" y1="261.67" x2="87.01" y2="116.67" stroke="#777" stroke-dasharray="none"/>
<text x="87.01" y="120.67" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">32</text>
<circle cx="87.01" cy="261.67" r="3.5"><title>XXZ chain, 32 sites input 1.019×</title></circle>
<text x="399.00" y="756.00" text-anchor="end">32</text>
<text x="412.00" y="756.00" text-anchor="start">XXZ chain, 32 sites input</text>
<text x="829.00" y="756.00" text-anchor="end">1.019×</text>
<line x1="83.07" y1="265.32" x2="228.07" y2="265.32" stroke="#777" stroke-dasharray="none"/>
<text x="228.07" y="269.32" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">33</text>
<circle cx="83.07" cy="265.32" r="3.5"><title>Honeycomb Kitaev, 12 sites input 1.011×</title></circle>
<text x="399.00" y="779.00" text-anchor="end">33</text>
<text x="412.00" y="779.00" text-anchor="start">Honeycomb Kitaev, 12 sites input</text>
<text x="829.00" y="779.00" text-anchor="end">1.011×</text>
<line x1="81.93" y1="265.92" x2="81.93" y2="96.92" stroke="#777" stroke-dasharray="none"/>
<text x="81.93" y="100.92" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">34</text>
<circle cx="81.93" cy="265.92" r="3.5"><title>Transverse-field Ising, 16 sites input 0.996×</title></circle>
<text x="399.00" y="802.00" text-anchor="end">34</text>
<text x="412.00" y="802.00" text-anchor="start">Transverse-field Ising, 16 sites input</text>
<text x="829.00" y="802.00" text-anchor="end">0.996×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="829.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Square Hubbard 6×6, half filled | 1.347× | 0.19579 | 0.14534 | 20.95 | 20.52 | +2.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Hubbard 6×6, four holes | 1.365× | 0.18436 | 0.13507 | 20.72 | 20.22 | +2.4% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Attractive Hubbard 6×6 | 1.327× | 0.20185 | 0.15214 | 20.92 | 20.53 | +1.9% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Extended Hubbard 6×6 | 1.329× | 0.20463 | 0.15396 | 20.90 | 20.64 | +1.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 | 1.382× | 0.22824 | 0.16519 | 21.19 | 20.47 | +3.4% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Hubbard 4×4, 32 sites | 1.229× | 0.15451 | 0.12567 | 20.57 | 20.09 | +2.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Hubbard chain, 32 sites | 1.252× | 0.14815 | 0.11833 | 20.62 | 20.16 | +2.2% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 | 1.085× | 0.56995 | 0.52518 | 19.98 | 20.08 | -0.5% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 | 1.125× | 1.211 | 1.0762 | 23.83 | 23.32 | +2.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square J1–J2 Heisenberg 6×6 | 1.086× | 0.37636 | 0.34671 | 20.28 | 19.63 | +3.2% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Triangular Heisenberg 6×6 | 1.083× | 0.35004 | 0.32306 | 20.26 | 19.60 | +3.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites | 1.117× | 0.2163 | 0.19369 | 20.15 | 19.53 | +3.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Heisenberg chain, 32 sites | 1.111× | 0.23656 | 0.21291 | 20.13 | 19.53 | +3.0% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Majumdar–Ghosh chain, 32 sites | 1.119× | 0.25627 | 0.22904 | 20.20 | 19.56 | +3.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| XXZ chain, 32 sites | 1.180× | 0.094314 | 0.079958 | 19.65 | 19.10 | +2.8% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites | 1.009× | 0.19109 | 0.18937 | 18.95 | 19.07 | -0.6% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Transverse-field Ising, 16 sites | 1.042× | 0.085543 | 0.082097 | 18.89 | 18.99 | -0.6% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Hubbard 6×6, half filled input | 0.999× | 0.014353 | 0.014371 | 12.65 | 12.68 | -0.2% | Identical | 1 input | 1 × 1 | Within budget |
| Square Hubbard 6×6, four holes input | 1.001× | 0.014397 | 0.014378 | 12.71 | 12.61 | +0.8% | Identical | 1 input | 1 × 1 | Within budget |
| Attractive Hubbard 6×6 input | 1.001× | 0.014401 | 0.014387 | 12.60 | 12.71 | -0.9% | Identical | 1 input | 1 × 1 | Within budget |
| Extended Hubbard 6×6 input | 0.995× | 0.014717 | 0.014795 | 12.63 | 12.70 | -0.6% | Identical | 1 input | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 input | 1.010× | 0.015361 | 0.015207 | 12.70 | 12.63 | +0.6% | Identical | 1 input | 1 × 1 | Within budget |
| Honeycomb Hubbard 4×4, 32 sites input | 0.995× | 0.012826 | 0.012884 | 12.60 | 12.62 | -0.2% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard chain, 32 sites input | 0.979× | 0.012145 | 0.0124 | 12.66 | 12.78 | -0.9% | Identical | 1 input | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 input | 0.991× | 0.014233 | 0.014361 | 12.65 | 12.65 | -0.0% | Identical | 1 input | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 input | 1.000× | 0.038138 | 0.038131 | 12.61 | 12.69 | -0.6% | Identical | 1 input | 1 × 1 | Within budget |
| Square J1–J2 Heisenberg 6×6 input | 1.000× | 0.014731 | 0.014726 | 12.66 | 12.64 | +0.2% | Identical | 1 input | 1 × 1 | Within budget |
| Triangular Heisenberg 6×6 input | 0.989× | 0.015591 | 0.015764 | 12.65 | 12.79 | -1.0% | Identical | 1 input | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites input | 1.002× | 0.012274 | 0.012254 | 12.68 | 12.70 | -0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Heisenberg chain, 32 sites input | 1.019× | 0.013 | 0.012763 | 12.68 | 12.71 | -0.2% | Identical | 1 input | 1 × 1 | Within budget |
| Majumdar–Ghosh chain, 32 sites input | 1.000× | 0.013033 | 0.01303 | 12.80 | 12.65 | +1.2% | Identical | 1 input | 1 × 1 | Inconclusive |
| XXZ chain, 32 sites input | 1.019× | 0.01298 | 0.012735 | 12.60 | 12.66 | -0.5% | Identical | 1 input | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites input | 1.011× | 0.011613 | 0.011487 | 12.62 | 12.63 | -0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Transverse-field Ising, 16 sites input | 0.996× | 0.011244 | 0.011292 | 12.63 | 12.64 | -0.1% | Identical | 1 input | 1 × 1 | Within budget |

Upstream coverage for [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) — smoke (incomplete), large (incomplete), scaling (not measured).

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

---
layout: null
title: mVMC benchmark results
---
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>mVMC benchmark results</title>
<style>
body { max-width: 82rem; margin: 1rem auto; padding: 0 1rem; background: white; color: black; font: 16px/1.5 system-ui, sans-serif }
@media (max-width: 26rem) { body { padding: 0 .5rem } }
h2 { font-size: 1.2rem; margin: 1em 0 .4em }
h3 { font-size: 1.05rem; margin: 1em 0 .3em }
p { margin: .45em 0 }
.timing { overflow-x: auto; margin: .5em 0 }
.timing svg { display: block; font: 14px system-ui, sans-serif; font-variant-numeric: tabular-nums }
table { display: block; overflow-x: auto; border-collapse: collapse; font-variant-numeric: tabular-nums }
td, th { border: 1px solid #aaa; padding: .3em; white-space: nowrap }
td:first-child { white-space: normal; min-width: 11rem }
</style>

## Benchmark results

Unofficial C fork of [mVMC](https://github.com/issp-center-dev/mVMC). [Repository](https://github.com/cohsh/mVMC) · [Full results](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md) · [Reproduction](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md)

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Selected cases 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Standard](data/2026-12-29-standard-d0a59961036f9a6a.json) · [Smoke](data/2026-12-29-smoke-f8acca4b31b44baf.json) · [Large](data/2026-12-29-large-eb027530d31c8aa6.json) · [Models](data/2026-12-29-models-054a1056da388430.json)

<div class="timing"><svg xmlns="http://www.w3.org/2000/svg" role="img" width="819" height="336" viewBox="0 0 819 336">
<title>Fixed work in seconds on equal logarithmic axes</title>
<desc>Below the diagonal the fork is faster. Numbers identify table rows. Only comparable fixed-work times are plotted.</desc>
<line x1="77.78" y1="16.00" x2="77.78" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="270.22" x2="332.00" y2="270.22" stroke="#ccc" stroke-dasharray="none"/>
<text x="77.78" y="298.00" text-anchor="middle">0.1</text>
<text x="61.00" y="274.22" text-anchor="end">0.1</text>
<line x1="159.26" y1="16.00" x2="159.26" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="188.74" x2="332.00" y2="188.74" stroke="#ccc" stroke-dasharray="none"/>
<text x="159.26" y="298.00" text-anchor="middle">1</text>
<text x="61.00" y="192.74" text-anchor="end">1</text>
<line x1="240.74" y1="16.00" x2="240.74" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="107.26" x2="332.00" y2="107.26" stroke="#ccc" stroke-dasharray="none"/>
<text x="240.74" y="298.00" text-anchor="middle">10</text>
<text x="61.00" y="111.26" text-anchor="end">10</text>
<line x1="322.22" y1="16.00" x2="322.22" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="25.78" x2="332.00" y2="25.78" stroke="#ccc" stroke-dasharray="none"/>
<text x="322.22" y="298.00" text-anchor="middle">100</text>
<text x="61.00" y="29.78" text-anchor="end">100</text>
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
<line x1="252.58" y1="110.97" x2="252.58" y2="97.97" stroke="#777" stroke-dasharray="none"/>
<text x="252.58" y="101.97" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="252.58" cy="110.97" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 1.552×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">1.552×</text>
<line x1="135.15" y1="242.61" x2="135.15" y2="255.61" stroke="#777" stroke-dasharray="none"/>
<text x="135.15" y="259.61" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="135.15" cy="242.61" r="3.5"><title>Hubbard 6×6 direct SR 2.319×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">2.319×</text>
<line x1="222.08" y1="149.10" x2="222.08" y2="136.10" stroke="#777" stroke-dasharray="none"/>
<text x="222.08" y="140.10" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="222.08" cy="149.10" r="3.5"><title>Hubbard 8×8 direct SR 1.925×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 8×8 direct SR</text>
<text x="811.00" y="89.00" text-anchor="end">1.925×</text>
<line x1="159.00" y1="205.39" x2="159.00" y2="218.39" stroke="#777" stroke-dasharray="none"/>
<text x="159.00" y="222.39" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="159.00" cy="205.39" r="3.5"><title>Hubbard 8×8 fixed state 1.589×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 8×8 fixed state</text>
<text x="811.00" y="112.00" text-anchor="end">1.589×</text>
<line x1="99.96" y1="258.33" x2="99.96" y2="271.33" stroke="#777" stroke-dasharray="none"/>
<text x="99.96" y="275.33" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="99.96" cy="258.33" r="3.5"><title>Triangular Hubbard 6×6 1.337×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Triangular Hubbard 6×6</text>
<text x="811.00" y="135.00" text-anchor="end">1.337×</text>
<line x1="123.44" y1="228.92" x2="123.44" y2="215.92" stroke="#777" stroke-dasharray="none"/>
<text x="123.44" y="219.92" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="123.44" cy="228.92" r="3.5"><title>Twisted Hubbard 6×6 1.131×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Twisted Hubbard 6×6</text>
<text x="811.00" y="158.00" text-anchor="end">1.131×</text>
<line x1="156.21" y1="194.28" x2="156.21" y2="181.28" stroke="#777" stroke-dasharray="none"/>
<text x="156.21" y="185.28" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">7</text>
<circle cx="156.21" cy="194.28" r="3.5"><title>Square Kondo lattice 6×6 1.073×</title></circle>
<text x="399.00" y="181.00" text-anchor="end">7</text>
<text x="412.00" y="181.00" text-anchor="start">Square Kondo lattice 6×6</text>
<text x="811.00" y="181.00" text-anchor="end">1.073×</text>
<line x1="98.39" y1="252.03" x2="98.39" y2="239.03" stroke="#777" stroke-dasharray="none"/>
<text x="98.39" y="243.03" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">8</text>
<circle cx="98.39" cy="252.03" r="3.5"><title>Kagome Heisenberg, 30 sites 1.071×</title></circle>
<text x="399.00" y="204.00" text-anchor="end">8</text>
<text x="412.00" y="204.00" text-anchor="start">Kagome Heisenberg, 30 sites</text>
<text x="811.00" y="204.00" text-anchor="end">1.071×</text>
<line x1="80.80" y1="267.28" x2="80.80" y2="218.28" stroke="#777" stroke-dasharray="none"/>
<text x="80.80" y="222.28" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">9</text>
<circle cx="80.80" cy="267.28" r="3.5"><title>Honeycomb Kitaev, 12 sites 1.002×</title></circle>
<text x="399.00" y="227.00" text-anchor="end">9</text>
<text x="412.00" y="227.00" text-anchor="start">Honeycomb Kitaev, 12 sites</text>
<text x="811.00" y="227.00" text-anchor="end">1.002×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.552× | 13.972 | 9.0041 | 11.38 | 11.45 | -0.6% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.319× | 0.50591 | 0.21819 | 296.79 | 61.31 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 8×8 direct SR | 1.925× | 5.9018 | 3.0652 | 2796.48 | 467.18 | +83.3% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | — | — | — | — | — | — | — | 3 × 128 | 1 × 1 | Not comparable |
| Hubbard 8×8 fixed state | 1.589× | 0.99281 | 0.62475 | 12.60 | 12.56 | +0.3% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 | 1.337× | 0.18718 | 0.13995 | 11.46 | 11.40 | +0.5% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 | 1.131× | 0.36337 | 0.32129 | 11.45 | 11.48 | -0.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 | 1.073× | 0.91742 | 0.85509 | 11.40 | 11.39 | +0.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites | 1.071× | 0.17907 | 0.16719 | 11.49 | 11.45 | +0.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites | 1.002× | 0.10892 | 0.10868 | 11.47 | 11.44 | +0.2% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |

**Not comparable** — Hubbard dimer singular, Hubbard dimer complex singular. **Slower** — Hubbard BackFlow complex (0.993×), input generation (11 comparisons).

[All cases, input timings and open checks](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md)

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Selected cases 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Standard](data/2026-12-29-standard-6097fffe3dc66738.json) · [Smoke](data/2026-12-29-smoke-7f4c2624ef688a0e.json) · [Large](data/2026-12-29-large-874450ba35446f62.json) · [Models](data/2026-12-29-models-70b4f5bc3758473b.json)

<div class="timing"><svg xmlns="http://www.w3.org/2000/svg" role="img" width="819" height="336" viewBox="0 0 819 336">
<title>Fixed work in seconds on equal logarithmic axes</title>
<desc>Below the diagonal the fork is faster. Numbers identify table rows. Only comparable fixed-work times are plotted.</desc>
<line x1="77.78" y1="16.00" x2="77.78" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="270.22" x2="332.00" y2="270.22" stroke="#ccc" stroke-dasharray="none"/>
<text x="77.78" y="298.00" text-anchor="middle">0.1</text>
<text x="61.00" y="274.22" text-anchor="end">0.1</text>
<line x1="159.26" y1="16.00" x2="159.26" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="188.74" x2="332.00" y2="188.74" stroke="#ccc" stroke-dasharray="none"/>
<text x="159.26" y="298.00" text-anchor="middle">1</text>
<text x="61.00" y="192.74" text-anchor="end">1</text>
<line x1="240.74" y1="16.00" x2="240.74" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="107.26" x2="332.00" y2="107.26" stroke="#ccc" stroke-dasharray="none"/>
<text x="240.74" y="298.00" text-anchor="middle">10</text>
<text x="61.00" y="111.26" text-anchor="end">10</text>
<line x1="322.22" y1="16.00" x2="322.22" y2="280.00" stroke="#ccc" stroke-dasharray="none"/>
<line x1="68.00" y1="25.78" x2="332.00" y2="25.78" stroke="#ccc" stroke-dasharray="none"/>
<text x="322.22" y="298.00" text-anchor="middle">100</text>
<text x="61.00" y="29.78" text-anchor="end">100</text>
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
<line x1="261.42" y1="100.57" x2="261.42" y2="87.57" stroke="#777" stroke-dasharray="none"/>
<text x="261.42" y="91.57" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="261.42" cy="100.57" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 1.485×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">1.485×</text>
<line x1="130.34" y1="255.27" x2="130.34" y2="242.27" stroke="#777" stroke-dasharray="none"/>
<text x="130.34" y="246.27" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="130.34" cy="255.27" r="3.5"><title>Hubbard 6×6 direct SR 2.895×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">2.895×</text>
<line x1="215.08" y1="163.60" x2="215.08" y2="176.60" stroke="#777" stroke-dasharray="none"/>
<text x="215.08" y="180.60" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="215.08" cy="163.60" r="3.5"><title>Hubbard 8×8 direct SR 2.379×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 8×8 direct SR</text>
<text x="811.00" y="89.00" text-anchor="end">2.379×</text>
<line x1="197.21" y1="161.82" x2="197.21" y2="148.82" stroke="#777" stroke-dasharray="none"/>
<text x="197.21" y="152.82" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="197.21" cy="161.82" r="3.5"><title>Hubbard 8×8 SR-CG 1.366×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 8×8 SR-CG</text>
<text x="811.00" y="112.00" text-anchor="end">1.366×</text>
<line x1="167.76" y1="199.14" x2="167.76" y2="212.14" stroke="#777" stroke-dasharray="none"/>
<text x="167.76" y="216.14" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="167.76" cy="199.14" r="3.5"><title>Hubbard 8×8 fixed state 1.706×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 8×8 fixed state</text>
<text x="811.00" y="135.00" text-anchor="end">1.706×</text>
<line x1="106.98" y1="252.46" x2="106.98" y2="265.46" stroke="#777" stroke-dasharray="none"/>
<text x="106.98" y="269.46" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="106.98" cy="252.46" r="3.5"><title>Triangular Hubbard 6×6 1.382×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Triangular Hubbard 6×6</text>
<text x="811.00" y="158.00" text-anchor="end">1.382×</text>
<line x1="139.36" y1="211.53" x2="139.36" y2="198.53" stroke="#777" stroke-dasharray="none"/>
<text x="139.36" y="202.53" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">7</text>
<circle cx="139.36" cy="211.53" r="3.5"><title>Twisted Hubbard 6×6 1.085×</title></circle>
<text x="399.00" y="181.00" text-anchor="end">7</text>
<text x="412.00" y="181.00" text-anchor="start">Twisted Hubbard 6×6</text>
<text x="811.00" y="181.00" text-anchor="end">1.085×</text>
<line x1="166.03" y1="186.14" x2="166.03" y2="173.14" stroke="#777" stroke-dasharray="none"/>
<text x="166.03" y="177.14" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">8</text>
<circle cx="166.03" cy="186.14" r="3.5"><title>Square Kondo lattice 6×6 1.125×</title></circle>
<text x="399.00" y="204.00" text-anchor="end">8</text>
<text x="412.00" y="204.00" text-anchor="start">Square Kondo lattice 6×6</text>
<text x="811.00" y="204.00" text-anchor="end">1.125×</text>
<line x1="105.08" y1="246.83" x2="105.08" y2="233.83" stroke="#777" stroke-dasharray="none"/>
<text x="105.08" y="237.83" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">9</text>
<circle cx="105.08" cy="246.83" r="3.5"><title>Kagome Heisenberg, 30 sites 1.117×</title></circle>
<text x="399.00" y="227.00" text-anchor="end">9</text>
<text x="412.00" y="227.00" text-anchor="start">Kagome Heisenberg, 30 sites</text>
<text x="811.00" y="227.00" text-anchor="end">1.117×</text>
<line x1="100.69" y1="247.63" x2="87.69" y2="260.63" stroke="#777" stroke-dasharray="none"/>
<text x="87.69" y="264.63" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">10</text>
<circle cx="100.69" cy="247.63" r="3.5"><title>Honeycomb Kitaev, 12 sites 1.009×</title></circle>
<text x="399.00" y="250.00" text-anchor="end">10</text>
<text x="412.00" y="250.00" text-anchor="start">Honeycomb Kitaev, 12 sites</text>
<text x="811.00" y="250.00" text-anchor="end">1.009×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.485× | 17.94 | 12.081 | 21.45 | 18.70 | +12.8% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.895× | 0.44169 | 0.15258 | 309.97 | 73.80 | +76.2% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 8×8 direct SR | 2.379× | 4.8421 | 2.035 | 2809.72 | 480.04 | +82.9% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.366× | 2.9226 | 2.14 | 35.31 | 33.76 | +4.4% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.706× | 1.2716 | 0.74531 | 28.75 | 28.23 | +1.8% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 | 1.382× | 0.22824 | 0.16519 | 21.19 | 20.47 | +3.4% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 | 1.085× | 0.56995 | 0.52518 | 19.98 | 20.08 | -0.5% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 | 1.125× | 1.211 | 1.0762 | 23.83 | 23.32 | +2.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites | 1.117× | 0.2163 | 0.19369 | 20.15 | 19.53 | +3.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites | 1.009× | 0.19109 | 0.18937 | 18.95 | 19.07 | -0.6% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |

**Not comparable** — Hubbard dimer singular, Hubbard dimer complex singular. **Slower** — input generation (7 comparisons).

[All cases, input timings and open checks](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md)

Upstream coverage for [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) — smoke (incomplete), large (incomplete), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md#time-to-precision) for independent replicas.

## Key changes from upstream

- Real stochastic reconfiguration (SR) uses real moments throughout matrix assembly, reducing [workspace memory](https://github.com/cohsh/mVMC/blob/develop/src/mVMC/setmemory.c). See the [fixed-work comparison](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md).
- For balanced antiparallel pairs, [optional spin compression](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#discrete-spin-projection) preserves the input quadrature moments.
- MPI ranks retain only their assigned samples in canonical runs without BackFlow or Lanczos corrections.
- Ordinary fixed-spin sampling and SR with antiparallel pairs retain configurations with [singular projection components](https://github.com/cohsh/mVMC/blob/develop/skills/mvmc-validation/references/dimer.md) when the total amplitude is nonzero. This path excludes BackFlow and Lanczos.
- [Research tools](https://github.com/cohsh/mVMC/blob/develop/skills/README.md) check inputs and restarts, diagnose SR and sampling, extract correlations and compare costs at a specified statistical precision.

[All highlights and supporting measurements](https://github.com/cohsh/mVMC/blob/develop/HIGHLIGHTS.md)

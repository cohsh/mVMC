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

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Selected cases 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](https://cohsh.github.io/mVMC/data/environments/env-b0380bb2457155cb747fab4f.json) · [Standard](https://cohsh.github.io/mVMC/data/2026-12-29-standard-a189ee6e509d6209.json) · [Smoke](https://cohsh.github.io/mVMC/data/2026-12-29-smoke-f3a974e5f5901479.json) · [Large](https://cohsh.github.io/mVMC/data/2026-12-29-large-d32cedfb824a13ee.json) · [Models](https://cohsh.github.io/mVMC/data/2026-12-29-models-afeda5ba77d758a8.json)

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
<line x1="261.44" y1="100.82" x2="261.44" y2="87.82" stroke="#777" stroke-dasharray="none"/>
<text x="261.44" y="91.82" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="261.44" cy="100.82" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 1.496×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">1.496×</text>
<line x1="130.38" y1="254.81" x2="130.38" y2="241.81" stroke="#777" stroke-dasharray="none"/>
<text x="130.38" y="245.81" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="130.38" cy="254.81" r="3.5"><title>Hubbard 6×6 direct SR 2.860×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">2.860×</text>
<line x1="215.08" y1="163.47" x2="215.08" y2="176.47" stroke="#777" stroke-dasharray="none"/>
<text x="215.08" y="180.47" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="215.08" cy="163.47" r="3.5"><title>Hubbard 8×8 direct SR 2.371×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 8×8 direct SR</text>
<text x="811.00" y="89.00" text-anchor="end">2.371×</text>
<line x1="197.25" y1="153.97" x2="197.25" y2="140.97" stroke="#777" stroke-dasharray="none"/>
<text x="197.25" y="144.97" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="197.25" cy="153.97" r="3.5"><title>Hubbard 8×8 SR-CG 1.095×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 8×8 SR-CG</text>
<text x="811.00" y="112.00" text-anchor="end">1.095×</text>
<line x1="167.77" y1="198.44" x2="167.77" y2="211.44" stroke="#777" stroke-dasharray="none"/>
<text x="167.77" y="215.44" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="167.77" cy="198.44" r="3.5"><title>Hubbard 8×8 fixed state 1.673×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 8×8 fixed state</text>
<text x="811.00" y="135.00" text-anchor="end">1.673×</text>
<line x1="107.05" y1="251.96" x2="107.05" y2="264.96" stroke="#777" stroke-dasharray="none"/>
<text x="107.05" y="268.96" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="107.05" cy="251.96" r="3.5"><title>Triangular Hubbard 6×6 1.365×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Triangular Hubbard 6×6</text>
<text x="811.00" y="158.00" text-anchor="end">1.365×</text>
<line x1="139.02" y1="212.02" x2="139.02" y2="199.02" stroke="#777" stroke-dasharray="none"/>
<text x="139.02" y="203.02" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">7</text>
<circle cx="139.02" cy="212.02" r="3.5"><title>Twisted Hubbard 6×6 1.090×</title></circle>
<text x="399.00" y="181.00" text-anchor="end">7</text>
<text x="412.00" y="181.00" text-anchor="start">Twisted Hubbard 6×6</text>
<text x="811.00" y="181.00" text-anchor="end">1.090×</text>
<line x1="165.80" y1="186.34" x2="165.80" y2="173.34" stroke="#777" stroke-dasharray="none"/>
<text x="165.80" y="177.34" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">8</text>
<circle cx="165.80" cy="186.34" r="3.5"><title>Square Kondo lattice 6×6 1.124×</title></circle>
<text x="399.00" y="204.00" text-anchor="end">8</text>
<text x="412.00" y="204.00" text-anchor="start">Square Kondo lattice 6×6</text>
<text x="811.00" y="204.00" text-anchor="end">1.124×</text>
<line x1="106.43" y1="245.49" x2="106.43" y2="232.49" stroke="#777" stroke-dasharray="none"/>
<text x="106.43" y="236.49" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">9</text>
<circle cx="106.43" cy="245.49" r="3.5"><title>Kagome Heisenberg, 30 sites 1.117×</title></circle>
<text x="399.00" y="227.00" text-anchor="end">9</text>
<text x="412.00" y="227.00" text-anchor="start">Kagome Heisenberg, 30 sites</text>
<text x="811.00" y="227.00" text-anchor="end">1.117×</text>
<line x1="99.01" y1="249.28" x2="86.01" y2="236.28" stroke="#777" stroke-dasharray="none"/>
<text x="86.01" y="240.28" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">10</text>
<circle cx="99.01" cy="249.28" r="3.5"><title>Honeycomb Kitaev, 12 sites 1.008×</title></circle>
<text x="399.00" y="250.00" text-anchor="end">10</text>
<text x="412.00" y="250.00" text-anchor="start">Honeycomb Kitaev, 12 sites</text>
<text x="811.00" y="250.00" text-anchor="end">1.008×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.496× | 17.949 | 11.997 | 21.65 | 18.95 | +12.5% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.860× | 0.4421 | 0.15456 | 310.18 | 74.07 | +76.1% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 8×8 direct SR | 2.371× | 4.8429 | 2.0423 | 2809.65 | 480.10 | +82.9% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.095× | 2.9256 | 2.6713 | 35.37 | 34.00 | +3.9% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.673× | 1.2718 | 0.76021 | 28.95 | 28.22 | +2.5% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 | 1.365× | 0.22869 | 0.16757 | 21.02 | 20.47 | +2.6% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 | 1.090× | 0.56446 | 0.51798 | 20.04 | 20.14 | -0.5% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 | 1.124× | 1.2029 | 1.0703 | 23.74 | 23.29 | +1.9% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites | 1.117× | 0.22475 | 0.20118 | 20.01 | 19.54 | +2.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites | 1.008× | 0.18219 | 0.18071 | 18.96 | 19.11 | -0.8% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |

**Not comparable** — Hubbard dimer singular, Hubbard dimer complex singular. **Slower** — input generation (11 comparisons).

[All cases, input timings and open checks](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md)

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF · All site pairs, 64 momenta. Elapsed time for 12 concurrent chains on distinct cores. Layout and peak RSS are per process.

**Spin-Correlations 2.0.0** · Requested on fork **green-products** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](https://cohsh.github.io/mVMC/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](https://cohsh.github.io/mVMC/data/2026-12-29-spin-correlations-c94c919dddc6c0cc.json)

**Slower** — input generation (1 comparison).

[All cases, input timings and open checks](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md)

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Selected cases 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](https://cohsh.github.io/mVMC/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Standard](https://cohsh.github.io/mVMC/data/2026-12-29-standard-050e09524d38eb2a.json) · [Smoke](https://cohsh.github.io/mVMC/data/2026-12-29-smoke-4820a9b2ad7631a4.json) · [Large](https://cohsh.github.io/mVMC/data/2026-12-29-large-e095fddd2d3b6125.json) · [Models](https://cohsh.github.io/mVMC/data/2026-12-29-models-c222b0f39396ddae.json)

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
<line x1="252.50" y1="110.58" x2="252.50" y2="97.58" stroke="#777" stroke-dasharray="none"/>
<text x="252.50" y="101.58" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="252.50" cy="110.58" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 1.531×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">1.531×</text>
<line x1="135.33" y1="242.16" x2="135.33" y2="255.16" stroke="#777" stroke-dasharray="none"/>
<text x="135.33" y="259.16" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="135.33" cy="242.16" r="3.5"><title>Hubbard 6×6 direct SR 2.301×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">2.301×</text>
<line x1="222.15" y1="148.89" x2="222.15" y2="135.89" stroke="#777" stroke-dasharray="none"/>
<text x="222.15" y="139.89" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="222.15" cy="148.89" r="3.5"><title>Hubbard 8×8 direct SR 1.918×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 8×8 direct SR</text>
<text x="811.00" y="89.00" text-anchor="end">1.918×</text>
<line x1="170.74" y1="181.91" x2="170.74" y2="168.91" stroke="#777" stroke-dasharray="none"/>
<text x="170.74" y="172.91" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="170.74" cy="181.91" r="3.5"><title>Hubbard 8×8 SR-CG 1.140×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 8×8 SR-CG</text>
<text x="811.00" y="112.00" text-anchor="end">1.140×</text>
<line x1="159.12" y1="205.21" x2="159.12" y2="218.21" stroke="#777" stroke-dasharray="none"/>
<text x="159.12" y="222.21" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="159.12" cy="205.21" r="3.5"><title>Hubbard 8×8 fixed state 1.586×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 8×8 fixed state</text>
<text x="811.00" y="135.00" text-anchor="end">1.586×</text>
<line x1="99.82" y1="258.30" x2="99.82" y2="271.30" stroke="#777" stroke-dasharray="none"/>
<text x="99.82" y="275.30" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="99.82" cy="258.30" r="3.5"><title>Triangular Hubbard 6×6 1.331×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Triangular Hubbard 6×6</text>
<text x="811.00" y="158.00" text-anchor="end">1.331×</text>
<line x1="123.28" y1="228.82" x2="123.28" y2="215.82" stroke="#777" stroke-dasharray="none"/>
<text x="123.28" y="219.82" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">7</text>
<circle cx="123.28" cy="228.82" r="3.5"><title>Twisted Hubbard 6×6 1.123×</title></circle>
<text x="399.00" y="181.00" text-anchor="end">7</text>
<text x="412.00" y="181.00" text-anchor="start">Twisted Hubbard 6×6</text>
<text x="811.00" y="181.00" text-anchor="end">1.123×</text>
<line x1="156.21" y1="194.21" x2="143.21" y2="181.21" stroke="#777" stroke-dasharray="none"/>
<text x="143.21" y="185.21" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">8</text>
<circle cx="156.21" cy="194.21" r="3.5"><title>Square Kondo lattice 6×6 1.071×</title></circle>
<text x="399.00" y="204.00" text-anchor="end">8</text>
<text x="412.00" y="204.00" text-anchor="start">Square Kondo lattice 6×6</text>
<text x="811.00" y="204.00" text-anchor="end">1.071×</text>
<line x1="98.16" y1="252.35" x2="98.16" y2="239.35" stroke="#777" stroke-dasharray="none"/>
<text x="98.16" y="243.35" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">9</text>
<circle cx="98.16" cy="252.35" r="3.5"><title>Kagome Heisenberg, 30 sites 1.074×</title></circle>
<text x="399.00" y="227.00" text-anchor="end">9</text>
<text x="412.00" y="227.00" text-anchor="start">Kagome Heisenberg, 30 sites</text>
<text x="811.00" y="227.00" text-anchor="end">1.074×</text>
<line x1="80.59" y1="267.50" x2="80.59" y2="218.50" stroke="#777" stroke-dasharray="none"/>
<text x="80.59" y="222.50" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">10</text>
<circle cx="80.59" cy="267.50" r="3.5"><title>Honeycomb Kitaev, 12 sites 1.003×</title></circle>
<text x="399.00" y="250.00" text-anchor="end">10</text>
<text x="412.00" y="250.00" text-anchor="start">Honeycomb Kitaev, 12 sites</text>
<text x="811.00" y="250.00" text-anchor="end">1.003×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.531× | 13.942 | 9.1051 | 11.46 | 11.40 | +0.5% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.301× | 0.50851 | 0.221 | 296.70 | 61.41 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 8×8 direct SR | 1.918× | 5.9138 | 3.084 | 2796.50 | 467.22 | +83.3% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.140× | 1.3833 | 1.2129 | 19.19 | 18.48 | +3.7% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.586× | 0.99607 | 0.6279 | 12.52 | 12.53 | -0.1% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 | 1.331× | 0.18644 | 0.14007 | 11.38 | 11.47 | -0.8% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 | 1.123× | 0.36179 | 0.32215 | 11.43 | 11.46 | -0.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 | 1.071× | 0.91738 | 0.85681 | 11.42 | 11.47 | -0.5% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites | 1.074× | 0.17789 | 0.1657 | 11.48 | 11.47 | +0.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites | 1.003× | 0.10828 | 0.108 | 11.40 | 11.50 | -0.8% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |

**Not comparable** — Hubbard dimer singular, Hubbard dimer complex singular. **Slower** — Hubbard BackFlow complex (0.996×), input generation (9 comparisons).

[All cases, input timings and open checks](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md)

[Experimental options](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#isolate-an-experimental-algorithm) apply only to eligible cases. Unmarked tables use defaults. Coverage counts default runs only.

Upstream coverage for [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) — smoke (incomplete), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md#time-to-precision) for independent replicas.

## Key changes from upstream

- Real stochastic reconfiguration (SR) uses real moments throughout matrix assembly, reducing [workspace memory](https://github.com/cohsh/mVMC/blob/develop/src/mVMC/setmemory.c). See the [fixed-work comparison](https://github.com/cohsh/mVMC/blob/develop/BENCHMARKS.md).
- SR-CG keeps full-width products by default. The [8×8 Hubbard runs](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#isolate-an-experimental-algorithm) matched upstream in stopping iterations and parameter histories with OpenBLAS and MKL. Explicit cache panels can change the trajectory.
- MPI ranks retain only their assigned samples in canonical runs without BackFlow or Lanczos corrections.
- Ordinary fixed-spin sampling and SR with antiparallel pairs retain configurations with [singular projection components](https://github.com/cohsh/mVMC/blob/develop/skills/mvmc-validation/references/dimer.md) when the total amplitude is nonzero. This path excludes BackFlow and Lanczos.
- [Research tools](https://github.com/cohsh/mVMC/blob/develop/skills/README.md) check inputs and restarts, diagnose SR and sampling, extract correlations and compare costs at a specified statistical precision.

[All highlights and supporting measurements](https://github.com/cohsh/mVMC/blob/develop/HIGHLIGHTS.md)

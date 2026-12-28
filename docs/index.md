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

**Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-28-standard-4e492d24d41b52ae.json)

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
<line x1="288.38" y1="59.04" x2="288.38" y2="46.04" stroke="#777" stroke-dasharray="none"/>
<text x="288.38" y="50.04" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="288.38" cy="59.04" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 0.974×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">0.974×</text>
<line x1="207.32" y1="163.43" x2="207.32" y2="150.43" stroke="#777" stroke-dasharray="none"/>
<text x="207.32" y="154.43" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="207.32" cy="163.43" r="3.5"><title>Hubbard 6×6 direct SR 2.828×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">2.828×</text>
<line x1="176.01" y1="172.77" x2="176.01" y2="159.77" stroke="#777" stroke-dasharray="none"/>
<text x="176.01" y="163.77" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="176.01" cy="172.77" r="3.5"><title>Hubbard 6×6 SR-CG 1.036×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 6×6 SR-CG</text>
<text x="811.00" y="89.00" text-anchor="end">1.036×</text>
<line x1="232.69" y1="115.58" x2="232.69" y2="102.58" stroke="#777" stroke-dasharray="none"/>
<text x="232.69" y="106.58" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="232.69" cy="115.58" r="3.5"><title>Hubbard 4×2 fixed state 1.012×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 4×2 fixed state</text>
<text x="811.00" y="112.00" text-anchor="end">1.012×</text>
<line x1="122.51" y1="225.48" x2="122.51" y2="238.48" stroke="#777" stroke-dasharray="none"/>
<text x="122.51" y="242.48" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="122.51" cy="225.48" r="3.5"><title>Hubbard 4×2 input 1.000×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 4×2 input</text>
<text x="811.00" y="135.00" text-anchor="end">1.000×</text>
<line x1="132.82" y1="214.92" x2="132.82" y2="201.92" stroke="#777" stroke-dasharray="none"/>
<text x="132.82" y="205.92" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="132.82" cy="214.92" r="3.5"><title>Hubbard 6×6 input 0.988×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard 6×6 input</text>
<text x="811.00" y="158.00" text-anchor="end">0.988×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 0.974× | 17.953 | 18.441 | 21.59 | 18.81 | +12.9% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.828× | 0.44178 | 0.15621 | 310.17 | 73.96 | +76.2% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.036× | 0.10566 | 0.10196 | 21.44 | 20.46 | +4.6% | 0 | 3 × 32 | 1 × 1 | Inconclusive |
| Hubbard 4×2 fixed state | 1.012× | 1.409 | 1.3918 | 19.90 | 17.48 | +12.2% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.000× | 0.0091592 | 0.0091637 | 12.67 | 12.63 | +0.3% | Identical | 1 input | 1 × 1 | Inconclusive |
| Hubbard 6×6 input | 0.988× | 0.014672 | 0.014853 | 12.78 | 12.64 | +1.1% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-28-standard-34b039538b7baf3e.json)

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
<line x1="288.36" y1="59.04" x2="288.36" y2="46.04" stroke="#777" stroke-dasharray="none"/>
<text x="288.36" y="50.04" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="288.36" cy="59.04" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 0.973×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">0.973×</text>
<line x1="207.24" y1="189.56" x2="207.24" y2="176.56" stroke="#777" stroke-dasharray="none"/>
<text x="207.24" y="180.56" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="207.24" cy="189.56" r="3.5"><title>Hubbard 6×6 direct SR 9.304×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">9.304×</text>
<line x1="175.90" y1="173.14" x2="175.90" y2="160.14" stroke="#777" stroke-dasharray="none"/>
<text x="175.90" y="164.14" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="175.90" cy="173.14" r="3.5"><title>Hubbard 6×6 SR-CG 1.049×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 6×6 SR-CG</text>
<text x="811.00" y="89.00" text-anchor="end">1.049×</text>
<line x1="233.37" y1="115.09" x2="233.37" y2="102.09" stroke="#777" stroke-dasharray="none"/>
<text x="233.37" y="106.09" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="233.37" cy="115.09" r="3.5"><title>Hubbard 4×2 fixed state 1.021×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 4×2 fixed state</text>
<text x="811.00" y="112.00" text-anchor="end">1.021×</text>
<line x1="122.58" y1="225.59" x2="122.58" y2="238.59" stroke="#777" stroke-dasharray="none"/>
<text x="122.58" y="242.59" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="122.58" cy="225.59" r="3.5"><title>Hubbard 4×2 input 1.008×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 4×2 input</text>
<text x="811.00" y="135.00" text-anchor="end">1.008×</text>
<line x1="132.50" y1="215.76" x2="132.50" y2="202.76" stroke="#777" stroke-dasharray="none"/>
<text x="132.50" y="206.76" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="132.50" cy="215.76" r="3.5"><title>Hubbard 6×6 input 1.012×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard 6×6 input</text>
<text x="811.00" y="158.00" text-anchor="end">1.012×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 0.973× | 17.939 | 18.438 | 21.21 | 18.71 | +11.8% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 9.304× | 0.44025 | 0.047317 | 310.17 | 22.71 | +92.7% | 4.7294e-11 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.049× | 0.1051 | 0.10021 | 21.59 | 20.41 | +5.5% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.021× | 1.4532 | 1.4228 | 19.95 | 17.49 | +12.3% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Inconclusive |
| Hubbard 4×2 input | 1.008× | 0.0091912 | 0.0091199 | 12.77 | 12.68 | +0.7% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.012× | 0.014464 | 0.014292 | 12.70 | 12.69 | +0.0% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-28-large-4c08e3cef6a80e2b.json)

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
<line x1="296.55" y1="80.78" x2="296.55" y2="93.78" stroke="#777" stroke-dasharray="none"/>
<text x="296.55" y="97.78" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="296.55" cy="80.78" r="3.5"><title>Hubbard 8×8 direct SR 2.291×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 8×8 direct SR</text>
<text x="760.00" y="43.00" text-anchor="end">2.291×</text>
<line x1="278.70" y1="70.74" x2="278.70" y2="57.74" stroke="#777" stroke-dasharray="none"/>
<text x="278.70" y="61.74" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="278.70" cy="70.74" r="3.5"><title>Hubbard 8×8 SR-CG 1.042×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 8×8 SR-CG</text>
<text x="760.00" y="66.00" text-anchor="end">1.042×</text>
<line x1="249.26" y1="108.69" x2="249.26" y2="95.69" stroke="#777" stroke-dasharray="none"/>
<text x="249.26" y="99.69" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="249.26" cy="108.69" r="3.5"><title>Hubbard 8×8 fixed state 1.325×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 8×8 fixed state</text>
<text x="760.00" y="89.00" text-anchor="end">1.325×</text>
<line x1="122.71" y1="225.27" x2="122.71" y2="212.27" stroke="#777" stroke-dasharray="none"/>
<text x="122.71" y="216.27" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="122.71" cy="225.27" r="3.5"><title>Hubbard 8×8 input 0.999×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 8×8 input</text>
<text x="760.00" y="112.00" text-anchor="end">0.999×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="760.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 2.291× | 4.8404 | 2.1131 | 2809.63 | 480.15 | +82.9% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.042× | 2.9232 | 2.8066 | 35.15 | 33.95 | +3.4% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.325× | 1.2722 | 0.96036 | 28.82 | 27.43 | +4.8% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 0.999× | 0.0356 | 0.035622 | 12.75 | 12.69 | +0.5% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-28-large-301999384ff64b33.json)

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
<line x1="296.53" y1="149.10" x2="296.53" y2="136.10" stroke="#777" stroke-dasharray="none"/>
<text x="296.53" y="140.10" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="296.53" cy="149.10" r="3.5"><title>Hubbard 8×8 direct SR 15.782×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 8×8 direct SR</text>
<text x="760.00" y="43.00" text-anchor="end">15.782×</text>
<line x1="278.69" y1="70.74" x2="278.69" y2="57.74" stroke="#777" stroke-dasharray="none"/>
<text x="278.69" y="61.74" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="278.69" cy="70.74" r="3.5"><title>Hubbard 8×8 SR-CG 1.041×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 8×8 SR-CG</text>
<text x="760.00" y="66.00" text-anchor="end">1.041×</text>
<line x1="249.23" y1="108.67" x2="249.23" y2="95.67" stroke="#777" stroke-dasharray="none"/>
<text x="249.23" y="99.67" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="249.23" cy="108.67" r="3.5"><title>Hubbard 8×8 fixed state 1.323×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 8×8 fixed state</text>
<text x="760.00" y="89.00" text-anchor="end">1.323×</text>
<line x1="122.71" y1="225.43" x2="122.71" y2="212.43" stroke="#777" stroke-dasharray="none"/>
<text x="122.71" y="216.43" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="122.71" cy="225.43" r="3.5"><title>Hubbard 8×8 input 1.004×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 8×8 input</text>
<text x="760.00" y="112.00" text-anchor="end">1.004×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="760.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 15.782× | 4.8384 | 0.30657 | 2809.65 | 41.27 | +98.5% | 4.9477e-10 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.041× | 2.9228 | 2.8067 | 35.23 | 34.05 | +3.3% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.323× | 1.2711 | 0.9608 | 28.90 | 27.50 | +4.8% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.004× | 0.035603 | 0.035454 | 12.70 | 12.70 | -0.0% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · Requested on fork **reuse, spin, stream** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [683c814e84](https://github.com/cohsh/mVMC/commit/683c814e847032e0268451b77ffad0edc8452cd4) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-28-standard-983e54039414b1f3.json)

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
<line x1="288.34" y1="76.83" x2="288.34" y2="63.83" stroke="#777" stroke-dasharray="none"/>
<text x="288.34" y="67.83" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="288.34" cy="76.83" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 2.192×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">2.192×</text>
<line x1="207.14" y1="163.87" x2="207.14" y2="150.87" stroke="#777" stroke-dasharray="none"/>
<text x="207.14" y="154.87" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="207.14" cy="163.87" r="3.5"><title>Hubbard 6×6 direct SR 2.861×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">2.861×</text>
<line x1="175.91" y1="173.08" x2="175.91" y2="160.08" stroke="#777" stroke-dasharray="none"/>
<text x="175.91" y="164.08" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="175.91" cy="173.08" r="3.5"><title>Hubbard 6×6 SR-CG 1.046×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 6×6 SR-CG</text>
<text x="811.00" y="89.00" text-anchor="end">1.046×</text>
<line x1="232.38" y1="118.61" x2="232.38" y2="105.61" stroke="#777" stroke-dasharray="none"/>
<text x="232.38" y="109.61" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="232.38" cy="118.61" r="3.5"><title>Hubbard 4×2 fixed state 1.146×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 4×2 fixed state</text>
<text x="811.00" y="112.00" text-anchor="end">1.146×</text>
<line x1="123.53" y1="224.97" x2="123.53" y2="237.97" stroke="#777" stroke-dasharray="none"/>
<text x="123.53" y="241.97" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="123.53" cy="224.97" r="3.5"><title>Hubbard 4×2 input 1.023×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 4×2 input</text>
<text x="811.00" y="135.00" text-anchor="end">1.023×</text>
<line x1="132.74" y1="215.30" x2="132.74" y2="202.30" stroke="#777" stroke-dasharray="none"/>
<text x="132.74" y="206.30" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="132.74" cy="215.30" r="3.5"><title>Hubbard 6×6 input 1.002×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard 6×6 input</text>
<text x="811.00" y="158.00" text-anchor="end">1.002×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 2.192× | 17.927 | 8.1765 | 21.75 | 19.14 | +12.0% | 7.8347e-10 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.861× | 0.4382 | 0.15314 | 310.21 | 73.88 | +76.2% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.046× | 0.10515 | 0.10049 | 21.43 | 20.20 | +5.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.146× | 1.3888 | 1.2118 | 19.89 | 18.62 | +6.4% | 4.5475e-13 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.023× | 0.0095984 | 0.0093825 | 12.76 | 12.62 | +1.1% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.002× | 0.014623 | 0.014595 | 12.63 | 12.63 | +0.0% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · Requested on fork **reuse, spin** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [ca4904bc01](https://github.com/cohsh/mVMC/commit/ca4904bc012e3ec542805b8f18edf2318bbdd18e) · [Environment](data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](data/2026-12-28-standard-a6fe3faf9e049adb.json)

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
<line x1="288.35" y1="76.74" x2="288.35" y2="63.74" stroke="#777" stroke-dasharray="none"/>
<text x="288.35" y="67.74" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="288.35" cy="76.74" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 2.183×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">2.183×</text>
<line x1="207.21" y1="163.14" x2="207.21" y2="150.14" stroke="#777" stroke-dasharray="none"/>
<text x="207.21" y="154.14" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="207.21" cy="163.14" r="3.5"><title>Hubbard 6×6 direct SR 2.777×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">2.777×</text>
<line x1="176.01" y1="172.08" x2="176.01" y2="159.08" stroke="#777" stroke-dasharray="none"/>
<text x="176.01" y="163.08" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="176.01" cy="172.08" r="3.5"><title>Hubbard 6×6 SR-CG 1.004×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 6×6 SR-CG</text>
<text x="811.00" y="89.00" text-anchor="end">1.004×</text>
<line x1="232.80" y1="118.17" x2="232.80" y2="105.17" stroke="#777" stroke-dasharray="none"/>
<text x="232.80" y="109.17" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="232.80" cy="118.17" r="3.5"><title>Hubbard 4×2 fixed state 1.145×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 4×2 fixed state</text>
<text x="811.00" y="112.00" text-anchor="end">1.145×</text>
<line x1="122.72" y1="225.06" x2="122.72" y2="238.06" stroke="#777" stroke-dasharray="none"/>
<text x="122.72" y="242.06" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="122.72" cy="225.06" r="3.5"><title>Hubbard 4×2 input 0.990×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 4×2 input</text>
<text x="811.00" y="135.00" text-anchor="end">0.990×</text>
<line x1="132.80" y1="215.16" x2="132.80" y2="202.16" stroke="#777" stroke-dasharray="none"/>
<text x="132.80" y="206.16" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="132.80" cy="215.16" r="3.5"><title>Hubbard 6×6 input 0.998×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard 6×6 input</text>
<text x="811.00" y="158.00" text-anchor="end">0.998×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 2.183× | 17.931 | 8.2127 | 21.77 | 19.96 | +8.3% | 7.8347e-10 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.777× | 0.43958 | 0.15827 | 310.05 | 74.19 | +76.1% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.004× | 0.10562 | 0.10519 | 21.47 | 20.49 | +4.6% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.145× | 1.4156 | 1.2361 | 19.87 | 18.63 | +6.2% | 4.5475e-13 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 0.990× | 0.009249 | 0.0093434 | 12.67 | 12.64 | +0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 0.998× | 0.014661 | 0.014688 | 12.69 | 12.69 | -0.0% | Identical | 1 input | 1 × 1 | Inconclusive |

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

Historical · **Standard 2.0.0** · 2026-12-28 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [9c6382807b](https://github.com/cohsh/mVMC/commit/9c6382807b37e12bff225e2de3e0526f4a64d86f) · [Environment](data/environments/env-92016029d9dda7ad48437d99.json) · [Data](data/2026-12-28-standard-4849868cee778aa4.json)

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
<line x1="272.83" y1="76.69" x2="272.83" y2="63.69" stroke="#777" stroke-dasharray="none"/>
<text x="272.83" y="67.69" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">1</text>
<circle cx="272.83" cy="76.69" r="3.5"><title>Hubbard 4×2 optimization (direct SR) 1.058×</title></circle>
<text x="399.00" y="43.00" text-anchor="end">1</text>
<text x="412.00" y="43.00" text-anchor="start">Hubbard 4×2 optimization (direct SR)</text>
<text x="811.00" y="43.00" text-anchor="end">1.058×</text>
<line x1="182.05" y1="188.42" x2="182.05" y2="175.42" stroke="#777" stroke-dasharray="none"/>
<text x="182.05" y="179.42" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">2</text>
<circle cx="182.05" cy="188.42" r="3.5"><title>Hubbard 6×6 direct SR 2.296×</title></circle>
<text x="399.00" y="66.00" text-anchor="end">2</text>
<text x="412.00" y="66.00" text-anchor="start">Hubbard 6×6 direct SR</text>
<text x="811.00" y="66.00" text-anchor="end">2.296×</text>
<line x1="135.42" y1="213.17" x2="135.42" y2="200.17" stroke="#777" stroke-dasharray="none"/>
<text x="135.42" y="204.17" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">3</text>
<circle cx="135.42" cy="213.17" r="3.5"><title>Hubbard 6×6 SR-CG 1.022×</title></circle>
<text x="399.00" y="89.00" text-anchor="end">3</text>
<text x="412.00" y="89.00" text-anchor="start">Hubbard 6×6 SR-CG</text>
<text x="811.00" y="89.00" text-anchor="end">1.022×</text>
<line x1="214.62" y1="133.69" x2="214.62" y2="120.69" stroke="#777" stroke-dasharray="none"/>
<text x="214.62" y="124.69" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">4</text>
<circle cx="214.62" cy="133.69" r="3.5"><title>Hubbard 4×2 fixed state 1.012×</title></circle>
<text x="399.00" y="112.00" text-anchor="end">4</text>
<text x="412.00" y="112.00" text-anchor="start">Hubbard 4×2 fixed state</text>
<text x="811.00" y="112.00" text-anchor="end">1.012×</text>
<line x1="90.18" y1="257.28" x2="90.18" y2="270.28" stroke="#777" stroke-dasharray="none"/>
<text x="90.18" y="274.28" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">5</text>
<circle cx="90.18" cy="257.28" r="3.5"><title>Hubbard 4×2 input 0.980×</title></circle>
<text x="399.00" y="135.00" text-anchor="end">5</text>
<text x="412.00" y="135.00" text-anchor="start">Hubbard 4×2 input</text>
<text x="811.00" y="135.00" text-anchor="end">0.980×</text>
<line x1="96.28" y1="251.75" x2="96.28" y2="238.75" stroke="#777" stroke-dasharray="none"/>
<text x="96.28" y="242.75" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">6</text>
<circle cx="96.28" cy="251.75" r="3.5"><title>Hubbard 6×6 input 1.001×</title></circle>
<text x="399.00" y="158.00" text-anchor="end">6</text>
<text x="412.00" y="158.00" text-anchor="start">Hubbard 6×6 input</text>
<text x="811.00" y="158.00" text-anchor="end">1.001×</text>
<text x="412.00" y="20.00" text-anchor="start">Fixed work</text>
<text x="811.00" y="20.00" text-anchor="end">Speedup</text>
</svg></div>

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.058× | 14.781 | 13.973 | 11.37 | 11.34 | +0.3% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.296× | 0.51496 | 0.2243 | 296.73 | 61.35 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.022× | 0.091805 | 0.089812 | 11.29 | 11.38 | -0.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.012× | 1.7174 | 1.6977 | 11.43 | 11.46 | -0.3% | 0 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 0.980× | 0.017225 | 0.017572 | 11.31 | 11.34 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.001× | 0.02159 | 0.021561 | 11.33 | 11.37 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |

[Experimental options](https://github.com/cohsh/mVMC/blob/develop/benchmarks/README.md#isolate-an-experimental-algorithm) apply only to eligible cases. Unmarked tables use defaults. Coverage counts default runs only.

Upstream coverage for [bb5a3c17fe](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482) — smoke (not measured), scaling (not measured).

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

# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)

## Fixed work against upstream mVMC 1.5.0

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-standard-a189ee6e509d6209.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.496× | 17.949 | 11.997 | 21.65 | 18.95 | +12.5% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.860× | 0.4421 | 0.15456 | 310.18 | 74.07 | +76.1% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.178× | 0.10597 | 0.089984 | 21.47 | 20.47 | +4.7% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.041× | 1.3985 | 1.3434 | 19.89 | 17.54 | +11.8% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 0.997× | 0.0091173 | 0.0091435 | 12.69 | 12.68 | +0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.000× | 0.014482 | 0.014481 | 12.72 | 12.62 | +0.8% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-smoke-f3a974e5f5901479.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard dimer regular | 1.144× | 0.32676 | 0.28575 | 19.73 | 17.15 | +13.1% | 0 | 12 × 1 × 2048 | 1 × 1 | Within budget |
| Hubbard dimer singular | — | — | — | — | — | — | — | 12 × 1 × 2048 | 1 × 1 | Not comparable |
| Hubbard dimer complex | 1.073× | 0.40323 | 0.37573 | 19.16 | 19.27 | -0.6% | 0 | 12 × 1 × 2048 | 1 × 1 | Within budget |
| Hubbard dimer complex singular | — | — | — | — | — | — | — | 12 × 1 × 2048 | 1 × 1 | Not comparable |
| Heisenberg-4×4 | 1.248× | 0.058843 | 0.047135 | 20.16 | 19.49 | +3.3% | 0 | 1 × 1 × 256 | 1 × 1 | Within budget |
| Kondo-chain-4 | 1.111× | 0.035434 | 0.031883 | 19.64 | 17.37 | +11.6% | 0 | 1 × 1 × 256 | 1 × 1 | Within budget |
| Hubbard BackFlow complex | 1.008× | 0.040178 | 0.03984 | 15.72 | 16.02 | -1.9% | 0 | 1 × 1 × 256 | 1 × 1 | Within budget |
| Hubbard Lanczos | 1.087× | 0.077347 | 0.071156 | 19.31 | 17.61 | +8.8% | 0 | 1 × 1 × 512 | 1 × 1 | Within budget |
| Heisenberg-4×4 input | 1.010× | 0.010918 | 0.010814 | 12.62 | 12.69 | -0.5% | Identical | 1 input | 1 × 1 | Within budget |
| Kondo-chain-4 input | 1.010× | 0.0099153 | 0.009818 | 12.74 | 12.69 | +0.4% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-large-d32cedfb824a13ee.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 2.371× | 4.8429 | 2.0423 | 2809.65 | 480.10 | +82.9% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.095× | 2.9256 | 2.6713 | 35.37 | 34.00 | +3.9% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.673× | 1.2718 | 0.76021 | 28.95 | 28.22 | +2.5% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.010× | 0.035726 | 0.035377 | 12.64 | 12.72 | -0.6% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF · All site pairs, 64 momenta. Elapsed time for 12 concurrent chains on distinct cores. Layout and peak RSS are per process.

**Spin-Correlations 2.0.0** · Requested on fork **green-products** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-spin-correlations-c94c919dddc6c0cc.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Heisenberg-8×8 fixed state | 13.522× | 120.93 | 8.9435 | 26.35 | 25.01 | +5.1% | 1.9326e-11 | 12 × 64 × 32 | 1 × 1 | Within budget |
| Heisenberg-8×8 input | 0.999× | 0.031005 | 0.031046 | 12.60 | 12.67 | -0.6% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Models 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-models-afeda5ba77d758a8.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Square Hubbard 6×6, half filled | 1.312× | 0.2031 | 0.15484 | 21.18 | 20.49 | +3.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Hubbard 6×6, four holes | 1.342× | 0.18477 | 0.13769 | 20.72 | 20.21 | +2.5% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Attractive Hubbard 6×6 | 1.311× | 0.20295 | 0.15479 | 21.25 | 20.45 | +3.7% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Extended Hubbard 6×6 | 1.313× | 0.20501 | 0.15613 | 21.11 | 20.54 | +2.7% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 | 1.365× | 0.22869 | 0.16757 | 21.02 | 20.47 | +2.6% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Hubbard 4×4, 32 sites | 1.210× | 0.15498 | 0.1281 | 20.56 | 20.01 | +2.7% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Hubbard chain, 32 sites | 1.227× | 0.14844 | 0.12096 | 20.52 | 20.14 | +1.9% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 | 1.090× | 0.56446 | 0.51798 | 20.04 | 20.14 | -0.5% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 | 1.124× | 1.2029 | 1.0703 | 23.74 | 23.29 | +1.9% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square J1–J2 Heisenberg 6×6 | 1.091× | 0.37723 | 0.34563 | 20.39 | 19.48 | +4.5% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Triangular Heisenberg 6×6 | 1.085× | 0.35874 | 0.33063 | 20.27 | 19.51 | +3.8% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites | 1.117× | 0.22475 | 0.20118 | 20.01 | 19.54 | +2.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Heisenberg chain, 32 sites | 1.118× | 0.23732 | 0.21218 | 20.14 | 19.60 | +2.7% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Majumdar–Ghosh chain, 32 sites | 1.123× | 0.25645 | 0.22841 | 20.03 | 19.67 | +1.8% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| XXZ chain, 32 sites | 1.184× | 0.094709 | 0.080002 | 19.54 | 19.06 | +2.5% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites | 1.008× | 0.18219 | 0.18071 | 18.96 | 19.11 | -0.8% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Transverse-field Ising, 16 sites | 1.046× | 0.077789 | 0.074369 | 18.83 | 19.03 | -1.1% | 0 | 1 × 2 × 256 | 1 × 1 | Inconclusive |
| Square Hubbard 6×6, half filled input | 0.989× | 0.014516 | 0.014673 | 12.66 | 12.71 | -0.4% | Identical | 1 input | 1 × 1 | Within budget |
| Square Hubbard 6×6, four holes input | 0.997× | 0.014518 | 0.014564 | 12.64 | 12.60 | +0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Attractive Hubbard 6×6 input | 1.001× | 0.01463 | 0.014612 | 12.62 | 12.66 | -0.3% | Identical | 1 input | 1 × 1 | Inconclusive |
| Extended Hubbard 6×6 input | 1.005× | 0.014983 | 0.014902 | 12.64 | 12.62 | +0.2% | Identical | 1 input | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 input | 0.996× | 0.015676 | 0.015735 | 12.70 | 12.59 | +0.9% | Identical | 1 input | 1 × 1 | Within budget |
| Honeycomb Hubbard 4×4, 32 sites input | 0.993× | 0.012924 | 0.013009 | 12.60 | 12.74 | -1.1% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard chain, 32 sites input | 0.997× | 0.012555 | 0.012598 | 12.69 | 12.72 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 input | 1.004× | 0.014493 | 0.014439 | 12.76 | 12.65 | +0.9% | Identical | 1 input | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 input | 0.994× | 0.038218 | 0.038448 | 12.68 | 12.65 | +0.2% | Identical | 1 input | 1 × 1 | Within budget |
| Square J1–J2 Heisenberg 6×6 input | 1.002× | 0.014958 | 0.01493 | 12.62 | 12.68 | -0.5% | Identical | 1 input | 1 × 1 | Within budget |
| Triangular Heisenberg 6×6 input | 0.995× | 0.015951 | 0.016034 | 12.73 | 12.66 | +0.5% | Identical | 1 input | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites input | 1.000× | 0.012328 | 0.012332 | 12.69 | 12.60 | +0.7% | Identical | 1 input | 1 × 1 | Within budget |
| Heisenberg chain, 32 sites input | 0.998× | 0.012886 | 0.012908 | 12.65 | 12.60 | +0.4% | Identical | 1 input | 1 × 1 | Within budget |
| Majumdar–Ghosh chain, 32 sites input | 1.007× | 0.013114 | 0.013024 | 12.80 | 12.77 | +0.2% | Identical | 1 input | 1 × 1 | Within budget |
| XXZ chain, 32 sites input | 0.982× | 0.012803 | 0.013042 | 12.66 | 12.65 | +0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites input | 1.013× | 0.01181 | 0.011663 | 12.62 | 12.69 | -0.6% | Identical | 1 input | 1 × 1 | Within budget |
| Transverse-field Ising, 16 sites input | 1.002× | 0.011466 | 0.01144 | 12.54 | 12.66 | -0.9% | Identical | 1 input | 1 × 1 | Within budget |

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-standard-050e09524d38eb2a.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.531× | 13.942 | 9.1051 | 11.46 | 11.40 | +0.5% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.301× | 0.50851 | 0.221 | 296.70 | 61.41 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.162× | 0.091283 | 0.078526 | 11.43 | 11.42 | +0.0% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.035× | 1.6541 | 1.5989 | 11.59 | 11.55 | +0.3% | 5.0132e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.013× | 0.018132 | 0.017905 | 11.51 | 11.38 | +1.2% | Identical | 1 input | 1 × 1 | Inconclusive |
| Hubbard 6×6 input | 1.000× | 0.022452 | 0.022449 | 11.50 | 11.45 | +0.4% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-smoke-4820a9b2ad7631a4.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard dimer regular | 1.140× | 0.40697 | 0.35702 | 11.55 | 11.60 | -0.5% | 0 | 12 × 1 × 2048 | 1 × 1 | Within budget |
| Hubbard dimer singular | — | — | — | — | — | — | — | 12 × 1 × 2048 | 1 × 1 | Not comparable |
| Hubbard dimer complex | 1.109× | 0.40589 | 0.36608 | 11.60 | 11.58 | +0.2% | 0 | 12 × 1 × 2048 | 1 × 1 | Within budget |
| Hubbard dimer complex singular | — | — | — | — | — | — | — | 12 × 1 × 2048 | 1 × 1 | Not comparable |
| Heisenberg-4×4 | 1.139× | 0.04732 | 0.041552 | 11.50 | 11.37 | +1.1% | 0 | 1 × 1 × 256 | 1 × 1 | Within budget |
| Kondo-chain-4 | 1.067× | 0.031225 | 0.029262 | 11.48 | 11.43 | +0.4% | 0 | 1 × 1 × 256 | 1 × 1 | Within budget |
| Hubbard BackFlow complex | 0.996× | 0.040631 | 0.040809 | 11.44 | 11.48 | -0.4% | 0 | 1 × 1 × 256 | 1 × 1 | Within budget |
| Hubbard Lanczos | 1.086× | 0.069308 | 0.063814 | 11.47 | 11.41 | +0.5% | 0 | 1 × 1 × 512 | 1 × 1 | Within budget |
| Heisenberg-4×4 input | 1.020× | 0.019998 | 0.019611 | 11.47 | 11.47 | -0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Kondo-chain-4 input | 1.013× | 0.019273 | 0.019025 | 11.39 | 11.46 | -0.6% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-large-e095fddd2d3b6125.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 1.918× | 5.9138 | 3.084 | 2796.50 | 467.22 | +83.3% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.140× | 1.3833 | 1.2129 | 19.19 | 18.48 | +3.7% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.586× | 0.99607 | 0.6279 | 12.52 | 12.53 | -0.1% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.006× | 0.042904 | 0.042648 | 11.45 | 11.48 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Models 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-models-c222b0f39396ddae.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Square Hubbard 6×6, half filled | 1.300× | 0.16895 | 0.12998 | 11.42 | 11.46 | -0.4% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Hubbard 6×6, four holes | 1.335× | 0.15462 | 0.11578 | 11.38 | 11.38 | +0.0% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Attractive Hubbard 6×6 | 1.301× | 0.1681 | 0.12921 | 11.43 | 11.52 | -0.7% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Extended Hubbard 6×6 | 1.304× | 0.16881 | 0.12941 | 11.51 | 11.46 | +0.4% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 | 1.331× | 0.18644 | 0.14007 | 11.38 | 11.47 | -0.8% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Hubbard 4×4, 32 sites | 1.256× | 0.13458 | 0.10715 | 11.46 | 11.46 | +0.0% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Hubbard chain, 32 sites | 1.232× | 0.12666 | 0.10279 | 11.38 | 11.40 | -0.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 | 1.123× | 0.36179 | 0.32215 | 11.43 | 11.46 | -0.3% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 | 1.071× | 0.91738 | 0.85681 | 11.42 | 11.47 | -0.5% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square J1–J2 Heisenberg 6×6 | 1.043× | 0.29754 | 0.28516 | 11.49 | 11.42 | +0.7% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Triangular Heisenberg 6×6 | 1.049× | 0.27734 | 0.26433 | 11.49 | 11.47 | +0.2% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites | 1.074× | 0.17789 | 0.1657 | 11.48 | 11.47 | +0.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Heisenberg chain, 32 sites | 1.088× | 0.1855 | 0.17048 | 11.51 | 11.43 | +0.7% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Majumdar–Ghosh chain, 32 sites | 1.080× | 0.20066 | 0.18579 | 11.46 | 11.48 | -0.1% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| XXZ chain, 32 sites | 1.175× | 0.082781 | 0.070461 | 11.36 | 11.47 | -1.0% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites | 1.003× | 0.10828 | 0.108 | 11.40 | 11.50 | -0.8% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Transverse-field Ising, 16 sites | 1.066× | 0.061327 | 0.057538 | 11.43 | 11.50 | -0.7% | 0 | 1 × 2 × 256 | 1 × 1 | Within budget |
| Square Hubbard 6×6, half filled input | 1.002× | 0.021805 | 0.02177 | 11.54 | 11.40 | +1.2% | Identical | 1 input | 1 × 1 | Within budget |
| Square Hubbard 6×6, four holes input | 0.991× | 0.021044 | 0.021245 | 11.50 | 11.46 | +0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Attractive Hubbard 6×6 input | 0.985× | 0.021144 | 0.021459 | 11.42 | 11.43 | -0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Extended Hubbard 6×6 input | 1.036× | 0.021213 | 0.020475 | 11.46 | 11.39 | +0.6% | Identical | 1 input | 1 × 1 | Within budget |
| Triangular Hubbard 6×6 input | 1.010× | 0.022176 | 0.021954 | 11.46 | 11.39 | +0.6% | Identical | 1 input | 1 × 1 | Within budget |
| Honeycomb Hubbard 4×4, 32 sites input | 0.998× | 0.01991 | 0.019943 | 11.42 | 11.48 | -0.5% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard chain, 32 sites input | 0.997× | 0.01981 | 0.019867 | 11.46 | 11.46 | -0.0% | Identical | 1 input | 1 × 1 | Within budget |
| Twisted Hubbard 6×6 input | 1.008× | 0.019947 | 0.019786 | 11.37 | 11.49 | -1.0% | Identical | 1 input | 1 × 1 | Within budget |
| Square Kondo lattice 6×6 input | 1.002× | 0.04589 | 0.045793 | 11.47 | 11.37 | +0.9% | Identical | 1 input | 1 × 1 | Within budget |
| Square J1–J2 Heisenberg 6×6 input | 1.007× | 0.022281 | 0.02213 | 11.39 | 11.42 | -0.2% | Identical | 1 input | 1 × 1 | Within budget |
| Triangular Heisenberg 6×6 input | 0.972× | 0.022319 | 0.022965 | 11.46 | 11.46 | +0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Kagome Heisenberg, 30 sites input | 0.997× | 0.020369 | 0.020434 | 11.42 | 11.38 | +0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Heisenberg chain, 32 sites input | 0.992× | 0.020639 | 0.020801 | 11.47 | 11.51 | -0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Majumdar–Ghosh chain, 32 sites input | 1.019× | 0.020904 | 0.020507 | 11.46 | 11.42 | +0.4% | Identical | 1 input | 1 × 1 | Within budget |
| XXZ chain, 32 sites input | 1.042× | 0.020496 | 0.019673 | 11.47 | 11.42 | +0.4% | Identical | 1 input | 1 × 1 | Within budget |
| Honeycomb Kitaev, 12 sites input | 0.969× | 0.020101 | 0.020735 | 11.47 | 11.47 | +0.0% | Identical | 1 input | 1 × 1 | Inconclusive |
| Transverse-field Ising, 16 sites input | 0.989× | 0.019707 | 0.019918 | 11.46 | 11.46 | +0.0% | Identical | 1 input | 1 × 1 | Within budget |

[Experimental options](benchmarks/README.md#isolate-an-experimental-algorithm) apply only to eligible cases. Unmarked tables use defaults. Coverage counts default runs only.

Upstream coverage for [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) — smoke (incomplete), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-standard-a189ee6e509d6209.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0091173 ± 8.4081e-05 | 0.0091435 ± 6.9321e-05 | +0.1% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.949 ± 0.016073 | 11.997 ± 0.019105 | +12.5% | Within budget | Within budget |
| Hubbard 6×6 input | 0.014482 ± 8.6898e-05 | 0.014481 ± 0.00012333 | +0.8% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.4421 ± 0.00035008 | 0.15456 ± 0.00095717 | +76.1% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.10597 ± 2.976e-05 | 0.089984 ± 0.0002545 | +4.7% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.3985 ± 0.0033897 | 1.3434 ± 0.0086457 | +11.8% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-smoke-f3a974e5f5901479.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard dimer regular | 0.32676 ± 0.01554 | 0.28575 ± 0.014464 | +13.1% | Within budget | Within budget |
| Hubbard dimer singular | — | — | — | Not comparable | Not comparable |
| Hubbard dimer complex | 0.40323 ± 0.00081665 | 0.37573 ± 0.00091139 | -0.6% | Within budget | Within budget |
| Hubbard dimer complex singular | — | — | — | Not comparable | Not comparable |
| Heisenberg-4×4 input | 0.010918 ± 7.0277e-05 | 0.010814 ± 0.00021746 | -0.5% | Within budget | Within budget |
| Heisenberg-4×4 | 0.058843 ± 0.00049554 | 0.047135 ± 0.00024785 | +3.3% | Within budget | Within budget |
| Kondo-chain-4 input | 0.0099153 ± 0.0001853 | 0.009818 ± 4.1103e-05 | +0.4% | Within budget | Within budget |
| Kondo-chain-4 | 0.035434 ± 0.00010766 | 0.031883 ± 0.00026149 | +11.6% | Within budget | Within budget |
| Hubbard BackFlow complex | 0.040178 ± 0.0001479 | 0.03984 ± 0.00024199 | -1.9% | Within budget | Within budget |
| Hubbard Lanczos | 0.077347 ± 0.000256 | 0.071156 ± 0.00035207 | +8.8% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-large-d32cedfb824a13ee.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.035726 ± 0.00011753 | 0.035377 ± 0.00020257 | -0.6% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 4.8429 ± 0.0031904 | 2.0423 ± 0.0047531 | +82.9% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 2.9256 ± 0.0014787 | 2.6713 ± 0.0015111 | +3.9% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 1.2718 ± 0.001227 | 0.76021 ± 0.0012 | +2.5% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF · All site pairs, 64 momenta. Elapsed time for 12 concurrent chains on distinct cores. Layout and peak RSS are per process.

**Spin-Correlations 2.0.0** · Requested on fork **green-products** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-spin-correlations-c94c919dddc6c0cc.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Heisenberg-8×8 input | 0.031005 ± 7.6224e-05 | 0.031046 ± 5.7193e-05 | -0.6% | Within budget | Within budget |
| Heisenberg-8×8 fixed state | 120.93 ± 0.021063 | 8.9435 ± 0.37693 | +5.1% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Models 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-models-afeda5ba77d758a8.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Square Hubbard 6×6, half filled input | 0.014516 ± 0.00015073 | 0.014673 ± 9.5347e-05 | -0.4% | Within budget | Within budget |
| Square Hubbard 6×6, half filled | 0.2031 ± 0.00030372 | 0.15484 ± 9.3759e-05 | +3.3% | Within budget | Within budget |
| Square Hubbard 6×6, four holes input | 0.014518 ± 0.00016791 | 0.014564 ± 0.00017108 | +0.3% | Within budget | Within budget |
| Square Hubbard 6×6, four holes | 0.18477 ± 0.00029177 | 0.13769 ± 0.00040681 | +2.5% | Within budget | Within budget |
| Attractive Hubbard 6×6 input | 0.01463 ± 0.00020867 | 0.014612 ± 0.00016623 | -0.3% | Inconclusive | Within budget |
| Attractive Hubbard 6×6 | 0.20295 ± 0.00018151 | 0.15479 ± 0.0001553 | +3.7% | Within budget | Within budget |
| Extended Hubbard 6×6 input | 0.014983 ± 9.5373e-05 | 0.014902 ± 0.00017461 | +0.2% | Within budget | Within budget |
| Extended Hubbard 6×6 | 0.20501 ± 0.00012993 | 0.15613 ± 0.00012965 | +2.7% | Within budget | Within budget |
| Triangular Hubbard 6×6 input | 0.015676 ± 0.00026247 | 0.015735 ± 9.6207e-05 | +0.9% | Within budget | Within budget |
| Triangular Hubbard 6×6 | 0.22869 ± 0.00019333 | 0.16757 ± 0.00026103 | +2.6% | Within budget | Within budget |
| Honeycomb Hubbard 4×4, 32 sites input | 0.012924 ± 7.6245e-05 | 0.013009 ± 0.00011297 | -1.1% | Within budget | Within budget |
| Honeycomb Hubbard 4×4, 32 sites | 0.15498 ± 0.00020765 | 0.1281 ± 0.00016348 | +2.7% | Within budget | Within budget |
| Hubbard chain, 32 sites input | 0.012555 ± 3.546e-05 | 0.012598 ± 0.00019801 | -0.3% | Within budget | Within budget |
| Hubbard chain, 32 sites | 0.14844 ± 0.00019165 | 0.12096 ± 0.00030588 | +1.9% | Within budget | Within budget |
| Twisted Hubbard 6×6 input | 0.014493 ± 0.00013123 | 0.014439 ± 0.00017602 | +0.9% | Within budget | Within budget |
| Twisted Hubbard 6×6 | 0.56446 ± 0.0016943 | 0.51798 ± 0.00038886 | -0.5% | Within budget | Within budget |
| Square Kondo lattice 6×6 input | 0.038218 ± 5.776e-05 | 0.038448 ± 0.00019812 | +0.2% | Within budget | Within budget |
| Square Kondo lattice 6×6 | 1.2029 ± 0.00053205 | 1.0703 ± 0.00035839 | +1.9% | Within budget | Within budget |
| Square J1–J2 Heisenberg 6×6 input | 0.014958 ± 0.00011239 | 0.01493 ± 0.00010758 | -0.5% | Within budget | Within budget |
| Square J1–J2 Heisenberg 6×6 | 0.37723 ± 0.00032428 | 0.34563 ± 0.00038686 | +4.5% | Within budget | Within budget |
| Triangular Heisenberg 6×6 input | 0.015951 ± 4.1816e-05 | 0.016034 ± 0.00013977 | +0.5% | Within budget | Within budget |
| Triangular Heisenberg 6×6 | 0.35874 ± 7.1296e-05 | 0.33063 ± 0.00018451 | +3.8% | Within budget | Within budget |
| Kagome Heisenberg, 30 sites input | 0.012328 ± 0.00017139 | 0.012332 ± 7.0628e-05 | +0.7% | Within budget | Within budget |
| Kagome Heisenberg, 30 sites | 0.22475 ± 0.00051571 | 0.20118 ± 0.00029354 | +2.3% | Within budget | Within budget |
| Heisenberg chain, 32 sites input | 0.012886 ± 2.0613e-05 | 0.012908 ± 9.1956e-05 | +0.4% | Within budget | Within budget |
| Heisenberg chain, 32 sites | 0.23732 ± 0.00016289 | 0.21218 ± 0.00037806 | +2.7% | Within budget | Within budget |
| Majumdar–Ghosh chain, 32 sites input | 0.013114 ± 6.5308e-05 | 0.013024 ± 0.00016132 | +0.2% | Within budget | Within budget |
| Majumdar–Ghosh chain, 32 sites | 0.25645 ± 0.00032869 | 0.22841 ± 0.00021587 | +1.8% | Within budget | Within budget |
| XXZ chain, 32 sites input | 0.012803 ± 0.00010176 | 0.013042 ± 5.6749e-05 | +0.1% | Within budget | Within budget |
| XXZ chain, 32 sites | 0.094709 ± 0.0022407 | 0.080002 ± 0.00066223 | +2.5% | Within budget | Within budget |
| Honeycomb Kitaev, 12 sites input | 0.01181 ± 4.4151e-05 | 0.011663 ± 0.00025816 | -0.6% | Within budget | Within budget |
| Honeycomb Kitaev, 12 sites | 0.18219 ± 0.00025898 | 0.18071 ± 0.00022765 | -0.8% | Within budget | Within budget |
| Transverse-field Ising, 16 sites input | 0.011466 ± 0.0001967 | 0.01144 ± 0.00013321 | -0.9% | Within budget | Within budget |
| Transverse-field Ising, 16 sites | 0.077789 ± 0.00027106 | 0.074369 ± 0.00010788 | -1.1% | Within budget | Inconclusive |

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-standard-050e09524d38eb2a.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.018132 ± 0.00022009 | 0.017905 ± 0.0001782 | +1.2% | Inconclusive | Within budget |
| Hubbard 4×2 optimization (direct SR) | 13.942 ± 0.016081 | 9.1051 ± 0.018567 | +0.5% | Within budget | Within budget |
| Hubbard 6×6 input | 0.022452 ± 0.00023071 | 0.022449 ± 0.00014875 | +0.4% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.50851 ± 0.00035681 | 0.221 ± 0.00084248 | +79.3% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.091283 ± 0.00034844 | 0.078526 ± 0.00022441 | +0.0% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.6541 ± 0.0074623 | 1.5989 ± 0.012552 | +0.3% | Within budget | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-smoke-4820a9b2ad7631a4.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard dimer regular | 0.40697 ± 0.0012905 | 0.35702 ± 0.0013715 | -0.5% | Within budget | Within budget |
| Hubbard dimer singular | — | — | — | Not comparable | Not comparable |
| Hubbard dimer complex | 0.40589 ± 0.0014622 | 0.36608 ± 0.0013539 | +0.2% | Within budget | Within budget |
| Hubbard dimer complex singular | — | — | — | Not comparable | Not comparable |
| Heisenberg-4×4 input | 0.019998 ± 0.00016587 | 0.019611 ± 0.00018079 | -0.1% | Within budget | Within budget |
| Heisenberg-4×4 | 0.04732 ± 0.00020145 | 0.041552 ± 0.00025909 | +1.1% | Within budget | Within budget |
| Kondo-chain-4 input | 0.019273 ± 9.4452e-05 | 0.019025 ± 0.00041642 | -0.6% | Within budget | Within budget |
| Kondo-chain-4 | 0.031225 ± 0.00033886 | 0.029262 ± 0.0002312 | +0.4% | Within budget | Within budget |
| Hubbard BackFlow complex | 0.040631 ± 6.9029e-05 | 0.040809 ± 0.00026139 | -0.4% | Within budget | Within budget |
| Hubbard Lanczos | 0.069308 ± 9.3735e-05 | 0.063814 ± 0.00031704 | +0.5% | Within budget | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-large-e095fddd2d3b6125.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.042904 ± 0.0003687 | 0.042648 ± 0.00023108 | -0.3% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 5.9138 ± 0.003592 | 3.084 ± 0.0073639 | +83.3% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 1.3833 ± 0.0017696 | 1.2129 ± 0.0011692 | +3.7% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 0.99607 ± 0.00072824 | 0.6279 ± 0.001149 | -0.1% | Within budget | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Models 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-models-c222b0f39396ddae.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Square Hubbard 6×6, half filled input | 0.021805 ± 0.00026021 | 0.02177 ± 0.00013713 | +1.2% | Within budget | Within budget |
| Square Hubbard 6×6, half filled | 0.16895 ± 0.00065424 | 0.12998 ± 0.00079531 | -0.4% | Within budget | Within budget |
| Square Hubbard 6×6, four holes input | 0.021044 ± 8.7374e-05 | 0.021245 ± 0.0003168 | +0.3% | Within budget | Within budget |
| Square Hubbard 6×6, four holes | 0.15462 ± 0.00064254 | 0.11578 ± 0.00019071 | +0.0% | Within budget | Within budget |
| Attractive Hubbard 6×6 input | 0.021144 ± 9.044e-05 | 0.021459 ± 7.0082e-05 | -0.1% | Within budget | Within budget |
| Attractive Hubbard 6×6 | 0.1681 ± 0.00054697 | 0.12921 ± 0.000312 | -0.7% | Within budget | Within budget |
| Extended Hubbard 6×6 input | 0.021213 ± 0.00064382 | 0.020475 ± 0.00015057 | +0.6% | Within budget | Within budget |
| Extended Hubbard 6×6 | 0.16881 ± 0.00028504 | 0.12941 ± 0.00019611 | +0.4% | Within budget | Within budget |
| Triangular Hubbard 6×6 input | 0.022176 ± 0.00014685 | 0.021954 ± 0.00014432 | +0.6% | Within budget | Within budget |
| Triangular Hubbard 6×6 | 0.18644 ± 0.00021062 | 0.14007 ± 0.00089496 | -0.8% | Within budget | Within budget |
| Honeycomb Hubbard 4×4, 32 sites input | 0.01991 ± 9.849e-05 | 0.019943 ± 8.1422e-05 | -0.5% | Within budget | Within budget |
| Honeycomb Hubbard 4×4, 32 sites | 0.13458 ± 0.00071345 | 0.10715 ± 0.00049109 | +0.0% | Within budget | Within budget |
| Hubbard chain, 32 sites input | 0.01981 ± 9.0445e-05 | 0.019867 ± 0.00016555 | -0.0% | Within budget | Within budget |
| Hubbard chain, 32 sites | 0.12666 ± 0.00016102 | 0.10279 ± 0.00020106 | -0.1% | Within budget | Within budget |
| Twisted Hubbard 6×6 input | 0.019947 ± 0.00050139 | 0.019786 ± 0.00012497 | -1.0% | Within budget | Within budget |
| Twisted Hubbard 6×6 | 0.36179 ± 0.00035512 | 0.32215 ± 0.00123 | -0.3% | Within budget | Within budget |
| Square Kondo lattice 6×6 input | 0.04589 ± 0.0003798 | 0.045793 ± 0.00029851 | +0.9% | Within budget | Within budget |
| Square Kondo lattice 6×6 | 0.91738 ± 0.00062033 | 0.85681 ± 0.00072582 | -0.5% | Within budget | Within budget |
| Square J1–J2 Heisenberg 6×6 input | 0.022281 ± 0.00019606 | 0.02213 ± 0.00037709 | -0.2% | Within budget | Within budget |
| Square J1–J2 Heisenberg 6×6 | 0.29754 ± 0.00021463 | 0.28516 ± 0.000349 | +0.7% | Within budget | Within budget |
| Triangular Heisenberg 6×6 input | 0.022319 ± 0.00052517 | 0.022965 ± 0.00020189 | +0.1% | Within budget | Within budget |
| Triangular Heisenberg 6×6 | 0.27734 ± 0.00029668 | 0.26433 ± 0.00035171 | +0.2% | Within budget | Within budget |
| Kagome Heisenberg, 30 sites input | 0.020369 ± 0.00013166 | 0.020434 ± 0.00021905 | +0.3% | Within budget | Within budget |
| Kagome Heisenberg, 30 sites | 0.17789 ± 0.00068739 | 0.1657 ± 0.00052264 | +0.1% | Within budget | Within budget |
| Heisenberg chain, 32 sites input | 0.020639 ± 0.00028329 | 0.020801 ± 0.00016122 | -0.3% | Within budget | Within budget |
| Heisenberg chain, 32 sites | 0.1855 ± 0.00021495 | 0.17048 ± 0.00031348 | +0.7% | Within budget | Within budget |
| Majumdar–Ghosh chain, 32 sites input | 0.020904 ± 8.3091e-05 | 0.020507 ± 0.00014833 | +0.4% | Within budget | Within budget |
| Majumdar–Ghosh chain, 32 sites | 0.20066 ± 0.00040397 | 0.18579 ± 0.0001159 | -0.1% | Within budget | Within budget |
| XXZ chain, 32 sites input | 0.020496 ± 0.00076457 | 0.019673 ± 0.00048292 | +0.4% | Within budget | Within budget |
| XXZ chain, 32 sites | 0.082781 ± 0.00018513 | 0.070461 ± 0.00016793 | -1.0% | Within budget | Within budget |
| Honeycomb Kitaev, 12 sites input | 0.020101 ± 0.00016632 | 0.020735 ± 0.00056875 | +0.0% | Inconclusive | Within budget |
| Honeycomb Kitaev, 12 sites | 0.10828 ± 0.00040025 | 0.108 ± 0.00033176 | -0.8% | Within budget | Within budget |
| Transverse-field Ising, 16 sites input | 0.019707 ± 0.00023184 | 0.019918 ± 0.00012398 | +0.0% | Within budget | Within budget |
| Transverse-field Ising, 16 sites | 0.061327 ± 0.00018703 | 0.057538 ± 0.00020307 | -0.7% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-standard-a189ee6e509d6209.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.3985 → 1.3434 | 0.52281 → 0.50223 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.3985 → 1.3434 | 0.0018038 → 0.0017328 | — | — |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-smoke-f3a974e5f5901479.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard dimer regular · Double occupancy | 0.01 | 0.0024425 → 0.0024425 | 0.32676 → 0.28575 | 0.019494 → 0.017047 | — | — |
| Hubbard dimer regular · Total energy | 0.01 | 0.0024425 → 0.0024425 | 0.32676 → 0.28575 | 0.019494 → 0.017047 | — | — |
| Hubbard dimer complex · Double occupancy | 0.01 | 0.0032397 → 0.0032397 | 0.40323 → 0.37573 | 0.042322 → 0.039436 | — | — |
| Hubbard dimer complex · Total energy | 0.01 | 0.0032397 → 0.0032397 | 0.40323 → 0.37573 | 0.042322 → 0.039436 | — | — |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF · All site pairs, 64 momenta. Elapsed time for 12 concurrent chains on distinct cores. Layout and peak RSS are per process.

**Spin-Correlations 2.0.0** · Requested on fork **green-products** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-spin-correlations-c94c919dddc6c0cc.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Heisenberg-8×8 fixed state · Total energy | 0.8 | 0.034459 → 0.034459 | 120.93 → 8.9435 | 0.22438 → 0.016594 | 0.62719 | 613.61 |
| Heisenberg-8×8 fixed state · Spin structure factor | 0.05 | 0.0032603 → 0.0032603 | 120.93 → 8.9435 | 0.5142 → 0.038027 | 0.58828 | 640.97 |

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-standard-050e09524d38eb2a.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.6541 → 1.5989 | 0.61838 → 0.59775 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.6541 → 1.5989 | 0.0021335 → 0.0020623 | — | — |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-smoke-4820a9b2ad7631a4.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard dimer regular · Double occupancy | 0.01 | 0.0024425 → 0.0024425 | 0.40697 → 0.35702 | 0.024279 → 0.021299 | — | — |
| Hubbard dimer regular · Total energy | 0.01 | 0.0024425 → 0.0024425 | 0.40697 → 0.35702 | 0.024279 → 0.021299 | — | — |
| Hubbard dimer complex · Double occupancy | 0.01 | 0.0032397 → 0.0032397 | 0.40589 → 0.36608 | 0.042601 → 0.038422 | — | — |
| Hubbard dimer complex · Total energy | 0.01 | 0.0032397 → 0.0032397 | 0.40589 → 0.36608 | 0.042601 → 0.038422 | — | — |

## Projected dimer

See the [independent reference](skills/mvmc-validation/references/dimer.md).

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-smoke-f3a974e5f5901479.json) · Linux 4.18.0, x86_64

| Case | Ground energy | Trial energy | Sample − trial | Identity residual |
|:---|---:|---:|---:|---:|
| Hubbard dimer regular | -0.82843 | -0.8 | -0.0039144 | 0 |
| Hubbard dimer complex | -0.82843 | -0.8 | -0.0022054 | 0 |

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [908b5a83c3](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-smoke-4820a9b2ad7631a4.json) · Linux 4.18.0, x86_64

| Case | Ground energy | Trial energy | Sample − trial | Identity residual |
|:---|---:|---:|---:|---:|
| Hubbard dimer regular | -0.82843 | -0.8 | -0.0039144 | 0 |
| Hubbard dimer complex | -0.82843 | -0.8 | -0.0022054 | 0 |

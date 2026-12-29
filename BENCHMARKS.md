# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)

## Fixed work against upstream mVMC 1.5.0

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-standard-d0a59961036f9a6a.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.552× | 13.972 | 9.0041 | 11.38 | 11.45 | -0.6% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.319× | 0.50591 | 0.21819 | 296.79 | 61.31 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.163× | 0.090481 | 0.077784 | 11.41 | 11.49 | -0.7% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.044× | 1.6767 | 1.6055 | 11.57 | 11.56 | +0.1% | 5.0132e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.010× | 0.017475 | 0.017296 | 11.46 | 11.42 | +0.3% | Identical | 1 input | 1 × 1 | Inconclusive |
| Hubbard 6×6 input | 1.002× | 0.021422 | 0.02137 | 11.45 | 11.42 | +0.3% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-smoke-f8acca4b31b44baf.json)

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

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-large-eb027530d31c8aa6.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 1.925× | 5.9018 | 3.0652 | 2796.48 | 467.18 | +83.3% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | — | — | — | — | — | — | — | 3 × 128 | 1 × 1 | Not comparable |
| Hubbard 8×8 fixed state | 1.589× | 0.99281 | 0.62475 | 12.60 | 12.56 | +0.3% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 0.994× | 0.042302 | 0.042543 | 11.42 | 11.37 | +0.5% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Models 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-models-054a1056da388430.json)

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

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-standard-6097fffe3dc66738.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.485× | 17.94 | 12.081 | 21.45 | 18.70 | +12.8% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.895× | 0.44169 | 0.15258 | 309.97 | 73.80 | +76.2% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.178× | 0.10492 | 0.089041 | 21.46 | 20.42 | +4.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.040× | 1.3965 | 1.3427 | 19.93 | 17.54 | +12.0% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 1.033× | 0.0095016 | 0.0092005 | 12.77 | 12.70 | +0.5% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.003× | 0.014257 | 0.014221 | 12.71 | 12.69 | +0.2% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-smoke-7f4c2624ef688a0e.json)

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

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-large-874450ba35446f62.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 2.379× | 4.8421 | 2.035 | 2809.72 | 480.04 | +82.9% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.366× | 2.9226 | 2.14 | 35.31 | 33.76 | +4.4% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.706× | 1.2716 | 0.74531 | 28.75 | 28.23 | +1.8% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.005× | 0.035389 | 0.035222 | 12.65 | 12.67 | -0.2% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Models 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-models-70b4f5bc3758473b.json)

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

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-standard-d0a59961036f9a6a.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.017475 ± 0.00021923 | 0.017296 ± 0.00023468 | +0.3% | Inconclusive | Within budget |
| Hubbard 4×2 optimization (direct SR) | 13.972 ± 0.031018 | 9.0041 ± 0.016785 | -0.6% | Within budget | Within budget |
| Hubbard 6×6 input | 0.021422 ± 8.8282e-05 | 0.02137 ± 0.00021025 | +0.3% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.50591 ± 0.00086835 | 0.21819 ± 0.00012814 | +79.3% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.090481 ± 0.00038344 | 0.077784 ± 0.00030138 | -0.7% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.6767 ± 0.0053643 | 1.6055 ± 0.0051988 | +0.1% | Within budget | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-smoke-f8acca4b31b44baf.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard dimer regular | 0.40249 ± 0.0015009 | 0.35284 ± 0.0025782 | -0.3% | Within budget | Within budget |
| Hubbard dimer singular | — | — | — | Not comparable | Not comparable |
| Hubbard dimer complex | 0.40494 ± 0.0047651 | 0.36788 ± 0.0022756 | -0.0% | Within budget | Within budget |
| Hubbard dimer complex singular | — | — | — | Not comparable | Not comparable |
| Heisenberg-4×4 input | 0.019902 ± 0.00013694 | 0.019883 ± 0.00047383 | -0.9% | Within budget | Within budget |
| Heisenberg-4×4 | 0.048159 ± 0.00017295 | 0.042262 ± 0.00011908 | +0.3% | Within budget | Within budget |
| Kondo-chain-4 input | 0.019254 ± 0.00018172 | 0.019151 ± 0.0004353 | -0.4% | Within budget | Within budget |
| Kondo-chain-4 | 0.032003 ± 0.00026218 | 0.030223 ± 0.00091564 | -0.7% | Within budget | Within budget |
| Hubbard BackFlow complex | 0.040935 ± 0.00015528 | 0.041223 ± 0.00014062 | +0.4% | Within budget | Within budget |
| Hubbard Lanczos | 0.069589 ± 0.00030148 | 0.06444 ± 0.0002657 | +0.2% | Within budget | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-large-eb027530d31c8aa6.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.042302 ± 0.0001684 | 0.042543 ± 0.00017819 | +0.5% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 5.9018 ± 0.0024912 | 3.0652 ± 0.0076914 | +83.3% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | — | — | — | Not comparable | Not comparable |
| Hubbard 8×8 fixed state | 0.99281 ± 3.163e-05 | 0.62475 ± 0.0016423 | +0.3% | Within budget | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Models 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-models-054a1056da388430.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Square Hubbard 6×6, half filled input | 0.021729 ± 0.00014524 | 0.021406 ± 0.00012254 | -0.3% | Within budget | Within budget |
| Square Hubbard 6×6, half filled | 0.16829 ± 0.00095537 | 0.12973 ± 0.00052478 | +0.2% | Within budget | Within budget |
| Square Hubbard 6×6, four holes input | 0.021335 ± 8.2445e-05 | 0.021501 ± 9.6577e-05 | +0.8% | Within budget | Within budget |
| Square Hubbard 6×6, four holes | 0.15417 ± 0.00025176 | 0.1166 ± 8.3822e-05 | +0.4% | Within budget | Within budget |
| Attractive Hubbard 6×6 input | 0.021377 ± 0.00035883 | 0.021353 ± 0.00019514 | +0.2% | Within budget | Within budget |
| Attractive Hubbard 6×6 | 0.16849 ± 0.00053245 | 0.12918 ± 0.00031028 | -0.6% | Within budget | Within budget |
| Extended Hubbard 6×6 input | 0.022025 ± 0.00015154 | 0.022116 ± 0.00021355 | -0.1% | Within budget | Within budget |
| Extended Hubbard 6×6 | 0.16857 ± 9.1191e-05 | 0.12955 ± 0.00035106 | -0.3% | Within budget | Within budget |
| Triangular Hubbard 6×6 input | 0.021551 ± 0.00034912 | 0.021703 ± 0.00047626 | +1.0% | Within budget | Within budget |
| Triangular Hubbard 6×6 | 0.18718 ± 0.00050933 | 0.13995 ± 0.00031315 | +0.5% | Within budget | Within budget |
| Honeycomb Hubbard 4×4, 32 sites input | 0.019374 ± 0.00028401 | 0.019236 ± 0.00015282 | -0.1% | Within budget | Within budget |
| Honeycomb Hubbard 4×4, 32 sites | 0.13412 ± 0.00020825 | 0.10764 ± 0.00037927 | +0.1% | Within budget | Within budget |
| Hubbard chain, 32 sites input | 0.019964 ± 0.00021947 | 0.019538 ± 0.00012417 | +0.5% | Within budget | Within budget |
| Hubbard chain, 32 sites | 0.12744 ± 0.00037688 | 0.10281 ± 0.00039138 | -0.7% | Within budget | Within budget |
| Twisted Hubbard 6×6 input | 0.021421 ± 7.445e-05 | 0.021599 ± 0.00026212 | +0.8% | Within budget | Within budget |
| Twisted Hubbard 6×6 | 0.36337 ± 0.00074988 | 0.32129 ± 0.00030682 | -0.3% | Within budget | Within budget |
| Square Kondo lattice 6×6 input | 0.046552 ± 0.00028597 | 0.046886 ± 0.00035113 | -0.2% | Within budget | Within budget |
| Square Kondo lattice 6×6 | 0.91742 ± 0.00077419 | 0.85509 ± 0.00083655 | +0.1% | Within budget | Within budget |
| Square J1–J2 Heisenberg 6×6 input | 0.023282 ± 0.0003498 | 0.023303 ± 0.00022534 | -0.4% | Within budget | Within budget |
| Square J1–J2 Heisenberg 6×6 | 0.29872 ± 0.00046942 | 0.2877 ± 0.00028887 | -0.6% | Within budget | Within budget |
| Triangular Heisenberg 6×6 input | 0.024165 ± 0.00017384 | 0.024519 ± 0.00014744 | -0.2% | Within budget | Within budget |
| Triangular Heisenberg 6×6 | 0.27871 ± 0.00018335 | 0.26649 ± 0.00052128 | +0.3% | Within budget | Within budget |
| Kagome Heisenberg, 30 sites input | 0.021368 ± 0.00016065 | 0.020968 ± 6.0279e-05 | -0.5% | Within budget | Within budget |
| Kagome Heisenberg, 30 sites | 0.17907 ± 0.00034211 | 0.16719 ± 0.00014407 | +0.3% | Within budget | Within budget |
| Heisenberg chain, 32 sites input | 0.021362 ± 0.00052958 | 0.0218 ± 0.00032687 | -0.3% | Within budget | Within budget |
| Heisenberg chain, 32 sites | 0.18656 ± 0.00036479 | 0.17268 ± 0.00048674 | +0.2% | Within budget | Within budget |
| Majumdar–Ghosh chain, 32 sites input | 0.021719 ± 0.00073604 | 0.021473 ± 0.00065096 | +0.5% | Within budget | Within budget |
| Majumdar–Ghosh chain, 32 sites | 0.20138 ± 0.0005323 | 0.18754 ± 0.00027357 | -0.2% | Within budget | Within budget |
| XXZ chain, 32 sites input | 0.021516 ± 0.00027424 | 0.021689 ± 0.00034924 | +0.8% | Within budget | Within budget |
| XXZ chain, 32 sites | 0.083393 ± 0.00026226 | 0.071953 ± 0.00015448 | -0.1% | Within budget | Within budget |
| Honeycomb Kitaev, 12 sites input | 0.020976 ± 0.0001277 | 0.020914 ± 0.00018775 | +0.4% | Within budget | Within budget |
| Honeycomb Kitaev, 12 sites | 0.10892 ± 0.00012353 | 0.10868 ± 0.00075708 | +0.2% | Within budget | Within budget |
| Transverse-field Ising, 16 sites input | 0.02044 ± 0.00018064 | 0.020505 ± 8.8572e-05 | -0.8% | Within budget | Within budget |
| Transverse-field Ising, 16 sites | 0.061631 ± 0.00027715 | 0.057991 ± 0.00037662 | +0.1% | Within budget | Within budget |

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-standard-6097fffe3dc66738.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0095016 ± 0.00010306 | 0.0092005 ± 0.00014761 | +0.5% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.94 ± 0.072832 | 12.081 ± 0.010566 | +12.8% | Within budget | Within budget |
| Hubbard 6×6 input | 0.014257 ± 6.6723e-05 | 0.014221 ± 6.3696e-05 | +0.2% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.44169 ± 0.00041332 | 0.15258 ± 0.00057327 | +76.2% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.10492 ± 0.00020843 | 0.089041 ± 0.00016872 | +4.8% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.3965 ± 0.0019333 | 1.3427 ± 0.010873 | +12.0% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-smoke-7f4c2624ef688a0e.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard dimer regular | 0.32331 ± 0.018609 | 0.2824 ± 0.016788 | +12.5% | Within budget | Within budget |
| Hubbard dimer singular | — | — | — | Not comparable | Not comparable |
| Hubbard dimer complex | 0.39757 ± 0.00081962 | 0.3707 ± 0.00057531 | -0.6% | Within budget | Within budget |
| Hubbard dimer complex singular | — | — | — | Not comparable | Not comparable |
| Heisenberg-4×4 input | 0.011033 ± 0.00024268 | 0.010838 ± 0.00016913 | -0.8% | Within budget | Within budget |
| Heisenberg-4×4 | 0.058102 ± 0.00043424 | 0.046979 ± 0.00046493 | +3.2% | Within budget | Within budget |
| Kondo-chain-4 input | 0.0098142 ± 0.00012042 | 0.0097937 ± 0.00013405 | -0.2% | Within budget | Within budget |
| Kondo-chain-4 | 0.03538 ± 0.00035573 | 0.031223 ± 0.00024873 | +10.5% | Within budget | Within budget |
| Hubbard BackFlow complex | 0.040301 ± 0.0005651 | 0.040139 ± 0.00028903 | +0.2% | Within budget | Within budget |
| Hubbard Lanczos | 0.07689 ± 0.00022751 | 0.071584 ± 0.00037352 | +9.3% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-large-874450ba35446f62.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.035389 ± 0.00012489 | 0.035222 ± 3.3811e-05 | -0.2% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 4.8421 ± 0.0021112 | 2.035 ± 0.0015983 | +82.9% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 2.9226 ± 0.0008527 | 2.14 ± 0.0013854 | +4.4% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 1.2716 ± 0.0019933 | 0.74531 ± 0.00065787 | +1.8% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Models 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-models-70b4f5bc3758473b.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Square Hubbard 6×6, half filled input | 0.014353 ± 0.0001937 | 0.014371 ± 9.9652e-05 | -0.2% | Within budget | Within budget |
| Square Hubbard 6×6, half filled | 0.19579 ± 0.00049538 | 0.14534 ± 0.00014425 | +2.1% | Within budget | Within budget |
| Square Hubbard 6×6, four holes input | 0.014397 ± 0.00013876 | 0.014378 ± 8.0467e-05 | +0.8% | Within budget | Within budget |
| Square Hubbard 6×6, four holes | 0.18436 ± 0.00030164 | 0.13507 ± 0.00066779 | +2.4% | Within budget | Within budget |
| Attractive Hubbard 6×6 input | 0.014401 ± 2.0903e-05 | 0.014387 ± 4.6089e-05 | -0.9% | Within budget | Within budget |
| Attractive Hubbard 6×6 | 0.20185 ± 0.0002325 | 0.15214 ± 0.00019915 | +1.9% | Within budget | Within budget |
| Extended Hubbard 6×6 input | 0.014717 ± 9.2606e-05 | 0.014795 ± 0.00014798 | -0.6% | Within budget | Within budget |
| Extended Hubbard 6×6 | 0.20463 ± 0.00039238 | 0.15396 ± 0.00027021 | +1.3% | Within budget | Within budget |
| Triangular Hubbard 6×6 input | 0.015361 ± 0.00022942 | 0.015207 ± 5.5998e-05 | +0.6% | Within budget | Within budget |
| Triangular Hubbard 6×6 | 0.22824 ± 0.00021285 | 0.16519 ± 0.00014508 | +3.4% | Within budget | Within budget |
| Honeycomb Hubbard 4×4, 32 sites input | 0.012826 ± 7.9508e-05 | 0.012884 ± 7.8504e-05 | -0.2% | Within budget | Within budget |
| Honeycomb Hubbard 4×4, 32 sites | 0.15451 ± 9.7798e-05 | 0.12567 ± 9.7943e-05 | +2.3% | Within budget | Within budget |
| Hubbard chain, 32 sites input | 0.012145 ± 0.00010403 | 0.0124 ± 7.8624e-05 | -0.9% | Within budget | Within budget |
| Hubbard chain, 32 sites | 0.14815 ± 0.00020304 | 0.11833 ± 0.00015427 | +2.2% | Within budget | Within budget |
| Twisted Hubbard 6×6 input | 0.014233 ± 0.00012562 | 0.014361 ± 0.00014313 | -0.0% | Within budget | Within budget |
| Twisted Hubbard 6×6 | 0.56995 ± 0.00066669 | 0.52518 ± 0.00062717 | -0.5% | Within budget | Within budget |
| Square Kondo lattice 6×6 input | 0.038138 ± 0.00014854 | 0.038131 ± 0.0001005 | -0.6% | Within budget | Within budget |
| Square Kondo lattice 6×6 | 1.211 ± 0.0010828 | 1.0762 ± 0.0019749 | +2.1% | Within budget | Within budget |
| Square J1–J2 Heisenberg 6×6 input | 0.014731 ± 0.00014578 | 0.014726 ± 5.1497e-05 | +0.2% | Within budget | Within budget |
| Square J1–J2 Heisenberg 6×6 | 0.37636 ± 0.00020961 | 0.34671 ± 0.00017596 | +3.2% | Within budget | Within budget |
| Triangular Heisenberg 6×6 input | 0.015591 ± 9.5557e-05 | 0.015764 ± 0.00018401 | -1.0% | Within budget | Within budget |
| Triangular Heisenberg 6×6 | 0.35004 ± 0.00017868 | 0.32306 ± 0.00062034 | +3.3% | Within budget | Within budget |
| Kagome Heisenberg, 30 sites input | 0.012274 ± 0.00027398 | 0.012254 ± 0.0001273 | -0.1% | Within budget | Within budget |
| Kagome Heisenberg, 30 sites | 0.2163 ± 0.00018514 | 0.19369 ± 0.00011293 | +3.1% | Within budget | Within budget |
| Heisenberg chain, 32 sites input | 0.013 ± 9.224e-05 | 0.012763 ± 6.5964e-05 | -0.2% | Within budget | Within budget |
| Heisenberg chain, 32 sites | 0.23656 ± 0.0004087 | 0.21291 ± 5.6038e-05 | +3.0% | Within budget | Within budget |
| Majumdar–Ghosh chain, 32 sites input | 0.013033 ± 0.00014179 | 0.01303 ± 0.00024956 | +1.2% | Inconclusive | Within budget |
| Majumdar–Ghosh chain, 32 sites | 0.25627 ± 0.00047466 | 0.22904 ± 0.00019653 | +3.1% | Within budget | Within budget |
| XXZ chain, 32 sites input | 0.01298 ± 0.0001748 | 0.012735 ± 5.8265e-05 | -0.5% | Within budget | Within budget |
| XXZ chain, 32 sites | 0.094314 ± 0.00034457 | 0.079958 ± 0.00035362 | +2.8% | Within budget | Within budget |
| Honeycomb Kitaev, 12 sites input | 0.011613 ± 7.6172e-05 | 0.011487 ± 0.00011943 | -0.1% | Within budget | Within budget |
| Honeycomb Kitaev, 12 sites | 0.19109 ± 0.00016963 | 0.18937 ± 0.00022845 | -0.6% | Within budget | Within budget |
| Transverse-field Ising, 16 sites input | 0.011244 ± 9.6532e-05 | 0.011292 ± 0.00021138 | -0.1% | Within budget | Within budget |
| Transverse-field Ising, 16 sites | 0.085543 ± 0.00011326 | 0.082097 ± 0.00023617 | -0.6% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-standard-d0a59961036f9a6a.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.6767 → 1.6055 | 0.62681 → 0.6002 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.6767 → 1.6055 | 0.0021626 → 0.0020708 | — | — |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-smoke-f8acca4b31b44baf.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard dimer regular · Double occupancy | 0.01 | 0.0024425 → 0.0024425 | 0.40249 → 0.35284 | 0.024012 → 0.02105 | — | — |
| Hubbard dimer regular · Total energy | 0.01 | 0.0024425 → 0.0024425 | 0.40249 → 0.35284 | 0.024012 → 0.02105 | — | — |
| Hubbard dimer complex · Double occupancy | 0.01 | 0.0032397 → 0.0032397 | 0.40494 → 0.36788 | 0.042501 → 0.038611 | — | — |
| Hubbard dimer complex · Total energy | 0.01 | 0.0032397 → 0.0032397 | 0.40494 → 0.36788 | 0.042501 → 0.038611 | — | — |

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-standard-6097fffe3dc66738.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.3965 → 1.3427 | 0.52207 → 0.50197 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.3965 → 1.3427 | 0.0018012 → 0.0017319 | — | — |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-smoke-7f4c2624ef688a0e.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard dimer regular · Double occupancy | 0.01 | 0.0024425 → 0.0024425 | 0.32331 → 0.2824 | 0.019288 → 0.016847 | — | — |
| Hubbard dimer regular · Total energy | 0.01 | 0.0024425 → 0.0024425 | 0.32331 → 0.2824 | 0.019288 → 0.016847 | — | — |
| Hubbard dimer complex · Double occupancy | 0.01 | 0.0032397 → 0.0032397 | 0.39757 → 0.3707 | 0.041728 → 0.038907 | — | — |
| Hubbard dimer complex · Total energy | 0.01 | 0.0032397 → 0.0032397 | 0.39757 → 0.3707 | 0.041728 → 0.038907 | — | — |

## Projected dimer

See the [independent reference](skills/mvmc-validation/references/dimer.md).

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-smoke-f8acca4b31b44baf.json) · Linux 4.18.0, x86_64

| Case | Ground energy | Trial energy | Sample − trial | Identity residual |
|:---|---:|---:|---:|---:|
| Hubbard dimer regular | -0.82843 | -0.8 | -0.0039144 | 0 |
| Hubbard dimer complex | -0.82843 | -0.8 | -0.0022054 | 0 |

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Smoke 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [d07e815ba8](https://github.com/cohsh/mVMC/commit/d07e815ba828460dd31fe6f7f06576c09dbc915b) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-smoke-7f4c2624ef688a0e.json) · Linux 4.18.0, x86_64

| Case | Ground energy | Trial energy | Sample − trial | Identity residual |
|:---|---:|---:|---:|---:|
| Hubbard dimer regular | -0.82843 | -0.8 | -0.0039144 | 0 |
| Hubbard dimer complex | -0.82843 | -0.8 | -0.0022054 | 0 |

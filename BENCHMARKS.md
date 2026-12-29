# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)

## Fixed work against upstream mVMC 1.5.0

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [36f8998bc2](https://github.com/cohsh/mVMC/commit/36f8998bc23f3e18e743934484afeba1c16c0da1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-standard-09b3f9cf5c4d8a81.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.576× | 14.752 | 9.3633 | 11.53 | 11.43 | +0.9% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 2.325× | 0.51638 | 0.22214 | 296.80 | 61.38 | +79.3% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.168× | 0.092231 | 0.078997 | 11.38 | 11.46 | -0.8% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.049× | 1.6841 | 1.6049 | 11.60 | 11.62 | -0.2% | 5.0132e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 0.974× | 0.017645 | 0.018117 | 11.47 | 11.43 | +0.3% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.001× | 0.021771 | 0.021757 | 11.45 | 11.42 | +0.3% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [36f8998bc2](https://github.com/cohsh/mVMC/commit/36f8998bc23f3e18e743934484afeba1c16c0da1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-large-e70ece8fd1ecb35c.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 1.936× | 5.9978 | 3.0974 | 2796.51 | 467.17 | +83.3% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | — | — | — | — | — | — | — | 3 × 128 | 1 × 1 | Not comparable |
| Hubbard 8×8 fixed state | 1.560× | 1.0079 | 0.64623 | 12.52 | 12.52 | -0.0% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.002× | 0.043266 | 0.043188 | 11.38 | 11.49 | -0.9% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Models 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [36f8998bc2](https://github.com/cohsh/mVMC/commit/36f8998bc23f3e18e743934484afeba1c16c0da1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-models-19dd4835c7fe1e6b.json)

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

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [36f8998bc2](https://github.com/cohsh/mVMC/commit/36f8998bc23f3e18e743934484afeba1c16c0da1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-standard-09b3f9cf5c4d8a81.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.017645 ± 0.00015299 | 0.018117 ± 0.0003144 | +0.3% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 14.752 ± 0.027237 | 9.3633 ± 0.0075175 | +0.9% | Within budget | Within budget |
| Hubbard 6×6 input | 0.021771 ± 0.0001294 | 0.021757 ± 0.00027327 | +0.3% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.51638 ± 0.00026669 | 0.22214 ± 0.00049529 | +79.3% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.092231 ± 9.3721e-05 | 0.078997 ± 0.00030811 | -0.8% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.6841 ± 0.0086556 | 1.6049 ± 0.001808 | -0.2% | Within budget | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [36f8998bc2](https://github.com/cohsh/mVMC/commit/36f8998bc23f3e18e743934484afeba1c16c0da1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-large-e70ece8fd1ecb35c.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.043266 ± 0.00027279 | 0.043188 ± 0.00021816 | -0.9% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 5.9978 ± 0.0040846 | 3.0974 ± 0.0023729 | +83.3% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | — | — | — | Not comparable | Not comparable |
| Hubbard 8×8 fixed state | 1.0079 ± 0.00056096 | 0.64623 ± 0.00062307 | -0.0% | Within budget | Within budget |

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Models 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [36f8998bc2](https://github.com/cohsh/mVMC/commit/36f8998bc23f3e18e743934484afeba1c16c0da1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-models-19dd4835c7fe1e6b.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Square Hubbard 6×6, half filled input | 0.0221 ± 0.00022488 | 0.021657 ± 0.00016257 | -0.4% | Inconclusive | Within budget |
| Square Hubbard 6×6, half filled | 0.16924 ± 0.00036959 | 0.12916 ± 0.00060649 | -0.3% | Within budget | Within budget |
| Square Hubbard 6×6, four holes input | 0.021998 ± 0.00032376 | 0.02212 ± 0.00038613 | -0.7% | Inconclusive | Within budget |
| Square Hubbard 6×6, four holes | 0.15506 ± 0.00021552 | 0.11678 ± 0.00026496 | +0.1% | Within budget | Within budget |
| Attractive Hubbard 6×6 input | 0.021816 ± 0.0002275 | 0.021741 ± 0.00010344 | -0.9% | Within budget | Within budget |
| Attractive Hubbard 6×6 | 0.1684 ± 0.00030547 | 0.12989 ± 0.00040834 | +0.6% | Within budget | Within budget |
| Extended Hubbard 6×6 input | 0.022436 ± 0.00023537 | 0.022322 ± 0.00043891 | +0.1% | Within budget | Within budget |
| Extended Hubbard 6×6 | 0.16947 ± 0.00058542 | 0.131 ± 0.00089351 | -0.3% | Within budget | Within budget |
| Triangular Hubbard 6×6 input | 0.02248 ± 0.00016312 | 0.022451 ± 0.00027748 | -0.5% | Within budget | Within budget |
| Triangular Hubbard 6×6 | 0.18722 ± 0.00035729 | 0.14155 ± 0.0015529 | +0.3% | Within budget | Within budget |
| Honeycomb Hubbard 4×4, 32 sites input | 0.020836 ± 0.00013278 | 0.021125 ± 0.00026442 | -0.8% | Within budget | Within budget |
| Honeycomb Hubbard 4×4, 32 sites | 0.13431 ± 0.00040307 | 0.1074 ± 0.00016031 | -0.7% | Within budget | Within budget |
| Hubbard chain, 32 sites input | 0.020556 ± 0.00011483 | 0.020513 ± 0.00022372 | -0.1% | Within budget | Within budget |
| Hubbard chain, 32 sites | 0.12799 ± 0.00048169 | 0.10349 ± 0.00026308 | +1.0% | Within budget | Within budget |
| Twisted Hubbard 6×6 input | 0.022034 ± 0.00034075 | 0.021696 ± 0.00013438 | -0.5% | Within budget | Within budget |
| Twisted Hubbard 6×6 | 0.3638 ± 0.00016912 | 0.32234 ± 0.00050853 | +0.3% | Within budget | Within budget |
| Square Kondo lattice 6×6 input | 0.04681 ± 0.00018289 | 0.046474 ± 0.00029239 | +0.4% | Within budget | Within budget |
| Square Kondo lattice 6×6 | 0.91756 ± 0.00077966 | 0.8551 ± 0.0009029 | -0.2% | Within budget | Within budget |
| Square J1–J2 Heisenberg 6×6 input | 0.023402 ± 0.0003654 | 0.023705 ± 0.00022 | -0.1% | Within budget | Within budget |
| Square J1–J2 Heisenberg 6×6 | 0.2988 ± 0.00017026 | 0.28828 ± 0.00085672 | -0.3% | Within budget | Within budget |
| Triangular Heisenberg 6×6 input | 0.023792 ± 0.00018712 | 0.023859 ± 0.00014424 | -1.6% | Within budget | Within budget |
| Triangular Heisenberg 6×6 | 0.2781 ± 0.00062674 | 0.26626 ± 0.0010482 | +0.4% | Within budget | Within budget |
| Kagome Heisenberg, 30 sites input | 0.020796 ± 7.5782e-05 | 0.020492 ± 0.00034131 | +0.6% | Within budget | Within budget |
| Kagome Heisenberg, 30 sites | 0.17855 ± 0.00020002 | 0.16536 ± 0.00029984 | +0.1% | Within budget | Within budget |
| Heisenberg chain, 32 sites input | 0.020901 ± 0.00011759 | 0.020921 ± 0.00013316 | -0.5% | Within budget | Within budget |
| Heisenberg chain, 32 sites | 0.18578 ± 0.00054954 | 0.17102 ± 0.00042122 | +1.3% | Within budget | Within budget |
| Majumdar–Ghosh chain, 32 sites input | 0.021477 ± 0.00032757 | 0.021058 ± 8.2985e-05 | -0.6% | Within budget | Within budget |
| Majumdar–Ghosh chain, 32 sites | 0.20045 ± 0.0004186 | 0.1867 ± 0.00018667 | -0.6% | Within budget | Within budget |
| XXZ chain, 32 sites input | 0.020955 ± 0.00032968 | 0.021125 ± 4.7444e-05 | -0.9% | Within budget | Within budget |
| XXZ chain, 32 sites | 0.083722 ± 0.00021694 | 0.071332 ± 0.00014033 | +0.0% | Within budget | Within budget |
| Honeycomb Kitaev, 12 sites input | 0.020381 ± 0.00042644 | 0.020607 ± 0.00029104 | -0.1% | Within budget | Within budget |
| Honeycomb Kitaev, 12 sites | 0.10863 ± 0.00035043 | 0.10793 ± 0.00049823 | +0.6% | Within budget | Within budget |
| Transverse-field Ising, 16 sites input | 0.020658 ± 0.00014838 | 0.020081 ± 9.2979e-05 | +0.5% | Within budget | Within budget |
| Transverse-field Ising, 16 sites | 0.061721 ± 0.00018175 | 0.057682 ± 0.00011708 | +0.1% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### AMD EPYC 7763

2 sockets, 128 cores, 251.2 GiB · GNU 10.3.0 (C/C++/Fortran) · BLAS/LAPACK OpenBLAS 0.3.15, MPI not launched, GNU OpenMP unknown, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [36f8998bc2](https://github.com/cohsh/mVMC/commit/36f8998bc23f3e18e743934484afeba1c16c0da1) · [Environment](docs/data/environments/env-8ed7af5d03fcec26bc1df8a2.json) · [Data](docs/data/2026-12-29-standard-09b3f9cf5c4d8a81.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.6841 → 1.6049 | 0.62958 → 0.59996 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.6841 → 1.6049 | 0.0021721 → 0.00207 | — | — |

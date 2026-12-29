# Latest Benchmark Results

[Reproduction](benchmarks/README.md) · [Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)

## Fixed work against upstream mVMC 1.5.0

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [3296fb8323](https://github.com/cohsh/mVMC/commit/3296fb832350e06cae8d5c5a14e702f7efa79007) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-standard-bdc3706d02933544.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 4×2 optimization (direct SR) | 1.480× | 17.925 | 12.111 | 21.67 | 18.66 | +13.9% | 0 | 500 × 1000 | 1 × 1 | Convergence open |
| Hubbard 6×6 direct SR | 9.967× | 0.44323 | 0.044469 | 310.02 | 22.53 | +92.7% | 4.7294e-11 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 6×6 SR-CG | 1.175× | 0.10619 | 0.090351 | 21.43 | 20.32 | +5.2% | 0 | 3 × 32 | 1 × 1 | Convergence open |
| Hubbard 4×2 fixed state | 1.035× | 1.4391 | 1.3904 | 19.89 | 17.48 | +12.1% | 6.5309e-14 | 12 × 32 × 32 | 1 × 1 | Precision open |
| Hubbard 4×2 input | 0.969× | 0.0092875 | 0.0095888 | 12.69 | 12.68 | +0.1% | Identical | 1 input | 1 × 1 | Within budget |
| Hubbard 6×6 input | 1.009× | 0.01498 | 0.014851 | 12.64 | 12.64 | +0.0% | Identical | 1 input | 1 × 1 | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [3296fb8323](https://github.com/cohsh/mVMC/commit/3296fb832350e06cae8d5c5a14e702f7efa79007) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-large-4eb985d14db1ecf4.json)

| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| Hubbard 8×8 direct SR | 20.862× | 4.8618 | 0.23305 | 2809.59 | 41.37 | +98.5% | 4.9477e-10 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 SR-CG | 1.370× | 2.9531 | 2.1558 | 35.28 | 34.01 | +3.6% | 0 | 3 × 128 | 1 × 1 | Convergence open |
| Hubbard 8×8 fixed state | 1.636× | 1.2724 | 0.77754 | 28.86 | 27.54 | +4.6% | 0 | 1 × 2 × 512 | 1 × 1 | Within budget |
| Hubbard 8×8 input | 1.005× | 0.036073 | 0.035899 | 12.81 | 12.70 | +0.8% | Identical | 1 input | 1 × 1 | Within budget |

[Experimental options](benchmarks/README.md#isolate-an-experimental-algorithm) apply only to eligible cases. Unmarked tables use defaults. Coverage counts default runs only.

Upstream coverage for [3296fb8323](https://github.com/cohsh/mVMC/commit/3296fb832350e06cae8d5c5a14e702f7efa79007) — smoke (not measured), scaling (not measured).

Work is steps × samples for SR, or seeds × bins × samples for measurements. MPI × OMP gives requested processes × threads. Times are alternating-run medians. Speedup compares the two times in the same row. RSS is the peak per process or the largest rank peak. A reported Δ means the paired outputs met the numerical tolerances. Fixed SR steps do not establish convergence. See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.

## Timing variability and memory

Tables include input generation. MAD is the median absolute deviation. Negative memory savings indicate higher usage. The two budget checks describe repeatability at fixed work. SR convergence requires separate evidence.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [3296fb8323](https://github.com/cohsh/mVMC/commit/3296fb832350e06cae8d5c5a14e702f7efa79007) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-standard-bdc3706d02933544.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 4×2 input | 0.0092875 ± 8.6599e-05 | 0.0095888 ± 0.00011909 | +0.1% | Within budget | Within budget |
| Hubbard 4×2 optimization (direct SR) | 17.925 ± 0.028266 | 12.111 ± 0.023771 | +13.9% | Within budget | Within budget |
| Hubbard 6×6 input | 0.01498 ± 0.00033172 | 0.014851 ± 0.00028875 | +0.0% | Within budget | Within budget |
| Hubbard 6×6 direct SR | 0.44323 ± 0.00087359 | 0.044469 ± 0.00081861 | +92.7% | Within budget | Within budget |
| Hubbard 6×6 SR-CG | 0.10619 ± 0.00025229 | 0.090351 ± 0.00021707 | +5.2% | Within budget | Within budget |
| Hubbard 4×2 fixed state | 1.4391 ± 0.0085646 | 1.3904 ± 0.010101 | +12.1% | Within budget | Within budget |

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Large 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [3296fb8323](https://github.com/cohsh/mVMC/commit/3296fb832350e06cae8d5c5a14e702f7efa79007) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-large-4eb985d14db1ecf4.json) · Linux 4.18.0, x86_64

| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |
|:---|---:|---:|---:|:---|:---|
| Hubbard 8×8 input | 0.036073 ± 0.00012988 | 0.035899 ± 2.3628e-05 | +0.8% | Within budget | Within budget |
| Hubbard 8×8 direct SR | 4.8618 ± 0.0019111 | 0.23305 ± 0.0010997 | +98.5% | Within budget | Within budget |
| Hubbard 8×8 SR-CG | 2.9531 ± 0.00069709 | 2.1558 ± 0.0036922 | +3.6% | Within budget | Within budget |
| Hubbard 8×8 fixed state | 1.2724 ± 0.0018718 | 0.77754 ± 0.001562 | +4.6% | Within budget | Within budget |

## Time to precision

Measured time covers a complete set of independent replicas reaching the target standard error (SE). A dash denotes insufficient evidence. The earliest stopping time is unknown. Projected times assume inverse-variance scaling. Repeated timings add no independent samples. Autocorrelation time and effective sample size (ESS) use bins.

### Intel Xeon Gold 6338

2 sockets, 64 cores, 125.5 GiB · GNU 8.5.0 (C/C++/Fortran) · BLAS/LAPACK MKL unknown, GMP 6.1.2, MPFR 3.1.6, MPI not launched, GNU OpenMP 8.5.0, PFAPACK ebaa11b722 · BLAS threads 1 · Block updates OFF

**Standard 2.0.0** · Requested on fork **sr-auto-direct** · 2026-12-29 UTC · Upstream 1.5.0 [fbe4d1daeb](https://github.com/cohsh/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c) → fork [3296fb8323](https://github.com/cohsh/mVMC/commit/3296fb832350e06cae8d5c5a14e702f7efa79007) · [Environment](docs/data/environments/env-b0380bb2457155cb747fab4f.json) · [Data](docs/data/2026-12-29-standard-bdc3706d02933544.json) · Linux 4.18.0, x86_64

| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |
|:---|---:|---:|---:|---:|---:|---:|
| Hubbard 4×2 fixed state · Density correlation | 0.015 | — → — | — → — | — → — | 0.70643 | 281.21 |
| Hubbard 4×2 fixed state · Total energy | 0.1 | — → — | — → — | — → — | — | — |
| Hubbard 4×2 fixed state · One-body Green function | 0.015 | 0.0091713 → 0.0091713 | 1.4391 → 1.3904 | 0.53797 → 0.51978 | 0.52879 | 343.71 |
| Hubbard 4×2 fixed state · Spin structure factor | 0.05 | 0.0017957 → 0.0017957 | 1.4391 → 1.3904 | 0.0018561 → 0.0017933 | — | — |

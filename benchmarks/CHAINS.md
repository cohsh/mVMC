# Independent Markov chains on one GPU

This experimental mode runs a complete group of fixed-spin chains in a
single process. It supports fixed-state measurements and direct stochastic
reconfiguration (SR). The default solver remains unchanged when the
chain controls are unset.

## Build and check

Follow the [CUDA build instructions](../skills/mvmc-build/SKILL.md#check-optional-cuda-measurements)
with the following CMake options.

~~~sh
cmake -S . -B build-cuda -DTesting=ON -DMVMC_CUDA=ON \
  -DMVMC_CUDA_HOPS=ON -DPFAFFIAN_BLOCKED=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-cuda
python3 skills/mvmc-build/scripts/check_build.py build-cuda \
  InitialSample_Unit ProjectedDimer_NoDevice Benchmark_Paired_Protocol --area cuda --run
~~~

Use one visible CUDA device. Leave the experimental environment variables
unset when launching the checks or benchmark driver. The
[stream test](../test/initial_sample_unit.c) checks exported SFMT states
across refills. The [dimer tests](../test/python/runtest_projected_dimer.py)
compare analytic identities, separate native runs, both ensemble backends,
a hidden device and recovery at a node of the wave function.

## Run a solver calculation

Use Expert input with an initial parameter file. Run from the input directory.

~~~sh
MVMC_CHAINS=16 MVMC_CHAIN_BACKEND=cuda vmc.out -e namelist.def initial.def
~~~

For a reference, use `MVMC_CHAIN_BACKEND=cpu` on the same input in
a separate directory. Both backends use the same chain algorithm. If
the backend is omitted, the request uses CUDA with host recovery.

- Use one MPI rank, balanced spins, real antiparallel orbitals, hopping
  updates (`NExUpdatePath=0`), one projection component with unit weight
  and a single spin quadrature point. Each spin must have an empty site.
- Supported Hamiltonians contain real, spin-preserving transfers and
  on-site Coulomb terms. Gutzwiller and charge Jastrow factors are
  supported within the existing correlation-field error bound.
- Fixed measurements support spin-preserving one-body Green functions
  and products of two densities in the direct two-body or N-body lists.
  Additional interactions, spin flips, general orbitals, local spins,
  BackFlow, RBM, Lanczos and optimized translations are outside this mode.
- For direct SR use `NSRCG=0`, `NStore=0` and an identity translation
  with positive phases. Leave streaming, charge inversion, selective
  repair, separate GPU hopping, batched LU and experimental SR switches
  unset. Unsupported combinations can stop the calculation.
- `MVMC_CHAINS` must be a positive divisor of `NVMCSample`. For
  $C$ chains, each bin or SR step contains `NVMCSample / C` retained
  configurations per chain. Chain $c$ uses `RndSeed + c`, starting at
  zero. Keep seed ranges disjoint across independent jobs.

Each chain performs `NVMCWarmUp` initial intervals. Subsequent bins and
steps continue its configuration and random stream, with the usual one
additional interval. Each interval contains `NVMCInterval × Nsite`
proposals. Equal retained counts across chain counts therefore have
different warmup costs. Shorter chains also have less information about
slow autocorrelation.

## What runs on the device

The host reads input, initializes valid configurations and captures
one SFMT state per chain. The device receives the current orbital table,
operators, coefficients, occupations and random states once per bin or
step. Each block owns one chain. It generates proposals, evaluates signed
Pfaffian ratios and Metropolis decisions, updates the inverse and
periodically rebuilds it. All accepted hops use the shared
[skew correction](../src/mVMC/include/single_row_correction.h).
The single-component rebuild uses the exact opposite-spin determinant
reduction with pivoting, a condition check and an inverse residual check.

At each retained visit the same block evaluates the local energy and
requested observables. The inverse stays on the device. In SR mode each
block also writes the logarithmic derivatives. A second kernel consumes
these columns and the local energies in sample order to form the full
overlap and energy moments. The host receives the moments and uses the
existing normalization, parameter selection, linear solve and parameter
update. Inverses and derivative columns never cross that boundary.
For $R=1+N_{\mathrm{para}}$ rows and $S$ retained configurations,
the direct SR columns and moments alone require
$8[RS+R(R+1)]$ device bytes in double precision. Budget separately for
walker matrices, scratch space, operators and host storage.

The solver checks each chain before using any of the ensemble. A failed
device call, an unresolved pivot or a close acceptance decision can
trigger a full host replay from the saved starting states. On the host,
unsafe ratios are reevaluated directly and an unresolved determinant can
use the full skew factorization. An unresolved host calculation fails
without discarding individual samples. Check the `backend` field in
each `MVMC_CHAINS` record for `cuda`, `cpu` or `fallback`.
The `h2d` and `d2h` fields give bytes for a completed GPU batch. Failed
attempts do not contribute to these counters. `MVMC_CHAIN_TRACE=1`
adds per-chain acceptance counts and the ordered local energies.

## Reproduce a sweep

~~~sh
python3 benchmarks/bench.py cuda-chains --build build-cuda --size 8 \
  --samples 4096 --threads 8 --blas-threads 1 --chains 1 4 16 64 --out fixed
python3 benchmarks/bench.py cuda-chains --build build-cuda --size 4 \
  --samples 1024 --threads 8 --blas-threads 1 --sr --out direct
~~~

The default grid is 1, 4, 16 and 64. Use a new output directory or append
`--resume` to check and continue an existing sweep. An archive build
also needs `--pin`. The fixed trial measures two bins. The SR trial
performs three direct updates. Both derive half-filled square Hubbard
inputs from the v2 large suite with one spin point, 32 initial warmup
intervals, orbital seed 1729 and base sampling seed 123456789. These
are separate device experiments. The regular large fixed-state case
uses four spin points.

Read `chains.json` and the per-count `chains-N/device.json`. Each pair
uses the same count, seeds, input, thread placement and binary. A warmup
pair precedes six alternating timed pairs. Wall time includes solver
startup, initialization, transfers, trace output and final output.
External checks run after timing. Timer 3 includes the fused GPU work
and timer 4 covers host accumulation. They cannot separate device
sampling from measurement. Host peak RSS excludes device memory.

The comparison checks the energy trace, per-chain acceptance, refresh
counts and ordinary output records, including the full SR trajectory.
A fallback or a failed comparison withholds the ratio. The timing
decision is the [usual regression check](README.md). A ratio above one
means the GPU median is shorter for that pair of implementations.

Use only the first scored fixed-state run for statistical diagnostics.
The `precision` field contains the per-chain diagnostics, uncertainty
across equal-length independent streams and, when supported, elapsed
seconds times squared standard error. This coefficient estimates the
cost of reaching a common precision under stationary sampling and
inverse-variance scaling. Report it separately from a measured stopping time. Repeated
timings add no independent samples. Treat unresolved mixing, too few
independent estimates and short optimizations as inconclusive.

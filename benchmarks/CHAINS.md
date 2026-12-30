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
one SFMT state per chain. The first bin uploads the orbital table,
operators, coefficients, occupations and streams. Fixed-state bins reuse
the same allocation and the updated device state. SR uploads the changed
parameter tables at each step. Each block owns one chain. It generates proposals, evaluates signed
Pfaffian ratios and Metropolis decisions, updates the inverse and
periodically rebuilds it.

A hop may draw several destinations before finding an empty site.
The GPU [decodes possible starting positions](../src/mVMC/include/chain_step.h)
in the current SFMT block with a private cursor per lane. Starting at the
actual cursor, it follows the next unused word after each draw to select
up to 32 consecutive proposals. Only the first proposal can refill SFMT.
The search window limits parallel work without capping destination retries.

Rejected moves leave the configuration unchanged. The first acceptance
or unresolved ratio ends the sequence. Later candidates are discarded,
and the cursor advances only past the consumed proposals. When the
block has at least one lane per site, it computes all Jastrow charge
fields once per configuration. Each accepted hop invalidates those
fields. Recomputing them in site order preserves the scalar sum.
Regular accepted hops use the shared
[skew correction](../src/mVMC/include/single_row_correction.h).
The single-component rebuild uses the exact opposite-spin determinant
reduction with pivoting, a condition check and an inverse residual check.

For these device chains the same-spin blocks of the inverse are zero.
After an accepted hop, only half the columns can contribute to the
update vector. The block computes those products alongside the charge
fields. The two off-diagonal blocks keep their own rounded values.
If the scaled vectors fail the paired correction checks, the walker
rebuilds its inverse. The host retains a general skew fallback and
evaluates the complete product.

At each retained visit the block accumulates all requested observables.
If no move has been accepted since the previous visit in this bin, the
configuration and its inverse are unchanged. The walker can reuse the
local energy. The first visit in each bin always computes it afresh.
Even a move followed by its reverse invalidates the saved value.

For up to 2,048 transfers the device packs the indices of terms allowed
by the current occupations. An occupied diagonal contributes its number
operator. An off-diagonal hop requires an occupied source and an empty
destination. The sum preserves the input order and multiplicity, including
terms that require direct reevaluation. Longer lists use the complete
traversal. Green function labels and per-visit weights stay unchanged.

All terms share the ordered charge fields of
the current configuration. A block can stage the opposite-spin inverse
entries in shared memory while preserving both orientations. The CPU and
GPU accumulate Green functions per chain and combine these sums in chain
order. The GPU returns one row of sums and a checkpoint of the walker
states. For $C$ walkers and $G$ output operators the Green buffer occupies
$8CG$ bytes, independent of the number of visits. The inverse stays on
the device.

For the complete spin-conserving matrix in destination-site, spin,
source-site order, the solver checks every label before selecting the
packed traversal. On up to 1,024 sites the GPU evaluates the occupied
diagonals and the occupied-to-empty pairs of each spin. At half filling
on 144 sites this visits 10,512 of 41,472 slots per configuration.
The other entries contribute zero. All slots remain in the output.
Incomplete, reordered or duplicated lists use the general traversal.

In SR mode each
block also writes the logarithmic derivatives. A second kernel consumes
these columns and the local energies in sample order to form the full
overlap and energy moments. The host receives the moments and uses the
existing normalization, parameter selection, linear solve and parameter
update. Inverses and derivative columns never cross that boundary.
For $R=1+N_{\mathrm{para}}$ rows and $S$ retained configurations,
the direct SR columns and moments alone require
$8[RS+R(R+1)]$ device bytes in double precision. Budget separately for
walker matrices, scratch space, operators and host storage.

A small proposed amplitude triggers a direct signed determinant evaluation.
When one is needed during measurement, the block can reevaluate up to
eight affected labels per visit without changing the chain inverse or
the order of the Hamiltonian terms. `MVMC_CHAIN_DIRECT` counts these
evaluations together with candidate repairs on completed GPU batches.
A queue overflow or unresolved value requests host recovery.
The solver checks each chain before using any of the ensemble. A failed
device call, an unresolved pivot or a close acceptance decision can
trigger a full host replay from the saved starting states. On the host,
unsafe ratios are reevaluated directly and an unresolved determinant can
use the full skew factorization. An unresolved host calculation fails
without discarding individual samples. Check the `backend` field in
each `MVMC_CHAINS` record for `cuda`, `cpu` or `fallback`.
The `h2d` and `d2h` fields give bytes for a completed GPU batch. Failed
attempts do not contribute to these counters. A fixed-state continuation
can report zero uploaded bytes after a successful GPU bin. A host replay
invalidates the workspace. The next device attempt uploads the new host
checkpoint in full. `MVMC_CHAIN_TRACE=1`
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

## Compare against a tuned CPU control

Choose a physical observable, an absolute standard error target and the
sample budgets **before timing**. The following example uses a half-filled
12×12 Hubbard lattice with $U/t=4$, 144 walkers and a target of 0.15 for
the standard error of the **total** energy in hopping units.

For a sampling comparison, first keep the two selected correlations.
Match the interval, observation list, accepted moves per walker and
rebuild count. The ratio of accepted to proposed hops helps explain
how much work the GPU can share across rejections. Timer 3 also includes
measurements in this mode. Label whole-process timings accordingly.
For a separate run with ordinary output, omit `MVMC_CHAIN_TRACE` on both
sides and compare the counters and output files with the traced run.
Use the traced run for autocorrelation and uncertainty estimates.

`--all-one-body` requests both spin-conserving one-body density matrices
and the selected density product. This yields 41,472 one-body entries
for 144 sites. The full matrix can be used to calculate momentum occupations.
Every operator label and both columns of complex values are checked. Omit
this option in both commands to study the two selected correlators alone.
Keep these results separate. The energy precision target does not certify
the statistical error of every matrix element.

Run on the same allocation with one visible device. Adjust the thread
grid to cover the physical cores available. Include competitive layouts
from a shorter screening run. Use the same OpenMP team and numerical
library settings on each side of the subsequent comparison.

~~~sh
python3 benchmarks/bench.py chain-pilot --build build-cuda --size 12 \
  --samples 73728 --chains 144 --all-one-body --energy-se 0.15 \
  --threads 24 36 48 64 72 --blas-threads 1 --repeats 3 --out pilot
team=$(python3 -c 'import json; print(json.load(open("pilot/pilot.json"))["best_threads"])')
python3 benchmarks/bench.py cuda-chains --build build-cuda --size 12 \
  --samples 73728 --chains 144 --all-one-body --energy-se 0.15 \
  --threads "$team" --blas-threads 1 --out paired
python3 benchmarks/bench.py chain-score pilot paired/chains-144
~~~

The pilot rotates the order of host teams, checks their placement,
energies, acceptance histories and output arrays, and ranks their
wall-time medians after warmup. It tunes the single-process CPU walker
backend. Compare other applicable CPU implementations separately before
making a broader claim. For the conventional solver, use one process
per seed with the same number of visits per chain. Include launch and
output costs consistently. For archived builds add `--pin` to each
measurement command. Both commands support `--resume`.

The paired measurement has its own warmup and six scored pairs. The
reported wall ratio is the CPU median divided by the GPU median. A
regression-budget decision alone cannot demonstrate a speedup.
`chain-score` checks the completed journals, build, placement and recipe.
It requires the pilot to finish first, at least two teams with three
scored rounds each and the fastest tested team as the control. A positive
verdict requires the following observations.

- The GPU completes all requested work without a fallback and passes
  all numerical checks.
- It finishes faster in every scored pair (at least six), and its median
  is below the fastest pilot median.
- Both arms meet the declared energy precision with resolved sampling
  diagnostics. The GPU also has a lower time times squared standard
  error than the CPU using the shorter of its pilot and paired medians.

A negative or inconclusive comparison returns exit 3 from `chain-score`.
An invalid comparison returns exit 2. Inspect the JSON even when there is
no positive verdict. An unresolved target does not erase fixed-work
timings. Keep all seeds and retain the earlier results if the sample
budget needs to increase.

For a sequence of fixed budgets, for example 73,728, 147,456 and
294,912 samples per bin, repeat the entire procedure with separate
directories at each checkpoint. The first budget with adequate precision
gives a measured wall time for that budget. Each checkpoint starts from
the specified input. These measurements do not locate the exact first
sample at which a continuously monitored run would stop. Time times
squared error is a separate efficiency estimate.

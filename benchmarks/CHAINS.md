# Independent Markov chains on one GPU

This experimental mode runs a complete group of fixed-spin chains in a
single process. It supports fixed-state measurements and stochastic
reconfiguration (SR) with dense or stored derivatives. The default solver
remains unchanged when the chain controls are unset.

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
- For SR use an identity translation with positive phases. Direct SR
  supports either value of `NStore`. Stored columns can also feed the
  existing SR-CG and sample-space paths with their usual eligibility
  and residual checks. Leave streaming, charge inversion, selective
  repair, separate GPU hopping and batched LU unset.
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

In SR mode each block writes a column of logarithmic derivatives per
visit. Independent orbital slots can be filled in parallel. If rows
share indices, a warp processes rows in electron order. Ties within
one row use a single writer. Integer Gutzwiller and charge Jastrow
counts can be accumulated exactly in binary64 under the site bound.

The sampler also skips the zero same-spin columns when the inverse
has the exact block structure. A host reconstruction with nonzero
same-spin entries retains the general update. In training mode both
backends evaluate the hopping exponential with the same range
reduction and binary64 polynomial. Small library rounding differences
can otherwise feed back through subsequent parameter updates.

For $R=1+N_{\mathrm{para}}$ rows and $S$ retained configurations, dense
device reduction requires $8[RS+R(R+1)]$ bytes for columns and moments.
The second kernel forms one triangle of the overlap and mirrors it.
With `NStore=1` and $S>R$, returning the overlap saves $8R(S-R)$ bytes
per step compared with returning the columns. Ordered stored solves
keep the host product instead. Compact SR returns the columns for the
solver and any retry. Normalization, parameter selection and parameter
updates stay on the host. The [training example](#optimize-a-12-by-12-hubbard-state)
compares complete solver runs.

A small proposed amplitude triggers a direct signed determinant evaluation.
When one is needed during measurement, the block can reevaluate up to
eight affected labels per visit without changing the chain inverse or
the order of the Hamiltonian terms. `MVMC_CHAIN_DIRECT` counts these
evaluations together with candidate repairs on completed GPU batches.
A queue overflow or unresolved value requests host recovery.
The solver checks each chain before using any of the ensemble. A walker
whose initial block passes structural checks but fails its numerical
test can use a full skew factorization on the host. The GPU resumes
that walker only if its same-spin inverse blocks are exactly zero.
The `host_starts` count and both transfers are recorded. A failed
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

## Optimize a 12 by 12 Hubbard state

Use a single visible CUDA device and the same executable on both arms.
The following example uses 48 physical cores for the OpenMP team and
requests 24 BLAS threads. Measure competitive CPU layouts separately
before interpreting a speed ratio. For archive builds supply the same
`--pin` to each command.

~~~sh
python3 benchmarks/bench.py cuda-chains --build build-cuda --size 12 \
  --chains 144 --samples 9216 --threads 48 --blas-threads 24 \
  --optimize --ordered-sr parameter --out training
pair=training/chains-144/hubbard-12x12-optimization
python3 benchmarks/bench.py chain-checkpoints --build build-cuda \
  --chains 144 --observation-seed 5300000 --out checkpoints \
  "$pair/0-123456789-base" "$pair/0-123456789-candidate"
~~~

This [derived workload](hubbard_sr.py) uses half filling, nearest-neighbor
hopping $t=1$, $U=4$, antiperiodic boundaries along the first lattice
direction and a 2 by 2 subcell. Two occupied projectors for opposite
staggered fields of magnitude one give the initial pair matrix. Each
signed orbital tie is checked before adding Gaussian noise of standard
deviation $10^{-4}$ to its shared amplitude (PCG64 seed 1729).
All 576 orbital amplitudes, one Gutzwiller factor and 47 of the 48
charge Jastrow parameters can vary. Fixing the longest displacement
removes a redundant direction at fixed filling. SR can subsequently
drop directions with small variance. Record the active dimensions.

Each process performs 120 SR steps with a step size of 0.02, diagonal
shift 0.02, variance cutoff 0.001, one spin point and no translation sum.
Each step retains 64 visits per walker at the settings above. The initial
32 warmup intervals and one further interval per later step count
towards elapsed time. Use `--training-seed` for disjoint replications.
Leave at least one full walker count between starting seeds.

- `--ordered-sr cuda` keeps the ordinary dense CPU control. The CUDA
  arm uses `MVMC_SR_FIXED_SUM=1` to send the stored derivatives back
  for the same BLAS product as the CPU. Both arms use `NStore=1` and
  `NSRCG=0`. The GPU performs sampling, local-energy measurement and
  derivative construction. This is a hybrid solve.
- `--ordered-sr dense` requests fixed sums on both arms.
- `--ordered-sr parameter` also requests fixed sums on both arms and
  selects the parameter-space direct solver through the stored-column
  interface (`NSRCG=2`, `MVMC_SR_SOLVER=direct`). Check the reported
  method and residual on every step.
- Omitting `--ordered-sr` tests the usual dense workflow with device
  reduction when eligible. An inconclusive run remains inconclusive even
  if all the averaged energies agree.

The warmup pair records every local energy and per-walker acceptance
count. The six alternating measured pairs omit those traces and include
process startup, device initialization, transfers, sampling, measurement,
linear solves and normal output. All pairs check the 120 sets of moments,
updates, pre-update states, counters and final parameters. Input generation
and independent checks run outside these timings. Inspect `device.json`
and the raw paired time distribution. A budget check by itself cannot
establish a speedup.

### Independent energy check

The second command checks the recorded first scored pair against the
training journal and build, then measures both states before training
and after 72 and 120 updates. The intermediate state is row 73 of the
pre-update records. The final checkpoint has no multi-step averaging.
Each check uses 48 independent walkers, 256 initial warmup intervals and
two bins of 196,608 samples each. The three observations use consecutive
disjoint groups of 48 seeds. Keep these separate from all training runs.

The report compares the local-energy traces, energy moments, selected
one-body and density correlations and sampling histories. It estimates
uncertainty across walker means after the individual autocorrelation and
split-chain checks. The declared energy standard error is at most
$0.001t$ per site. A plateau requires an energy decrease above $0.04t$,
a final energy at or below $-0.84t$ and a late change at most $0.003t$, all per
site, with screening margins of 2.4 estimated standard errors. For a
difference, combine the independent standard errors in quadrature.
These are workload-specific diagnostics. They say nothing about the
exact ground-state energy, convergence of every parameter, or the first
time a target was crossed. Keep unresolved runs. If needed, repeat both
arms with the same seeds and `--samples 393216` or `--samples 786432`
in new directories. A standalone pair has `training_journal: null`
and supplies no evidence for a measured speedup.

### Measured training runs

On 30 December 2026 the [tested source tree](https://github.com/cohsh/mVMC/tree/260340b6c5aefda6fb76854076eb17025661fa38)
ran the example above with speedup-toolkit 0.4.0. The system had
one socket with 72 Arm Neoverse-V2 cores and one NVIDIA GH200 120GB GPU
(reporting 97,871 MiB). The benchmark used GNU 11.4.1, OpenBLAS 0.3.21,
CUDA compiler 13.0.48, driver 615.71.09 and binary64 arithmetic.
Product labels were checked separately from the saved environment.
The build used `-O3`, disabled floating-point contraction, disabled MPI
and enabled `MVMC_CUDA_ORDERED` for CUDA architecture 90. Each arm
ran one process on 48 observed OpenMP cores and requested 24 BLAS threads.

The CPU screening varied OpenMP teams up to 72 threads, BLAS workers,
storage and solver. The shortest CPU median among the tested full runs
used a direct solve in parameter space. In the table, **Parameter**
uses `--ordered-sr parameter`. **Dense** uses `--ordered-sr cuda` with the
ordinary dense CPU solver as control. Each row gives the median and
median absolute deviation of six complete solver runs in seconds.
Set `--training-seed`, adapt both trial paths and use the indicated
`--observation-seed` in the second command. Use fresh directories for
each row. Energies and standard errors come from the independent
final-state check in units of $t$.

| Method | Training seed | Observation seed | CPU (s) | CUDA (s) | CPU / CUDA | Final $E/N$ | SE per site |
|:---|---:|---:|---:|---:|---:|---:|---:|
| Parameter | 123456789 | 5300000 | 7.763 ± 0.017 | 5.596 ± 0.007 | 1.387× | -0.849973 | 0.000043 |
| Parameter | 123457789 | 5301000 | 7.712 ± 0.009 | 5.714 ± 0.105 | 1.350× | -0.850003 | 0.000057 |
| Parameter | 123458789 | 5302000 | 7.749 ± 0.035 | 5.668 ± 0.029 | 1.367× | -0.850017 | 0.000045 |
| Dense | 123456789 | 5300000 | 8.279 ± 0.018 | 6.083 ± 0.059 | 1.361× | -0.849973 | 0.000043 |
| Dense | 123457789 | 5301000 | 8.176 ± 0.010 | 6.276 ± 0.036 | 1.303× | -0.850003 | 0.000057 |
| Dense | 123458789 | 5302000 | 8.211 ± 0.038 | 6.218 ± 0.060 | 1.321× | -0.850017 | 0.000045 |

The GPU finished first in all 36 pairs. Each GPU run for the last
two seeds used one host starting factorization. All sampling steps
ran on the requested backend. The host performed the linear solve in
both arms. Median host peak RSS rose from 171.0 MiB for the parameter
solver and 180.0 MiB for the dense solver to 383.5 MiB on the GPU runs.
Device allocations are excluded.

All recorded energy and parameter histories matched at every step.
Across the six traced warmup pairs, the maximum local-energy difference
was below $1.43 \times 10^{-14}$. The largest reported parameter-space
solve residual was below $3.03 \times 10^{-13}$.
The independent checks passed the late energy, one-body and density
comparisons. The final frozen states yielded about 118,000 to 121,000
effective energy samples per 393,216 retained visits, estimated by
summing the per-walker counts. These error bars apply only to energy
at fixed parameters. The two methods share seeds and do not provide
six independent replications.

Earlier implementations with backend-specific exponential rounding
failed isolated local-energy checks despite agreement of the average
energies. No speed ratio is assigned to those trials. The figures here
compare backends of this fork. The [upstream comparison](../BENCHMARKS.md)
uses separate CPU workloads.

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

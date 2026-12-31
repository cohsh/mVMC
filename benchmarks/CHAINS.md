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
  -DMVMC_CUDA_HOPS=ON -DMVMC_CUDA_ORDERED=ON -DPFAFFIAN_BLOCKED=OFF -DCMAKE_BUILD_TYPE=Release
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

## Reversible mixtures of local and global hops

For the supported batched chains, set `MVMC_CHAIN_LOCAL=k` with an
integer from 0 through 15. Leave it unset to reproduce the original
proposal stream. The new sampler spends four SFMT words per attempt,
including a rejected or null attempt. This gives the GPU a known offset
for each proposal in a window. Only attempts through the first accepted
move or numerical exception advance the cursor.

With probability $k/16$, choose a transfer entry uniformly and exchange
the occupations of its endpoints. The list excludes requested Green
functions. Otherwise choose a spin and two independent uniform sites
and exchange their occupations. Equal occupations give a self-transition.
Surplus words beyond a whole number of residue cycles also produce
self-transitions. Each selected transposition reverses itself. The
draw probabilities are independent of the occupations, even with
duplicate or directed entries. Consequently $q(x,y)=q(y,x)$ and the
usual Metropolis acceptance probability preserves the fixed-state
distribution proportional to $|\Psi|^2$. The global part retains every
single-hop proposal. Nodes of the wave function can still disconnect
the support. Detailed balance alone does not establish mixing.

An optional positive `MVMC_CHAIN_ATTEMPTS` overrides the number of
proposals in **every** interval of a mixed run, including warmup.
Record that change in both the trial budget and the thermalization
check. Keep the default interval for matched-work studies. Compare
the two backends with identical schedules and seeds. Changing the
schedule changes the trajectory, so compare independent estimates
across schedules.

The [three-site reference](../test/initial_sample_unit.c) counts the
proposal multiplicities on an irregular graph in two spin-balanced
sectors. It integrates the acceptance rule over a discrete grid for
each of nine states. The grid resolves the rational probabilities of
the reference wave function exactly. It checks stationary probability
flow at every state for all 16 mixture fractions.

## Joint precision at fixed budgets

Prepare one frozen Expert directory as in the
[checkpoint procedure](#independent-energy-check). Keep the initial
parameters, geometry and spin sector unchanged. Set the three SE
targets before collecting validation data. For example,

~~~sh
CUDA_VISIBLE_DEVICES=0 python3 benchmarks/bench.py chain-precision frozen \
  --control-build control --build candidate --out paired-precision \
  --size 12 --chains 144 --threads 48 --warmup 512 --seed 7300000 \
  --local-parts 12 --visits 14336 4096 --targets 0.000055 0.000100 0.000125
~~~

Use `--control-pin` and `--pin` for archive builds. Add `--resume`
to verify and reuse the completed pairs. Both builds need batched
CUDA measurements. The control uses its original proposal stream.
The candidate must support the original stream and mixed proposals.
Use equal visit counts for fixed work. Different counts specify two
budgets, in visits per walker, at which to test the targets. Add
`--control-chains COUNT` when the control runs a different number of
walkers than `--chains`. Each arm then has its own layout. Both start
at the same seed, and their means are compared as independent samples
with separate variances. A single pair of budgets cannot locate the
first crossing or establish that a given control is the fastest
available. Test the layouts of the control separately.

Both timed arms request the same observables. The targets refer to
the energy per site in hopping units, double occupancy per site and
$S^{zz}(\pi,\pi)/N$ in that order. The last quantity is the mean of
the squared longitudinal staggered magnetization per site. With
$2S_z=0$ the staggered sum of spin differences is twice the sum on one
sublattice. Thus the upper triangle of the density products on that
sublattice and the remaining on-site doubles suffice. The
[reader](square_observables.py) checks the square lattice, site order
and ordered output labels. This identity gives no transverse spin
components.

Each solver process includes startup, equilibration and output. The
driver alternates the order after a warmup pair. Afterwards each build
repeats its own schedule with traces. This run checks both density
contractions against the per-visit counts. It also checks the energy,
total acceptance and rebuild count against the timed runs of the same
build. Timing repetitions add no independent statistical evidence. Compare the elapsed medians and host
peak RSS separately. The raw time ratio remains diagnostic whenever
a target or mixing check fails. The larger of the between-walker SE
and the autocorrelation-based SE must meet each target. Projected
times assume independent repetition. The comparison counts the shift
in paired means among its [calibrated tests](SAMPLING.md#decide-a-report-with-many-tests).
The absence of a detected shift does not prove
physical equivalence. These checks concern one frozen wave function
and cannot estimate its variational bias or establish SR convergence.

For [conditional hopping controls, the independent validation panel
and its trace audit](SAMPLING.md), see the fixed-state accuracy study.
It also reports [timings of an earlier revision with a separate pilot](SAMPLING.md#timings-with-independent-pilot-fits).

### Paired sampler trials

These GPU experiments compare two implementations in this fork.
They do not enter the upstream CPU table. The
[control](https://github.com/cohsh/mVMC/tree/7d9125e250c08c81a14a98dc536ca00931366d12)
uses the original batched single-hop stream. The candidate uses
12 local parts out of 16, the same interval of one attempt per
site on average and 512 initial intervals. The inputs are the frozen
states after update 120 in the [training runs](#measured-training-runs).
Use the same single GPU and toolchain, 48 host threads, one BLAS thread
and 144 walkers. Use the three targets from the example above.
Each run starts with a warmup pair. The times are medians of the subsequent
alternating pairs and memory is median peak host RSS. All runs below
were measured on 2026-12-30 UTC. The training group is the offset in
thousands from the first training seed, 123456789.

| Side | Group | First observation seed | Visits per walker | Pairs | Control s | Mixed s | Control → mixed MiB | Joint assessment |
|---:|---:|---:|---:|---:|---:|---:|---:|:---|
| 12 | 2 | 7300000 | 14336 → 4096 | 6 | 5.617 | 2.849 | 1902 → 1372 | Split warnings in both arms |
| 16 | 2 | 7400000 | 4096 → 4096 | 2 | 8.423 | 11.233 | 1895 → 1886 | Control mixing unresolved |
| 16 | 0 | 7500000 | 16384 → 4096 | 6 | 16.899 | 11.521 | 1922 → 1886 | Mixed energy split warning |
| 16 | 1 | 7600000 | 16384 → 4096 | 6 | 16.864 | 11.537 | 2411 → 1878 | Mixed energy split warning |
| 16 | 0 | 7500000 | 16384 → 2048 | 6 | 17.048 | 6.841 | 1922 → 1374 | Exploratory targets reached |
| 16 | 0 | 8100000 | 16384 → 2048 | 6 | 40.813 | 6.714 | 1922 → 1374 | Split warnings in both arms |
| 16 | 1 | 8200000 | 16384 → 2048 | 6 | 52.617 | 6.748 | 1922 → 1127 | Split warnings in both arms |

The [12 × 12 build](https://github.com/cohsh/mVMC/tree/c6c9711d590a824c8e2ad7863b3ca34254896c38)
predates the [charge-field retry](https://github.com/cohsh/mVMC/tree/783f6f76c84bdd6c33bf289c61482b4496991e20)
used in the 16 × 16 equal-work comparison. The longer group 2
control at 16,384 visits returned to the CPU. It has no valid GPU time.
At equal work the mixed run was slower. Its between-walker SE for
the squared staggered magnetization fell from 0.000224 to 0.000078.
The control split R-hat for this quantity was 1.0266, so those two
errors alone do not establish a time to precision.

Groups 0 and 1 at 16 × 16 used the
[rejection-bound solver](https://github.com/cohsh/mVMC/tree/7960fbbc8d96be14e32ae75fcc1fb004244e2c44).
At 4,096 mixed visits the largest individual half-chain shifts for
energy were 3.14 and 3.03 SE respectively. The spin and charge
diagnostics met their targets. The unresolved energy check prevents
an equal-precision claim for either 4,096-visit run.

In group 0 we inspected prefixes in increments of 2,048 visits. The
first passing budgets on that grid were 16,384 and 2,048 visits.
Rerunning those budgets gave a median time ratio of **2.49×**.
The mixed solver used 40.09–40.21% of the control time in each pair.
These are exploratory results. The timing repetitions use the same
streams as the prefix search. They provide no new evidence of mixing.
In particular, the longer energy warning still stands.

| Quantity | Target SE | Control → mixed SE | Median integrated autocorrelation time in visits | Paired difference in SE |
|:---|---:|---:|---:|---:|
| Energy per site | 0.000055 | 0.0000220 → 0.0000418 | 2.75 → 1.49 | +0.85 |
| Double occupancy | 0.000100 | 0.0000841 → 0.0000888 | 28.70 → 3.95 | −0.96 |
| Squared longitudinal order | 0.000125 | 0.0001116 → 0.0001063 | 51.67 → 5.62 | +0.09 |

The reported SE is the larger of the two estimates. The last column
uses the SE across paired walker differences (mixed minus control).
For this state the slowest observable is the magnetic order. Its
effective sample count rose from about 21,465 to 25,117 despite the
smaller budget. The energy had a larger error at the mixed budget.

The two independent repeats at these budgets **did not confirm** the
exploratory result. The diagnostic flagged 6 and 2 half-chain shifts
respectively among 864 comparisons per pair of ensembles. Both arms
needed host preparation for two starting states in group 0 and three
in group 1. The control launched these walkers serially after the other
walkers finished. The mixed build launched the ensemble together.
The exploratory pair needed no host preparation. The larger differences
in raw time therefore include recovery costs. None of these runs
establishes a general twofold improvement at equal statistical precision.

A separate concurrency screen kept the total retained budgets at
2,359,296 and 294,912 for group 0 with seed 7500000. It varied the
number of walkers, so the warmup work and the length of each series
changed. Single untraced control runs took 17.10, 14.86 and 13.45 s
at 144, 192 and 256 walkers respectively. Mixed runs took 6.70, 7.04
and 6.99 s. The two larger ensembles had split warnings in both arms.
At 256 walkers the control split R-hat for magnetic order reached
1.0108, above the limit of 1.01. These observations do not rank the
layouts at matched precision. The 2.49× result applies only to the
exploratory comparison with 144 walkers.

## What runs on the device

The host reads input and draws a valid configuration for each chain. It
factorizes the first draws of all further chains in parallel. A chain
whose draw has no amplitude repeats the serial search. The first bin
uploads the pair amplitudes, operators, coefficients, occupations and
SFMT states. Fixed-state bins reuse the same allocation and the updated
device state. SR uploads the changed parameter tables at each step. Each
block owns one chain. The scalar host backend compiles the same
[chain loop](../src/mVMC/include/chain_step.h).

### Walker state

Without pairs of equal spins the Pfaffian reduces to the determinant of
the block $F$ of pair amplitudes $\varphi$ between the occupied up and
the occupied down sites. For $N_s$ sites each walker keeps an
$N_s \times N_s$ [tableau](../src/mVMC/include/chain_tableau.h) $T$ in
$8N_s^2$ bytes.

| Row | Occupied up site | Empty down site |
|---|---|---|
| Empty up site | $\varphi F^{-1}$ | $\varphi - \varphi F^{-1}\varphi$ |
| Occupied down site | $F^{-1}$ | $-F^{-1}\varphi$ |

Every amplitude ratio of a single hop is one entry, with the opposite
sign for a down electron. Neither a proposal nor a transfer term needs a
sum over the electrons. An accepted hop exchanges the site of row $p$
with the site of column $q$. With the pivot $v=T_{pq}$ the entries become

$$
T_{ij} - (T_{iq}+\delta_{ip})(T_{pj}-\delta_{qj})/v .
$$

The block collects up to 24 of these outer products before it adds them
to the tableau. They stay in shared memory, which holds fewer products on
a large lattice. Every reader includes the pending products in their
order, so the result depends neither on the number of lanes nor on the
time of the addition. Both backends round a product and its sum together
if the host processor has such an instruction.

After $N_s$ accepted hops, or after a hop with a small ratio, the walker
solves its tableau again. It starts from the pair amplitudes and exchanges
the down site of every pair with an occupied up site under partial
pivoting. The pivots give the signed Pfaffian. The rebuild must pass a
residual and a condition check of $F^{-1}$.

### Proposals and decisions

Each attempt of a mixed run takes four SFMT words, so the block decodes
all attempts in the current words at once. In the default sampler a hop
may draw several destinations before finding an empty site. The block
decodes possible starting positions with a private cursor per lane and
then follows the next unused word after each draw. This limits the
parallel work without capping destination retries.

Up to 64 lanes each decide one proposal against the same configuration.
Rejected moves preserve that configuration. The first acceptance or
unresolved ratio ends the group, and only the words through that proposal
advance the stream. A decision compares the draw with the squared product
of the projection factor and the ratio. Both backends evaluate this
product with the same operations, so even a tie has the same answer on
each of them and needs no recovery.

For a charge field $h_i = \sum_k V_{ik} q_k$ with zero diagonal, the
exponent of a hop from $a$ to $b$ contains $h_b - h_a - V_{ab}$. The
solver rounds each coupling to a multiple of $2^{-52}$ and keeps the
fields as 64-bit integers in this unit. An accepted hop subtracts $V_{ia}$
and adds $V_{ib}$ exactly. A field never drifts, whatever the number of
hops. The [input check](../src/mVMC/projection.c) keeps every sum far
inside the range of the integers.

### Measurements

At each retained visit the block accumulates all requested observables.
If no move has been accepted since the previous visit in this bin, the
walker can reuse the local energy. The first visit in each bin always
computes it afresh. Even a move followed by its reverse invalidates the
saved value.

The transfers of the Hamiltonian form 256 ordered partial sums, which a
fixed binary tree combines. The total does not depend on the number of
lanes. A product of two densities is zero or one. The block marks the
occupied orbitals of up to 64 visits in one word per orbital and counts
the common bits of each requested pair once per group of visits. These
integer sums are exact.

The CPU and GPU accumulate Green functions per chain and combine these
sums in chain order. The GPU returns one row of sums and a checkpoint of
the walker states. For $C$ walkers and $G$ output operators the Green
buffer occupies $8CG$ bytes, independent of the number of visits. The
tableaus stay on the device.

For the complete spin-conserving matrix in destination-site, spin,
source-site order, the solver checks every label before selecting the
packed traversal. On up to 1,024 sites the GPU evaluates the occupied
diagonals and the occupied-to-empty pairs of each spin. At half filling
on 144 sites this visits 10,512 of 41,472 slots per configuration.
The other entries contribute zero. All slots remain in the output.
Incomplete, reordered or duplicated lists use the general traversal.

In SR mode each block writes a column of logarithmic derivatives per
visit. Independent orbital slots can be filled in parallel. Rows linked
by shared orbital indices belong to one warp, which processes them
in electron order. Ties within one row use a single writer. Integer
Gutzwiller and charge Jastrow counts can be accumulated exactly in binary64
under the site bound.

In training mode both backends evaluate the hopping exponential with the
same range reduction and binary64 polynomial. Small library rounding
differences can otherwise feed back through subsequent parameter updates.

For $R=1+N_{\mathrm{para}}$ rows and $S$ retained configurations, dense
device reduction requires $8[RS+R(R+1)]$ bytes for columns and moments.
The second kernel forms one triangle of the overlap and mirrors it.
With `NStore=1` and $S>R$, returning the overlap saves $8R(S-R)$ bytes
per step compared with returning the columns. Ordered dense solves
keep the host product. Compact SR accumulates the mean, diagonal
and energy product from the same panels in visit order.

### Resident parameter-space SR

The [parameter-space path](../src/mVMC/stcopt_cg.c) with real walkers,
`NSRCG=2`, `MVMC_SR_SOLVER=direct`, no column rescaling and the ordered
CUDA build can retain all raw derivatives on the device. The host
selects active coordinates from the compact statistics. The device
centers and scales those rows and forms the upper triangle of the
parameter Gram matrix in ordered 128-sample panels. The positive
definite factorization and parameter update remain on the host.

A second product checks the solution against the original uncentered
columns, independently of the centered Gram matrix. The host applies
the original mean correction, diagonal shift and residual tests. Both
products borrow retired walker scratch. An unavailable workspace or a
failed check restores the original columns for the host path. If the
transfer fails, a full replay must reproduce the occupied labels, random
streams, counters, energy samples and unnormalized moments. An unresolved
replay stops the calculation.

Inspect `MVMC_CHAIN_SR` for subsequent transfers and `resident=1` on
successful steps. The benchmark adds these bytes to the batch totals.
The [training example](#optimize-a-square-hubbard-state) exercises this
path. Compare the number of resident steps with all measured SR steps.

### Unresolved values and host recovery

A small proposed amplitude triggers a direct signed determinant evaluation.
When one is needed during measurement, the block can reevaluate up to
eight affected labels per visit without changing the tableau or the order
of the Hamiltonian terms. `MVMC_CHAIN_DIRECT` counts these evaluations
together with candidate repairs on completed GPU batches.

A failed direct evaluation of a proposed hop has one further test on
blocks with a lane per pair of electrons. An up electron replaces row $j$
of $F$ by a new row $b$. Expansion along that row gives the ratio
$(b F^{-1})_j$. Let $X$ be the stored inverse, $R=I-FX$ and
$\rho=\|R\|_1$. When $\rho<1$, the Neumann series for $(I-R)^{-1}$ gives

$$
|(b F^{-1})_j| \le |(bX)_j| +
\max_k |(bX)_k|\,\rho/(1-\rho).
$$

A down electron replaces a column and uses the transposed factors. The
GPU encloses the dot products with directed rounding and uses an upper
bound on the squared projection factor. A rejection requires an upper
bound below half the original uniform draw. The solver records these
cases in `MVMC_CHAIN_BOUND`. The bound cannot authorize acceptance or
stand in for a measured matrix element. Other unresolved ratios still
require replay. For numerical failures, `MVMC_CHAIN_REPLAY` reports the
walker, accepted count and stage of failure.

The first multi-walker batch checks the starting tableaus together.
This keeps recovered walkers in the same GPU launch as the rest of the
ensemble. Later batches check for recovery at the usual bin boundary.
A walker whose initial block passes structural checks but fails its
numerical test can use a full skew factorization on the host, which
fills its tableau. The `host_starts` count and both transfers are
recorded.

A walker that meets an unresolved value during its walk stops alone. The
host repeats its bin from the saved labels and random stream. Both
backends use the same arithmetic, so the repeated walker takes the same
steps up to that value and evaluates it with the methods of the host. The
device then receives its measurements and final state and completes the
sums over all walkers. The `replayed` count gives the number of these
walkers. Their time belongs to the measured step. The solver checks each
chain before using any of the ensemble.

A failed device call or a start that the host cannot resolve triggers a
replay of the complete ensemble from the saved starting states. On the host,
unsafe ratios are reevaluated directly and an unresolved determinant can
use the full skew factorization. An unresolved host calculation fails
without discarding individual samples. Check the `backend` field in
each `MVMC_CHAINS` record for `cuda`, `cpu` or `fallback`.
The `h2d` and `d2h` fields give bytes for a completed GPU batch. Failed
attempts do not contribute to these counters. A fixed-state continuation
can report zero uploaded bytes after a successful GPU bin. A replay of
the complete ensemble invalidates the workspace. The next device attempt
uploads the new host checkpoint in full. `MVMC_CHAIN_TRACE=1`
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

## Optimize a square Hubbard state

Use `--size 12`, `14` or `16` and change the lattice dimensions in
the trial paths accordingly. The per-site criteria remain fixed.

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
For side $L$ the model declares $4L^2$ orbital amplitudes, one
Gutzwiller factor and $(L/2+1)^2-1$ charge Jastrow coefficients.
The supported sizes 12, 14 and 16 have 625, 848 and 1,105 parameters.
The 14 × 14 case only received a short trajectory check.
Fixing the longest displacement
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
By default each check uses 48 independent walkers, 256 initial warmup intervals and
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
arms with the same seeds and a larger per-bin budget in a new
directory. Options include `--samples 393216`, `786432` and `1572864`.
Set `--warmup` to discard a longer initial interval on every walker. A standalone pair has `training_journal: null`
and supplies no evidence for a measured speedup.

### Measured training runs

On 30 December 2026 the [tested source tree](https://github.com/cohsh/mVMC/tree/7d9125e250c08c81a14a98dc536ca00931366d12)
used speedup-toolkit 0.4.0, a single visible NVIDIA GH200 120GB GPU
(reporting 97,871 MiB) and one 72-core Arm Neoverse-V2 socket.
The build used GNU 11.4.1, OpenBLAS 0.3.21, CUDA compiler 13.0.48,
driver 615.71.09, binary64 arithmetic, CUDA architecture 90, `-O3`
and disabled contraction. MPI was disabled. Device and CPU labels were
checked separately from the saved metadata.

The CPU screen varied the solver, storage, OpenMP team and BLAS width.
The fastest full-length CPU trials in this search used the
parameter-space direct solve. Use `--ordered-sr parameter`, 144 walkers, 9,216 visits per
step and the commands above. Set `--training-seed`, change both paths,
and set `--observation-seed` to the number in the third column.
Each arm ran as one process. The observed OpenMP team occupied distinct
cores. The BLAS widths are requests.

| Side | OpenMP | BLAS | Frozen samples per bin | Parameters |
|---:|---:|---:|---:|---:|
| 12 | 48 | 24 | 196,608 | 625 |
| 16 | 60 | 12 | 393,216 (first check) | 1,105 |

Times are the median ± median absolute deviation of six alternating
whole-process runs, in seconds. The speedup divides the CPU median by
the GPU median. The next column counts pairs reaching twice the speed.
Energy and standard error are in units of $t$ per site from a separate
measurement of the final state.

| Lattice | Training seed | Observation seed | CPU (s) | GPU (s) | Speedup | ≥2× | Final $E/N$ | SE |
|:---|---:|---:|---:|---:|---:|---:|---:|---:|
| 12 × 12 | 123456789 | 5300000 | 7.852 ± 0.012 | 3.889 ± 0.095 | 2.019× | 4/6 | -0.849973 | 0.000043 |
| 12 × 12 | 123457789 | 5301000 | 7.805 ± 0.008 | 4.055 ± 0.037 | 1.925× | 2/6 | -0.850003 | 0.000057 |
| 12 × 12 | 123458789 | 5302000 | 7.787 ± 0.006 | 3.870 ± 0.077 | 2.012× | 3/6 | -0.850017 | 0.000045 |
| 16 × 16 | 123456789 | 5300000 | 25.535 ± 0.064 | 10.087 ± 0.200 | 2.531× | 6/6 | -0.849698 | 0.000032 |
| 16 × 16 | 123457789 | 5301000 | 25.638 ± 0.029 | 10.018 ± 0.563 | 2.559× | 6/6 | -0.849639 | 0.000033 |
| 16 × 16 | 123458789 | 5302000 | 25.790 ± 0.078 | 10.670 ± 0.183 | Inconclusive | — | — | — |

For each model and seed the benchmark verified 720 measured GPU
steps with resident derivatives and independent residual checks.
The host performed Cholesky factorization and the parameter update.
The largest reported residual was below $9.89 \times 10^{-13}$. Accepted-hop
counts, update histories, final checkpoints, local energies and selected
one-body and density correlations passed the fixed numerical criteria.
The maximum absolute difference across all optimization warmup traces
was below $4.64 \times 10^{-8}$ with the original combined absolute
and relative tolerance.
Both qualified 16 × 16 runs exceeded 2× in every timed pair. The
12 × 12 medians were near 2× with one seed below that threshold.
Some starting configurations needed a full skew factorization on
the host. No measured GPU step required a full CPU replay. The
median host RSS of the CPU control was 180 MiB at 12 × 12 and
198 MiB at 16 × 16. The GPU process used more host memory in both
cases.

#### GPU memory and transfer costs

A separate four-pair comparison used the first seed and the same
layout for the [previous GPU solver](https://github.com/cohsh/mVMC/tree/260340b6c5aefda6fb76854076eb17025661fa38)
and the current solver. Host peak RSS excludes device allocations.
Transfer counts sum the completed batches and SR steps over one
120-step optimization. Returning the smaller active matrix saves
device-to-host traffic. Sending the active map and residual vectors
increases traffic in the other direction.

| Lattice | Previous GPU (s) | Current GPU (s) | Host RSS (MiB) | GPU to host (GB) | Host to GPU (GB) |
|:---|---:|---:|---:|---:|---:|
| 12 × 12 | 5.480 | 3.876 | 392.5 → 374.5 | 5.603 → 0.438 | 0.122 → 0.125 |
| 16 × 16 | 14.442 | 9.915 | 428.5 → 382.1 | 9.859 → 1.221 | 0.383 → 0.387 |

#### Scope of the statistical checks

The first 16 × 16 pilot at 196,608 frozen samples per bin was
inconclusive because one final-state chain showed a large split-chain
shift. Both arms used 393,216 samples per bin in the larger-system
comparison. The third seed triggered a similar warning after 72 updates.
At 786,432 samples per bin the warning moved to the initial state.
These two checks remain inconclusive.
The [extended observation driver](https://github.com/cohsh/mVMC/blob/b2dea20c2b1029a0476ca11779d8a63ee2511bdf/benchmarks/hubbard_sr.py) permits a longer check on an
existing pair without rerunning optimization. For the third 16 × 16
seed we also used `--samples 1572864 --warmup 33025`. The warmup
covers the earlier window of 256 initial intervals, two bins of 16,384
visits per walker and one inter-bin interval. Two of the 48 final-state
walkers still triggered the split-chain warning. We retain the timings
but withhold the ratio and statistical conclusion for that seed.
The split warning concerned an individual walker. In the third training
group, the following checks used 48 walkers at each of three checkpoints.
The maximum split R-hat is over the three energy ensembles. Walker indices
start at zero. The second observation window overlaps the first.

| Visits per walker | Initial warmup | SR step and flagged walker | Late minus early in SE | Max split R-hat |
|---:|---:|:---|---:|---:|
| 16,384 | 256 | 72, walker 26 | +3.18 | 1.00119 |
| 32,768 | 256 | 0, walker 19 | −3.08 | 1.00060 |
| 65,536 | 33,025 | 120, walkers 22 and 39 | −3.23 and +3.62 | 1.00022 |

The CPU and GPU agreed on every walker acceptance count in these windows.
The maximum absolute difference in local energy was below $2.3\times10^{-13}$.
For each checkpoint, the signed shift averaged over walkers was within
1.43 SE of zero using the scatter of the 48 paired differences.
The warnings moved between walkers and changed sign. Screening 144
independent standard normal values at three SE would produce at least
one warning with probability about 0.32. This reference calculation
ignores uncertainty in the estimated SE and dependence between tests.
The data support a contribution from multiple screening. They cannot
exclude slow relaxation or clear a flagged run.

As a follow-up, split each 65,536-visit trajectory into four disjoint
windows of 16,384 visits. Walker 26 at update 72 had signed shifts
of −0.13, −1.10, −0.39 and +0.64 SE, following its original +3.18 SE.
Two of the 576 later walker-window checks exceeded three SE. They
involved other walkers. Across all 12 checkpoint-window combinations,
the largest absolute mean shift over 48 walkers was 2.15 SE. These
windows share trajectories and do not give independent replications.
The original and extended checks remain inconclusive.

For the separate paired trials with observation seeds 8100000 and
8200000, the joint reversal p-values ranged from 0.36 to 0.92 over
the four arms. This diagnostic addresses a coherent change of the
mean across walkers. An isolated split warning remains visible even
when there is no evidence of such a change.

Earlier trials with different exponential rounding also failed isolated
local-energy comparisons. Those attempts have no accepted speedup.

The plateau check concerns energy at the three prescribed checkpoints.
It does not bound variational bias, establish convergence of each
parameter or locate the first time a statistical target is reached.
The same seeds across sizes do not constitute six independent
replications. These comparisons use two backends of this fork.
[Previous measurements](https://github.com/cohsh/mVMC/blob/2671dd2fa839adf86c21f7a90b99fe57550ef77e/benchmarks/CHAINS.md#measured-training-runs)
remain available. The [upstream comparison](../BENCHMARKS.md)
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

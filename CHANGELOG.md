# Changelog

## Third stable update to the C solver (2026-12-29)

This unofficial fork retains the upstream mVMC 1.5.0 version number.
The [previous stable revision](https://github.com/cohsh/mVMC/commit/2874adf60fb6029391075698ef1c6e501333c302)
and the [tested solver](https://github.com/cohsh/mVMC/commit/908b5a83c37cefad90a7af37fc43c042d993aea1)
identify the two releases for reproducible comparisons.

### Changes affecting calculations

- SR-CG uses full-width matrix products by default. Automatic panel
  selection in development builds could change the CG stopping iteration
  and subsequent optimization trajectory. Leave `MVMC_CG_PANELS` unset for
  the stable behavior. Setting it to `1` enables a single-rank experiment
  that can still reproduce the discrepancy.
- Ordinary serial real SR reuses measurements of identical ordered
  configurations within an optimization step. Each visit retains its
  statistical weight. Set `MVMC_REUSE_MEASUREMENT=0` to recompute each visit.
- Accepted single-electron updates accumulate adjacent inverse rows in
  order. Full skew factorizations gather only the upper triangle. These
  changes share the real and complex update paths.

### Optional methods

- [Sample-space SR](benchmarks/README.md#stored-sr-columns) now handles
  complex states and independent MPI chains in eligible canonical runs
  with stored derivatives and `NSplitSize=1`. Complex samples contribute
  two real columns. The input still selects the default solver.
  `MVMC_SR_SOLVER=auto` enables cost-based selection and residual checks.
- [Fixed-state measurements](benchmarks/README.md#streaming-diagnostics)
  can reuse checked sampler inverses. The optional
  [Green-function products](benchmarks/README.md#all-site-spin-correlations)
  share contractions across many operators on real states.
- [CUDA pair inversion](benchmarks/README.md#cuda-measurement-diagnostics)
  remains experimental. It requires a CUDA build and explicit activation.
  The CPU release tests do not establish device performance.

### Verification and limits

- The serial build passed all 1,293 enabled CPU tests. The MPI build
  passed all 1,962 after isolating the runtime directories of concurrent
  tests. Each included six long statistical cases with eight seeds per
  case. All 61 observable checks per build passed the simultaneous bounds.
- The [fixed comparisons](BENCHMARKS.md) include 17 model workloads.
  The default 6×6 and 8×8 Hubbard SR-CG runs matched upstream in iteration
  counts, energies, parameter histories and sampling counters with both
  OpenBLAS and MKL. Fixed step counts do not establish convergence.
- Upstream initialization failed for the two partially singular projected
  dimers. No speedup is reported for those cases. MPI scaling remains
  unmeasured because the upstream launch could not be verified.

## Second stable update to the C solver (2026-12-28)

The fork retains the upstream mVMC 1.5.0 version number. The
[previous stable revision](https://github.com/cohsh/mVMC/commit/17be5b8b3abca1af9c85403f6a386725fd7bfe71)
remains available for comparisons.

### Solver changes

- Real stochastic reconfiguration (SR) packs derivative columns on demand
  and forms only the triangle used by the Cholesky solver. The default
  choice between direct SR and SR-CG still follows the input.
- Real fixed-spin transfer energies can accumulate only the changed
  correlation factors, in parameter order. This optimization applies to
  large parameter tables without doublon–holon factors.
- The [experimental options](benchmarks/README.md#isolate-an-experimental-algorithm)
  include spin quadrature compression, determinant reduction, repeated
  state reuse and streaming measurement. Each has separate eligibility
  checks. Repeated visits retain their full statistical weight.

### Trying sample-space SR

Set `MVMC_SR_SOLVER=auto-direct` to try the
[sample-space solver](benchmarks/README.md#stored-sr-columns) with
`NSRCG=0` and `NStore=1`. Eligible real, single-rank calculations require
a positive shift and at least twice as many active parameters as samples.
The solver checks the residual in the original equation. A rejected
step falls back to dense SR, so allow enough memory for that solve.

### Verification

The [analytic dimer and trajectory checks](benchmarks/SAMPLE_SR.md)
separate numerical agreement from optimization convergence. The
[fixed benchmarks](benchmarks/README.md) now support paired measurements,
restarts and reuse of matching upstream controls. The
[results](BENCHMARKS.md) show the latest direct comparisons, including
slowdowns. Fixed-step timings alone cannot establish time to a target
statistical precision.

## First stable update to the C solver

This fork retains the upstream mVMC 1.5.0 version number. Record the Git
revision and build settings when comparing results.

### Changes that can affect results

- A configuration can have a nonzero projected amplitude even when one
  component Pfaffian vanishes. The fixed-particle sampler now retains such
  configurations, evaluates transitions from singular components directly
  and uses Pfaffian cofactors for their stochastic reconfiguration (SR)
  derivatives. This applies to ordinary sampling and SR with antiparallel
  pairing at fixed spin projection, without BackFlow or Lanczos corrections.
  General orbitals and grand-canonical calculations use separate paths.
- Fixed-spin and general-orbital calculations without BackFlow now share
  the row updates for real and complex Pfaffians. This fixes a crash in
  the real general-orbital update with Intel oneAPI. In these paths,
  full inverse rebuilds rescale uniformly tiny complex matrices by powers
  of two and reject nonfinite inverses even when the factorization succeeds.
- Metropolis decisions use logarithms to avoid overflow. Ordinary
  measurements and SR stop on incomplete sample batches, including
  missing derivative contributions in SR-CG.
- Direct Green functions preserve the requested spin labels. With
  antiparallel pairing at fixed spin projection, two opposite spin flips
  can contribute even when each flip has zero expectation. The split-product
  estimator `TwoBodyGEx` still requires spin-conserving factors in this case.
  See the [Expert input rules](doc/en/source/expert.rst).

### Running existing calculations

- Start with a clean CMake build when switching revisions. The oneAPI
  Release configuration no longer targets the build host's instruction
  set. It uses precise floating-point arithmetic and preserves subnormals
  in C, C++ and Fortran.
- Check Expert input with `vmc.out --check -e namelist.def` before sampling.
  Append the initial parameter file to check a restart. The reader rejects
  complex coefficients in paths that require real values. The
  [input guide](skills/mvmc-input/SKILL.md) also covers Standard input.
- Stabilized Lanczos estimators use absolute Pfaffians with either setting
  of `PFAFFIAN_BLOCKED`, including runs with an independent operator or
  grand-canonical sampling. When [selective repair](doc/en/source/algorithm.rst)
  is active, the first-step sampler updates the inverse immediately.
- Real SR now assembles its system from real moments. In canonical runs
  without BackFlow or Lanczos corrections, MPI ranks store only their
  assigned samples. SR-CG still requires `NSplitSize=1`.
- Both direct SR and SR-CG skip the solve when all parameters are fixed
  or removed by the diagonal cut. The SR history records a zero update
  and index `-1`. SR-CG uses checked sizes for its workspace and sample
  offsets, including arrays with more than `INT_MAX` entries.
- The [energy output](doc/en/source/output.rst) retains six columns. At
  exactly zero mean energy, column four reports `nan` for the undefined
  relative variance. The analysis CLI represents that field as JSON `null`
  and keeps the bin.
- Hybrid MPI and OpenMP runs with multiple threads require
  `MPI_THREAD_FUNNELED` or higher. CMake now selects the complex dot
  product calling convention for the GNU Fortran interface to MKL.

### Validation and analysis

The [research tools](skills/README.md) cover input checks, convergence,
sampling uncertainty, observables and performance at matched precision.
The [projected Hubbard dimer](skills/mvmc-validation/references/dimer.md)
compares equivalent wave functions with and without singular components.
It separates the exact trial-state expectation from the ground-state
energy and the uncertainty of the Monte Carlo estimate.

The [build guide](skills/mvmc-build/SKILL.md) shows how to compare serial
and MPI test inventories with `--mpi-against`. Set `MVMC_MPI_SINGLETON=1`
for regression drivers that need an explicit launcher for one-rank
reference calculations.

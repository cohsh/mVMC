# Changelog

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

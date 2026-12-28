# Key Changes from Upstream

This fork builds on [mVMC 1.5.0](https://github.com/issp-center-dev/mVMC/tree/fbe4d1daeb152874e498d52a53259f3c6c0b290c).
The upstream developers provided the variational Monte Carlo solver,
its wave functions, quantum-number projection, stochastic reconfiguration
(SR), BackFlow and Lanczos methods. The changes below describe work in
this fork of the C solver.

## Computation and memory

- **Real SR** builds the system from real moments. Avoiding complex copies
  reduces the [workspace](src/mVMC/setmemory.c) needed to assemble and
  solve large real systems.
- **Distributed sample storage** keeps only the configurations assigned
  to each measurement rank in canonical runs without BackFlow or Lanczos.
  The saving depends on the number of ranks sharing a chain.
- **Pfaffian updates** share one- and two-row kernels across fixed and
  explicit spins for real and complex matrices without BackFlow. Small
  projection slices avoid starting an OpenMP team for one worker.
  The shared implementation also fixes a crash with Intel oneAPI.

## Numerical reliability

- **Projected sampling** retains configurations with a nonzero projected
  amplitude even if one component vanishes. Direct transitions and
  cofactor derivatives cover ordinary sampling and SR for antiparallel
  pairs at fixed spin projection without BackFlow or Lanczos.
  The [two-site test](skills/mvmc-validation/references/dimer.md) compares
  equivalent representations of the same state.
- **Acceptance and inverse updates** use log-domain Metropolis decisions
  and check rebuilt inverses for nonfinite entries. Power-of-two scaling
  protects uniformly tiny complex skew matrices during factorization.
- **SR and observables** stop on incomplete ordinary measurement batches.
  SR-CG checks the sample offsets and both solvers handle an empty active
  parameter set. Direct Green functions preserve spin labels, including
  allowed products of opposite spin flips in the fixed-spin sector.
- **Stabilized Lanczos** uses absolute Pfaffians with either block-update
  build setting. The first-step sampler switches to immediate updates
  when selective repair needs a current inverse.

## Research workflows

- **Input checks** validate Expert definitions and restarts before
  sampling. The [input workflow](skills/mvmc-input/SKILL.md) also checks
  the definitions produced by Standard mode.
- **Analysis and regression tools** diagnose SR histories, sampling and
  uncertainty, extract correlations and compare matched measurements.
  The [workflow index](skills/README.md) links the command-line tools.
  The [build checks](skills/mvmc-build/SKILL.md) compare serial and MPI
  test inventories to identify tests missed by a serial build.

See the [changelog](CHANGELOG.md) for compatibility notes and the
[upstream project](https://github.com/issp-center-dev/mVMC) for the
original methods, authors and releases.

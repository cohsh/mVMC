---
name: mvmc-validation
description: Validate mVMC results against exact trial states, diagnose numerical discrepancies and separate variational bias from sampling error. Use for selecting regression tests, auditing CTest growth and runtime, checking MPI parity and assessing release coverage.
---

# Validate an mVMC calculation

## Choose regression coverage

Follow the [regression guide](references/regression.md) for focused edits,
pre-commit physics checks, routine coverage and serial plus MPI release runs.
Start with a plan. Compare enabled sets and elapsed time before attributing
a slowdown to new tests.

```sh
python3 skills/mvmc-build/scripts/check_build.py build --tier edit --area sr
```

For [batched Hubbard training](../../benchmarks/CHAINS.md#independent-energy-check),
check the first scored pair with `bench.py chain-checkpoints`. Verify
the journal link and disjoint seed ranges. A late energy plateau tests
the declared observable and resolution only. Report unresolved mixing
and repeat training with independent seed ranges. For a longer frozen
check, preserve all walkers and the earlier report, then use a new
output directory with a specified `--warmup` and `--samples`. A split
warning on either arm leaves that comparison inconclusive.

For [mixed proposals](../../benchmarks/CHAINS.md#reversible-mixtures-of-local-and-global-hops),
run `InitialSample_Unit` for transition symmetry, then the projected
dimer suite with `--cuda` for the independent plaquette density check.
Check `SamplingDiagnostics_CLI` for constant, drifting and trapped
walkers. The negative-hopping plaquette checks all 16 configurations
against exact conditional expectations. Test the signed transfer pairs
before fitting any coefficients. For `chain-precision`, preserve the
ordered diagnostics, including every listed walker and test. A CPU replay
invalidates GPU timing. For independent validation blocks, follow
the [panel checks](../../benchmarks/SAMPLING.md#independent-precision-and-warmup-validation)
and retain the per-walker audit alongside the block summary.

## Identify the calculation

Read the effective Expert definitions, including initial parameter overrides.
For Standard input, use the same build of `vmcdry.out` to inspect what StdFace generated.
Check the model, particle and spin sectors, boundary signs, active transformations,
orbital type, update path and requested operators against [the Expert manual](../../doc/en/source/expert.rst).
Follow the dispatch in [vmcmain.c](../../src/mVMC/vmcmain.c) and the C files
included by [vmcmain.h](../../src/mVMC/include/vmcmain.h).

Record the source revision, dependency pins, build options, BLAS provider and
thread counts. Check which tests are enabled in each build.
Verify the actual process count from the solver or per-rank diagnostics.
A test name ending in `_mpi` alone cannot distinguish a single process,
several independent serial processes and an MPI group.
In ordinary sampling, ranks in one inner group share a chain. Projection
components are split during proposals and saved observations are split during
measurement. Keep the chain identity and time index when combining estimates.

## Locate a numerical discrepancy

- Freeze the same parameters and configuration. Compare signed amplitudes
  up to a common phase, then projected sums, the proposal ratio, the random
  draw, the acceptance decision and the state after commit or rollback.
- If a hop or pair move changes unrelated occupations, check the projection
  buffer length against `NProj` in [readdef.c](../../src/mVMC/readdef.c).
  Sites sharing a Gutzwiller index contribute to one parameter. Counting
  sites instead can overwrite adjacent sampler state in a test fixture.
  Run `Projection_Update_Unit` for in-place and separate buffers, then
  `GCSampler_Unit` for acceptance and rollback.
- Separate a singular projection component from a zero total amplitude.
  Use the [projected dimer](references/dimer.md#distinguish-a-singular-projection-term-from-a-node)
  to check transitions, Green functions and SR updates. Compare the
  full projected sum before rejecting a configuration. A zero component
  can have a nonzero derivative.
- For [charge inversion](../../benchmarks/README.md#charge-inversion-at-half-filling),
  run `InitialSample_Unit` for label reversibility, `ProjectedDimer_np1` for
  asymmetric weights and `SR_ReuseMeasurement` for buffered and streamed
  outputs. Compare traces only within the same sampling kernel.
- For [batched spin correlations](../../benchmarks/README.md#all-site-spin-correlations), run `Expert_Definition_Counts` and `Benchmark_Workflow`. Check the direct table, exchange sign, Néel and dimer limits, and the energy reconstructed from bonds in every bin.
- For Green functions, preserve the original ordered site and spin labels.
  Check repeated indices, transverse exchange and fermionic signs on a small
  Fock basis. Read the support condition for split products in
  [the algorithm manual](../../doc/en/source/algorithm.rst).
- For stochastic reconfiguration, compare the same sample columns, total
  weight, moments, active indices, diagonal shift, residual and parameter update.
  A successful solver status cannot establish that the samples were complete.

## Compare accuracy and cost

Use the [fixed benchmark protocol](../../benchmarks/README.md) when
accepting a performance change. Require a fresh standard comparison of
the exact development revision with the pinned upstream release before
publication. Check the latest attempt in each environment, including
failed trials. Report missing coverage explicitly. A stored control is
useful for daily checks but cannot establish a current direct result. Replay
the same inputs in smoke for regular and singular dimer representations.
Check the signed, same-sample residuals, then compare replica means to
the exact trial energy. An incomplete control or a different projection
grid makes a speed comparison invalid. Preserve the failed case.

Start with the [two-site Hubbard comparison](references/dimer.md) when
validating fixed-state energies, hopping signs or double occupancy.
Run the [example](scripts/hubbard_dimer.py) from the repository root with a
new output directory and a build containing `vmc.out`.

```sh
OMP_NUM_THREADS=1 python3 skills/mvmc-validation/scripts/hubbard_dimer.py \
    build dimer-example --samples 512 --seeds 11 23 47 83
```

For small systems use an enumerated expectation in the fixed trial state
to test the estimator. Compare the exact ground state separately to assess
variational quality. Remeasure the saved optimized parameters with independent
seeds. The spread over optimization steps includes changes in the state.

Report uncertainty per observable with autocorrelation and block-size checks.
Preserve numerator and denominator together for reweighted estimates. Use
[the output manual](../../doc/en/source/output.rst) for the Power-Lanczos
autocorrelation convention and available diagnostics. A constant trace
can indicate a frozen chain. Check sector visits and independent starts.

Measure setup, equilibration, optimization, frozen measurement and output
separately. Compare peak memory, actual proposals and wall time to the same
preselected uncertainty targets, including a slow correlation function.
Report inconclusive and failed runs alongside the successful ones.

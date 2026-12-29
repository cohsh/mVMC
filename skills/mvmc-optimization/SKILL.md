---
name: mvmc-optimization
description: Set up and diagnose stochastic reconfiguration in mVMC. Use for stalled optimization, noisy energy, singular SR systems, CG failures or deciding which parameters to remeasure.
---

# Optimize a variational state

Start with the generated `modpara.def`, the active parameter definitions,
initial values, seed, MPI grouping, solver log and output headers. For an
ordinary optimization use `NVMCCalMode=0`. Set the averaging window
`NSROptItrSmp` between 1 and `NSROptItrStep` inclusive.

## Choose a controlled comparison

- Use direct SR as a small-system control. Matrix-free CG still stores
  derivative samples even with `NStore=0`. It requires `NSplitSize=1`.
  Grand-canonical optimization in mVMC 1.5.0 requires direct SR.
- For stored canonical SR with one chain per rank, try
  `MVMC_SR_SOLVER=auto` with the original `NSRCG` value. To isolate
  direct SR use `auto-direct` with `NSRCG=0`, `NStore=1` and no
  reweighting. Reserve memory for a dense retry. For CG inputs, expect
  parameter space, sample space or CG depending on the active dimension,
  global column count and iteration budget.
- For a solver comparison use the same initial state, parameter ordering,
  stochastic stream, sample budget, projection, cutoff and diagonal shift.
  Compare the **first update** before trajectories diverge.
  For [stored columns](../../benchmarks/README.md#stored-sr-columns), record
  the active dimension, sample count, chosen solver, residual and fallback
  reason. Count two columns per complex configuration. Check
  [serial and distributed updates](../mvmc-validation/references/regression.md)
  before attributing a timing change to SR.
  Use `python3 benchmarks/bench.py trajectory BASE_DIR CANDIDATE_DIR` for
  matched direct SR trials. Inspect the first divergent row and sampling
  counters before interpreting energy differences at later steps.
- For a noisy or stationary-looking run, follow the
  [diagnostic table](references/diagnosis.md) before changing parameters.
  Preserve the last successful checkpoint separately from failed runs.

## Reproduce a one-step check

From the repository root, point `BUILD_DIR` at a completed test build.

```sh
python3 skills/mvmc-build/scripts/check_build.py "${BUILD_DIR:-build}" \
  HubbardChain_DiagCG NSRCG_NStore_Compare SR_StoredSolvers \
  SRCG_NoActiveParameter_DiagCut SR_DirectSolver_ExitStatus --run
```

The [six-site pair of inputs](../../test/python/data/HubbardChain_DiagCG)
compares direct SR and diagonally scaled CG on the same seed and 100
samples. The other tests exercise storage, an empty active set and
propagation of a failed solve. Check that all four tests actually ran.

## Decide what to publish

Read the [optimization driver](../../src/mVMC/vmcmain.c) and
[averaging routine](../../src/mVMC/avevar.c) together. The measured
energy precedes an update and the stored parameters follow it.
The spread across the final steps includes parameter drift. The energy of
the averaged parameters must be measured separately.

Freeze each candidate from a stable window. Use a fresh observation
directory, `NVMCCalMode=1`, the same physical definitions and independent
seeds. Compare energy and a sensitive correlation across multiple starts.
Report the averaging window, active dimension, solver failures and
uncertainty of the fresh measurements.

## Examine an existing trajectory

Run the [shared diagnostic CLI](../mvmc-sampling/scripts/diagnose.py) with
Python and NumPy from the repository root, substituting the actual outputs.

```sh
python3 skills/mvmc-sampling/scripts/diagnose.py sr output/zvo_SRinfo.dat \
  --energy output/zvo_out_001.dat --time-log output/zvo_time_001.dat --json
```

Add `--expected-steps` with the requested iteration count to detect an
incomplete history. Use `--max-update` with a bound appropriate to the
parameterization. The report locates the first affected step for each
anomaly and compares equal windows at the beginning and end. A changing
state precludes interpreting those windows as stationary Monte Carlo bins.

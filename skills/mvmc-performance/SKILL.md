---
name: mvmc-performance
description: Measure CPU mVMC costs, memory and parallel efficiency, and compare time to a target energy standard error for independently sampled fixed states.
---

# Profile mVMC with matched controls

Record the solver and submodule revisions, compiler flags, libraries, node type,
affinity, MPI ranks, OpenMP team size and BLAS threads. Freeze the Hamiltonian,
trial parameters, output list and projection grid. Keep input generation, SR
optimization and frozen-state measurements in separate directories.

## Measure a run

From the repository root, with an existing Expert calculation directory and
new output and log names, run

```sh
python3 skills/mvmc-performance/scripts/measure.py --cwd "$CASE" --log run.log \
  -- "$PWD/build/src/mVMC/vmc.out" -e namelist.def initial.def > cost.json
```

Record the exit status and retain the log. On Linux and macOS the helper uses
the local child's resource record. With an MPI launcher this can describe the
launcher alone. Use the scheduler or node instrumentation for aggregate job
memory. Summing individual peaks can overestimate a simultaneous peak.

## Decide what to change

- Compare full wall time with [timer definitions](../../src/mVMC/vmcclock.c).
  Nested timers overlap. Rank-zero timings may miss a straggler. Separate
  sampling rebuilds from the per-observation reconstruction.
- Changing rank count with fixed `NSplitSize` can change the number of chains.
  Record total proposals, warmup and samples. For strong scaling keep the
  global workload fixed. Check actual MPI execution before using the ratio.
- Compare direct and CG memory with the active parameter count and the
  retained derivative columns. Record solver residuals and failed steps.
  A smaller final SR matrix need not reduce the cost of forming moments.
- For sampling changes use [the comparison manifest](references/comparison.md).
  Confirm the projected cost independently at the requested precision, including
  a slow correlation observable. Retain runs whose mixing remains unresolved.

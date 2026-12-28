---
name: mvmc-performance
description: Run and replay paired mVMC benchmark suites, diagnose performance regressions, and distinguish fixed-work speed from time to a target statistical uncertainty.
---

# Profile mVMC with matched controls

Record the solver and submodule revisions, compiler flags, libraries, node type,
affinity, MPI ranks, OpenMP team size and BLAS threads. Freeze the Hamiltonian,
trial parameters, output list and projection grid. Keep input generation, SR
optimization and frozen-state measurements in separate directories.

## Measure a run

For a solver change start with the [versioned suites](../../benchmarks/README.md).
Use unmodified upstream mVMC 1.5.0 as the cumulative control. Resolve the
public `develop` tip independently and pin it before timing both builds.
Run a fresh direct pair for significant improvements, changed environments
and published results. Reuse a verified build when possible.
For [algorithm experiments](../../benchmarks/README.md#isolate-an-experimental-algorithm),
measure each candidate option separately and in combination. Check which
paths actually ran. Keep diagnostic timings separate from default results.

```sh
CANDIDATE_ID=$(git rev-parse refs/heads/develop)
python3 benchmarks/bench.py run standard --base control --candidate candidate \
  --candidate-id "$CANDIDATE_ID" --out paired-standard
python3 benchmarks/bench.py report paired-standard --candidate-id "$CANDIDATE_ID"
```

For daily checks [reuse a stored upstream measurement](../../benchmarks/README.md#reuse-a-stored-upstream-measurement)
and time only the candidate under matching conditions. Label these results
with the original date. Reserve stable and pre-change controls for diagnosing
individual changes. Never fill a missing upstream comparison with an older
candidate or a chain of speed ratios.

Read [the comparison tables](../../BENCHMARKS.md) one environment at a time.
Check both commit links, the device model, library versions and thread layout
before quoting a ratio. The same processor can appear with different builds.
Keep older devices visible with the measured revision and date. Exclude
hardware or compiler changes from estimates of solver speedup.

Inspect every decision and both sets of costs. An inconclusive SR result
still provides fixed-step timings. A slowdown across paired rounds requires
investigation even if another case improved. Follow up with the large and
scaling suites for memory or parallel changes. For release evidence, review
the [recording procedure](../../benchmarks/README.md#maintain-the-public-record)
and update the [highlights](../../HIGHLIGHTS.md) when warranted.

## Isolate a single command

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
Use the paired runner for comparisons. A standalone command lacks the
shared environment, workload and numerical checks.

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

---
name: mvmc-performance
description: Plan, build, run, resume and compare mVMC benchmarks. Use for matched upstream timings, solver option sweeps, memory or scaling regressions, target precision and benchmark tables or scatter plots.
---

# Profile mVMC with matched controls

Check the [toolkit declaration](../../benchmarks/speedup-toolkit.json)
and [upgrade procedure](../../benchmarks/README.md#benchmark-dependencies)
at startup and between studies. Use the shared schedule, cost policy and
descriptive statistics via the driver. Keep the original harness for
resumed work. Send reusable changes to the toolkit with a synthetic test.

Use [the experiment ranking](../../benchmarks/README.md#rank-the-next-experiment)
for a measured case. Keep the proposal and attempt IDs stable. Record
the original revision, measured work, new and replayed pairs and any
failures before choosing the next experiment. Reprofile an accepted
revision and confirm the selection directly against the original.

Record the solver and submodule revisions, compiler flags, libraries, node type,
affinity, MPI ranks, OpenMP team size and BLAS threads. Freeze the Hamiltonian,
trial parameters, output list and projection grid. Keep input generation, SR
optimization and frozen-state measurements in separate directories.

Use a CPU build for the fixed suites. Keep `MVMC_CUDA` off and leave
device and experimental SR switches unset in the parent process. A device experiment needs separate evidence for device
assignment, actual offload, fallback counts, transfers and device memory.
After the [device checks](../mvmc-build/SKILL.md#check-optional-cuda-measurements),
run [`cuda-batches`](../../benchmarks/README.md#cuda-measurement-diagnostics)
on trials with `MVMC_CUDA_BATCH=1`. A CPU fallback can preserve the
measurement but cannot demonstrate GPU throughput.

For [independent chains](../../benchmarks/CHAINS.md), run `cuda-chains`
with the same total samples for each count. Use `--sr` for direct SR.
Compare the CPU and GPU medians within each row, report warmup work,
check `device_steps` and retain inconclusive precision estimates.
Timer 3 includes the device measurement and SR moment kernels.

For [variational optimization](../../benchmarks/CHAINS.md#optimize-a-square-hubbard-state)
use `--optimize --ordered-sr parameter` and compare with `cuda` and the
fastest measured host solve. Check the active method, residuals,
`host_starts`, `replayed`, `resident_steps`, transfers and solver wall times.
Parameter-space GPU products require `MVMC_CUDA_ORDERED=ON`.
Check the reported resident count against all measured updates. Reserve trace output for the warmup.
Validate with `chain-checkpoints` after timing. A training trajectory
cannot provide fixed-state autocorrelation or an energy standard error.

For a [tuned CPU comparison](../../benchmarks/CHAINS.md#compare-against-a-tuned-cpu-control),
declare `--energy-se` and the budgets first. Use `chain-pilot` with
competitive thread counts through the full host, then `cuda-chains`
and `chain-score`. Keep `--all-one-body` identical across the comparison.
Retain matched slow runs and each inconclusive checkpoint.
For a [fixed-state sampler comparison](../../benchmarks/CHAINS.md#joint-precision-at-fixed-budgets),
use `bench.py chain-precision` with a pinned GPU control. Choose visits,
thermalization and all three SE targets before the validation runs.
Report fixed-work timing separately from qualified budget ratios.
Preserve every inconclusive trial and exclude diagnostic replays from timing.
For [control variates](../../benchmarks/SAMPLING.md#conditional-hopping-controls),
use `--controls` on `chain-precision`. Report the total including the
fit of each timed run. Keep `production_time` separate and
inspect paired mean shifts for both raw and adjusted estimates.
For Metropolis changes, start with the two selected correlations.
Compare accepted hops per walker, rebuilds and ordered local energies
before reporting speed. Separate timings with and without trace output.
For accepted hops, measure the inverse and charge field work together
when they overlap. For local energy, separate an energy-only run from
selected and full correlation outputs. Use the same labels in each pair.
Report repeated visits and accepted moves alongside the sample count.
For full Green matrices, separate first-use CUDA setup from later bins,
check byte counters in both directions and compare every original label.
Include both a short and a sustained run. A drop in transfer volume alone
does not establish a wall-time improvement.

For [GPU hopping products](../../benchmarks/README.md#cuda-hopping-products),
start with `cuda-hops-bench --control native --phase both` and use the
ordered control for stage isolation. Add `--fixed` for measurements at
fixed parameters. Use `cuda-hops` to audit both stages in a trial
directory. For a GPU-to-GPU comparison, use `--previous-build` in place
of `--control`. Compare [inverse uploads, reuses and blocking copies](../../benchmarks/README.md#reading-the-transfer-counters)
per phase. Check the output history and wall time. A lower transfer
count alone cannot establish a speedup.

For [sample-space SR](../../benchmarks/README.md#cuda-sample-space-sr), use
`bench.py cuda-sr-gram` with explicit sample, OpenMP and BLAS counts.
Tune the CPU control first. Compare wall time with timer 51 and its
nested Gram time. Check `device_steps` and verify that every measured
and warmup pair used the requested solver before interpreting a ratio.

For [GPU SR-CG](../../benchmarks/README.md#independent-timings), use
`bench.py cuda-sr-bench --build build-cuda --size 8 --out pair-8`.
Check `device_steps` against `expected_steps` and inspect trajectory
differences before quoting any ratio. Report host RSS separately from
device buffers. Reserve `MVMC_CUDA_SR=1` for numerical diagnostics.
Never time its CPU replay as GPU performance. Use
[`cuda-sr-validate`](../../benchmarks/README.md#separating-arithmetic-drift-from-solver-error)
to isolate product order. Its fixed-order CPU reference is for validation.
Retain the original BLAS timings and withhold ratios on trajectory drift.

For pair inversion, compare three runs of the same device-capable executable on eligible input.
Use the default CPU path, then `MVMC_PAIR_DETERMINANT=1` alone and finally
`MVMC_CUDA_BATCH=1` alone. Check actual path selection and full observables.
If changing the projection grid makes a case eligible, repeat every control
on that grid and keep it in a separate series. Vary the sample count across
matched sets to expose setup costs. Report separate ratios against each CPU
control and assess uncertainty with independent chains before claiming a
gain at equal precision.

## Run the workflow

Use [bench.py](../../benchmarks/bench.py) from the repository root.
Start with the [one-command procedure](../../benchmarks/README.md#run-a-comparison-from-local-sources).
Resolve the public development revision independently. Keep private build
settings in a trusted argument file and raw outputs outside the checkout.

```sh
python3 benchmarks/bench.py focus --repo "$CANDIDATE" --since "$PREVIOUS"
python3 benchmarks/bench.py auto standard @settings.args \
  --base-source "$REFERENCE" --candidate-source "$CANDIDATE" \
  --candidate-id "$CANDIDATE_ID" --cache "$WORK/cache" --out "$WORK/run"
```

| Task | Action |
|---|---|
| Publish or verify a major change | Add `--fresh` to time unmodified upstream 1.5.0 and the current candidate together. Daily runs may reuse the last matching control. |
| Use existing artifacts | `pin` identifies archived sources. `run` compares prepared builds. `retain` attaches a verified control to an older direct run. `auto` supports `--base-build` and `--import-control`. |
| Recover interrupted work | Repeat the command with `--resume`. Investigate identity or numerical failures before attempting a new run. Preserve all failed evidence. |
| Isolate an effect | Preview [focused suites and combinations](../../benchmarks/README.md#select-workloads-and-compare-algorithms). Use `auto focus` or a fixed suite with `--sweep` and repeated `--candidate-option`. Verify activation in solver output. |
| Test a change across models | After `standard`, run [`models` in v2](../../benchmarks/README.md#model-coverage). Inspect the generated interaction counts, orbital mode and projection grid for each case. Report losses and mismatches alongside gains. The single seed supports fixed-work comparisons only. |
| Compare sample space against direct SR | Use [`--candidate-option sr-auto-direct`](../../benchmarks/README.md#stored-sr-columns) with the original direct inputs on `standard` and `large`. Use `bench.py solvers` to count accepted steps and dense retries. Compare full updates and acceptance histories before interpreting time and peak RSS. |
| Test CPU kernels | Use [`small-skew` or `cg-panels`](../../benchmarks/README.md#isolate-an-experimental-algorithm) on eligible cases. For both direct SR and CG, run `trajectory` on the paired trial directories. For CG, compare active dimensions, iterations and termination on every step. Check for a panel width in the log only when explicitly requested. The default must use full-width products. |
| Diagnose repeated SR rebuilds | Follow [streaming diagnostics](../../benchmarks/README.md#streaming-diagnostics). Compare `stream` and `no-reuse` separately and together. Request `reuse` for buffered visit counts. Run `visits` on trial directories and verify the sampling trajectory before interpreting timer 40 or peak memory. |
| Measure dense two-body observables | Run [spin-correlations](../../benchmarks/README.md#all-site-spin-correlations) with `green-products`. Compare timer 42 including table construction, full ensemble time, per-process peak RSS and measured precision. Use the standard and large cases for sparse observables. |
| Measure fixed-state storage | Compare `stream-fixed` and `checked-fixed` separately with the buffered control. Run `visits` for each bin series. Verify the full observable traces and counters. Check timer 40, wall time and peak RSS even when rebuild counts fall. |
| Check slow mixing | Use [run mixing](../../benchmarks/README.md#charge-inversion-at-half-filling) for the half-filled v2 state. Report per-observable uncertainty and measured cost. Keep the altered sampling trajectory out of fixed-work ratios. |
| Reanalyze | Use `report` on one campaign or `study` on several. Check costs, timers and target precision separately. The single-seed large run needs a separate [mixing check](../../benchmarks/README.md#fixed-state-mixing-check) for statistical claims. |
| Maintain the site | [Archive and render](../../benchmarks/README.md#maintain-the-public-record) with `archive` and `pages`. Check the ten fixed cases against the full report. Verify scatter points, omitted-case warnings and environment boundaries before publication. |

Label reused controls with their original dates. Reserve stable and
pre-change controls for diagnosis. Never fill a missing upstream
comparison with an older candidate or a chain of speed ratios.

For a new kernel, first compare with the previous revision using only the
new options. Report combinations with existing options separately. The
runner applies `--candidate-option` to one arm. To measure the incremental
effect on an already tuned run, keep every pre-existing option fixed in
both arms and verify matching inputs and sampling counters.

Use `report` to recompute a completed run from its journal. Reserve
`run --resume` for interrupted measurements. For an automated sweep,
`auto --resume` also rechecks the raw evidence of completed entries.

Read [the comparison tables](../../BENCHMARKS.md) one environment at a time.
Check both commit links, the device model, library versions and thread layout
before quoting a ratio. The same processor can appear with different builds.
Show only the latest upstream attempt per suite and environment for the
measured revision. Keep prior results in the archive. Check the option label
and default coverage separately. Use `pages --refresh` only for layout
changes. Exclude hardware or compiler changes from solver speedups.

For [fixed-work totals](../../benchmarks/README.md#interpret-the-report),
sum solver times by round before taking medians. Report the dominant case
and keep input generation separate.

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
python3 skills/mvmc-performance/scripts/measure.py --cwd "$CASE" --log "$CASE/run.log" \
  -- "$PWD/build/src/mVMC/vmc.out" -e namelist.def initial.def > "$CASE/cost.json"
```

Record the exit status and retain the log. On Linux and macOS the helper uses
the local child's resource record. With an MPI launcher this can describe the
launcher alone. Use the scheduler or node instrumentation for aggregate job
memory. Summing individual peaks can overestimate a simultaneous peak.
Use the paired runner for comparisons. A standalone command lacks the
shared environment, workload and numerical checks.

To investigate regression suite cost, use the
[CTest timing procedure](../mvmc-validation/references/regression.md#measure-the-cost-of-the-suite).
Keep test harness timings separate from solver benchmarks.

## Decide what to change

- Compare full wall time with [timer definitions](../../src/mVMC/vmcclock.c).
  Nested timers overlap. Rank-zero timings may miss a straggler. Separate
  sampling rebuilds from the per-observation reconstruction.
- Changing rank count with fixed `NSplitSize` can change the number of chains.
  Record total proposals, warmup and samples. For strong scaling keep the
  global workload fixed. Check actual MPI execution before using the ratio.
- For [automatic SR](../../benchmarks/README.md#stored-sr-columns),
  check the logged factor order against the active dimension and
  `samples × ranks × components`. Complex states double the column count,
  while the number of samples stays fixed. Use `bench.py solvers` on
  both trials. Compare actual CG iterations against the cap and report
  retries separately. Keep the strict trajectory check even when the
  residual is small.
- Compare direct and CG memory with the active parameter count and the
  retained derivative columns. Record solver residuals and failed steps.
  A smaller final SR matrix need not reduce the cost of forming moments.
- For sampling changes use [the comparison manifest](references/comparison.md).
  Confirm the projected cost independently at the requested precision, including
  a slow correlation observable. Retain runs whose mixing remains unresolved.

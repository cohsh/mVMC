# Choosing mVMC regression tests

Use the [build checker](../../mvmc-build/scripts/check_build.py) from the source
root with a freshly configured, built test tree. Run one CTest process per
build directory. A plan reads registrations and checks commands without
starting the solver. Add `--run` only inside an appropriate allocation.

| Stage | Request | Coverage |
|---|---|---|
| While editing | `--tier edit --area sr` | Targeted checks for the changed path. Add exact names for the reproducer. |
| Before committing | `--tier commit --area sr` | Same selection plus the version check, real and complex Hubbard chains and the projected dimer. |
| After substantial changes | `--tier routine` | Every enabled test in this build except tests labelled `long` or `cuda`. |
| Before merging to main | `--tier release` | Routine plus long CPU tests. Requires the finite-spin statistics cases. Complete the build matrix below. |

The default tier is `edit`. Repeat `--area` for coupled changes. Put exact
test names immediately after the build directory. With no matching area,
name the reproducer directly. Inspect `--help` and the plan for the current
mapping. Add coverage for affected real, complex, blocked, MPI or optional
paths even when a focused set passes.

```sh
check=skills/mvmc-build/scripts/check_build.py
python3 "$check" build --tier edit --area sr
python3 "$check" build NSRCG_NStore_Compare --tier commit --area sr --run
python3 "$check" build --tier edit --area pfaffian --area projection --run
```

For SR-CG storage changes, the explicit `NSRCG_NStore_Compare` case above
checks that changing `NStore` leaves both CG variants unchanged. Both
settings use stored derivatives for CG. Compare the same sample columns,
active map, residuals and final update.

For solver selection, run `SR_StoredSolvers` and, in an MPI build,
`SR_StoredSolvers_mpi`. Both compare real and complex updates with
streaming direct SR. Check both orientations of the Gram matrix and
the forced residual rejection. For direct retries compare all eight
diagnostic fields. A CG retry must start from the original zero vector.
Use `GCSize_Unit` for dimension, memory and work limits.

For projection compression add
`Spin_Compression` on a build without blocked updates.
For a change to projected amplitudes, inspect a singular component and a
true node separately with the [dimer reference](dimer.md). A changed
numerical kernel also needs an independent result or a matched trajectory.
Keep performance claims on the [fixed protocol](../../mvmc-performance/SKILL.md).

For batched Green functions, run `Expert_Definition_Counts` and its MPI
variant. The [four-electron fixture](../../../test/python/runtest_definition_counts.py)
compares every one- and two-body entry with batching on and off. In its
translation test, two of four components have zero Pfaffians on every
sample. A hop can restore a nonzero amplitude. Check the energy and
sampling counters as well as the Green tables.

When auditing path selection, use a separate coverage build. Isolate the
mixed case of `check_green_products` and start with fresh counters.
In [the kernel](../../../src/mVMC/include/fixed_green_products.h), expect
two product tables and two unavailable components per sample. Verify that
`fixedGreenPair` returns a batched value for at least one term. Agreement
alone can hide a run that used the direct path throughout.

## Measure the cost of the suite

Use the same configuration and dependencies across revisions. Preserve
the reports, raw CTest output and `Testing/Temporary/LastTest.log` privately
before the next invocation. Even listing tests can replace this log.
Compare the plans first.
For example, with `WORK` set to a fresh private directory and `JOBS` to a
positive number of allocated CTest slots, run

```sh
python3 "$check" build --tier routine --compare-build build-previous --json
python3 "$check" build --tier routine --compare-build build-previous \
  --run --jobs "$JOBS" --json > "$WORK/routine.json" 2> "$WORK/ctest.log"
```

- Compare `registered`, `inventory` and `count`. The inventory splits the build
  into disabled, enabled CUDA, remaining long and routine tests. Changes to
  registration (`added`, `removed`) and routine membership (`entered_routine`,
  `left_routine`) can differ. Investigate changes in MPI or backend detection.
  The comparison only reads the previous inventory. Run the previous build
  separately to compare elapsed time.
- Inspect `result.elapsed_seconds` for CTest wall time. The sum of individual
  passing durations overlaps under parallel execution. Use `slowest` (up to
  20 tests), `added_passed` and `added_test_seconds` to identify expensive
  cases. Look for repeated setup, excess output and scheduler contention
  before changing scientific coverage. Preserve independent oracles.
- Keep solver and numerical-library threads fixed. Some versions of `nproc`
  respect `OMP_NUM_THREADS=1`. On Linux compare `env -u OMP_NUM_THREADS nproc`
  with the allocation and CPU affinity. Choose slots that fit physical cores
  and peak memory. Pass them via `--jobs`. CTest schedules `PROCESSORS`,
  `RESOURCE_LOCK` and `RUN_SERIAL` within one invocation. Check actual MPI
  ranks and thread placement separately. Leave `MVMC_MPI_PROCS`,
  `MVMC_CUDA_BATCH` and `MVMC_CUDA_SR` unset in the parent process.

## Interpret the evidence

Require a zero exit and `status=passed` for the **selected** tests.
`planned` means no execution. A nonzero CTest exit gives `failed`.
Missing, unexpected or repeated success records, incomplete log coverage
and PMIx errors give `incomplete` on a zero exit. Check `unconfirmed` for
skipped tests or unfamiliar CTest output. Inspect `log_complete` and
`pmix_errors` even if CTest reports all tests passed. A launcher error
can be hidden in a passing test, especially one expecting failure. Verify
the expected solver diagnostic and actual communicator size. Check the MPI
runtime and private temporary storage, then rerun the affected selection.
Inspect stderr for selection errors, which can stop before JSON is
written. Preserve the failing case and rerun by name after diagnosis.

## Complete release coverage

Use matched serial and MPI builds of the same revision with the refinement
backend enabled. Check the [refinement inventory](../../mvmc-build/SKILL.md#diagnose-the-first-failure)
and preview the MPI difference before running both full selections.
Here `--refinement off` expects a serial build and `on` expects MPI.
Both require refinement. A release plan alone checks the presence of
long statistics but does not audit every optional backend.

```sh
python3 "$check" build-serial --tier release --refinement off
python3 "$check" build-mpi --mpi-against build-serial --refinement on --json
python3 "$check" build-serial --tier release --run --jobs "$JOBS"
python3 "$check" build-mpi --tier release --run --jobs "$JOBS"
```

The MPI difference is useful for a focused run with `--run`. A complete
MPI release run already includes those enabled cases. Verify the launch
and rank counts, including empty projection slices. Report disabled or
missing variants and any untested dependency configuration explicitly.
For CUDA changes, run the [fallback and device checks](../../mvmc-build/SKILL.md#check-optional-cuda-measurements)
separately. A CPU release result provides no evidence of offload.
For [SR-CG timings](../../../benchmarks/README.md#independent-timings), verify
the solver path and the numerical trajectory separately. Check the first
differing update, CG iteration count and sampling counters. A small true
residual alone cannot certify the next step of an optimization.

Use [the SR-CG comparison](../../../benchmarks/README.md#separating-arithmetic-drift-from-solver-error)
to test the independent updates. Inspect the first product and normalized
state after step one. Check the ordered profile against the sample-space
solution as well as the ordered CPU solver. Report cross-order disagreements
and nonconvergence, even when the ordered results are identical.

For [GPU sample-space SR](../../../benchmarks/README.md#cuda-sample-space-sr),
compare two CPU trajectories at the chosen thread layout first. Check
the ordered real transfer sum, the compensated correction, the true
residual and the fallback with hidden devices. A successful CPU retry
must invalidate the offload comparison.

For [hopping products](../../../benchmarks/README.md#cuda-hopping-products),
test both a regular and a partially singular projected dimer. Check the
accepted single-hop count separately from the number of measured states.
Compare the original CPU path and the ordered CPU reference with the
device. Check that regular chains both load and reuse the inverse.
The [CUDA unit test](../../../test/cuda_sr_unit.c) changes the host
matrix at the same address and crosses a thread-block boundary. The
[projected dimer](../../../test/python/runtest_projected_dimer.py)
injects a bad product after the first successful device call. Check
the output records after host recovery as well as the hidden-device
and unsupported-update paths before using a larger input.

For [independent walkers](../../../benchmarks/CHAINS.md), compare one
chain with the native solver and multiple chains with separate seeds.
Check the combined dimer observables, singular-move replay and direct
SR update. A fallback must invalidate a GPU timing comparison. Inspect
per-chain energy traces even when the combined means agree.

For the walker prefix, check stream positions across refills, rejections
and the last proposal of each interval. Test a tiny nonzero orbital and
an exact node separately. The former exercises direct evaluation on the
device and the latter requires a replay of that walker on the host. In a [full one-body trial](../../../benchmarks/CHAINS.md#compare-against-a-tuned-cpu-control)
check every operator and repeat with the selected channels alone.

For accepted updates, keep both inverse orientations and compare the
rebuild count. For local energy, check the first visit after each bin
boundary and visits with no accepted hop. The CUDA dimer check splits
each bond into repeated terms and tests diagonal shifts, a partial warp,
the transfer packing limit and the longer-list path. Compare ordered
energies and the original Green function indices after compaction.

For complete one-body output, check the spin-resolved diagonal sums and
retain the reversed and duplicate-label controls. Verify the four-bin
recovery case across device execution, host replay, full upload and reuse.
Stored results and paired statistics must agree after a toolkit update.
Reject a changed declaration before resuming a sweep or scoring a pilot.

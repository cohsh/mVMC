# Reproducible mVMC performance comparisons

Measure cumulative performance against **unmodified upstream mVMC 1.5.0**
and the current `develop` revision. Use the [fixed release ID](v1/protocol.json)
for every suite. Repeat the direct comparison after each significant optimization,
when the environment changes and before publishing performance results.
Stable and pre-change controls help explain regressions. Never multiply their ratios
to infer cumulative speedup.

Use the same harness checkout for both builds. Start with **standard** on
an otherwise idle compute node. Keep private run directories outside the
source tree. A comparison needs the Python dependencies below, Git, CMake,
the [solver dependencies](../skills/mvmc-build/SKILL.md) and a system
supporting process resource accounting with `wait4`.

## Benchmark dependencies

Use Python 3.9 or later for comparisons and full regression tests. In the
environment used by CTest, run `python3 benchmarks/install_tools.py`
from the repository root before starting work. For an offline run, provision
NumPy and the same reviewed toolkit revision in advance. The solver build
has no toolkit dependency.

The benchmark checks the [pinned release](speedup-toolkit.json) locally
and records its identity in the measurement plan. Finish active campaigns
with their original harness and environment. The installer reads
the same declaration. Run the five benchmark checks before switching.

With CMake 3.7 or later, CTest can provision a missing toolkit in a
build-local directory when a benchmark test is selected. This optional
fixture downloads the pinned archive and needs pip. NumPy must already
be available. `MVMC_FETCH_BENCHMARK_TOOLS` defaults to the value of
`GIT_SUBMODULE_UPDATE`. For an offline build use
`-DMVMC_FETCH_BENCHMARK_TOOLS=OFF` and a preconfigured Python environment.
An incompatible installed release fails validation. The fixture does
not overwrite it.

~~~sh
ctest --test-dir build -R '^Benchmark_' --output-on-failure
~~~

The toolkit owns alternating order, paired and historical cost decisions,
status priority and descriptive statistics. mVMC checks the numerical
outputs, accepted moves, sampling uncertainty, placement and device use.
Replay of older records without a toolkit identity remains possible.
Resume with the original checkout and dependencies. A pilot and its
timed sweep must share the same toolkit identity, including when both
predate the declaration.

Use the [shared feedback and update procedure](https://github.com/cohsh/speedup-toolkit/blob/main/docs/dependency.md#return-a-shared-improvement)
at startup and between studies. Report reusable fixes with a public synthetic
test. Verify the latest stable release before starting new work. Keep ongoing
measurements on the exact version recorded when they started.

## Run a comparison from local sources

Use clean checkouts with the recorded submodules available locally. Set
`REFERENCE` to the unmodified release and `CANDIDATE` to the fork. Verify
the public development tip independently. In the following Linux CPU example
the allocation provides GCC and OpenBLAS. Choose a private writable workspace
outside the checkout for `WORK`.

~~~sh
CANDIDATE_ID=$(git -C "$CANDIDATE" rev-parse refs/heads/develop)
REFERENCE_ID=$(git -C "$REFERENCE" rev-parse HEAD)
python3 benchmarks/bench.py auto standard \
  --base-source "$REFERENCE" --candidate-source "$CANDIDATE" \
  --candidate-id "$CANDIDATE_ID" --cache "$WORK/cache" \
  --cmake-arg=-DCONFIG=gcc --cmake-arg=-DBLA_VENDOR=OpenBLAS \
  --cmake-arg=-DCMAKE_DISABLE_FIND_PACKAGE_MPI=ON \
  --fresh --out "$WORK/release"
~~~

`auto` checks both revisions and dependencies, prepares out-of-tree
Release builds with testing enabled and submodule updates disabled, times
the runs, verifies the numerical outputs and writes `study.md` and
`study.json`. The directory `release/standard-default` contains the paired
report and evidence. Use that child as `paired-standard` in the examples
below. Change the suite to `smoke`, `large`, `models` or `scaling` as needed. For
scaling, remove the MPI exclusion, provide a working MPI toolchain and
follow the [launcher instructions](#what-each-suite-measures).

- Keep a persistent owner-only cache and choose a new output directory
  each time. Daily runs omit `--fresh`. They look up the matching retained
  upstream trial and time only the candidate when possible. Keep both the
  cache and original directories. `--fresh` retimes both arms while reusing
  verified builds. Use it for publication and after environmental changes.
- To adopt an existing trusted control, supply `--base-build control` and
  the same CMake settings. To seed the cache for one suite, also pass
  `--import-control paired-standard` once. A missing or inconsistent
  requested control stops the run. Inspect compiler, library, dependency
  and binary changes before replacing it.
- Use `--jobs` for build parallelism. Each `--cmake-arg=-DNAME=VALUE`
  applies to both builds. GEMMT and blocked updates default to off.
  Keep site-specific settings outside the repository. A trusted private
  argument file can hold repeated settings, one argument per line, without
  shell quoting or expansion. Pass it as `@settings.args`. Keep revisions,
  workload choices and result directories explicit.
- Upon interruption, repeat the **same command** with `--resume`. The
  journal verifies the original plan, tools, builds, placement, input files
  and output digests before appending. It replays numerical checks to restore
  cross-round comparisons. A complete pair is never timed again. Both arms
  of an unfinished direct pair restart together and the partial files
  are preserved. A changed condition, partial journal line or failed
  measurement needs investigation. Keep the original evidence intact.

## Select workloads and compare algorithms

~~~sh
python3 benchmarks/bench.py focus --repo "$CANDIDATE" --since "$PREVIOUS" \
  --sweep --candidate-option spin --candidate-option reuse
python3 benchmarks/bench.py auto focus @settings.args \
  --base-source "$REFERENCE" --candidate-source "$CANDIDATE" \
  --candidate-id "$CANDIDATE_ID" --cache "$WORK/cache" --since "$PREVIOUS" \
  --sweep --candidate-option spin --candidate-option reuse --out "$WORK/sweep"
python3 benchmarks/bench.py study "$WORK"/sweep/standard-* --out "$WORK/replay"
~~~

`focus` prints a JSON plan without running calculations. It compares
committed paths and parallel directives against the first parent or
`--since`. Set `--until` to preview a specific revision. For archives,
supply repository-relative paths with repeated `--changed` arguments.
The heuristic always includes standard. It adds smoke for special physics
paths, large for matrix, sampling and SR changes, and scaling for parallel
changes. In v2 it also selects `models` for changes to Standard examples,
the model definitions, input readers and Hamiltonian kernels. It selects
entire versioned suites. Review resource requirements
before `auto focus`. To constrain a sweep, specify one suite directly.

`--sweep` includes defaults, each individual option and every compatible
combination. For example, two independent switches and two mutually
exclusive SR alternatives generate 12 variants per suite. Without
`--sweep`, the selected options describe a single run. Check
[eligibility and fallback](#isolate-an-experimental-algorithm) in the
solver output before attributing speedup to a requested algorithm.

`study` reads completed campaign directories without launching a solver.
It reports each control comparison, then compares each variant with its
available strict subsets on the same build. Check the following fields.

| Evidence | Interpretation |
|---|---|
| `comparisons` | Fixed work, dispersion, peak RSS, numerical checks and run numbers. Unconfirmed placement makes cost comparisons provisional. |
| `profiles` | Zero-based row indices by sites, declared parameters, samples per bin or SR step, MPI ranks and OpenMP threads. Compare like models, stages, solvers and environments. |
| `precision` | Measured and projected costs and their separate ratios when both arms supply the same precision metric. Chain ESS totals and median autocorrelation times describe individual chains. |
| `regressions`, `bottleneck` | Repeatable budget overruns and the largest reported rank-zero phases. Nested timers overlap. |
| `speedup`, `efficiency` | Strong scaling within each executable, relative to its own serial layout, when the existing scaling checks permit it. |

These files are private working reports. Only the
[archive procedure](#maintain-the-public-record) creates public records.

## Rank the next experiment

Run `profile` after a measurement and again after accepting a change.
Choose a single case from a completed campaign, or supply the
`precision.json` from one chain comparison.

~~~sh
python3 benchmarks/bench.py profile paired-standard --case hubbard-6x6-direct
python3 benchmarks/bench.py profile paired/precision.json \
  --proposals proposals.json --ledger attempts.json
~~~

Both optional inputs are JSON arrays. An example proposal is
`{"id":"reuse","stage":"sampling","method":"reuse a table","stage_speedup":1.2}`.
Use a measured stage name from the first invocation. The factor is a
hypothesis. Keep each attempted ID in the ledger once, including rejected
changes and trials awaiting results. The toolkit ranks remaining proposals
by their estimated effect on elapsed time and returns `next_candidate`.
Proposals without usable stage timings appear under `unmeasured` and
cannot win. A null choice means no untried proposal has a measured stage.
Keep the diagnostic JSON to [rank saved profiles](https://github.com/cohsh/speedup-toolkit/blob/main/docs/profiling.md#reuse-saved-profiles)
again when the proposals change. Combine cases only for the same build
and environment.

The report uses aligned candidate times from scored rounds. Timers
overlap and are never added across stages. Timer 3 for batched walkers
includes observation kernels. The report lists zero and missing samples
under `excluded`. Concurrent replica timers represent work across processes
and cannot supply an elapsed fraction. A campaign profile checks the trial
journal through replay. A standalone precision summary is descriptive
and cannot certify the original artifacts. The source digest identifies
the evidence, and the original status and reasons stay visible.

Use the ranking to select one experiment. Keep the incumbent fixed
until the planned paired checks, memory limits and scientific criteria
pass. A timing estimate cannot resolve a precision warning or an
incomplete panel. Obtain a new profile from the accepted revision
before selecting another change.

## Use prepared builds

Use separate, clean CMake Release builds with the same toolchain and
numerical libraries. The candidate provides the common input checker,
`greenr2k` and `mvmc_series` for both sides. A historical control can
omit these tools. With builds in `control` and `candidate`, run

~~~sh
python3 benchmarks/bench.py run standard --reference upstream \
  --base control --candidate candidate --candidate-id "$CANDIDATE_ID" --out paired-standard
~~~

`run` also supports `--resume` for an interrupted measurement.
The [protocol](v1/protocol.json) pins the original
upstream and initial stable revisions. All revision arguments are full
40-character commit IDs.

| Reference | Select with | Interpretation |
|---|---|---|
| Released upstream mVMC 1.5.0 | `--reference upstream` | Cumulative change since the pinned release |
| Previous stable release | `--reference stable` | Use the stable pin or specify a later stable commit with `--base-id` |
| Before an implementation change | `--reference before --base-id SHA` | Isolate a change using its tested predecessor |

The default control is upstream. Always pass the full `--candidate-id SHA`
resolved independently of the result files. Verify the local development
branch against the public fork before choosing the candidate.
The harness checks Git objects for tracked build inputs, captures linked
libraries and hashes both binaries before and after the run. These checks
supplement clean builds. They cannot certify an arbitrary prebuilt executable.
To reproduce an old experiment, check out the harness version containing
its recipe and public record, and use the exact source and dependency pins.

The [first standard 2.0.0 comparison](../docs/data/2026-12-28-standard-4849868cee778aa4.json)
has a [matching harness snapshot](https://github.com/cohsh/mVMC/tree/53d39bd4a26df10ae7df867f0f39e89dc87ac3ba).
Use that snapshot for the Python commands. In separate solver checkouts,
select the record's `base.revision` and `candidate.revision` respectively.
For historical runs, set `CANDIDATE_ID` from the checked-out candidate
`HEAD` and pass `--version v2`. Compare the input identifiers and the
[environment](../docs/data/environments/env-92016029d9dda7ad48437d99.json)
before interpreting a timing difference.

For the [Xeon Gold comparison](../docs/data/2026-12-28-standard-8dca1e41d686e54d.json)
the candidate checkout also supplies the harness. Use GCC 8.5.0 with the
sequential LP64 Intel MKL interface for both builds. Set `BLA_VENDOR` to
`Intel10_64lp_seq` and link `mkl_intel_lp64`, `mkl_sequential` and `mkl_core`.
The exact runtime version was unavailable to the collector. The [environment
record](../docs/data/environments/env-b0380bb2457155cb747fab4f.json) therefore
reports it as unknown. Keep this series separate from the OpenBLAS measurements.

For archive builds, run the following once in each corresponding clean
source checkout with its submodules present, using the same harness.
Transfer only the exported pin and the required source files. Supply
`--base-pin` and `--candidate-pin` when running the comparison.

~~~sh
python3 benchmarks/bench.py pin "$REVISION" --repo "$CHECKOUT" > source-pin.json
~~~

## Reuse a stored upstream measurement

A complete direct upstream run retains the verified source inputs, source pin
and both executables in `upstream/` alongside the original trial outputs,
timings and `retained.json`. Keep that entire run directory on private storage.
The condition identifier binds the build and environment, workload, inputs
and observed placement. Keep one directory per measured configuration.
For an older complete direct run, attach the original build once with
`python3 benchmarks/bench.py retain paired-standard --base control`.
Add `--base-pin` for an archive build.

For routine work on the same machine, rebuild only the candidate. Refresh
`CANDIDATE_ID` from the development branch. Use a new output directory.

~~~sh
python3 benchmarks/bench.py run standard --reuse-upstream paired-standard \
  --candidate candidate --candidate-id "$CANDIDATE_ID" --out daily-standard
~~~

The daily run invokes only the candidate. It checks the stored artifacts,
reuses the original costs and compares the new numerical outputs with the
saved upstream outputs for the same round and seed. The report identifies
`stored-upstream-wait4`, the upstream measurement date and condition ID.
Different hardware, build settings, library fingerprints, timing tool,
input files or placement invalidate reuse. Unknown hardware details warrant
a fresh control if equivalence cannot be established independently.

Use daily ratios to identify changes worth investigating. System load can
drift between dates. For publication use `--base` to time both builds again
in alternating order (`paired-alternating-wait4`). Reuse an intact, verified
build under unchanged conditions. Rebuild after toolchain or library changes.
Keep earlier records when refreshing the control.

## Isolate an experimental algorithm

Run the default pair first. Add one `--candidate-option` at a time, then
combine the same requests in a fresh directory. For example, with the
stored control above, run

~~~sh
python3 benchmarks/bench.py run standard --reuse-upstream paired-standard \
  --candidate candidate --candidate-id "$CANDIDATE_ID" --out spin-only \
  --candidate-option spin
~~~

The harness rejects ambient settings for these switches. It records
the requests in the plan, candidate trials and report. Input generation
and the control run use the defaults. Fresh paired records with options have a separate schema and table.
They never count toward default coverage. Inspect solver diagnostics for
actual use and fallbacks before attributing a speedup.

| Option | Standalone setting | Applicability |
|---|---|---|
| `spin` | `MVMC_COMPRESS_SPIN=1` | Balanced fixed-spin antiparallel pairs with at least two retained angles. Excludes block updates, BackFlow, Lanczos and reweighting. |
| `small-skew` | `MVMC_SMALL_SKEW=1` | Real spin-major matrices of order 2 through 8 in direct SR or fixed-state measurements. Paired principal pivots compute the signed Pfaffian and inverse together. Unsafe pivots, conditioning, products or inverse residuals trigger the original factorization. Stored-column SR stays on the original path. |
| `cg-panels` | `MVMC_CG_PANELS=1` | Single-rank SR-CG. Apply each derivative panel and its transpose while the data are in cache. Inspect the width and active dimension in the solver log. The independent Gram residual still uses the full matrix. |
| `green-products` | `MVMC_GREEN_PRODUCTS=1` | [Batch two-row Green contractions](#all-site-spin-correlations) for ordinary real fixed states with many direct two-body terms. |
| `fixed-real` | `MVMC_FIXED_REAL=1` | Select real kernels for a complex checkpoint only when the parameters, transfer and interaction coefficients, projection weights and assembled orbitals are finite and exactly real. One rank, immediate updates and ordinary fixed spin only. Excludes N-body interactions. Check `fixed_real_selected` in the trial alongside the declared input precision. |
| `fixed-field` | `MVMC_FIXED_FIELD=1` | Reuse charge and spin Jastrow fields across one-body Hamiltonian transfers in ordinary measurements. Requires a large projection table without doublon–holon terms and a safe bound on log-ratio roundoff. |
| `pair` | `MVMC_PAIR_DETERMINANT=1` | Real canonical fixed-state measurements and conventional direct SR with exactly zero occupied same-spin blocks. Stored-column SR keeps full skew rebuilds because CG termination can amplify changes in roundoff. Singular, ill-conditioned or out-of-range results also use the full skew path. |
| `reuse` | `MVMC_REUSE_MEASUREMENT=1` | Report automatic reuse in ordinary serial real SR. Each visit still contributes one sample. |
| `no-reuse` | `MVMC_REUSE_MEASUREMENT=0` | Recompute every visit, including immediate returns. |
| `checked-fixed` | `MVMC_STREAM_FIXED=checked` | Check the updated sampler inverse and signed Pfaffian before borrowing them on a fixed-state visit. |
| `stream-fixed` | `MVMC_STREAM_FIXED=1` | Ordinary serial real fixed-state measurements with unblocked updates. Keep two configurations and reuse an exact inverse on immediate returns. |
| `stream` | `MVMC_STREAM_SR=1` | Ordinary serial real SR with unblocked updates. Measure each configuration immediately and borrow a fresh full factorization when available. |
| `sr-auto` | `MVMC_SR_SOLVER=auto` | Select from the eligible [stored-column solvers](#stored-sr-columns) for the requested direct or CG input. |
| `sr-sample`, `sr-direct`, `sr-cg` | `MVMC_SR_SOLVER=sample`, `direct`, `cg` | Choose a method within SR-CG (`NSRCG=1` or `2`). |
| `sr-auto-direct` | `MVMC_SR_SOLVER=auto-direct` | Try sample space for [direct SR](#stored-sr-columns) with `NSRCG=0` and `NStore=1`. Leaves SR-CG unchanged. |

SR-CG uses full-width products by default, including large real solves.
Only `MVMC_CG_PANELS=1` requests the single-rank panel experiment.
The product spans all local samples for multiple ranks, residual checks
and diagnostic matrices. A small residual alone cannot certify the same
CG stopping iteration. Keep BLAS single-threaded for serial comparisons.

Both paired pivots and BLAS panel boundaries can change roundoff. Check
sampling counters, all intermediate energies, parameter histories and CG
iteration counts on the intended machine. A shorter solve with a different
stopping point needs separate numerical review.

In the [8×8 Hubbard comparison with OpenBLAS 0.3.15](../docs/data/2026-12-29-large-9d94ee3fac4e3ffe.json),
the former automatic panel selection failed the upstream energy check at step three.
The iteration counts already differed at step one. The [preceding fork
revision](../docs/data/2026-12-29-large-27be02620bd8bd29.json) reproduced
the same discrepancy. For diagnosis, replay the same Expert inputs with
`MVMC_CG_PANELS=0` and run `bench.py trajectory` against the upstream output.
Both fork revisions matched upstream in that control. The original record
remains invalid. The fixed-state measurement uses no SR solve and passed
its separate checks of moments, density and Green functions.

The corrected default matched upstream in the
[OpenBLAS](../docs/data/2026-12-29-large-e095fddd2d3b6125.json) and
[MKL](../docs/data/2026-12-29-large-d32cedfb824a13ee.json) repeats.
All seven paired trajectories per environment, including warmup, agreed
on the CG iteration counts, energy records, parameters and sampling
counters. The three optimization steps test numerical reproducibility.
They do not establish convergence.

### Streaming diagnostics

Serial real SR automatically reuses the overlap, local energy and logarithmic
derivatives when the ordered particle indices, configuration, occupations and
projection counts match within one optimization step. With stored derivatives,
the search covers the preceding eight visits. Their unit weights allow use of
the existing columns without a second derivative buffer. Streaming or direct
accumulation without stored columns can reuse only the preceding visit.
The sampler still makes every proposal. Each visit enters the moments in order.

Use `--sweep --candidate-option stream --candidate-option no-reuse` to
separate the effects of immediate measurement and repeated visits. Request
`reuse` for counts in buffered runs. Earlier versions required that setting
to reuse even consecutive states.
The `MVMC_STREAM_SR` line partitions visits into reused contributions,
shared full factorizations and measurement rebuilds. A missing line means
the path was inactive. Check that the counts sum to `NVMCSample` at every
step. Run `python3 benchmarks/bench.py visits TRIAL_DIR ...` on private
directories containing `run.log` and `modpara.def`. The JSON array follows
argument order. Missing reports give `unreported` and exit 3. Malformed
counts or an incomplete series give exit 2. Counts alone establish no
speedup. Compare sampling counters and the full SR trajectory with the
buffered control. The dimer regression `SR_ReuseMeasurement` also checks
the parameter update independently.

The streaming path requires one rank, one OpenMP thread, fixed spin
populations and no BackFlow, RBM, Lanczos or reweighting. Only two
configurations are retained. Every stored derivative column remains
distinct. After a low-rank update the measurement rebuilds into a
separate buffer so the chain keeps its original rounding history.
That buffer can offset the storage savings for small sample counts
or many projections. Compare peak RSS as well as timer 40 and wall time.

For fixed-state measurements, pass `--candidate-option stream-fixed`.
Run `visits` on the candidate directory. Expect one `MVMC_STREAM_FIXED`
record per bin. Here `shared` counts full factorizations borrowed from
the sampler and `reused` counts consecutive visits with an identical
ordered configuration and a valid measurement inverse. Every visit
still evaluates the observables. Check the energy moments, Green
functions and acceptance counters against the buffered run. A changed
particle order precludes reuse even if all occupations match.

With `checked-fixed` the `MVMC_STREAM_CHECKED` record also counts
`checked` visits. Each occupied matrix $A$ and updated inverse $X$
must satisfy $\|AX-I\|_1 \le 10^{-12}$. When necessary, the measurement
corrects a private copy once with $X' = X-X(AX-I)$ and rechecks this
same bound. An independent value-only
factorization checks the signed Pfaffian to the same relative tolerance.
Ill-conditioned components, singularities and unresolved cancellation
in the projected sum retain the full rebuild. The checks use scratch
storage and leave the sampler unchanged. They still cost cubic work.
Measure their cost against `stream-fixed` for the same system and
compare all bins before interpreting rebuild counts.

### CUDA measurement diagnostics

Keep device trials separate from the fixed CPU suites. Follow the
[build and device checks](../skills/mvmc-build/SKILL.md#check-optional-cuda-measurements).
In a private directory, retain the Expert inputs, the initial wave function
and the combined solver output as `run.log`. After a successful run, use

```sh
python3 benchmarks/bench.py cuda-batches TRIAL_DIR ...
```

The JSON array follows the input order. Each bin or step must account
for all `NVMCSample` visits. Expect `NDataQtySmp` records for fixed
measurements and `NSROptItrStep` records for optimization. The fallback
count includes every visit without a device reconstruction, including
reused states. A missing report or zero GPU results
in any trial gives exit 3. A partial or inconsistent report gives exit 2.
Exit 0 confirms some GPU use in every trial. It says nothing about speed
or numerical agreement. A singular component can require a CPU rebuild
of the entire configuration.

Match the random stream and compare observables and proposal counts with
the CPU control. Include setup, transfers and cleanup in elapsed time.
Check the CPU determinant option separately to isolate the cost of the
device from the benefit of reducing the matrix dimension. Report host RSS
and device memory separately. Keep the projection rule fixed across arms.

The same batched LU path can rebuild matrices during conventional real
direct SR (`NSRCG=0`) without optimized translations. The occupied
same-spin blocks must vanish exactly. A single singular or unresolved
projection sends the entire configuration back to the full CPU path.
The existing restriction on determinant reduction in SR-CG remains
in force. Check update histories in addition to the offload counts.

### Independent chains on one GPU

Use the [chain sweep](CHAINS.md) for batched Metropolis sampling,
resident fixed-state measurements and direct SR moments. Compare equal
numbers of chains in each CPU/GPU pair. Check the warmup cost, accepted
moves and per-chain mixing before comparing different counts.

For [precision at fixed measurement budgets](SAMPLING.md), use
`chain-precision`. The optional `--controls` adjusts each walker with
control slopes fitted on the other walkers. Use `--validation-panel` separately for run-to-run
scatter and warmup checks. Run `chain-audit` on the saved panel to
inspect every ordered series without rerunning the GPU solver.

For a [120-step optimization](CHAINS.md#optimize-a-square-hubbard-state),
run `cuda-chains --optimize --ordered-sr parameter` on a square with
side 12, 14 or 16 and then `chain-checkpoints`. Time the solver before remeasuring
the frozen states. Compare against the best tested CPU solver as well
as the matched control.

### CUDA hopping products

Build with `-DMVMC_CUDA=ON -DMVMC_CUDA_HOPS=ON`, a CUDA compiler and a
single visible GPU. Use `-DPFAFFIAN_BLOCKED=OFF` for the paired trials.
Start with the [device tests](../skills/mvmc-build/SKILL.md#check-optional-cuda-measurements).
The experimental kernels target ordinary real, fixed-spin runs on one
rank. Both SR and fixed-parameter measurements use the same implementation.

| `MVMC_CUDA_HOPS` | Accepted single hops | Local energy transfers |
|---|---|---|
| Unset | Original CPU | Original CPU |
| `cpu` | Ordered CPU | Ordered CPU |
| `sample` | CUDA | Ordered CPU |
| `measure` | Ordered CPU | CUDA |
| `both` | CUDA | CUDA |

For a prepared Expert input, run the solver from the input directory.
Set the variable on the solver process only. Leave it unset when
running the benchmark driver.

~~~sh
MVMC_CUDA_HOPS=both vmc.out -e namelist.def initial.def >run.log 2>&1
~~~

The CPU generates proposals and random draws and decides acceptance.
For an accepted single-electron hop, the GPU computes the negative
product of the transposed inverse and the new occupied row. A block owns
one projection at a time. All columns finish reading the inverse before
the block snapshots the scaled pivot row. Warps then apply the correction
to disjoint rows or pairs of entries. The block keeps vectors of up to
256 elements in shared memory. Longer vectors use the global workspace.

The CPU needs its own current inverse for the next proposal. It checks
all products and Pfaffian pivots before committing any projection.
Both processors use the [same skew correction](../src/mVMC/include/single_row_correction.h).
The device state is speculative until those host checks succeed. On
failure the solver discards that state and retries on the host.

The first eligible accepted hop loads the inverse and occupied orbitals.
Subsequent single hops send the changed row and destination as kernel arguments.
Rejections preserve the device state. Rebuilding the chain, accepting a
two-row move or taking a host-only update invalidates it, even if the
address of the host matrix is unchanged. Delayed block updates and
selective repair keep their original host paths.

For each measured configuration, eligible hopping terms are grouped
across projections. The GPU contracts the corresponding inverse rows
with the Slater rows at the destinations. The CPU keeps sector checks,
correlation factors, cancellation repair, projection weights, term
accumulation and other observables. A zero Pfaffian component has no
inverse, so that configuration uses the existing CPU treatment.

The Slater table stays on the device for a chain or a measurement pass.
Measurements keep a separate workspace and upload the current inverse
for each eligible configuration. A pinned host buffer packs each upload
into one asynchronous copy. A blocking read returns the products for
the host checks. This still requires one result wait per device call.
Host staging, the device mirror and its scaled pivot cost memory.

Use the native CPU control for performance comparisons. The ordered
CPU path uses the same FP64 dot product as CUDA and helps isolate
arithmetic differences. Small products and frequent rebuilds can
still make GPU execution slower.

~~~sh
python3 benchmarks/bench.py cuda-hops-bench --build build-cuda --size 8 \
  --samples 128 --threads 8 --blas-threads 8 --control native --phase both --out hops-native
python3 benchmarks/bench.py cuda-hops-bench --build build-cuda --size 8 \
  --samples 128 --threads 8 --blas-threads 8 --control ordered --phase measure --out hops-measure
python3 benchmarks/bench.py cuda-hops-bench --fixed --build build-cuda --size 12 \
  --samples 512 --threads 8 --blas-threads 8 --out hops-fixed
python3 benchmarks/bench.py cuda-hops TRIAL_DIR
~~~

Use `--phase sample`, `measure` and `both` with `--control ordered`
to isolate stages. The default trial uses the same three-step Hubbard inputs
and numerical safeguards as [sample-space SR](#cuda-sample-space-sr).
Both arms keep the Gram matrix on the CPU.

With `--fixed`, the driver instead uses the v2 large fixed-state Hubbard
input, with four spin quadrature points, 64 warmup sweeps and two bins.
`--samples` applies to each bin. Compare the energy moments, selected
one-body Green function, density correlation and sampling counters in
both bins. Neither mode uses batched LU. One warmup pair precedes six
alternating pairs of fresh solver processes. The elapsed time includes
initialization, transfers and output. Numerical comparisons follow the
timed solver calls. These repetitions use one random stream and cannot
establish an improvement in time to a target statistical error.

For a direct comparison with an earlier GPU build, select the same
phase on both sides. Omit `--control` and supply `--previous-build`.

~~~sh
python3 benchmarks/bench.py cuda-hops-bench --fixed --size 12 --samples 512 \
  --threads 8 --blas-threads 8 --phase both --previous-build build-before \
  --build build-cuda --out hops-change
~~~

Use `--previous-pin` for an archived control. Both builds must support
the requested kernels and use matching dependencies, CUDA settings and
placement. The report records both revisions. A ratio above one means
the new GPU path finished sooner than the earlier GPU path. Run the
native CPU comparison separately. An older build can lack transfer
counters. Its missing fields are omitted, never filled with zero.

Use `--pin` for an archive build and `--resume` to verify an
existing run. Check the complete wall time, sampling timer 3 and
measurement timer 4. Times for nested stages overlap.

`cuda-hops` reads the combined solver log `run.log` from each trial.
It expects one record per stage per SR update or measurement bin.
A sampling call is an eligible accepted update. A measurement call is
one configuration with a nonempty transfer batch. `terms` counts hops
before expansion over projections. `skipped` includes work outside the
kernel and reused visits. `fallback` records host recovery after requested
GPU execution. Exit 0 of this standalone audit requires device work and
no fallback in both stages of every record. A single-stage experiment
therefore returns 3 here. The paired command checks the selected stage
and the SR trajectory or fixed-state observables before computing a
ratio. In `device.json`, `device_steps` counts updates or bins that
used every requested phase. See `arms.candidate.hops` for actual
calls, skipped work, term counts and device workspace bytes. The
workspace excludes the CUDA context and other allocations.

#### Reading the transfer counters

The counters describe successful explicit copy calls in the hopping loop.
They exclude one-time Slater setup, kernel arguments and driver traffic.

| Counter | Interpretation |
|---|---|
| `inverse_uploads`, `inverse_bytes` | Inverse payloads and bytes submitted to the device |
| `reuses` | Completed products using a resident sampling inverse |
| `h2d_calls`, `h2d_bytes` | Packed uploads including orbital indices and any transfer targets |
| `d2h_calls`, `d2h_bytes` | Completed product reads and their bytes |
| `blocking_copies` | Synchronous copy calls that completed in the loop |

For a successful run without retries, uploads plus reuses equal device
calls. Measurements have zero reuses. A rejected device result can
still contribute to the traffic counters. A blocking call count does
not measure stall duration or include implicit synchronization during
allocation or cleanup. Use full wall times to judge performance.

### CUDA sample-space SR

The optional single-rank path forms the upper triangle of
$B^T B$ with FP64 cuBLAS. Here $B$ contains the centered, diagonally
scaled derivatives used by [sample-space SR](#stored-sr-columns).
For complex states the two real blocks contribute to the column count.
The CPU and GPU paths share column preparation, the shift, Cholesky solve,
update and check against the original SR operator. Only the symmetric
rank update runs on the device.

Build with `-DMVMC_CUDA=ON`. Reserve one visible GPU and use a threaded
BLAS. Start with the [device tests](../skills/mvmc-build/SKILL.md#check-optional-cuda-measurements).
Choose the CPU thread layout in a separate pilot before scoring paired
runs. Check the BLAS provider's concurrency independently of OpenMP.
Retain slow cases and failed comparisons, including the small control.

~~~sh
python3 benchmarks/bench.py cuda-sr-gram --build build-cuda --size 12 \
  --samples 8192 --threads 16 --blas-threads 48 --out gram-8192
~~~

Use a fresh output directory. An archive build also needs `--pin`.
Add `--resume` to verify and continue the same experiment. The driver
derives a half-filled Hubbard input from the v2 large suite for side
lengths 8, 12 and 16. It fixes three optimization steps, one spin point,
32 warmup sweeps, interval one and the same initial parameters and
sampling seed in both arms. The following settings are useful for
checking the dependence on sample count.

| Side length | Samples per step | Purpose |
|---:|---:|---|
| 8 | 128 | Expose device startup cost |
| 12 | 4096 | Check the cost of transfers relative to multiplication |
| 12 | 8192 | Measure large Gram products with the same Hamiltonian |

Both arms request `MVMC_SR_SOLVER=sample` on the same `NSRCG=2` input.
The CPU control sets `MVMC_CUDA_GRAM=cpu`. The device arm uses
`MVMC_CUDA_GRAM=1`. The paired runs enable two numerical safeguards
on both processors.

- `MVMC_SR_FIXED_SUM=1` evaluates real hopping terms in parallel and
  sums them in input order for real fixed-spin SR with only diagonal
  terms and transfers. It uses one real number per transfer. Check that
  two CPU controls agree before attributing drift to the GPU.
- `MVMC_SR_GRAM_REFINE=1` applies one correction using the existing
  sample-space factor. For $u=h-By$, the reduced residual is
  $r=B^T u-y$. The solver retains product and summation errors in the
  two rectangular products, solves $(I+B^T B)z=r$ with the same factor
  and subtracts $Bz$ from $u$. The full residual check is unchanged.

Inspect `device.json` and the individual records in `trials.jsonl`.
A fallback can finish a valid calculation. The comparison requires
every step in both arms to use the requested backend, including warmup.
The driver checks the factor order, parameter and energy histories,
sampling counters and solver status. A device failure rebuilds the upper
triangle on the CPU. A failed solve or residual check follows the existing
retry policy. Either event withholds the ratio.

Each arm starts a separate process. One warmup pair precedes six
alternating measured pairs. `wall_ratio` divides median end-to-end CPU
time by median GPU time, including startup, transfers, sampling and
output. Timer 51 includes SR setup and solution. Its nested
`gram_seconds` includes device setup, copies and cleanup for the
offloaded product. Host peak RSS and device workspace are separate.
The device buffer holds $8m(n+m)$ bytes for $n$ active parameters and
$m$ columns, excluding CUDA context and library storage.

This measures fixed work within one revision. Compare other eligible
CPU solvers independently before claiming an advantage over the best
CPU implementation. Neither optimization convergence nor time to equal
statistical precision follows from three steps with a repeated seed.

### CUDA SR-CG verification

Use one MPI rank, one visible GPU and a CUDA build. Leave the solver
switches unset in the parent process. Both GPU modes use FP64. The default
products use cuBLAS. The CPU owns the iteration and stopping rule.

| Mode | Which update does the next step use? | Purpose |
|---|---|---|
| Unset | CPU | Control |
| `MVMC_CUDA_SR=benchmark` | GPU after the true residual passes | Measure an independent trajectory |
| `MVMC_CUDA_SR=1` | CPU after a full replay | Diagnose rounding differences |

#### Independent timings

Run the following command inside an allocation. Select the GPU before
starting the command. If more than one GPU is installed, expose one
numeric ordinal through `CUDA_VISIBLE_DEVICES`.

~~~sh
python3 benchmarks/bench.py cuda-sr-bench --build build-cuda --size 8 --out pair-8
~~~

Use `--pin` with the [source manifest](#run-a-comparison-from-local-sources)
for an archive build. Use a new directory for each experiment. Add
`--resume` to check an interrupted run and finish missing pairs, or to
revalidate a complete run against its saved inputs, logs and outputs.

- Sizes 6 and 8 use the v2 standard and large Hubbard SR-CG inputs.
  Size 12 extends the large case at half filling with 128 samples and
  the default iteration limit. `--diagonal` sets `NSRCG=2` in both arms.
  These variants are separate experiments.
- Each pair launches the same executable twice in fresh directories.
  The candidate alone requests GPU products. One warmup pair precedes
  six measured pairs in alternating order. Wall time includes process
  startup, sampling, CUDA initialization, copies, residuals and output.
  Input generation and comparison run outside the timer.
- `device.json` reports medians, median absolute deviations, host peak
  RSS and GPU completion counts. Inspect `plan.json` for the input and
  environment and `trials.jsonl` for each pair's iteration counts,
  residuals, transfers, first differing rows and sampling counters.
  Keep these local records private.
- The benchmark withholds the ratio if any step falls back, a proposal
  count changes or a trajectory fails the existing comparison, even in
  warmup. The ratio is median CPU time divided by median GPU time.
  Exit 3 means inconclusive, 2 invalid, 1 a timing regression
  and 0 within the timing budget. A budget pass does not imply a speedup.
  Three SR steps cannot establish convergence or time to equal statistical
  precision. This experiment cannot replace the upstream CPU comparison.

#### Separating arithmetic drift from solver error

Use a CUDA compiler and configure with `-DMVMC_CUDA=ON` and
`-DMVMC_CUDA_ORDERED=ON`. The latter builds the optional fixed-order
products. Keep the default full-width CPU BLAS path as a separate control.

~~~sh
python3 benchmarks/bench.py cuda-sr-validate --build build-cuda --size 8 --diagonal --out check-8
python3 benchmarks/bench.py cuda-sr-validate --build build-cuda --size 8 --diagonal --unit-tol --out strict-8
~~~

This is a numerical experiment. Use a fresh directory and inspect
`validation.json`. The solver runs independently on each processor.
Each arithmetic profile also runs a separate CPU replay to probe the first
search direction before the iterates diverge. The command reports no
timing ratio. It uses the same inputs as the paired timings and requires
a sample-space factorization as an independent linear solver.

- `profiles.blas` compares the host library with cuBLAS.
  `profiles.ordered` compares a CPU reference with a CUDA kernel using
  the same FP64 order. For the latter, every independent GPU update must
  finish, the replay must reproduce every update bit for bit and all four
  scientific output files must be byte-identical. Sampling counters and
  iteration counts are checked in both profiles.
- `sample_trajectories` compares the energies, intermediate states, final
  checkpoint and sampling counters with sample-space SR. Factorization
  has no CG iteration count. Only the first update starts from a guaranteed
  common state. Its normalized parameter error is reported separately.
  The factorization is a numerical reference for the shifted system.
  It cannot establish variational accuracy or equilibration.
  Each profile reports `matches` for CPU versus GPU and
  `sample_agreement` for both against the factorization.
- `cpu_order_change` and `ordered_gpu_against_blas_cpu` retain the
  BLAS control at the selected tolerance. The overall result
  remains inconclusive (exit 3) if any required comparison fails, even
  when fixed-order CPU and GPU runs agree. Exit 2 signals an invalid or
  failed experiment. Exit 0 requires every comparison to pass.

To repeat the independent fixed-order GPU run on a validated Jacobi
input, set `MVMC_SR_ORDERED=1 MVMC_SR_UNIT_TOL=1 MVMC_CUDA_SR=benchmark`
for the solver process. The corresponding CPU reference uses the first
two settings. Look for one ordered product plan and one scale per step
in both logs, and `result=device` on every GPU step. Check each new
problem with independent outputs before relying on this combination.

For a single-rank full-width solve, `MVMC_SR_ORDERED=1` selects the
shared [product order](../src/mVMC/include/sr_ordered.h). Each column
uses 128 partial sums with explicit fused multiply-adds and a fixed binary
tree. Rows visit columns in ascending order. The reference CPU cost is
specific to this arithmetic. Agreement on one system does not imply
bitwise agreement across different compiler flags, hardware or inputs.

Let $n$ be the active dimension and $t$ the value of `DSROptCGTol`. The original recurrence
tests its squared residual measure against $(nt)^2$. Jacobi CG uses the
preconditioned measure. With `--unit-tol` the driver sets
`MVMC_SR_UNIT_TOL=1` for the CG runs. This single-rank option solves
$Hu=sg$ where $s$ is the smallest power of two at least $n$, then returns
$x=u/s$. The recurrence bound in physical units becomes $(nt/s)^2$.
Scaling helps keep the small denominators of late iterations above the
existing breakdown guard. The solver checks the true residual against
$t$ after restoring physical units, including the preconditioned check
when applicable. The independent check always uses the original full-width
CPU operator. Neither the diagonal shift nor the iteration cap changes.
Plain CG may exhaust the cap. Record such a failure and test the Jacobi
variant separately. This option leaves the published CPU benchmarks intact.

#### Replay diagnostics

For a numerical investigation, prepare two copies of the same Expert
inputs including the initial parameters and run

~~~sh
(cd control && "$SOLVER" -e namelist.def initial.def >run.log 2>&1)
(cd trial && MVMC_CUDA_SR=1 "$SOLVER" -e namelist.def initial.def >run.log 2>&1)
python3 benchmarks/bench.py trajectory control trial
python3 benchmarks/bench.py cuda-sr trial
~~~

`trajectory` checks committed outputs. A fallback can pass this check.
The first six checkpoint entries contain two energy moment triplets.
Use `state_differences` to separate those from the variational parameters.
Row two of the pre-update series contains the state after the first update.
The first bit difference can be a signed zero. The first numeric difference
can lie within tolerance. Only a threshold violation changes the continuous
output comparison.
`cuda-sr` audits execution. It counts independent GPU updates in
`device_steps` and bitwise matches against CPU replay in `matched`.
Exit 0 requires every step to succeed in the same mode. Missing,
skipped, rejected or failed attempts give exit 3 and inconsistent
evidence gives exit 2. Never subtract replay time to estimate speedup.

For $n$ active directions and $m$ local samples, the GPU receives $nm$
doubles per real component once per solve. Complex derivatives have
two contiguous real blocks. For each product the GPU computes
$A(A^T x)$ for each block in order and returns their sum. The CPU
retains centering, the diagonal shift, preconditioning and the stopping
criterion. A device error, failed iteration or excessive residual
restarts the CPU solve from zero. Both modes use one full-width CPU
product to check the residual of a completed GPU solve. Only mode `1`
then repeats CG in the original workspace. A `trajectory` rejection
keeps the CPU update. Distributed products, active cache panels
and successful stored-column solves stay on the CPU.

`matrix_bytes` counts the uploaded columns. `workspace_bytes` also includes
two length-$n$ vectors and a length-$m$ intermediate. It excludes CUDA
context and library storage. `vector_bytes` counts completed products
only, with one input and one output vector per product. Transfers from
an interrupted product are excluded. `attempt_seconds` includes setup,
transfers, iteration, cleanup and any residual check. `setup_seconds`
is nested within it. `replay_seconds` records the CPU comparison after a
residual pass. Measure the entire executable separately to include all
fallbacks, sampling and startup costs. Keep these diagnostics separate
from the fixed CPU comparisons with upstream.

### Discrete spin projection

For $p$ up and $p$ down electrons, every Pfaffian matching contains
equally many pairs of each like-spin type. Each pair of such factors
contributes $1-x^2$ up to a constant, with $x=\cos\beta$. Each opposite-spin
factor is affine in $x$. The degree is at most $p$ for each translated
amplitude, its parameter derivatives and fixed-sector transitions.
The total-spin polynomial raises the bound to $p+S$.

The compressed rule uses $k=\lfloor(p+S)/2\rfloor+1$ nodes for the **original
discrete measure** including the sine Jacobian. Simply reducing
`NSPGaussLeg` changes that measure. The solver checks Legendre moments
through degree $2k-1$ and retains the original grid if checks fail, there
is no saving, or the split would have too few components. Check the
requested and effective orders. Near cancellation, small absolute errors
can change amplitude ratios or a Monte Carlo trajectory. Compare individual
amplitudes and the first update as well as complete runs.

### Stored SR columns

Use one independent chain per rank (`NSplitSize=1`) in the canonical
ensemble. Let $P$ count active real parameter directions and $L$ the
samples on each of $R$ ranks. The number of real columns is $M=cRL$,
where $c=1$ for real states and $c=2$ for complex states. For each
derivative $O_j$, the columns of $A$ are

$$
\sqrt{w_j / \sum_k w_k}\,
\left[\operatorname{Re} O_j - \langle\operatorname{Re} O\rangle_w,
      \operatorname{Im} O_j\right].
$$

Omit the imaginary column for real states. Only the real mean enters
[mVMC's covariance](../src/mVMC/stcopt.c). Centering both columns
would change the equation. Two columns from one configuration still
represent one Monte Carlo sample.

For a positive diagonal shift $D$, set $B=D^{-1/2}A$. The Woodbury
solve factors $I+B^T B$ of order $M$ in place of $I+BB^T$ of order $P$.
It costs $O(PM^2+M^3)$ and can lose accuracy by subtraction. The factor
uses $O(\min(P,M)^2)$ space. On one rank the solver borrows idle CG
vectors when $M^2 \leq 3P$ in sample space or $P^2 \leq 3P+M$ in
parameter space.

**Direct SR.** Keep the original Expert files, initial parameters and
seed. Run the control with the selector unset. For an isolated comparison
pass `--candidate-option sr-auto-direct` to the same benchmark command.
For a standalone run use

~~~sh
MVMC_SR_SOLVER=auto-direct vmc.out -e namelist.def initial.def
~~~

Both `auto-direct` and `auto` can select sample space for `NSRCG=0`,
`NStore=1` with ordinary positive-shift SR and no reweighting. The
direct parameter indices and eight-column `SRinfo` are preserved.
With $2M \le P$ the solver can form just the means and diagonal
before solving in sample space, avoiding both quadratic parameter
matrices. The stored and packed derivatives still require space
proportional to the sample count.

The solver checks $r=g-(AA^T+D)x$ using the original uncentered columns.
For $t=$ `DSROptCGTol` it requires $\|r\|_2 < Pt$ and
$\|D^{-1/2}r\|_2 \le \min(t,10^{-10})\|D^{-1/2}g\|_2$.
The reported residual is the unscaled norm. A small residual alone
cannot establish convergence of the stochastic optimization.

An uncertain variance cutoff, an insufficient active dimension, a
nonpositive shift on any active row or a rejected solve triggers the
conventional direct path. When necessary it rebuilds the full overlap
from the **same** columns and repeats parameter selection. Allow memory
for a dense retry. Count `SR solver: sample` lines and inspect each
`SR solver: direct` reason before assigning a speedup to sample space.
The unchanged default and any unsupported direct inputs retain the dense solve.

Use `python3 benchmarks/bench.py solvers TRIAL_DIR ...` on optimization
directories with the standard output prefix. The JSON summary counts
accepted methods and fallback reasons and reports the maximum unscaled
residual over accepted solves. The reader checks each reported order and
sample count against the input and active dimensions in `zvo_SRinfo.dat`.
Exit status 3 means that at least one trial lacks solver reports.

For a matched direct SR or SR-CG pair with text parameter output, run
`python3 benchmarks/bench.py trajectory BASE_DIR CANDIDATE_DIR`.
Use the benchmark layout with `initial.def`, the default output prefix
and data index 1. The comparison requires matching Expert inputs. It
checks energy moments, the full pre-update parameter history, `SRinfo`,
the final checkpoint and the printed sampling counters. CG iteration counts
must match exactly. Negative CG status invalidates the comparison. Each `first_row`
is one-based within its file. The checkpoint may average several updated
states. Exit codes 0, 1 and 2 indicate agreement within the protocol,
a difference and an invalid comparison, respectively. Inspect the first
difference before interpreting a later drift. Printed acceptance rates
are rounded and cannot prove identical configurations.

**SR-CG.** `sr-auto` tries the smaller dense system when
its order is at most half the larger dimension and below twice the CG
iteration limit. A further [work estimate](../src/mVMC/stcopt_cg_layout.h)
includes the triangular product, Cholesky solve, column scaling, Woodbury
products when applicable, and verification against the original equation.
It must fit within the work of the configured CG iteration budget. CG may
converge much earlier. Check the reported order and residual against the
measured time. The original matrix-free operator
checks the result. Unsupported cases, a failed factorization or an
excessive residual retain CG from its original starting point. Compare
the first update with streaming direct SR under the same shift and cutoff.
Use `large` to check whether the savings persist at higher parameter counts.

**MPI.** In sample space, each rank collects all columns for a block
of parameter rows. Summing the partial Gram matrices includes the
cross-chain terms. In parameter space the local products add directly,
without redistributing the columns. Only rank zero factors the sum and
broadcasts the solution. The original operator checks the residual on
all ranks before any update. A direct retry reduces the rebuilt overlap
from all chains while retaining the previously reduced energy moments.

Automatic selection requires $q^2 \le P c L$ for a distributed factor of
order $q$. Allow additional space for a padded exchange buffer when
$P$ is not a multiple of $R$ in sample space. For CG inputs the estimate
uses the largest row block and the full root factorization. The volume
of collective operations must also fit the CG budget, including column
exchange, factor reduction, solution broadcast and residual evaluation.
These comparisons count operations and doubles, without modelling
network latency. Inspect `samples`, `ranks` and `components` in accepted
solver reports. An omitted rank or component count means one.

Use `bench.py solvers` on both trials. The `cg` field totals actual
iterations from nonnegative CG rows and counts negative status rows
separately. Accepted Gram steps do not contribute CG iterations.
An unreported method assumes an ordinary CG run for a nine-column
history, so retain the complete log. A short measured CG solve can
beat the estimate based on its iteration cap.

## Versioned initial states

The default [v2 protocol](v2/protocol.json) inherits the [v1 settings](v1/protocol.json)
and suite definitions. For full site-by-site Hubbard pairing matrices it
uses a separate Python random generator with a fixed seed. It maps each
draw to the interval `[-1, 1)` in orbital index order. Direct SR, SR-CG
and scaling layouts start from the same amplitudes at a given size.
The smaller standard case, projector values and Monte Carlo seeds are
unchanged.

Use `--version v1` to reproduce the original measurements. In that version,
a sine and a cosine of the flattened orbital index produce a matrix of
rank at most four in exact arithmetic. Each harmonic separates into two
outer products by the angle addition formulas. A 36-site half-filled
antiparallel state needs nonzero minors of order 18. Roundoff in the
legacy initialization can therefore dominate the initial amplitude.
Keep those failed comparisons in the history. Never combine the two
versions in a performance trend.

## What each suite measures

| Suite | Cases and scientific purpose |
|---|---|
| [standard](v1/standard.json) | Half-filled 4 × 2 Hubbard optimization for 500 steps, a 6 × 6 real direct SR and SR-CG pair, and independent measurements of a fixed 4 × 2 state |
| [smoke](v1/smoke.json) | Regular and partially singular projected Hubbard dimers with real and complex amplitudes, a Heisenberg square, a Kondo chain, nonidentity BackFlow and first-step Lanczos |
| [large](v1/large.json) | An 8 × 8 Hubbard system with a full pairing matrix, direct and iterative SR, and a separate fixed-state measurement with selected Green functions |
| [models](v2/models.json) | Seventeen fixed-state v2 cases spanning itinerant electrons, local moments, frustrated magnets and spin anisotropy |
| [spin-correlations](spin_correlations.py) | Additional v2 measurement of every spin pair and lattice momentum in a frozen 8 × 8 Heisenberg state |
| [scaling](v1/scaling.json) | A fixed 6 × 6 state and one global chain across MPI ranks, OpenMP threads and hybrid layouts |

The [shared generator](../test/python/regression.py) writes deterministic
pairing and correlation parameters for Standard inputs. Expert fixtures use
the same writers or saved restart as the regression tests. The fixed state
never depends on the output of a timed optimization. The input identities
include all generated definition files and the restart. Changes in the
quadrature, initial wave function, output list, seed sequence, equilibration
or sample count define a different experiment.

For blocked updates build both sides with `PFAFFIAN_BLOCKED=ON` and a
suitable GEMMT provider. Run a second matched pair for immediate updates.
The build option describes availability. Selective Lanczos repair and
singular components can require the immediate path even in a blocked build.

For scaling, use MPI-enabled builds with rank reporting and a launcher that
provides numeric rank and group sizes. `NSplitSize` follows the number of
ranks so that ranks share one chain. Bind disjoint physical cores to each
rank. For example, on a compatible Open MPI installation use

~~~sh
export MVMC_MPIEXEC='mpiexec --map-by slot:PE={threads} --bind-to core'
python3 benchmarks/bench.py run scaling --reference upstream \
  --base upstream-mpi --candidate candidate-mpi --candidate-id "$CANDIDATE_ID" --out paired-scaling
~~~

The harness checks the MPI communicator and reads the OpenMP team's
[affinity format](https://www.openmp.org/spec-html/5.1/openmpse71.html)
where available. Unobserved quantities remain unknown. A rank wrapper
records the peak resident size of each process. Launcher and wrapper startup
are included in end-to-end MPI time. Never sum independent rank peaks to
estimate a simultaneous node peak. Scaling uses the one-worker timing of
the same executable and workload. CPU measurements imply no GPU speedup.

## Model coverage

Run `standard` first. Use `models` to check how the same solver change
performs across Hamiltonians. For [prepared builds](#use-prepared-builds),
use a new output directory for each comparison.

~~~sh
python3 benchmarks/bench.py run models --version v2 --reference upstream \
  --base control --candidate candidate --candidate-id "$CANDIDATE_ID" --out paired-models
python3 benchmarks/bench.py report paired-models --candidate-id "$CANDIDATE_ID"
~~~

| Group | Fixed cases | What to check |
|---|---|---|
| Square Hubbard, 6 × 6 | Half filling, four holes, attractive interaction, nearest-neighbor repulsion, 90° boundary twist | Particle count, interaction tables and complex arithmetic for the twist |
| Hubbard on other lattices | 32-site chain, 4 × 4 honeycomb cells, 6 × 6 triangular | Connectivity and hopping terms |
| Kondo lattice | 6 × 6 square, 36 conduction electrons and 36 local moments | Both hopping and exchange moves, conduction propagator and local–itinerant density correlation |
| Frustrated Heisenberg magnets | Square J1–J2 at J2/J1 = 0.5, triangular, 30-site kagome | Diagonal bonds, coordination and multiple sites per cell |
| Spin chains | 32-site Heisenberg, Majumdar–Ghosh and easy-axis XXZ | Next-neighbor exchange and anisotropy |
| Variable spin projection | 12-site honeycomb Kitaev and 16-site transverse-field Ising chain | Equal-spin pairing, spin-changing terms and complex amplitudes |

The [recipe](v2/models.json) fixes the Standard edits, active interaction
counts, spin and particle sectors, projection sizes and operator indices.
The pairing seed is 1729. The twisted, Kitaev and Ising cases draw both
components of each complex pair amplitude. The remaining cases use real
amplitudes. The spin observables use the local up occupation and a
two-site up-density product. The runner checks each bin's energy moments
and both components of the selected Green-function outputs against the
matching control.

Each case uses one chain with seed 123456789, 64 equilibration sweeps and
two bins of 256 samples at unit interval. Timed repetitions test fixed
work. They cannot establish mixing, ground-state accuracy or time to a
target standard error. A fixed trial state can yield the same sampled
configurations under different Hamiltonians. For instance, changing the
sign of the on-site interaction changes the local energy while leaving
the sampling weight unchanged. Interpret ratios within each case only.

The [first matched run](../docs/data/2026-12-29-models-2f2d650a8fdbd3e0.json)
retains a slow kagome trial that left the timing check inconclusive.
We repeated the [entire suite](../docs/data/2026-12-29-models-19dd4835c7fe1e6b.json)
with the same binaries and inputs. The delay did not recur. All 17
measurement cases met the fixed-work budgets on the repeat. Timing for
input generation remained inconclusive for the half-filled and four-hole
square Hubbard cases. Each record retains all six measured pairs.

## All-site spin correlations

Run on Linux with `taskset` and at least 12 available physical cores.
Use the [prepared builds](#use-prepared-builds) and a new results directory.

~~~sh
python3 benchmarks/bench.py run spin-correlations --version v2 \
  --reference upstream --base control --candidate candidate \
  --candidate-id "$CANDIDATE_ID" --candidate-option green-products \
  --out paired-spin
~~~

Each alternating arm runs 12 independent chains concurrently, one process
and one thread per chain, with a fixed physical core per seed. The clock
covers dispatch through completion of the last worker, including the
measurement launchers and solver output. Preparation and numerical checks
are outside that interval. The journal commits the complete ensemble as
one unit. Peak RSS is the largest individual process peak. Internal solver
timers sum work over replicas and can exceed elapsed time.
A retained control must match the ensemble layout.

The square lattice has periodic boundaries and nearest-neighbour exchange
$J=1$. The v2 trial generator assigns 4,096 independent real pair entries
with seed 1729. No translation symmetry of this state is assumed.
Four spin quadrature points, 64 warmup sweeps, unit interval and 64 bins
of 32 samples per seed are fixed. This is a trial-state measurement.
There is no optimization or inference about the ground-state energy.

For each unordered pair measure the up-density product and both transverse
exchange orientations. Reconstruct the longitudinal term from the local
up occupations. Fermionic reordering gives a minus sign for the exchange
rows. Compute $S(q)=N^{-1}\sum_{ij}e^{iq(r_i-r_j)}\langle S_i\cdot S_j\rangle$
for all 64 momenta in each bin. Check the fixed-$S^z$ row sums, the local
moment sum rule and the bond reconstruction of the energy. Compare
the complete Green tables, all momenta, energy moments, proposal counts
and printed acceptance fractions. Standard errors across replicas refer to
the total energy and $S(\pi,\pi)$. The energy target scales with site count.
The spin target uses the per-site convention above. Only the first scored
round contributes independent data.

Use the measured ensemble times for comparisons at matched precision.
The variance-based projections ignore the minimum cost of launching and
equilibrating 12 concurrent chains. They cannot predict a stopping time
for this layout. Computing the structure factors from the solver output
and checking the sum rules take place outside the timed interval.

The [batched kernel](../src/mVMC/include/fixed_green_products.h) collects
the unoccupied Slater rows as columns of $V$ on the original occupied list.
For each projection with inverse $X$, it forms $XV$, $X^T V$ and
$V^T X V$ once. A disjoint two-hop proposal changes two entries of each
destination vector. Applying both corrections recovers the usual rank-two
formula without assuming exact skew symmetry in floating point. For $n$
electrons and $m$ holes the additional tables take $2nm+m^2$ doubles per
component. With $m$ proportional to $n$, a dense set of $O(n^2)$ exchanges
requires $O(n^3)$ contraction work instead of $O(n^4)$. The solver keeps
the direct path for short operator lists, more than twice as many holes as
electrons, failed allocation, singular or ill-conditioned components and
severe cancellation. Sparse measurements can have a different bottleneck.

## Interpret the report

- Each distinct Standard input is generated and timed separately. Each
  solver round starts from the frozen Expert files. One excluded warmup
  precedes six scored rounds. Direct runs alternate execution order. Every scored round
  uses the complete seed set. The report gives median elapsed time,
  median absolute deviation, paired costs and the largest process RSS
  per round. Nested [rank-zero timers](../src/mVMC/vmcclock.c) overlap.
- For a fixed-work total on Standard or Large, use one complete paired
  record. Exclude rows with `stage = generation`. For each arm, sum
  `wall_seconds` across all remaining rows at each round index, then take
  the median of those sums. Divide the control median by the candidate
  median. Never drop an invalid case to obtain a total. Report the dominant
  workload, options and individual ratios alongside it. This statistic
  describes that mix of solver calls only. It cannot establish convergence
  or a cost at matched statistical precision.
- The repeatability rule checks each paired candidate/reference cost
  against the predeclared budget. All pairs over budget flag a regression.
  All at or below the budget are within it. For a stored control or
  separate algorithm runs, check every combination of recorded rounds.
  This conservative comparison adds no independent observations. Mixed results remain
  inconclusive. This rule describes repeatability on one machine and
  makes no claim about a population significance level. A repeatable
  cost regression remains visible even if the scientific interpretation
  is inconclusive. Each record lists the independent reasons for a hold.
- Complete the numerical check before interpreting performance. For each
  recorded element, require an absolute difference no larger than the
  absolute tolerance plus the relative tolerance times the reference
  magnitude. Diverging stochastic trajectories need a separate statistical
  study. An unmatched trajectory cannot establish an implementation error.
- A fixed number of SR iterations measures work. The solver status and
  [SR diagnostics](../skills/mvmc-optimization/SKILL.md) cannot by themselves
  establish convergence. Keep the convergence decision open, even when
  both runs have identical parameters.
- Only the first scored round contributes independent replica estimates.
  The same seed appearing in six timed rounds still counts once. The
  [sampling diagnostics](../skills/mvmc-sampling/SKILL.md) operate on
  ordered bins within a chain. The reported autocorrelation time and
  effective sample count use bins as their unit. A single structure factor
  per chain supports between-chain uncertainty only.
- **Measured time to precision** is the observed cost of a complete seed
  set meeting a specified standard error, including startup and warmup.
  The earliest stopping time remains unknown. **Projected time**
  scales serial cost by the squared ratio of observed to target standard
  error under independent replication. It does not certify mixing,
  convergence or variational accuracy.
- The [dimer reference](../skills/mvmc-validation/references/dimer.md)
  separates the ground-state energy, exact expectation of the trial state
  and sampled estimate. Same-sample identities check implementation error.
  A deviation above four estimated standard errors prompts investigation.

Replay a completed run without launching either executable.

~~~sh
python3 benchmarks/bench.py report paired-standard --candidate-id "$CANDIDATE_ID"
~~~

`compare` is an alias for `report`. The command checks the stored plan
and trial digests and rebuilds `report.json` and `report.md`. A missing
or failed trial, changed input, incompatible environment or numerical
mismatch prevents a comparable result. Exit statuses are 0 for within
budget, 1 for regression, 2 for invalid evidence and 3 for inconclusive
evidence. Inspect individual rows even when another case failed.

### Fixed-state mixing check

The v2 `hubbard-8x8-fixed` row times a single seed with two bins.
A passing time and memory check leaves equilibration open. Even short
autocorrelation times within individual chains can miss slow transitions.

To reproduce a separate diagnostic, use the [paired CPU setup](../docs/data/2026-12-28-large-ed9e0c37df09e6b7.json)
and the [large input](v1/large.json). Keep the same v2 `initial.def`,
four projection angles and 64 warmup intervals. In fresh directories
set `RndSeed` to each of the 12 [replica seeds](v1/protocol.json).
Run both solvers with default options. Keep these runs outside the
versioned timing set.

- With `NDataQtySmp=128` and `NVMCSample=8`, the density correlation
  had a standard error of 0.119 across replicas. The individual chains
  predicted only 0.00592 for the average. The target of 0.015 remained
  unresolved.
- With `NDataQtySmp=32` and the original `NVMCSample=512`, seven chains
  stayed above 0.7 in every bin, three stayed below 0.1 and two visited
  both ranges. Both versions produced the same bin values. The ranges
  describe this run only.

Read the real part of the selected `density` operator from each
`zvo_cisajscktalt_*.dat` in bin order using [the measurement reader](observables.py).
Keep one scalar trace per seed. Compare the replica means and use the
[ordered-chain diagnostics](../skills/mvmc-sampling/references/cli.md#ordered-chains).
Do not quote a time to matched precision while mixing is unresolved.

### Charge inversion at half filling

In a real fixed-state run with one rank and one OpenMP thread,
`MVMC_CHARGE_INVERSION=1` adds a nonlocal proposal after each interval
with probability one half, including warmup. It requires balanced fixed
spin populations, half filling, no localized spins and `NExUpdatePath`
0 or 1. General orbitals, BackFlow, RBM, Lanczos and reweighting are
excluded. The default chain uses no extra draws.

Pair the doubly occupied and empty sites in ascending site order and
transfer both spins of every pair. This sends $n_{i,\sigma}$ to
$1-n_{i,\bar\sigma}$ while leaving singly occupied sites unchanged.
Half filling makes the lists equally long. Repeating the map restores
the original electron labels, so the proposal probabilities cancel.
The [sampler](../src/mVMC/vmcmake_real.c) recomputes the projected
amplitudes at both ends and includes the full correlation-factor ratio
in the Metropolis decision. The two weights can differ. This kernel
and the ordinary local kernel each preserve the target distribution.
They need not connect every component of its support.

Use the same verified builds as for `run large` and leave the environment
switch unset. The following diagnostic activates inversion only on the
candidate. It fixes the v2 trial state, 12 seeds, 128 bins of eight
samples and the three observable targets in [the recipe](workloads.py).

~~~sh
python3 benchmarks/bench.py run mixing --version v2 --reference upstream \
  --base upstream-build --candidate candidate-build \
  --candidate-id "$CANDIDATE_ID" --out "$WORK/mixing"
python3 benchmarks/bench.py report "$WORK/mixing"
~~~

Use `--resume` for an interrupted run. Add `--candidate-option stream-fixed`
to check both features together. The solver reports nonidentity attempts
and acceptances separately from the ordinary local counters. Inspect
`arms.candidate.inversions` and the per-seed `bin_ranges` for each
observable in `report.json`. Only the first scored round contributes
statistical evidence. Repeated timings reuse the same seeds.

A complete diagnostic returns exit code 3 because the two samplers follow
different trajectories. Check each observable's target and reasons.
Use measured seconds only for an achieved target, including a check of
between-chain scatter. A single budget cannot identify the earliest
stopping time. The diagnostic cannot enter a fixed-work study or archive.
The regular timing suites continue to require matched numerical outputs.

For the [8×8 solver sources](https://github.com/cohsh/mVMC/tree/7e9f3dbdc3de9e036ebb0b64df7c9c97c3ddab02)
and the [v2 CPU setup](../docs/data/2026-12-28-large-3da7ba6b5b86ffca.json),
the diagnostic gave the following standard errors across 12 replica means.
The density column refers to $n_{0\uparrow}n_{1\uparrow}$.

| Sampler | Samples per seed | Energy SE | Green function SE | Density SE | Mean density correlation |
|---|---:|---:|---:|---:|---:|
| Upstream 1.5.0 | 1,024 | 0.2954 | 0.00571 | 0.11853 | 0.50122 |
| Fork with charge inversion | 1,024 | 0.2829 | 0.00211 | 0.00742 | 0.76774 |
| Independent check with inversion and streaming | 4,096 | 0.1390 | 0.00112 | 0.00466 | 0.75513 |

The fork accepted 598 of 7,342 nonidentity proposals in the first scored
round. The upstream density estimate missed the target and showed excess
between-chain scatter. Its apparent mean is unreliable. No speedup at
matched density precision can be inferred.

For the independent check, add 95,028 to each replica seed, keep 128 bins,
set `NVMCSample=32` and enable both switches on the same initial state.
The two inversion estimates of the density correlation differ by 1.44
combined standard errors. This check concerns sampling of one trial state.
It does not bound the variational bias or prove equilibration.

## Maintain the public record

Keep raw outputs, deployment settings and local paths out of the public
record. Check the source IDs and redistribution rights independently. Use
only already public revisions and a verified, reproducible experiment.
The following commands write files locally. They perform no upload.

~~~sh
python3 benchmarks/bench.py archive paired-standard \
  --public-base "$REFERENCE_ID" --public-candidate "$CANDIDATE_ID"
python3 benchmarks/bench.py pages --repo "$CANDIDATE" --candidate-id "$CANDIDATE_ID"
~~~

The archive accepts contemporaneous measurements only. The renderer checks
the candidate against the local `develop` tip. Check the public tip again
before uploading. Both results pages show only direct upstream comparisons
for the target revision and current suite version. For each suite and
environment, the last attempt by UTC completion time replaces earlier
tables and plots, even across option settings. The caption identifies the
requested options. Failures and slowdowns remain visible. Each ratio uses
the two arms of a single trial. Tables are grouped by processor model.
A visible but unused GPU does not change the grouping.

Coverage uses the latest default attempt in each environment independently
of the visible selection. Experimental options cannot establish default
coverage. A missing or incomplete default standard measurement sets exit
code 2 and blocks publication of new results for that revision.
Assess convergence and statistical precision separately from measurement coverage.

Supply `--public-revision SHA` for each additional verified public revision
outside the original release pins. For a layout change only, add `--refresh`
to the same `pages` command, keeping `--candidate-id` at the current
`develop` tip. This requires an unchanged published archive and checks
the changes since the last measured upstream comparison. The report keeps
the measured revision. A solver change requires a new measurement.

The [full report](../BENCHMARKS.md) keeps every suite row, including input
generation and smoke tests. GitHub Pages uses the same formatted rows for
the ten workloads in `FEATURED` in [pages.py](pages.py). The fixed list
is independent of speedup. A missing case leaves a shorter table.
Runs with different environments, solver binaries, timing methods or
candidate options stay separate. The site names failed comparisons,
regressions and slower solver cases outside the selection and summarizes
slower input generation below each table.

Before each direct comparison table, the site plots its
valid wall-time medians on equally scaled logarithmic axes. Upstream time
runs horizontally and fork time vertically. A point below the diagonal
indicates shorter fork time. Guides show 1×, 2×, 5× and 10×. Failed
selected cases remain in the table without a plotted point. The summary
uses the opening bullets from [the highlights](../HIGHLIGHTS.md).
Matching environments share one record
in the [immutable archive](../docs/data/), which retains all measurements
including prior revisions, configurations and supplementary controls.
The engine fingerprint covers the Python benchmark, regression and skill
scripts. Reuse the original harness checkout for historical measurements.
Inspect the generated [tables](../BENCHMARKS.md), [site](../docs/index.md)
and data before publication. Retain regressions, unchanged measurements
and cases where comparison failed. Introduce a new suite version for a
change to the experiment, preserve the old definitions, and keep results
from incompatible protocols out of the same trend.

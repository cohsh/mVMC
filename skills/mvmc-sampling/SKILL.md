---
name: mvmc-sampling
description: Diagnose mVMC equilibration, update acceptance, independent chain counts, autocorrelation and uncertainty. Use when interpreting Monte Carlo bins, comparing seeds or planning a sampling budget for a fixed state.
---

# Diagnose Monte Carlo sampling

Identify the observable, fixed wave function, sampling mode, requested
precision and available data. Separate optimization steps, consecutive
measurement bins and independent runs. Only combine results with the
same target distribution and estimator.

## Reconstruct the experiment

1. Check the [effective update path](../../doc/en/source/expert.rst) against
   the spin, particle and site constraints. In the time log read the header
   and pair each acceptance fraction with its trial count. In
   [OutputTime](../../src/mVMC/vmcclock.c), zero trials also produce a zero
   fraction. Diagnose that case separately from repeated rejection.
2. Reconstruct the chain groups from [the MPI split](../../src/mVMC/vmcmain.c).
   In ordinary sampling, ranks in a group use the same seed. For four ranks
   and `NSplitSize=2`, two groups each save `NVMCSample` observations per
   bin. Choose distinct, nonoverlapping group seeds across replicas.
3. Inspect the first and subsequent bins. The
   [fixed-spin sampler for real and complex orbitals](../../src/mVMC/vmcmake_real.c) attempts
   `NVMCInterval × Nsite` proposals per outer step. It can carry the last
   configuration into the next bin. Increasing `NDataQtySmp` does not
   independently reinitialize those bins.
4. Follow the [uncertainty workflow](references/uncertainty.md) appropriate
   to the actual output resolution. State explicitly which diagnostics are
   unavailable from the retained data.

In the [single-rank chain sweep](../../benchmarks/CHAINS.md),
`NVMCSample` is the total across walkers. Each walker has its own
SFMT stream, warmup and continuation. Read `precision` in `chains.json`
for individual traces and the error across seeds. Timing repeats use
the same streams. Increasing the number of walkers at fixed sample
count can leave too few observations to diagnose each walker.
Specify a total-energy target with `--energy-se` before a
[matched trial](../../benchmarks/CHAINS.md#compare-against-a-tuned-cpu-control).
Keep every stream if a half-to-half shift prompts a longer run. Report
the measured budget separately from extrapolations to other errors.

## Check a fixed-state walker ensemble

Use one run directory containing `modpara.def` and `run.log`. Require
`NVMCCalMode=1` and `MVMC_CHAIN_TRACE=1`. For example, a run with
`MVMC_CHAINS=48` and `MVMC_CHAIN_SQUARE=12` supports

```sh
python3 skills/mvmc-sampling/scripts/diagnose.py ensemble run \
  --chains 48 --square 12 --series-tool "${BUILD_DIR:-build}/tool/mvmc_series" --json
```

Omit `--square` for energy per site alone. Before using it, verify an
even square of side L with site index `x + L*y`. The extra traces give
double occupancy per site and the squared staggered magnetization per
site, `(sum_i (-1)^(x+y) S_i^z / Nsite)^2`, averaged after squaring.
For mixed updates only, match `--local-parts` (0 to 15) to the run.
Supply `--attempts` if the run set an explicit proposal count per
walker interval, including warmup. The default is `Nsite * NVMCInterval`.
Specify `--discard` in visits per walker before inspecting the data.

Check each observable's `reasons` and `per_chain` by seed. Compare the
SE across independent means with the within-chain prediction. Inspect
the signed half shifts across walkers as well. A common trend can be
too small to detect in any single walker. A shared shift above three
SE or identical nonzero shifts across walkers require follow-up. Classical
split R-hat above 1.01 or unresolved autocorrelation leaves the combined
SE and effective count inconclusive. `drift_seeds` lists each walker
beyond three of its own SE. Large stationary ensembles usually contain
some, so the list alone decides nothing. The [family-wise screen](references/cli.md#interpret-the-screening-diagnostics)
decides whether one walker stands apart. Its p-values are in `tests`.
`significance` allows for every such test in the report. Use it when
many ensembles are judged together. Repeat with longer chains and
independent starts, keeping all walkers. An estimated SE alone cannot
establish SR convergence.

Before relying on these checks for another ensemble size, chain length
or observable, count their warnings on synthetic walkers. For example,

```sh
python3 skills/mvmc-sampling/scripts/calibrate.py --chains 144 --visits 2304 \
  --observable 4 gaussian --observable 21 square --trials 1000 --jobs 16 \
  --series-tool "${BUILD_DIR:-build}/tool/mvmc_series"
```

Each observable takes a statistical inefficiency and a shape. `square`
gives the skewed distribution of a squared order parameter. Add
`--defect offset 5`, `jump 5` or `drift 3` to displace one walker
throughout, one walker after the midpoint, or every walker before it.
The first two sizes are in standard deviations of a walker mean. The
last is the resulting bias in standard errors of the ensemble mean.

For [conditional hopping controls](../../benchmarks/SAMPLING.md#conditional-hopping-controls),
run with `MVMC_CHAIN_CONTROL=1`, `MVMC_CHAIN_TRACE=1` and
`MVMC_CHAIN_SQUARE`. Add `--controls` to the ensemble command. It
adjusts each walker with slopes fitted on the other walkers and needs
at least seven. Check both
`observables` and `adjusted.observables`, then `correction_check`.
Keep a warning on either estimate. The joint `reversal` test retains
correlations between observables. Its p-value addresses a common drift.
It says nothing about a single walker.

For an [independent repeatability check](../../benchmarks/SAMPLING.md#independent-precision-and-warmup-validation),
use `chain-precision --validation-panel BLOCKS EXTRA` with the original
SE targets. Recheck all saved series with `bench.py chain-audit`.
Pass `--control-panel DIR` to link the control blocks of an earlier
panel with the same control, input and seeds.
Never count overlapping windows as independent runs. A panel of fewer
than 32 blocks cannot qualify its scatter estimates. The comparison
and the audit [judge their calibrated tests together](../../benchmarks/SAMPLING.md#decide-a-report-with-many-tests).
Read `significance` and `local_warnings` before the per-walker lists.

## Inspect a worked example

From the repository root with a test build and `PFAFFIAN_BLOCKED=OFF`, run

```sh
python3 skills/mvmc-build/scripts/check_build.py "${BUILD_DIR:-build}" \
  KrylovStreamingStatistics_Unit GCLanczos_Sample --run
```

Check that both tests ran. The [two-site sample](../../samples/GrandCanonical/FirstLanczos)
uses separate chains for the Lanczos coefficients and the final observable.
The [sample driver](../../test/python/runtest_gc_lanczos.py) compares the
corrected energy to an independent reference. Inspect the particle-number
histogram alongside the energy uncertainty. A histogram loses time ordering,
so it cannot reveal how often the chain switched sectors.

## Diagnose saved data

In the [standard benchmark](../../benchmarks/v1/standard.json) the
measurement stage freezes one trial state across replica seeds. Check
ordered energy, hopping and density bins within each replica, then use
the between-replica spread. A structure factor averaged over a whole run
only provides one independent estimate per seed. Repeated timing rounds
reuse seeds and cannot increase the effective sample count. Reusing a
saved upstream run adds no independent observations either. Compare time
to precision separately from fixed-work time for each observable and
identify which measurements were collected together.

The [all-site spin suite](../../benchmarks/README.md#all-site-spin-correlations)
retains a structure factor per bin. Check both half-chain diagnostics and
the spread of the 12 independent means. All chains run concurrently, so
use the full ensemble wall time once for each measured target.

In the [paired report](../../benchmarks/README.md#interpret-the-report),
quote measured seconds only for an achieved target. Check the correlation
observable as well as the energy. Preserve unresolved equilibration and
short chains in the result. For a [fixed-state mixing check](../../benchmarks/README.md#fixed-state-mixing-check),
compare the range of density bin means across seeds. A short within-chain
autocorrelation time can coexist with very different replica means.

If chains remain in different charge configurations at half filling,
check the [charge inversion conditions](../../benchmarks/README.md#charge-inversion-at-half-filling).
Use `bench.py run mixing` to compare the original and augmented kernels.
Inspect inversion acceptance separately from hopping. Require agreement
across replicas for each observable even when both density ranges appear.

Use the [diagnostic CLI](scripts/diagnose.py) from the repository root with
Python and NumPy. Start with `python3 skills/mvmc-sampling/scripts/diagnose.py acceptance output/zvo_time_001.dat --json`.
Follow [the examples](references/cli.md) to choose between a raw trace,
consecutive bins and independent replicas. Only ordered data support
autocorrelation estimates.

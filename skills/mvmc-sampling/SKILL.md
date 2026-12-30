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

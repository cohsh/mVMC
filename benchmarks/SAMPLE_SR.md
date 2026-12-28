# Sample-space SR on direct inputs

These tests extend the optimization and separate its cost from the cost
of estimating an observable. See the [benchmark tables](../BENCHMARKS.md)
and the [standard](../docs/data/2026-12-28-standard-34b039538b7baf3e.json)
and [large](../docs/data/2026-12-28-large-301999384ff64b33.json) records for
the repeated runs. The following checks are supplemental runs on 28 December
2026, with one timed execution per optimization and seed. They do not
establish time to a converged variational state.

## Conditions

- [Upstream mVMC 1.5.0](https://github.com/issp-center-dev/mVMC/commit/fbe4d1daeb152874e498d52a53259f3c6c0b290c)
  and the solver sources at [bb5a3c17](https://github.com/cohsh/mVMC/commit/bb5a3c17fe479473031e9a52fceb3a2d5814c482).
  The fork used [`MVMC_SR_SOLVER=auto-direct`](README.md#stored-sr-columns)
  for optimization. No other experimental options were enabled.
  These diagnostics used a separate build of the same solver sources,
  dependencies and build settings as the repeated runs.
- [CPU and software](../docs/data/environments/env-b0380bb2457155cb747fab4f.json).
  One serial process. OpenMP and BLAS were each set to one thread.
  The runtime did not report thread counts, so timing ratios are provisional.
  Wall times include solver startup and output. Peak memory is process RSS.
- Start with the [v2](v2/protocol.json) `hubbard-6x6-direct` Expert files
  from [standard](v1/standard.json). This is a half-filled 6 × 6 Hubbard
  lattice with 1,962 declared parameters, 32 samples per step and
  `NSPGaussLeg=1`. Keep the same `initial.def`, `NSRCG=0`, `NStore=1`,
  cutoff, shift, warmup and interval on both sides.

## Analytic reference

The [projected dimer test](../test/python/runtest_projected_dimer.py)
checks all four real pair parameters with just two samples. The shift
regularizes a rank-one covariance. The exact update after normalization
agreed to an absolute tolerance of 1e-11 for regular, singular and mixed
projection components, with one and two OpenMP threads requested.
This tests a finite-sample equation independently of a dense solve.

## Long trajectories

Set `NSROptItrStep=500`, `NSROptItrSmp=100` and the listed `RndSeed`.
Each pair ran upstream first. Use separate directories for each arm.

| Seed | Upstream s | Fork s | Upstream MiB | Fork MiB | Sample solves | Maximum residual norm |
|---:|---:|---:|---:|---:|---:|---:|
| 123456789 | 73.405 | 4.256 | 349.23 | 26.10 | 500 / 500 | 1.327e-11 |
| 123464708 | 72.999 | 4.241 | 346.99 | 26.12 | 500 / 500 | 2.931e-11 |

~~~sh
python3 benchmarks/bench.py solvers FORK_DIR
python3 benchmarks/bench.py trajectory BASE_DIR FORK_DIR --version v2
~~~

The printed sampling counters and all eight `SRinfo` columns agreed at
every step. The largest absolute difference in a pre-update parameter was
2.61e-11 or less. Energy moments, pre-update states and final checkpoints
all used less than 52% of the [elementwise error allowance](v1/protocol.json).
The late median maximum update remained about 0.10 and the energy was
still changing. A matched trajectory tests the implementation. It gives
no bound on the variational error.

## Cost at a common sampling precision

In a separate pair, use seed 123456789, 100 steps and an averaging window
of 20. Both runs started from the same v2 state. Both trajectories passed
the same comparison. For the observation phase use the **same upstream
checkpoint** as `initial.def` for both executables. This isolates measurement
cost from differences in the prepared states.

Set `NVMCCalMode=1`, `NVMCWarmUp=64`, `NDataQtySmp=256` and keep
32 samples per bin. Use all 12 [replica seeds](v1/protocol.json) in order,
alternating which executable runs first. Keep just the `green` and `density`
operators listed for `hubbard-4x2-fixed` in the standard definition, on the
6 × 6 lattice. Use the [ordered-series and replica checks](../skills/mvmc-sampling/SKILL.md)
before computing costs. A shorter 32-bin pilot on the fork left some
chains unresolved.

| Observable | Mean | Replica SE | Median integrated autocorrelation time (bins) | Effective bins (sum) |
|:---|---:|---:|---:|---:|
| Total energy | 28.04201 | 0.03702 | 0.561 | 2,579 |
| Hopping correlator | −0.006010 | 0.001569 | 0.594 | 2,620 |
| Density correlator | 0.271230 | 0.001726 | 0.542 | 2,792 |

Replica means matched between executables for these three observables.
The SE is the standard deviation of the 12 independent means divided by
the square root of 12. Matching seeds across executables make the two
sets paired. The SE describes sampling at this fixed state only.

| Solver cost | Upstream s | Fork s | Ratio |
|:---|---:|---:|---:|
| Optimization, 100 steps | 13.997 | 0.866 | 16.16× |
| Fixed-state observations, 12 serial runs | 33.009 | 27.611 | 1.20× |
| Measured sum, energy SE 0.03702 | 47.006 | 28.477 | 1.65× |
| Projected sum, energy SE 0.025 | 86.39 | 61.42 | 1.41× |

The measured sum charges each solver once for optimization and once for
the full observation budget. These are fixed-budget endpoints. The first
time the target SE was reached is unknown. The [projection](../skills/mvmc-performance/scripts/report.py)
holds optimization time fixed and multiplies observation time by the
squared ratio of observed SE to target SE, assuming independent repetitions
at unchanged efficiency. The ratios include all changes since upstream.

# Accuracy of fixed-state GPU sampling

This note concerns the [batched solver](CHAINS.md) in the C fork.
The calculations use one real pairing component, balanced spin
populations and a fixed variational state. They test statistical
precision and numerical consistency for that state. They cannot
measure its variational bias or the convergence of a training run.

Use the [paired driver](CHAINS.md#joint-precision-at-fixed-budgets)
for timings and the independent validation panel below to study
precision across fresh ensembles. A warning on any timed comparison
still applies, even when a separate diagnostic finds no coherent drift.

## Conditional hopping controls

For a fixed square state, append `--controls` to `chain-precision` to
adjust the mixed estimator with conditional hopping controls. No
separate run is needed. The solver requires reciprocal off-diagonal
transfers with equal multiplicities for each sign and unit hopping
magnitude. This includes real boundary signs.

Suppose a transfer connects configurations $x$ and $y$ with real
wave function ratio $r=\Psi(y)/\Psi(x)$. Conditional on the unordered
pair, the probability of $y$ is $b=r^2/(1+r^2)$. For a diagonal
quantity $h$ the change from its raw value to its conditional mean is
$b[h(y)-h(x)]$. The forward and reverse contributions cancel in
expectation since $|\Psi(x)|^2 b=|\Psi(y)|^2(1-b)$. For the kinetic
term $-t r$, the conditional mean is $-2t r/(1+r^2)$ and the change
is $t r(2b-1)$. Both corrections vanish at a node with $r=0$.
The algorithm reuses the ratios from the local energy, including any
direct evaluations. It sums changes over the fixed transfer list for
the kinetic term, double occupancy and squared longitudinal order.
There is no normalization by the number of available moves.

A fourth control comes from a commutator. Summing $t r[D(y)-D(x)]$
over the transfers from $x$, with $D$ the number of doubly occupied
sites, gives the local value of the commutator of the Hamiltonian with
$D$ up to a sign. This operator is antisymmetric. Its expectation
vanishes in a real state, and the control costs no additional ratio.

With controls the solver reports one line per walker. It holds the
sums of the energy, the double occupancy count, the squared order and
the four controls over the visits of that walker. The
[fit](../skills/mvmc-sampling/scripts/control_variates.py) uses one
mean per walker. For each walker it regresses the means of the
**other** walkers on their control means with an intercept, after
centering and scaling the columns and checking the rank. It then
subtracts these slopes times the walker's own **uncentered** control
means. The slopes of a walker are independent of its own visits. For
independent walkers and controls of zero expectation the adjusted mean
is therefore unbiased at any number of walkers. Slopes fitted once on
all walkers would follow each control mean and bias the result at
order 1/walkers. The scatter of the adjusted walker means estimates
the SE and includes the uncertainty of the slopes. For Gaussian walker
means, $m$ walkers and $p$ controls this adds a fraction $p/(m-p-3)$
to the variance, about 3% for 144 walkers. At least seven walkers are
required. The zero expectations hold in equilibrium. Compare the
adjusted and ordinary records on the same visits and keep their paired
shifts. The adjustment does not change the transition kernel or
establish thermalization.

Every timed candidate run is charged the time to read its walker sums
and fit its slopes. A separate replay with traces checks each walker
sum and control mean in every digit and reuses the recorded slopes
instead of relying on a second least-squares solve to round
identically. The reported RSS is the solver peak and excludes the
separate Python analysis process. The ordinary Green function outputs
remain available. Unresolved mixing in the raw or adjusted walkers, or
a large paired correction, blocks a qualified comparison.

A separate 16 × 16 check used an
[earlier conditional estimator](https://github.com/cohsh/mVMC/tree/f33e50bdc3824f568e70335a3f820ffd2cd9a32a)
on the first training state with 144 walkers, 12 local parts and 512
warmup intervals. That revision fitted one set of slopes on separate
pilot walkers. Pilot seed 9100000 and production seed 9110000 each
used 1,024 visits per walker. The two columns below use exactly the
same production draws. This diagnostic compares the scatter of walker
means before and after adjustment. It gives no speed ratio.

| Observable | Raw between-walker SE | Adjusted between-walker SE |
|:---|---:|---:|
| Energy per site | 0.00005804 | 0.00005746 |
| Double occupancy | 0.00012189 | 0.00002370 |
| Squared longitudinal order | 0.00013146 | 0.00003112 |

The energy remained above target. There were split warnings for raw
double occupancy and magnetic order and one adjusted magnetic trace. The runtime check used
one NVIDIA A100-SXM4-40GB, 48 host threads on a 64-core AMD EPYC 7763,
GNU 10.3.0 and single-threaded OpenBLAS 0.3.15. The 5,041,564 accepted
hops and all three ordinary observables agreed with the unadjusted
production replay.

## Joint reversal check

For a reversible stationary path sampled symmetrically in time,
reversal swaps the first and last halves. The signs of all measured
half differences from the same walker must change together. For each
observable use the absolute sum of the signed shifts divided by their
Euclidean norm across independent walkers. Compare the maximum over
all varying quantities, including adjusted ones when present, to its
distribution under independent reversals of whole walkers. Up to 16
walkers the code enumerates every orientation modulo a common reversal.
Otherwise it uses 65,535 random orientations with a fixed seed and
includes the observed statistic in the tail count. The paired driver
and the audit count this p-value among their
[calibrated tests](#decide-a-report-with-many-tests) and retain the
split R-hat check. A large reversal p-value cannot exclude trapping,
a single outlier or shifts of opposite signs.

## Decide a report with many tests

Each diagnostic report separates two kinds of evidence.

- Reasons that hold without a significance test. These are a split
  R-hat above 1.01, unresolved autocorrelation in a walker, scatter
  between walkers above three times the within-walker prediction,
  identical nonzero shifts, a missed SE target and missing data. Any
  of them leaves the report inconclusive.
- Calibrated tests with a p-value for independent stationary walkers.
  These are the two [replica screens](../skills/mvmc-sampling/references/cli.md#interpret-the-screening-diagnostics)
  and the mean half shift of each observable, the joint reversal test
  of each arm and the mean shifts between two estimates. Estimates
  on the same walkers are compared in pairs, others as independent
  samples with separate variances.

A report on one ensemble warns when any of its tests passes the
two-sided three-sigma level of 0.0027. A timed comparison with controls
contains 38 tests and a 32-block audit 1,856. At 0.0027 each, chance
alone would hold about one sound comparison in ten and nearly every
sound audit. `chain-precision` and `chain-audit` therefore multiply
the smallest available p-value by the number of available tests and
compare the product with 0.0027. This Bonferroni bound holds for any
dependence between the tests. Both commands use the same function.
`significance` records the count, the smallest p-value and its label.
`local_warnings` in the comparison lists each test beyond three sigma
on its own. Those tests stay visible and decide only together.

The bound costs power. A single test must reach about 0.00007 in a
comparison and 0.0000015 in a 32-block audit. The reversal test
resolves p-values down to 1/65,536. It can decide a comparison and
cannot decide an audit alone. The four-SE bands of the validation
panel are separate requirements and stay unchanged.

### False alarms and detection on synthetic walkers

[calibrate.py](../skills/mvmc-sampling/scripts/calibrate.py) runs the
complete screen on autoregressive walkers of known statistical
inefficiency. The first series contained 75,000 stationary ensembles of
120 walkers with 3,072 visits and three observables. Two were Gaussian
with inefficiencies of 4 and 14 visits. The third had the skewed
distribution of a squared order parameter and an inefficiency of 21.
They give nine calibrated tests.

| Decision at 0.0027 | Fraction of stationary ensembles held |
|:---|---:|
| One given test | 0.0025–0.0035 |
| Any of the nine tests on its own | 0.0272 ± 0.0006 |
| All nine judged together | 0.0031 ± 0.0002 |

The joint decision held 10 of 4,000 stationary ensembles of 144 walkers
with 16,384 visits and inefficiencies of 6, 58 and 100.

The second series contained 1,000 ensembles per entry with a defect in
every observable. The table gives the fraction that the joint decision
found among 120 walkers with 3,072 visits.

| Defect | 3 | 4 | 5 | 6 | 8 |
|:---|---:|---:|---:|---:|---:|
| One walker displaced throughout, SD of a walker mean | | 0.41 | 0.87 | 0.99 | 1.00 |
| One walker displaced after the midpoint, SD of a walker mean | | 0.52 | 0.94 | 1.00 | 1.00 |
| All walkers displaced before the midpoint, SE of the ensemble mean | 0.58 | 0.94 | 1.00 | | |

A displacement of one walker by five SD moves the mean of 120 walkers by
less than half of its SE. The screen therefore finds a stray walker
before it matters. A common drift needs more care. The screen misses 42%
of the drifts of three SE. The validation panel below bounds such a bias
with many independent ensembles.

## Independent precision and warmup validation

Use `--validation-panel BLOCKS EXTRA` with `--controls` to run a
separate statistical experiment. No solver time from this mode qualifies
a speed comparison. For example, for the first 16 × 16 frozen state,

~~~sh
CUDA_VISIBLE_DEVICES=0 python3 benchmarks/bench.py chain-precision frozen \
  --control-build control --build candidate --out validation \
  --size 16 --chains 144 --threads 48 --warmup 512 --seed 12000000 \
  --local-parts 6 --visits 16384 2304 --targets 0.000055 0.000100 0.000125 \
  --controls --validation-panel 32 512
~~~

The two schedules start at the same seed within a block. The next
block advances the starting seed by the larger number of walkers. Both
executables must support the requested square traces. The main and
late means use equal-length windows offset by `EXTRA` visits of the
same chain. Each window of the candidate fits its own slopes on its
own walker means. Only the first window estimates the original budget.
The overlap is intentional for a paired warmup check. Never treat the
two windows as independent measurements. The journal binds every
complete block to its input, outputs and measured placement.

The control walkers do not depend on the candidate. To validate another
candidate against the same control, append `--control-panel DIR` with the
output of a completed panel. Its control build, environment, input,
layout and seeds must match. The driver repeats the first control block
and requires every walker mean and counter of the record. It then links
the traces of the other control blocks. The plan stores the identity of
the earlier panel, and the audit reads all traces again. No comparison
of times can reuse a control in this way.

The [panel analysis](../skills/mvmc-sampling/scripts/panel_statistics.py)
uses at least 32 independent blocks per state. Compare the sample
standard deviation of the **block means** against each SE target.
Separately, estimate the variance of one block mean from the scatter
of its independent walker means, average these variance estimates over
blocks, add four SE of that average and take the square root. Both
quantities must meet the same target. Neither is the SE of the grand
mean over all blocks.

Apply the same target to the absolute mean of each paired difference
plus four SE across blocks. Check candidate versus control, corrected
versus raw, and each arm after the warmup extension. The four-SE
bands are descriptive approximations. Short panels, unresolved
scatter, failed bounds or unresolved split R-hat produce an inconclusive
panel. The audit below judges the individual traces. The panel provides
additional evidence about repeatability and does not override a
single-run decision.

To revisit individual traces without launching another solver, use
the same analysis environment and a fresh output directory.

~~~sh
python3 benchmarks/bench.py chain-audit validation \
  --series-tool build/tool/mvmc_series --jobs 4 --out window-checks
~~~

This checks the original journal and artifact digests, verifies walker
means and recomputes autocorrelation, effective sample counts and split
warnings in both windows. Each block retains its individual records.
The audit is inconclusive when the panel is, when an ensemble has a
reason beyond the calibrated tests or when the smallest p-value over
all blocks [stays significant](#decide-a-report-with-many-tests).
`unresolved_ensembles` counts the ensembles that warn on their own
and `structural_ensembles` those with a reason beyond the tests.
The batched C estimator reads native binary64 rows with
`mvmc_series --rows ROWS COUNT` from a local pipe and emits one JSON
object per row. The scalar text interface remains available for older
builds. A failed stream invalidates the whole batch, including any rows
already written.
The `both` count is the intersection of walker labels in the two windows.
A repeated warning here shares observations with the first warning.
Parallel audit workers each read one complete block, so allow sufficient
memory. The audit does not modify the measured directory or run decisions.

## Timings with independent pilot fits

These trials compare the [earlier GPU solver](https://github.com/cohsh/mVMC/tree/7960fbbc8d96be14e32ae75fcc1fb004244e2c44)
and the [mixed sampler with conditional controls](https://github.com/cohsh/mVMC/tree/f0501cfc93b29e0b5189f82d320a054c780ec2cb)
on 30 December 2026. Both support concurrent initialization repairs.
The candidate revision predates the slopes fitted on the other
walkers. It fitted one set of slopes on a separate pilot run with
`--control-pilot SEED VISITS` and charged that run to the candidate.
Use the [hardware, software and three training groups](CHAINS.md#measured-training-runs)
of the 16 × 16 Hubbard experiment, with one NVIDIA GH200 120GB, 48 host
threads, one OpenBLAS thread and 144 walkers. Each input is the frozen
state after 120 updates. The third training group retains its original
plateau warning.

Use 512 discarded intervals and the same total energy and density
requests in both arms. The control keeps 16,384 visits per walker. The
candidate uses 6 local parts in 16 and keeps 2,304 visits after fitting
on separate 256-visit walkers. Each pilot seed range starts 2,000 above
the listed observation seed. The target SEs are 0.000055, 0.000100 and
0.000125 for the energy per site, double occupancy and squared
longitudinal order. For the first state and the linked revisions, use

~~~sh
CUDA_VISIBLE_DEVICES=0 python3 benchmarks/bench.py chain-precision frozen \
  --control-build control --build candidate --out paired \
  --size 16 --chains 144 --threads 48 --warmup 512 --seed 10000000 \
  --local-parts 6 --visits 16384 2304 --targets 0.000055 0.000100 0.000125 \
  --control-pilot 10002000 256
~~~

The table shows medians from six alternating pairs following a warmup
pair. The mixed total includes the pilot. Neither side required a host
repair at initialization. All three comparisons had split warnings.
**No equal-precision speedup is assigned to these runs.**

| Group | First seed | Control (s) | Pilot (s) | Mixed total (s) | Peak solver RSS (MiB) | Decision |
|---:|---:|---:|---:|---:|---:|:---|
| 0 | 10000000 | 17.601 | 2.213 | 6.834 | 2167 → 1128 | Inconclusive |
| 1 | 10100000 | 17.815 | 2.129 | 6.726 | 1922 → 1392 | Inconclusive |
| 2 | 10200000 | 17.649 | 2.117 | 6.706 | 1922 → 1388 | Inconclusive |

Within the mixed runs, the ratio of raw to adjusted between-walker
SE was 5.39–6.51 for double occupancy and 5.44–6.22 for magnetic
order. The same ratio for energy was only 1.01–1.03. These are
descriptive scatter estimates for identical visits. They exclude
timing effects and do not remove individual warnings.

### Isolating proposal staging

A separate paired test kept both proposal schedules and visit counts
identical within each pair. The comparison used the
[previous implementation](https://github.com/cohsh/mVMC/tree/f33e50bdc3824f568e70335a3f820ffd2cd9a32a)
and the mixed sampler above, on group 0, with 512 retained visits per
walker. The GPU staged a 33,024-byte panel of proposal products. The
same memory could not hold the full observation tile. Each of the six
timed pairs improved at each setting. Separate replays agreed on
accepted counts and on all ordered energy, density, spin and control
traces. The timed runs omitted trace output and conditional controls.

| Local fraction | Seed | Warmup intervals | Previous median (s) | Staged median (s) |
|---:|---:|---:|---:|---:|
| 12/16 | 7500000 | 256 | 2.530 | 2.437 |
| 6/16 | 9300000 | 512 | 2.164 | 2.086 |

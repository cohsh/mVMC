# From saved observations to a defensible error bar

## Establish equilibration

Use independent starts and seeds for the same frozen wave function. Compare
early and late bins of energy and a slower observable, such as a distant
spin correlation. For a grand-canonical state also check particle-number
visits. If the starts disagree, repeat with a longer `NVMCWarmUp` while
holding the production budget fixed. Persistent differences call for a check
of the allowed moves and reachable sectors. An acceptance fraction alone
cannot establish mixing.

## Choose a method supported by the data

| Available data | What can be inferred |
|---|---|
| One ordinary `zvo_out_*.dat` bin | The local-energy second moment and relative variance do not give the Monte Carlo uncertainty of the mean. Obtain independent replicates or ordered measurements. Check the denominator when the mean is near zero. |
| Ordered, equally sized bins from a continuing chain | Group consecutive bins within each chain into longer blocks. Check whether the standard error stabilizes while enough blocks remain. Autocorrelation inferred at this resolution is in bins. Lost within-bin lags cannot be reconstructed. |
| Independent equal-budget replicas | For each replica form the same estimator after warmup. Use the sample standard deviation of the replica estimates divided by the square root of the replica count. Retain all individual values, seeds and failed runs. |
| Per-sample traces | Keep chain boundaries. Analyze each observable separately. Inspect tails, repeated configurations, variance stability and block-length dependence. Compare estimated errors with the spread of independent replicas. |
| Stabilized Power-Lanczos output | Read the file header and [output convention](../../../doc/en/source/output.rst). The reported energy error is conditional on the fitted coefficients. Repeat both stages to measure variability from coefficient estimation. |

For the stabilized estimator, the existing
[statistics code](../../../src/mVMC/krylov_streaming_statistics.c) uses
statistical inefficiency `g = 2 τ_int` with a lower bound of one. For
8,192 saved observations on one chain and a hypothetical `τ_int = 4`,
the effective count is 1,024. A constant trace can reach the minimum
reported autocorrelation time while the sampler is frozen. The energy
effective count does not transfer to spin correlations or particle number.

For a reweighted ratio, preserve the joint numerator and denominator in
each block. Recompute the ratio after deleting each block when applying
the existing ratio jackknife. Averaged ratios alone cannot recover those
sums. Weight concentration and serial correlation are distinct effects.
If the support omits contributing configurations, collecting more observations
cannot recover their contribution. Check the [support discussion](../../../doc/en/source/algorithm.rst).

## Plan a production run

At fixed state and estimator, halving a standard error typically takes four
times the effective observations once the variance and mixing are stable.
Compare candidate intervals at matched wall time including measurement
cost. Use separate pilot and confirmation seeds, then confirm the chosen
budget on the slowest required observable. Report uncertainty, units, bin
length, independent chain count and which equilibration checks passed.

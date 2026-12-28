# Read an SR trajectory

Find the first suspect iteration by aligning the energy history, parameter
history and SR diagnostics using the configured output prefixes. With the
default names these are `zvo_out_001.dat`, `zvo_var_001.dat` in text mode
and `zvo_SRinfo.dat`. Read their [field definitions](../../../doc/en/source/output.rst).
On failure, check the exit code and stderr before using an existing
`zqp_opt.dat`. The [direct-solver test](../../../test/python/runtest_sr_exit_status.py)
deliberately verifies that a previous checkpoint can survive a failed solve.

| Evidence | Interpretation and next comparison |
|---|---|
| Flat energy and `Msize=0` | Inspect optimization flags and `optCut` first. If `diagCut` removed the remaining coordinates, check whether the corresponding log derivatives fluctuate over the sampled configurations. CG can legitimately skip an empty system. |
| Many cuts and almost no accepted moves | Check the proposed moves, sector constraints and distinct configurations before loosening the cutoff. A chain confined to one configuration can give a vanishing empirical covariance. |
| Direct solver reports a positive `DPOSV` status | The factorization encountered a non-positive-definite leading minor. Examine redundant directions and sample support. Compare a larger sample budget, then a positive diagonal shift with the budget fixed. A multiplicative shift cannot repair an exactly zero diagonal. |
| CG fails near the iteration limit | Inspect active dimension and the actual limit. Compare `NSRCG=1` with `NSRCG=2` at fixed data. Reproduce a smaller case with direct SR. A failure well before the limit calls for finite-value and conditioning checks first. |
| Negative CG `info` or a missing final SR row | Read the primary and fallback diagnostics. Negative status can survive a successful retry. Strict failure can stop before a row is written. Preserve the failure and avoid using a warn-and-continue result as the control. |
| Large oscillating updates despite successful solves | Track the absolute magnitude of `absRmax` and the affected coordinate. Compare a smaller positive `DSROptStepDt` at fixed sampling. A separate run with more samples tests whether the direction itself was noisy. |

In the [SR diagnostic](../../mvmc-sampling/scripts/diagnose.py) JSON,
`cg_negative_info_steps` counts rows with negative `info`. Zero means
that none were recorded. A direct solver has no such column and reports
`null`. Check the expected step count separately.

The [direct solver](../../../src/mVMC/stcopt.c) filters coordinates relative
to the maximum diagonal. Its real path can include virtual imaginary slots.
Compare physical coordinates after mapping the reported index. A zero
`sDiagMin` over all slots alone does not establish singularity of the retained
matrix. The extrema of the diagonal cannot determine its condition number.

For a residual audit, recompute the residual of the same retained,
regularized system. In [the 1.5.0 CG implementation](../../../src/mVMC/stcopt_cg_impl.c),
the unscaled stopping comparison uses the squared residual norm against
`DSROptCGTol² × Msize²`. The scaled path uses a preconditioned inner product.
Distinguish those criteria from a separately measured RMS residual.

Use the [Expert manual](../../../doc/en/source/expert.rst) to check supported
solver combinations. Keep a record of each single change and its effect on
the retained directions, update magnitude and independently measured energy.

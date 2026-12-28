# Key Changes from Upstream

This unofficial fork builds on the C solver in [mVMC 1.5.0](https://github.com/issp-center-dev/mVMC/tree/fbe4d1daeb152874e498d52a53259f3c6c0b290c).
The original methods and software are the work of the upstream mVMC developers.

- Real stochastic reconfiguration (SR) uses real moments throughout matrix assembly, reducing [workspace memory](src/mVMC/setmemory.c). See the [fixed-work comparison](BENCHMARKS.md).
- For balanced antiparallel pairs, [optional spin compression](benchmarks/README.md#discrete-spin-projection) preserves the input quadrature moments.
- [Streaming](benchmarks/README.md#streaming-diagnostics) keeps two configurations for unblocked serial real SR or fixed-state measurements. It shares full factorizations and preserves every visit. See [fixed-state memory and timing against the previous solver](docs/data/2026-12-28-large-c8ac46ab60c14aa1.json) and [against upstream](docs/data/2026-12-28-large-cc6e818c3a61da7b.json).
- [Optional charge inversion](benchmarks/README.md#charge-inversion-at-half-filling) exchanges empty and doubly occupied sites in half-filled real measurements. It reduced the scatter of density estimates across 12 chains in the 8×8 example. The upstream sampler missed the precision target, leaving the time ratio unresolved.
- [Sample-space SR](benchmarks/README.md#stored-sr-columns) can now use the original direct inputs. For real single-rank runs with stored derivatives and at least twice as many active directions as samples, `sr-auto-direct` checks the original equation and retries rejected steps with dense SR. See [trajectory and precision checks](benchmarks/SAMPLE_SR.md) and the [combined large run](docs/data/2026-12-28-large-4280f7a005e22648.json).
- Fixed-spin single-electron proposals and real transfer energies [sum only affected correlation terms](src/mVMC/projection.c) in index order for large tables without doublon–holon factors. Only accepted moves update the chain. See the [full recount test](test/projection_update_unit.c) and [fixed-state timings](docs/data/2026-12-28-large-3da7ba6b5b86ffca.json).
- [Paired pivots](src/mVMC/include/small_skew.h) can compute the Pfaffian and inverse together for real spin-major matrices up to order eight. The [cofactor tests](test/full_skew_recovery_unit.c) check signs, both inverse products and fallback to the full factorization. See the [incremental comparison](docs/data/2026-12-28-standard-2c19dd0254e18877.json) and [combined options against upstream](docs/data/2026-12-28-standard-dde38c5a1b6e8e1c.json).
- [Single-rank SR-CG](src/mVMC/stcopt_cg_impl.c) writes covariance products directly to the output vector. Eligible [large serial real solves](benchmarks/README.md#isolate-an-experimental-algorithm) reuse eight derivative columns at a time and check the residual at full width. See the [comparison with the prior default](docs/data/2026-12-28-large-2ab6f66749675851.json) and [upstream comparison](docs/data/2026-12-28-large-3da7ba6b5b86ffca.json). Check iteration counts when changing BLAS libraries.
- [Real canonical rebuilds](benchmarks/README.md#isolate-an-experimental-algorithm) can use a half-size determinant when both occupied same-spin blocks vanish exactly. Singular and ill-conditioned blocks retain the full skew treatment.
- MPI ranks retain only their assigned samples in canonical runs without BackFlow or Lanczos corrections.
- Ordinary fixed-spin sampling and SR with antiparallel pairs retain configurations with [singular projection components](skills/mvmc-validation/references/dimer.md) when the total amplitude is nonzero. This path excludes BackFlow and Lanczos.
- Shared real and complex Pfaffian row updates fix an Intel oneAPI crash for general orbitals. Rebuilds rescale uniformly tiny complex matrices and reject nonfinite inverses.
- Log-domain Metropolis decisions avoid overflow. Ordinary measurements and SR reject incomplete batches before reporting observables or solving the system.
- Direct Green functions preserve spin labels, including paired spin flips at fixed spin projection. Ordinary real measurements with real projection weights and fixed-spin real SR without optimized translations can use the real inverse directly.
- Stabilized Lanczos estimators work with either block-update build setting. Selective repair uses immediate inverse updates.
- [Research tools](skills/README.md) check inputs and restarts, diagnose SR and sampling, extract correlations and compare costs at a specified statistical precision.
- [Versioned benchmarks](benchmarks/README.md) compare the C solver directly with upstream mVMC 1.5.0. Daily checks can reuse a stored control. Published comparisons measure both revisions together.

See the [changelog](CHANGELOG.md) for compatibility details.

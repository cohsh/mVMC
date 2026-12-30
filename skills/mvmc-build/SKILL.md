---
name: mvmc-build
description: Configure and diagnose CPU and optional CUDA builds of mVMC, identify dependency, ABI, MPI and OpenMP problems, and verify which tests can actually run.
---

# Build and check mVMC

Work from a source checkout. Keep each compiler, MPI and integer ABI combination
in a separate build directory. Use the selected machine's supported toolchain
and an authorized allocation for builds and runs.

For benchmark tests, check the [pinned Python dependencies](../../benchmarks/README.md#benchmark-dependencies)
before configuring. Use the same interpreter for CTest and the driver.
On offline workers provision the matching release once and disable
`MVMC_FETCH_BENCHMARK_TOOLS`. Keep older installations for resumed runs.

1. Check `git submodule status` in a checkout. A leading minus means a missing
   checkout and a plus means a different revision. A parent source archive can
   contain empty dependency directories. Inspect `src/StdFace/CMakeLists.txt`
   and `src/pfapack/fortran/CMakeLists.txt` before configuring offline.
2. For a GCC and LAPACK reference build with the pinned sources already present,
   run the following from the repository root. Choose parallel build concurrency
   for the available memory.

   ```sh
   cmake -S . -B build -DCONFIG=gcc -DGIT_SUBMODULE_UPDATE=OFF \
     -DTesting=ON -DUSE_GEMMT=OFF -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
   cmake --build build
   python3 skills/mvmc-build/scripts/check_build.py build Version_Option SerialMPI_Unit
   ```

3. Inspect the selected BLAS, actual MPI and OpenMP compiler flags, and linked
   libraries on the execution host. Compare `vmcdry.out -v` and `vmc.out -v`.
   `SerialMPI_Unit` exercises the serial interface even in an MPI build.
   For MPI, request `Version_Option_mpi` and `HubbardChain_mpi` explicitly.
   The helper checks selection without running tests unless given `--run`.
   Use the [regression guide](../mvmc-validation/references/regression.md)
   for staged coverage, CTest parallelism and test cost comparisons.
4. For a no-MPI control add `-DCMAKE_DISABLE_FIND_PACKAGE_MPI=ON` and
   `-DUSE_SCALAPACK=OFF` in a fresh build directory. Compare output for the
   same logical chains and seeds. See [validation](../mvmc-validation/SKILL.md).

## Check optional CUDA measurements

The default build needs no CUDA toolkit. For a separate build of the same
source, add `-DMVMC_CUDA=ON` to step 2 with CMake 3.17 or newer, the CUDA
runtime and cuBLAS. Use `-DCUDAToolkit_ROOT` if discovery is ambiguous.
With testing enabled, check the CPU fallback first. Run the CUDA group
only on an allocated GPU. Leave CUDA and experimental SR switches unset in the parent process.
For [fixed-order validation](../../benchmarks/README.md#separating-arithmetic-drift-from-solver-error),
add `-DMVMC_CUDA_ORDERED=ON` with a CUDA compiler suitable for the device.
Rebuild both test and solver executables before comparing results.

```sh
python3 skills/mvmc-build/scripts/check_build.py build-cuda ProjectedDimer_NoDevice --run
python3 skills/mvmc-build/scripts/check_build.py build-cuda --area cuda --run
```

The same tests cover [sample-space SR](../../benchmarks/README.md#cuda-sample-space-sr).
Check the upper triangle against independent column products and confirm
that the hidden-device dimer reports CPU fallback.

For [SR-CG](../../benchmarks/README.md#cuda-sr-cg-verification),
`SRCG_Product_CUDA` checks repeated products after overwriting the host
columns. The dimer tests cover real and complex updates, both CG modes,
the analytic solution and the CPU reference. Check both CPU replay
and independent GPU updates, including the hidden-device fallback.

For [whole-chain execution](../../benchmarks/CHAINS.md), use the same
hopping build with immediate updates. Verify `InitialSample_Unit` and
both CUDA dimer checks. Build `mvmc_series` for statistical diagnostics.

For [single-hop products](../../benchmarks/README.md#cuda-hopping-products),
add `-DMVMC_CUDA_HOPS=ON` and use immediate updates. The device tests
check both inverse orientations, reuse after consecutive accepted hops,
host rebuilds, singular configurations and recovery from bad products.
Leave all device switches unset when running the test driver.

For batched matrix reconstruction, set `MVMC_CUDA_BATCH=1` for the solver
process only. Start with a single rank, one visible GPU and a real state
with fixed particle number and spin. This option batches double precision
LU and inversion when the occupied same-spin blocks vanish. It supports
fixed parameters and direct SR with `NSRCG=0` and fixed translation
weights. CG keeps the full skew reconstruction. With this switch alone,
sampling, projection, observables and accumulation stay on the CPU.
Leave `MVMC_PAIR_DETERMINANT` and `MVMC_STREAM_FIXED` unset since both
CPU options take precedence.

Check `accelerated` and `fallback` counts on standard error with the
[batch audit](../../benchmarks/README.md#cuda-measurement-diagnostics). A successful
exit alone gives no evidence of GPU execution. Unsupported modes, oversized
projection groups, numerical rejection or a device failure use the CPU.
The dimer check verifies the counts and all reported observables with the
same chain. The matrix check exercises pivot exchanges and both inverse
residuals. These are correctness checks. Include transfers and setup in
any timing, and keep GPU trials separate from the fixed CPU suites.

## Compare release inventories

Use two complete builds of the same revision with matching optional
features. Disable MPI discovery in the serial reference and enable it in
the other build. The command below checks reactivated tests, new
registrations and MPI launch modes under shared test names.

```sh
python3 skills/mvmc-build/scripts/check_build.py build-mpi --mpi-against build-serial --json
```

Add `--run` inside the allocation for a focused MPI run. Check the JSON
status, exit code and actual rank counts in the solver output.
A label or name suffix alone misses some cases. Use one CTest process
per build directory so fixtures can share resource locks.

If multi-rank checks run but their single-process references fail in
`MPI_Init`, use `MVMC_MPI_SINGLETON=1` for the MPI build. Drivers using
`solver_command` will explicitly launch one rank for the reference.
Keep the same inputs and numerical tolerances. When several launchers
share a node, inspect CPU binding if unrelated tests time out together.

## Diagnose the first failure

- A C compiler alone is insufficient. The [build](../../CMakeLists.txt) enables
  Fortran and C++. Check the Fortran ABI and BLAS integer width before treating
  an invalid leading dimension as a physical problem.
- `PFAFFIAN_BLOCKED=ON` can turn GEMMT back on. Check the provider and
  [BLIS artifact selection](../../download_blis_artifact.cmake) before using
  a disconnected environment. Record the effective options.
- If `MVMC_GC_REFINEMENT=ON` fails, check both development headers and both
  libraries for GMP and MPFR on the build node. Login and compute nodes may
  differ. With AUTO, record the detected backend. For a build expected to
  include refinement, add `--refinement on` for MPI or `--refinement off`
  for serial. Both use the [CI inventory check](../../test/python/check_gc_refinement_inventory.py).
  The argument selects the expected MPI configuration. It does not toggle
  refinement or select additional tests to execute.
- If single-process MPI initialization fails but launched ranks work, compare
  MPI runtime versions, the launcher's allocation integration, singleton
  support and the accessibility and length of the temporary directory.
  Keep temporary files within the permitted job storage.
- If an OpenMP speedup is missing, inspect effective team size and nested BLAS
  threads. Some real multi-projection BackFlow runs explicitly select one thread.

If only complex blocked updates disagree, follow the
[BLAS interface diagnosis](references/complex-blas.md). It uses a strided
complex product and checks agreement across unequal projection partitions.

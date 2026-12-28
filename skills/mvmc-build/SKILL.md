---
name: mvmc-build
description: Configure and diagnose an mVMC CPU build, identify dependency, ABI, MPI and OpenMP problems, and verify which tests can actually run.
---

# Build and check mVMC

Work from a source checkout. Keep each compiler, MPI and integer ABI combination
in a separate build directory. Use the selected machine's supported toolchain
and an authorized allocation for builds and runs.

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
4. For a no-MPI control add `-DCMAKE_DISABLE_FIND_PACKAGE_MPI=ON` and
   `-DUSE_SCALAPACK=OFF` in a fresh build directory. Compare output for the
   same logical chains and seeds. See [validation](../mvmc-validation/SKILL.md).

## Compare release inventories

Use two complete builds of the same revision with matching optional
features. Disable MPI discovery in the serial reference and enable it in
the other build. The command below checks reactivated tests, new
registrations and MPI launch modes under shared test names.

```sh
python3 skills/mvmc-build/scripts/check_build.py build-mpi --mpi-against build-serial --json
```

Add `--run` inside the allocation. The JSON describes the selection.
Check the exit status and CTest results separately for execution, skipped
cases and failures. Verify actual rank counts in the solver output.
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

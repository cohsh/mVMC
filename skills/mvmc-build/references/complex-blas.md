# Real tests pass and complex blocked updates diverge

A useful signature is agreement for real examples with a large imaginary
energy or a changed trajectory only for complex examples. First freeze the
initial files, seed, MPI groups, thread count and projection rows. Record
the first different acceptance decision before examining the final SR step.

## Inspect the interface

With a configured CMake build and the solver on the same host, inspect the
following files when using Makefiles. For other generators use the verbose
build output and the compiler command database.

```sh
grep -Ei 'BLAS|LAPACK|PFAFFIAN_BLOCKED' build/CMakeCache.txt
cat build/src/mVMC/CMakeFiles/vmc.out.dir/link.txt
cat build/src/pfupdates/CMakeFiles/pfupdates.dir/flags.make
```

The last file exists only when the blocked updater was built. On Linux
inspect the resolved libraries with `ldd build/src/mVMC/vmc.out`. On macOS
use `otool -L`. Check the libraries in the runtime environment as well as
the requested vendor. Linking both the GNU and Intel Fortran interface
libraries of oneMKL can leave resolution dependent on link order.

The C++ wrapper uses an **unconjugated** complex dot product in the update.
The GNU Fortran interface returns its value, while the Intel interface
takes an extra result address. The top-level CMake configuration decides
which convention to use. Changing the BLAS integer width is a separate
decision. Reconfigure a fresh directory if the interface changes.

## Test the diagnosis

Run from the build directory with testing enabled.

```sh
ctest --output-on-failure --no-tests=error -R '^Pfapack_Interface_Unit$'
ctest --output-on-failure --no-tests=error -R '^QPSplit_.*_mpi$'
```

The second command requires an MPI build and a launcher with four ranks
available. The [interface test](../../../test/pfapack_interface_unit.cc)
checks a strided product with an exact complex result. The projection tests
compare individual iterations across partitions including empty slices.
They can miss an error shared by all partitions. Compare real and complex
model regressions too. For a causal claim change the linked interface,
wrapper selection and update mode separately and retain each result.

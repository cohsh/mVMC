---
name: mvmc-development
description: Trace and change the mVMC C solver. Use for debugging a divergent trajectory, adding an observable or update path, and reviewing changes across arithmetic and MPI variants.
---

# Trace an mVMC change

Start with a saved input, initial parameters and seed. Record the source revision,
actual rank groups, threads, linked libraries and relevant options. Compare one
change at a time. For a changed observable, keep the state fixed before running
a new optimization.

## Find the production owner

| Question | Starting point | First invariant |
|---|---|---|
| Which definitions are active? | [Reader](../../src/mVMC/readdef.c) and [parameter setup](../../src/mVMC/parameter.c) | Counts, spin conventions and parameter order after overrides |
| Which C path runs? | [Dispatch](../../src/mVMC/vmcmain.c), [included files](../../src/mVMC/include/vmcmain.h) and [compiled sources](../../src/mVMC/CMakeLists.txt) | Check the actual preprocessor flags and the selected orbital and arithmetic modes |
| Where did two chains diverge? | [Move selection](../../src/mVMC/vmcmake.c), [projection](../../src/mVMC/qp.c) and [matrix rebuild](../../src/mVMC/matrix.c) | Same proposed move, draw, signed amplitude, weight and rollback |
| Which estimator changed? | [Ordinary measurements](../../src/mVMC/vmccal.c) and [Green functions](../../src/mVMC/calgrn.c) | Full ordered labels, sector, weight and sample identity |
| Why did a parameter move? | [Direct SR](../../src/mVMC/stcopt.c), [CG](../../src/mVMC/stcopt_cg_impl.c) and [reductions](../../src/mVMC/average.c) | Same valid columns, active map, diagonal shift and true residual |

A source included by a header may already be in the main translation unit.
Check both the includes and CMake before adding an object. Verify which tests
compile the source independently. Retain a separate numerical oracle where
the test depends on its independence.

## Work a discrepancy backwards

For a Pfaffian discrepancy, start with the existing partial-singularity
fixture and the full-skew recovery test. From a configured test build run

```sh
ctest -V --no-tests=error -R '^(ClassicPfaffianLegacyExecutionAB_Unit|FullSkewRecovery_Unit)$'
```

Identify the first different component and whether its inverse exists.
An individual component can vanish while the projected total remains finite.
A test that records a legacy failure is evidence of the failure mode.
Check the expected status before reporting a successful scientific result.

For a new transition, test the forward and reverse proposal probabilities,
particle and spin constraints, rejected-state identity and the RNG position.
For an observable, exercise repeated indices and spin exchange in an enumerated
Fock basis. For a parallel change, test empty and uneven component and sample
ranges. Preserve diagnostic evidence before re-running.

Use [validation](../mvmc-validation/SKILL.md) to choose independent controls.
Document the smallest reproducible input and which variants were exercised.

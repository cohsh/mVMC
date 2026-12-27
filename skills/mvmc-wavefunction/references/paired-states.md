# Paired-state checks

## Converting an opposite-spin pair

In the [four-site grand-canonical ring](../../../samples/GrandCanonical/AntiParallel),
the anti-parallel table directly supplies the signed up-down pairing matrix
`F`. The general form uses the antisymmetric difference of its two ordered
entries. For an antisymmetric encoding, assign `F/2` to the up-down entry,
its negative to the reverse entry and zero to equal-spin pairs. Check the
index and sign tables before translating parameter values.

In a fixed even particle sector a uniform nonzero multiplier of the pair
matrix changes the overall normalization and phase. Across sectors the
multiplier is raised to the number of pairs, so it changes relative
amplitudes. When converting, compare a two-particle amplitude relative to
the vacuum and a four-particle amplitude in the same convention. Inspect
particle-number moments and anomalous observables after sampling. The
general grand-canonical input requires `2Sz -1`, while the anti-parallel
one requires `2Sz 0`.

## Distinguish spin projection from a fixed spin component

For the supported anti-parallel spin projection, `NSPStot` specifies the
target total spin S. `NSPGaussLeg = 1` omits the rotation integral, even
if a target was supplied. Compare increasing quadrature orders at fixed
parameters before reoptimizing. Check a spin-sensitive observable as well
as energy. The [finite-spin example](../../../samples/GrandCanonical/FiniteSpin/S1/modpara.def)
uses `2Sz 0`, `NSPStot 1` and 16 nodes. The latter is an example grid.

General pairing does not enable this spin integral. Examine the reader
messages for an adjusted grid or an unsupported combination. The spin
Jastrow factor uses the difference between up and down occupancies, twice
the local spin component. It can change the total-spin content. The
grand-canonical spin-projection path rejects this factor.

## Diagnose a vanishing projected state

1. Look up active transformation indices from zero through
   `abs(NMPTrans) - 1` in `TransSym`. Check permutations, signs, weights
   and compatibility with the orbital classes. A negative `NMPTrans`
   enables the antiperiodic sign convention. Inspect the hopping phases
   separately.
2. Inspect the [momentum example](../../../samples/GrandCanonical/MomentumProjection/qptransidx.def).
   The four weights are proportional to `1, -1, 1, -1`. A configuration
   giving identical amplitudes under these transformations cancels exactly.
   The vacuum and fully occupied state vanish in this example. Its
   [starting sector](../../../samples/GrandCanonical/MomentumProjection/modpara.def)
   has four electrons. Increasing warmup cannot restore a projected-out state.
3. For an interior configuration compare the signed components and their
   weighted sum. A zero component can coexist with a finite sum. Near
   cancellation warrants an independent higher-accuracy check before
   classifying a node. Never remove an inconvenient component to continue.

## BackFlow control

Use both `BFRange` and `BF` as in [the multiple-translation fixture](../../../test/python/data/BackFlow_Optimization_Real_MultiQP/namelist.def).
Set the first BackFlow coefficient to one and all others to zero for the
identity comparison. Setting every coefficient to zero also removes the
base orbital term. Hold the other coefficients, signed boundary maps and
configurations fixed. Check that each active translation preserves the
neighbor range, shell and boundary signs. Keep `NSPGaussLeg = 1` for this
BackFlow path.

The following test selection checks the opposite-spin and momentum
examples and the exact cancellation at the vacuum boundary. Run from the
repository root with `MVMC_BUILD` set to the test-enabled build directory.

```sh
(
  cd "${MVMC_BUILD:?}" || exit 1
  ctest --output-on-failure --no-tests=error \
    -R '^(GC_AntiPair_Sample|GC_MP_Sample|GC_MP_Vacuum_K)$'
)
```

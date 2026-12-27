# Input cases and failure diagnosis

## Generate an antiperiodic grand-canonical case

The supplied [conversion program](../../../samples/GrandCanonical/APBC_chain/make_gc_apbc_input.py)
is specific to its four-site chain. From the repository root, use the same
absolute build and run directories as in the input skill.

```sh
(
  set -eu
  example=samples/GrandCanonical/APBC_chain
  case_dir=$(mktemp -d "${MVMC_RUNS:?}/apbc.XXXXXXXX")
  printf '%s\n' "$case_dir"
  TMPDIR="$case_dir" python3 "$example/make_gc_apbc_input.py" \
    "${MVMC_BUILD:?}/src/mVMC/vmcdry.out" "$case_dir/expert"
  cat "$case_dir/expert/namelist.def" "$case_dir/expert/modpara.def"
)
```

Expect one active orbital form, `OrbitalGeneral`, with `2Sz -1`,
`NGrandCanonical 1`, `NGCInitNelec 4` and `NMPTrans -1`. Inspect the
signed orbital table and the hopping across the seam. The converter keeps
these signs from StdFace. A second sign change would alter the model.
The starting particle number only selects the initial sector.

## Diagnose mismatches

| Symptom | Check first |
|---|---|
| The sublattice is rejected | Verify that the chosen subcell tiles the lattice including its basis. Changing `Wsub` or `Lsub` also changes parameter sharing. |
| Unexpected filling in a canonical case | With `Ncond` specified, the number of pairs is half the sum of itinerant electrons and localized spins. This sum must be positive and even. A pure localized spin system has `Ncond 0`. |
| A coefficient is imaginary | Verify Hermitian partners, boundary phases and the active orbital type. For an ordinary Hubbard chain with a 90-degree twist use `ComplexType = 1`. Discarding the imaginary part changes the hopping. |
| Edits appear to have no effect | Inspect comments and filenames in the active namelist, check the working directory, and confirm whether another Standard run regenerated the case. |
| A restart reads a different state | Compare the last record, parameter map, ordering and effective `In*` files. The text format uses two moment triplets followed by parameter triplets. A complete record can still belong to a different parameterization. |
| A custom operator is rejected | Check creation and annihilation order, spin labels, total spin change, and whether the requested estimator is direct or a product of local estimators. |

For a test-enabled build, the following cases exercise the supplied converter,
definition counts, projection parser and restart handling. Inspect the CTest
inventory for missing or disabled cases before interpreting the result.

```sh
(
  cd "${MVMC_BUILD:?}" || exit 1
  ctest --output-on-failure --no-tests=error \
    -R '^(GC_AP_StdFaceExample|Expert_Definition_Counts|ProjectionParserContract|TextRestart_Records)$'
)
```

These fixtures test the reader and generator. A new research input still
needs its own checks of physical conventions and effective definitions.

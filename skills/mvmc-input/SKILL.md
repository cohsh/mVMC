---
name: mvmc-input
description: Prepare or diagnose Standard and Expert input for the mVMC C solver. Use for StdFace conversion, particle or spin sectors, definition files, boundary conditions and restart compatibility.
---

# Prepare a reproducible mVMC input

Record the intended lattice, site ordering, bonds, filling, spin sector, boundary
phases and requested observables before choosing a template. Start with a
[Standard example](../../samples/Standard) for a supported model and lattice.
Use Expert definitions for custom operators, index maps or variable particle
number. Preserve a supplied Expert case and edit a separate copy.

## Generate and inspect

Run from the repository root. Set `MVMC_BUILD` to the absolute CMake build
directory and `MVMC_RUNS` to an existing writable directory for new runs.

```sh
(
  set -eu
  src=$PWD
  case_dir=$(mktemp -d "${MVMC_RUNS:?}/square.XXXXXXXX")
  printf '%s\n' "$case_dir"
  cd "$case_dir"
  "${MVMC_BUILD:?}/src/mVMC/vmcdry.out" "$src/samples/Standard/Hubbard/square/StdFace.def"
  cat namelist.def modpara.def
)
```

Expect eight sites, eight itinerant electrons, `2Sz 0` and 500 optimization
steps. Check the **generated** seed, spin quadrature, translation count and
update path. Defaults can differ between the Standard generator and Expert
reader. On this short periodic lattice, account for neighbors that coincide
when comparing hopping coefficients with a separate Hamiltonian.

Follow the active entries of `namelist.def` from the run directory. Check
declared counts, site and spin ranges, parameter classes and optimization
flags against the [Expert formats](../../doc/en/source/expert.rst). A class
count can be smaller than the number of site pairs. Preserve the input,
generated definitions and subsequent changes together.

## Choose the next action

- `vmcdry.out` generates definitions. The solver reads and cross-checks them
  when running `vmc.out -e namelist.def` in the case directory. Run this only
  when a calculation is intended. `vmc.out -s` regenerates files and can
  replace manual edits.
- For a fixed-state measurement, use `NVMCCalMode 1` in a fresh compatible
  case and pass the saved parameter file after `namelist.def`. Check the
  ordering of all parameter classes and any `In*` overrides. The solver
  applies these after the command-line parameter file.
- For changing particle number, use `NGrandCanonical 1` in Expert mode.
  Standard model names ending in `GC` relax spin conservation while retaining
  fixed particle number. See [the conversion and diagnostic cases](references/cases.md).

Use the [Standard manual](../../doc/en/source/standard.rst) for generator
keywords and [readdef.c](../../src/mVMC/readdef.c) for the active reader.
Report the first failing file, row or inconsistent setting and the smallest
change that preserves the requested physics.

## Check without sampling

With a build that provides `vmc.out --check`, run either command from the
repository root. Both use the solver's production reader.

```sh
python3 skills/mvmc-input/scripts/check_input.py --build "${MVMC_BUILD:?}" \
  --work-root "${MVMC_RUNS:?}" --standard samples/Standard/Hubbard/square/StdFace.def
python3 skills/mvmc-input/scripts/check_input.py --build "${MVMC_BUILD:?}" \
  --work-root "${MVMC_RUNS:?}" --expert samples/GrandCanonical/MomentumProjection/namelist.def \
  --initial samples/GrandCanonical/MomentumProjection/initial.def --json
```

Standard generation runs in a temporary directory. Expert paths resolve
from the namelist directory, and `--initial` resolves from the invocation
directory. Use `--opt-trans` for the solver's `-o` mode. A direct Expert
check in the case directory is `vmc.out --check -e namelist.def initial.def`.
Omit the last argument when no restart is intended.

Exit 0 means the reader accepted the case, 1 means the check failed, and 2
means it could not verify the case. Inspect warnings and the effective
settings, including any adjusted quadrature. Check mode stops before
sampling, numerical factorization and ordinary output. Reader acceptance
does not certify every field, output permissions or physical validity.

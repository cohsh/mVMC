# From measured Green functions to a spin correlation plot

Run commands from the repository root. Use a separate, complete measurement
directory with its original definitions, geometry and output files.
Standard mode with `OutputMode = "correlation"` requests the operator
indices used by [greenr2k](../../../tool/greenr2k.F90). Preserve their order.
The utility maps results by the positions of rows in the definition files.

## Reproduce the four-site chain example

With a testing build in `build`, the [tool regression](../../../test/python/runtest_greenr2k.py)
generates a small measurement and runs the transform. Its random initial
parameters and short sampling schedule serve only to check the workflow.

```sh
python3 skills/mvmc-build/scripts/check_build.py build \
  Greenr2k_Tool Greenr2k_TwistedBoundary --run
run=build/test/python/work/Greenr2k_Tool/normal
python3 skills/mvmc-analysis/scripts/check_example.py "$run/output"
python3 skills/mvmc-analysis/scripts/extract.py corr "$run/output/zvo_corr.dat" \
    --channel S.S --orbitals 1 1
```

The [example check](../scripts/check_example.py) compares the extracted
spin channel to the fixed single-orbital columns, checks the local number
operator identity and rejects malformed records. Add `--svg` to the check
to exercise rendering with Matplotlib.

Expect five path points. For this single orbital pair the real and imaginary
values occupy columns 12 and 13, with file-based standard errors in 24 and
25. The extractor prints path distance followed by these four values.
The orbital numbers in the header start at **one**. Record both indices
when there is more than one orbital.

## Analyze a new run

Set `run` to the measurement directory. For an existing square-lattice
geometry without a path, create a fresh geometry copy with the example
path below. If the geometry already contains a path, pass that file
directly. Use the [geometry format](../../../doc/en/source/fourier/format.rst)
to choose nodes in the reciprocal basis of the actual cell.

```sh
green="$PWD/build/tool/greenr2k"
(
    cd "$run" || exit 1
    set -eC
    cat geometry.dat > path.dat
    printf '\n4 20\nG 0 0 0\nX 0.5 0 0\nM 0.5 0.5 0\nG 0 0 0\n16 16 1\n' >> path.dat
    "$green" namelist.def path.dat
)
```

For the default output names, export a table and draw the real part using
the tick positions produced by the utility. Run this example in a fresh
directory with a trusted, locally generated `kpath.gp`.

```sh
python3 skills/mvmc-analysis/scripts/extract.py corr "$run/output/zvo_corr.dat" \
    --channel S.S --orbitals 1 1 > "$run/spin.tsv" &&
(cd "$run" && gnuplot <<'PLOT'
set terminal svg size 840,480
set output "spin.svg"
load "kpath.gp"
set xlabel "Reciprocal path distance"
set ylabel "Re S.S (orbital 1, 1)"
plot "spin.tsv" using 1:2 with linespoints title "mVMC"
PLOT
)
```

## Diagnose unexpected curves

- **Missing indices.** Check `OneBodyG`, direct `TwoBodyG` and each numbered
  partner file. Restore the corresponding measurement definitions or rerun
  with the required terms. Incomplete index coverage can stop the tool.
- **Unexpected scale.** The transform subtracts a density product from the
  density channel. It divides the spin and density transforms by the number
  of cells and uses a different normalization for the one-body channels.
  Check these conventions before comparing peak heights across sizes.
- **Twisted boundaries.** A single fermion carries the boundary phase.
  Local spin and density operators are neutral. The
  [twist regression](../../../test/python/runtest_greenr2k_twist.py)
  distinguishes the two. Off-diagonal orbital entries can be complex.
- **Vanishing errors.** The utility writes zero errors with one input bin.
  With multiple bins it computes errors from their dispersion, which can
  underestimate uncertainty if consecutive bins are correlated. Check
  independent runs or block stability before plotting uncertainty bars.
  Retain the original real-space data for high-precision comparisons because
  the transformed table is written with limited precision.

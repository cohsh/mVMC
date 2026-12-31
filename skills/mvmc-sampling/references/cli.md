# Inspect one sampling experiment

Run these examples from the repository root. Replace the paths with the
actual data. The command reads existing files and writes to standard output.
Add `--json` after a subcommand to emit one strict JSON object. Exit code 2
indicates a usage or input error. For a valid report, inspect `status` and
`reasons` even when the process exits successfully.

```sh
diagnose=skills/mvmc-sampling/scripts/diagnose.py
python3 "$diagnose" acceptance output/zvo_time_001.dat
python3 "$diagnose" replicas seed17/zvo_out_001.dat seed43/zvo_out_001.dat \
    --seeds 17 43 --target-se 0.001 --json
```

The acceptance summary weights each printed rate by its proposal count.
Rates are rounded in the log. A null rate means no recorded trials.
For `replicas`, supply a single ordinary fixed-state energy bin from each
independent equal-budget run. The result uses the real total energy,
in its input units. The uncertainty is the standard error across runs.
Distinct seed labels alone do not guarantee independent streams. Check the
MPI grouping, run provenance, equilibration and target state separately.

## Ordered chains

Build the small `mvmc_series` executable in a configured CMake tree.
It calls the same C estimator as the solver. Use the updated checkout
with its test helpers available.

```sh
export BUILD_DIR="${BUILD_DIR:-build}"
cmake --build "$BUILD_DIR" --target mvmc_series
python3 "$diagnose" bins output/zvo_out_*.dat --discard 2 --json
python3 "$diagnose" trace chain17.txt chain43.txt --seeds 17 43 \
    --discard 100 --target-se 0.001 --json
```

Use `--series-tool PATH` to select another build. Supply consecutive,
equal-sized files in chronological order to `bins`, one six-field
energy row per file. It estimates the correlation of bin means in units
of bins. For `trace` each file must contain one finite scalar per line
from a single chain, recorded at a fixed interval. The caller supplies
these traces. Ordinary energy summaries cannot recover individual draws.
Multiple trace files require equal retained lengths and distinct seeds.
Discard counts apply to each input chain, in the selected lag units.
Only use unweighted series for these examples.

## Interpret the screening diagnostics

- The C estimator provides the statistical inefficiency and the population
  variance. The reported SE uses the sample variance divided by the
  effective count. Fewer than eight retained or effective observations,
  constant series and unresolved lag truncation return inconclusive
  estimates. Eight is a screening floor. Much longer chains may be necessary.
- The split comparison uses equally long early and late portions. A shift
  exceeding three times the quadrature sum of their estimated errors flags
  possible drift. For a single series this withholds the estimate.
  Adjacent portions can remain dependent. This screen cannot establish
  equilibration or a formal significance level. If either half lacks a
  usable error estimate, the precision decision stays open even when a
  full-series estimate is available.
- Several traces are judged as one family. A trace beyond three of its
  own errors keeps the `possible drift` label and the estimate. Among
  144 stationary traces at least one such label is expected in about one
  ensemble in three, for each observable. Instead each trace is cut into
  eight consecutive parts. `extreme_mean` asks whether one trace stays
  above or below the others throughout. `extreme_shift` asks whether one
  trace changes between its halves unlike the others. Each p-value is an
  exact count over every choice of one value per part. It assumes no
  distribution and allows for both tails and for the selection among
  traces. A value below 0.0027 withholds the estimate.
- The count treats the parts of one trace as independent, so check split
  R-hat first. An unusual part alone does not single out a trace, since
  any trace could have drawn it. A displacement must persist over about
  three parts. Two traces cannot reach the level.
- For independent traces compare the SE across replica means to the
  prediction from within-chain errors. A discrepancy above a factor of
  three merits inspection of sectors, starting states and thermalization.
  The requested SE applies to the combined mean for multiple replicas.
  Recheck conclusions with independent production seeds.

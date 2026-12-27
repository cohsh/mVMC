---
name: mvmc-analysis
description: Extract mVMC energy histories, real-space Green functions and structure factors as JSON or TSV, plot SVG figures and diagnose unexpected momentum profiles from greenr2k.
---

# Analyze mVMC output

Identify the effective ModPara file through the run's namelist. Resolve
`OutputDir`, `CDataFileHead`, `CParaFileHead` and the data indices before
selecting files. For ordinary measurement expect `NDataQtySmp` bins starting
at `NDataIdxStart`. Check the exit status and complete bin inventory. Mixing
old bins into a new run can produce a plausible curve with the wrong state.

## Extract and plot

Run [extract.py](scripts/extract.py) from the repository root with Python 3
and NumPy. Use the [four-site example](references/path.md) for ready-made
measurement files or set `out` to your own output directory.

```sh
out=build/test/python/work/Greenr2k_Tool/normal/output
extract=skills/mvmc-analysis/scripts/extract.py
python3 "$extract" energy "$out/zvo_out_001.dat" --format json
python3 "$extract" green "$out/zvo_cisajs_001.dat" --indices 0 0 0 0
python3 "$extract" green "$out/zvo_cisajscktalt_001.dat" --indices 0 0 0 0 0 1 0 1
python3 "$extract" corr "$out/zvo_corr.dat" --channel S.S --orbitals 1 1
```

The two Green queries select spin-up occupancy and double occupancy at
site zero. Omit `--indices` to keep all rows in input order. Repeated
labels can arise from reordering on-site terms. They measure the same
configurations and must not increase the sample count. TSV includes
commented headers. JSON contains `label`, `columns` and `rows`. Add
`--svg spin.svg` to a command to create a new plot with Matplotlib.
The plot shows both components. The Green plot uses row order, so its
horizontal axis has no spatial interpretation. For an energy trajectory,
pass the optimization history instead of the single-bin measurement.

When both parts of the mean energy are exactly zero, the relative variance
is undefined. A `nan` in column four alone is retained as `null` in JSON
and `nan` in TSV. The energy remains available for analysis. Other
nonfinite values and empty or malformed records stop extraction before
selection. Check the named row and field in the original output.

## Pick the observable

- **Energy.** In ordinary `*_out_*.dat`, the first two fields give the real
  and imaginary parts of total energy. Divide by the chosen site or cell
  count only when reporting that normalization. Column four is a relative
  variance and becomes ill-conditioned near zero energy. Estimate the
  uncertainty of the mean separately from stationary measurements.
- **Real-space correlations.** Match the complete ordered site and spin
  labels in `*_cisajs_*.dat` or `*_cisajscktalt_*.dat`. The last two fields
  are real and imaginary parts. A missing label means the requested value
  is unavailable. Keep direct `TwoBodyG` separate from the split-product
  `TwoBodyGEx`, whose validity depends on the sampled support.
- **Momentum-space correlations.** Follow the [worked path analysis](references/path.md)
  for charge, spin and spin-resolved occupations. The
  [channel reader](scripts/mvmc_data.py) reads the column numbers
  advertised by `greenr2k` for the chosen orbital pair.
- **Lanczos and variable particle number.** Use the estimator-specific
  headers and [output manual](../../doc/en/source/output.rst). Keep the raw
  trial-state energy alongside any corrected result. For the stabilized
  estimator inspect the retained rank, residual and uncertainty together.

## Check the interpretation

For a complete one-body matrix, check Hermiticity within sampling error
and compare its diagonal sum with the expected particle count. In a fixed
sector include any localized spins represented as singly occupied sites.
For a single-orbital Hubbard site, compare the measured double occupancy
with the bounds zero and the smaller of the two spin occupations.
Investigate label order, spin conventions and bin provenance before
attributing discrepancies to Monte Carlo noise.

Report the state and sector, operator ordering, normalization, estimator,
measurement schedule and uncertainty method with each figure. Use the
[algorithm manual](../../doc/en/source/algorithm.rst) for support limitations
and [validation guidance](../mvmc-validation/SKILL.md) for independent checks.

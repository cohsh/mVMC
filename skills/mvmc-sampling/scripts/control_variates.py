"""Adjust fixed-state walkers with zero-mean controls fitted on the other walkers."""
from collections.abc import Mapping
import math

import numpy as np

from ensemble import walker_arrays, walker_seeds
from regression import CONTROLS


QUANTITIES = ("energy_per_site", "double_occupancy", "staggered_z2")
_RCOND = math.sqrt(np.finfo(float).eps)


def fit_dof(count):
    # Each fit omits one walker and has one intercept and one slope per control.
    dof = count - 2 - len(CONTROLS)
    if dof < 1:
        raise ValueError("Insufficient walkers for cross-fitted controls")
    return dof


def _standardize(means):
    # Subtract a common origin first so identical columns center exactly.
    means = means - means[0]
    means -= means.mean(axis=0)
    scale = means.std(axis=0, ddof=1)
    scale[scale == 0] = 1.0
    return means / scale, scale


def _table(means, seeds):
    if not isinstance(means, Mapping) or set(means) != {*QUANTITIES, *CONTROLS}:
        raise ValueError("Expected walker means of all fixed-state quantities and controls")
    table = {}
    for key, values in means.items():
        column = np.asarray(values)
        if column.dtype.kind not in "iuf" or column.shape != (len(seeds),):
            raise ValueError("Expected one real mean per walker")
        table[key] = np.asarray(column, dtype=float)
        if not np.isfinite(table[key]).all():
            raise ValueError("Expected finite walker means")
    return table


def cross_fit(means, seeds):
    """Regress the walker means on the controls once for each omitted walker.

    Every walker receives slopes fitted on the other walkers. A slope is
    then independent of the control mean that it multiplies. For independent
    walkers and controls of zero expectation the adjustment has exactly zero
    expectation, with no separate pilot. Slopes fitted on all walkers would
    correlate with each control mean and bias the result at order 1/walkers.
    The scatter of the adjusted walker means still estimates the error of
    their mean. The shared slopes couple two walkers only at second order.
    Check mixing separately. The slopes keep physical units.
    """
    seeds = walker_seeds(seeds)
    table = _table(means, seeds)
    count = len(seeds)
    dof = fit_dof(count)
    x = np.column_stack([table[key] for key in CONTROLS])
    y = np.column_stack([table[key] for key in QUANTITIES])
    slopes = np.empty((count, len(CONTROLS), len(QUANTITIES)))
    condition = 1.0
    try:
        with np.errstate(over="raise", invalid="raise", divide="raise"):
            for i in range(count):
                others = np.arange(count) != i
                xs, sx = _standardize(x[others])
                ys, sy = _standardize(y[others])
                fit, _, rank, singular = np.linalg.lstsq(xs, ys, rcond=_RCOND)
                if rank != len(CONTROLS):
                    raise ValueError("Rank-deficient or ill-conditioned controls")
                slopes[i] = fit * sy / sx[:, None]
                condition = max(condition, float(singular[0] / singular[-1]))
    except (FloatingPointError, np.linalg.LinAlgError) as exc:
        raise ValueError("Unstable control regression") from exc
    if not np.isfinite(slopes).all() or not math.isfinite(condition):
        raise ValueError("Nonfinite control regression")
    coefficients = {key: {name: slopes[:, j, k].tolist() for j, name in enumerate(CONTROLS)}
                    for k, key in enumerate(QUANTITIES)}
    return dict(coefficients=coefficients, seeds=seeds, residual_dof=dof,
                condition_number=condition)


def adjust_means(means, seeds, fit):
    """Subtract each walker's own slopes times its raw control means.

    The caller must establish zero expectation for each control at this state.
    Centering the controls on the measured sample would undo the adjustment.
    """
    seeds = walker_seeds(seeds)
    return _apply(_table(means, seeds), seeds, fit)


def adjust_observables(observables, controls, seeds, fit):
    """Apply the same slopes at every visit of each walker's trace."""
    if (not isinstance(observables, Mapping) or set(observables) != set(QUANTITIES)
            or not isinstance(controls, Mapping) or set(controls) != set(CONTROLS)):
        raise ValueError("Expected all fixed-state quantities and control traces")
    seeds = walker_seeds(seeds)
    arrays, _ = walker_arrays({**observables, **controls}, seeds)
    return _apply(arrays, seeds, fit)


def _apply(arrays, seeds, fit):
    if not isinstance(fit, Mapping):
        raise ValueError("Missing control variate fit")
    coefficients = fit.get("coefficients")
    condition = fit.get("condition_number")
    if (fit.get("seeds") != seeds or fit.get("residual_dof") != fit_dof(len(seeds))
            or type(condition) not in (float, int) or not 1 <= condition < 1 / _RCOND
            or not isinstance(coefficients, Mapping) or set(coefficients) != set(QUANTITIES)):
        raise ValueError("Control variate fit belongs to other walkers or is invalid")
    adjusted = {}
    for key in QUANTITIES:
        row = coefficients[key]
        if not isinstance(row, Mapping) or set(row) != set(CONTROLS):
            raise ValueError("Invalid control variate coefficients")
        values = np.array(arrays[key], dtype=float, copy=True)
        with np.errstate(over="ignore", invalid="ignore"):
            for name in CONTROLS:
                slopes = row[name]
                if (not isinstance(slopes, list) or len(slopes) != len(seeds)
                        or any(type(v) not in (float, int) or not math.isfinite(v) for v in slopes)):
                    raise ValueError("Invalid control variate coefficients")
                # One slope per walker multiplies that walker's mean or whole trace.
                values -= np.reshape(slopes, (-1,) + (1,) * (values.ndim - 1)) * arrays[name]
        if not np.isfinite(values).all():
            raise ValueError("Nonfinite adjusted observations")
        adjusted[key] = values
    return adjusted

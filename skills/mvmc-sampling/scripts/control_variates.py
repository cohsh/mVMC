"""Fit zero-mean control variates on independent fixed-state pilot walkers."""
from collections.abc import Mapping
import math

import numpy as np

from ensemble import walker_arrays, walker_seeds
from regression import CONTROLS


QUANTITIES = ("energy_per_site", "double_occupancy", "staggered_z2")
_RCOND = math.sqrt(np.finfo(float).eps)


def _traces(observables, controls, seeds):
    if (not isinstance(observables, Mapping) or set(observables) != set(QUANTITIES)
            or not isinstance(controls, Mapping) or set(controls) != set(CONTROLS)):
        raise ValueError("Expected all fixed-state quantities and control traces")
    seeds = walker_seeds(seeds)
    arrays, visits = walker_arrays({**observables, **controls}, seeds)
    return arrays, seeds, visits


def pilot_dof(count, visits):
    # Fit one intercept and one slope per control. Each half needs at least
    # eight visits for the separate ordered diagnostic to be possible.
    dof = count - 1 - len(CONTROLS)
    if dof < 1 or type(visits) is not int or visits < 16:
        raise ValueError("Insufficient pilot walkers or visits")
    return dof


def _standardized_means(arrays, names):
    means = np.column_stack([arrays[key].mean(axis=1) for key in names])
    # Subtract a common origin first so identical columns center exactly.
    means -= means[0].copy()
    means -= means.mean(axis=0)
    scale = means.std(axis=0, ddof=1)
    scale[scale == 0] = 1.0
    return means / scale, scale


def fit_controls(observables, controls, seeds):
    """Regress walker means, preserving physical units in the frozen slopes.

    Use equal-budget pilot walkers drawn at one fixed state. Check mixing
    separately and measure the variance on independent production walkers.
    """
    arrays, seeds, visits = _traces(observables, controls, seeds)
    dof = pilot_dof(len(seeds), visits)
    try:
        with np.errstate(over="raise", invalid="raise", divide="raise"):
            x, sx = _standardized_means(arrays, CONTROLS)
            y, sy = _standardized_means(arrays, QUANTITIES)
            slopes, _, rank, singular = np.linalg.lstsq(x, y, rcond=_RCOND)
            if rank != len(CONTROLS):
                raise ValueError("Rank-deficient or ill-conditioned pilot controls")
            slopes = slopes * sy / sx[:, None]
    except (FloatingPointError, np.linalg.LinAlgError) as exc:
        raise ValueError("Unstable pilot regression") from exc
    if not np.isfinite(slopes).all() or not np.isfinite(singular).all():
        raise ValueError("Nonfinite pilot regression")
    coefficients = {key: dict(zip(CONTROLS, row.tolist()))
                    for key, row in zip(QUANTITIES, slopes.T)}
    return dict(coefficients=coefficients, pilot_seeds=seeds, visits_per_chain=visits,
                residual_dof=dof, rank=int(rank), condition_number=float(singular[0] / singular[-1]))


def adjust_observables(observables, controls, seeds, fit):
    """Subtract the frozen slopes times the raw controls at each new visit.

    The caller must establish zero expectation for each control at this state.
    Centering controls on the production sample would undo the adjustment.
    """
    arrays, seeds, _ = _traces(observables, controls, seeds)
    return _apply(arrays, seeds, fit)


def adjust_means(observables, controls, seeds, fit):
    """Apply the same slopes directly to aggregate output without a trace."""
    if set(observables) != set(QUANTITIES) or set(controls) != set(CONTROLS):
        raise ValueError("Incomplete observed means")
    values = _apply({**observables, **controls}, walker_seeds(seeds), fit)
    return {key: float(value) for key, value in values.items()}


def _apply(arrays, seeds, fit):
    if not isinstance(fit, Mapping):
        raise ValueError("Missing pilot fit")
    pilot = walker_seeds(fit.get("pilot_seeds", ()))
    dof = pilot_dof(len(pilot), fit.get("visits_per_chain"))
    if not set(pilot).isdisjoint(seeds):
        raise ValueError("Production streams overlap the pilot")
    coefficients = fit.get("coefficients")
    condition = fit.get("condition_number")
    if (fit.get("rank") != len(CONTROLS) or fit.get("residual_dof") != dof
            or type(condition) not in (float, int) or not 1 <= condition < 1 / _RCOND
            or not isinstance(coefficients, Mapping) or set(coefficients) != set(QUANTITIES)):
        raise ValueError("Invalid control variate fit")
    adjusted = {}
    for key in QUANTITIES:
        row = coefficients[key]
        if (not isinstance(row, Mapping) or set(row) != set(CONTROLS)
                or any(type(v) not in (float, int) or not math.isfinite(v) for v in row.values())):
            raise ValueError("Invalid control variate coefficients")
        values = np.array(arrays[key], dtype=float, copy=True)
        with np.errstate(over="ignore", invalid="ignore"):
            for name in CONTROLS:
                values -= row[name] * arrays[name]
        if not np.isfinite(values).all():
            raise ValueError("Nonfinite adjusted observations")
        adjusted[key] = values
    return adjusted

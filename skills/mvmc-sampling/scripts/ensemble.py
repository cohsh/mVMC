"""Compare independent, equal-budget chains at one fixed variational state."""
from collections.abc import Mapping
import math
from statistics import median

import numpy as np

from diagnose import ordered, replica_statistics


def _split_rhat(values):
    """Classical split R-hat, omitting the middle visit for odd lengths."""
    count, visits = values.shape
    half = visits // 2
    if count < 2 or half < 2:
        return None
    parts = np.concatenate((values[:, :half], values[:, -half:]))
    within = float(parts.var(axis=1, ddof=1).mean())
    if within <= 0:
        return None
    between = float(parts.mean(axis=1).var(ddof=1))
    return math.sqrt((half - 1) / half + between / within)


def _drift(chains):
    """Screen for shared drift while retaining every individual warning."""
    flagged = [c["seed"] for c in chains if c["equilibration"] == "possible drift"]
    shifts = [abs(c["half_shift_in_se"]) for c in chains if "half_shift_in_se" in c]
    largest = max(shifts, default=None)
    # Gaussian reference for the largest absolute shift over one observable.
    # Estimated uncertainties and serial dependence preclude an exact test.
    reference = None
    if len(shifts) == len(chains):
        reference = min(1.0, len(shifts) * math.erfc(largest / math.sqrt(2)))

    # Pair the halves of each walker before estimating scatter across seeds.
    # An identical nonzero shift has no estimable standardized displacement.
    average = se = standardized = common = None
    if all("late_minus_early" in c for c in chains):
        paired = replica_statistics([c["late_minus_early"] for c in chains],
                                    [c["seed"] for c in chains])
        average, se = paired["mean"], paired["se"]
        if se:
            standardized = average / se
            common = abs(average) > 3 * se
        elif paired["n"] > 1 and paired["minimum"] == paired["maximum"]:
            common = average != 0
    return dict(drift_seeds=flagged, tested_chains=len(shifts),
                mean_half_shift=average, half_shift_se=se,
                mean_half_shift_in_se=standardized, common_drift=common,
                largest_abs_half_shift_in_se=largest,
                gaussian_bonferroni_reference=reference)


def _reuse(row, values, seed, discard, lag_unit):
    """Catch mismatched chain order, units and retained intervals in memory."""
    half = len(values) // 2
    if (row.get("seed", seed) != seed or row["n"] != len(values)
            or row["discard"] != discard or row["lag_unit"] != lag_unit
            or not math.isclose(row["mean"], math.fsum(values) / len(values), rel_tol=1e-14)):
        raise ValueError("Ordered diagnostics do not match the requested chain")
    if half:
        early = math.fsum(values[:half]) / half
        late = math.fsum(values[-half:]) / half
        if (row["half_length"] != half or not math.isclose(
                row["late_minus_early"], late - early, rel_tol=1e-14,
                abs_tol=1e-14 * max(abs(early), abs(late)))):
            raise ValueError("Ordered diagnostics do not match the split chain")
    return row


def _observable(values, seeds, series_tool, discard, lag_unit, limit, cached):
    if cached is not None and len(cached) != len(seeds):
        raise ValueError("Expected one ordered result per seed")
    chains = []
    for index, (seed, trace) in enumerate(zip(seeds, values)):
        row = (ordered(trace, series_tool, discard=discard, lag_unit=lag_unit)
               if cached is None else _reuse(cached[index], trace[discard:], seed, discard, lag_unit))
        chains.append(dict(row, seed=seed))

    means = [c["mean"] for c in chains]
    stats = replica_statistics(means, seeds, chains=chains)
    reasons = list(stats["reasons"])
    between = stats["se"]
    if between is None:
        # Keep the raw scatter for diagnosis even when mixing is unresolved.
        between = replica_statistics(means, seeds)["se"]
    rhat = _split_rhat(values[:, discard:])
    if rhat is None:
        reasons.append("Split R-hat unavailable")
    elif rhat > limit:
        reasons.append("Split R-hat exceeds the specified limit")
    diagnostic = _drift(chains)
    if diagnostic["common_drift"]:
        reasons.append("Identical nonzero half-to-half shifts across chains"
                       if diagnostic["half_shift_se"] is None else
                       "Mean half-to-half shift exceeds three SE across chains")

    tau = ess = None
    if not reasons:
        tau = median(c["tau_int"] for c in chains)
        # Equal chain weights and a common marginal variance give a harmonic
        # combination of chain ESS. No lag spans a chain boundary.
        ess = len(chains)**2 / math.fsum(1 / c["effective_samples"] for c in chains)
    return dict(status="inconclusive" if reasons else "estimated", reasons=reasons,
                mean=stats["mean"], se=None if reasons else between,
                between_chain_se=between, within_chain_se=stats.get("within_chain_se"),
                tau_int_median=tau, effective_samples=ess, split_rhat=rhat,
                diagnostic=diagnostic, per_chain=chains)


def walker_seeds(seeds):
    """Validate the ordered stream labels shared by all observables."""
    seeds = list(seeds)
    if (not seeds or any(isinstance(s, bool) or not isinstance(s, (int, np.integer))
                         for s in seeds) or len(set(seeds)) != len(seeds)):
        raise ValueError("Provide one distinct integer seed per chain")
    return list(map(int, seeds))


def walker_arrays(observables, seeds, *, discard=0):
    """Check equal-length real traces before any per-walker analysis."""
    if not isinstance(observables, Mapping) or not observables:
        raise ValueError("Provide at least one observable")
    arrays = {}
    visits = None
    for name, data in observables.items():
        values = np.asarray(data)
        if (not isinstance(name, str) or not name.strip() or values.dtype.kind not in "iuf"
                or values.ndim != 2 or len(values) != len(seeds) or values.shape[1] <= discard
                or (visits is not None and values.shape[1] != visits)):
            raise ValueError("Expected named real arrays with matching chain and visit counts")
        arrays[name] = np.asarray(values, dtype=float)
        if not np.isfinite(arrays[name]).all():
            raise ValueError("Expected finite observations")
        visits = values.shape[1]
    return arrays, visits


def diagnose_ensemble(observables, seeds, series_tool, *, discard=0, lag_unit="sample",
                      rhat_limit=1.01, ordered_results=None):
    """Summarize real [chain, visit] arrays sharing independent seeds and visits.

    Pass ordered_results only for trusted diagnose.ordered rows computed from
    the same traces in this analysis, indexed by observable and then chain.
    The consistency checks cannot establish the provenance of a saved record.
    Each reported SE uses independent chain means. A resolved diagnostic alone
    cannot establish equilibration, independence or variational convergence.
    """
    seeds = walker_seeds(seeds)
    if (isinstance(discard, bool) or not isinstance(discard, (int, np.integer)) or discard < 0
            or not isinstance(lag_unit, str) or not lag_unit.strip()
            or not math.isfinite(rhat_limit) or rhat_limit < 1):
        raise ValueError("Invalid discard, lag unit or split R-hat limit")
    discard = int(discard)
    arrays, visits = walker_arrays(observables, seeds, discard=discard)
    cached = {} if ordered_results is None else ordered_results
    if not isinstance(cached, Mapping) or set(cached) - set(arrays):
        raise ValueError("Unexpected ordered results")
    results = {name: _observable(values, seeds, series_tool, discard, lag_unit,
                                 rhat_limit, cached.get(name))
               for name, values in arrays.items()}
    reasons = [f"{name}: {reason}" for name, item in results.items() for reason in item["reasons"]]
    return dict(status="inconclusive" if reasons else "estimated", reasons=reasons,
                seeds=seeds, visits_per_chain=visits - discard, discard=discard,
                lag_unit=lag_unit, rhat_limit=float(rhat_limit), observables=results)

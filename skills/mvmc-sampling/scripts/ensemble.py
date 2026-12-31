"""Compare independent, equal-budget chains at one fixed variational state."""
from collections.abc import Mapping
import math
from statistics import median

import numpy as np

from diagnose import SCREEN, SIGNIFICANCE, familywise, ordered_rows, replica_statistics
from student_t import student_t_two_sided


RHAT_LIMIT = 1.01


def split_rhat(values):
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
    """Screen for shared drift and list every walker beyond its own limit."""
    # Each listed walker exceeds three of its own standard errors. The
    # list makes no allowance for the number of walkers examined.
    flagged = [c["seed"] for c in chains if c["equilibration"] == "possible drift"]
    shifts = [abs(c["half_shift_in_se"]) for c in chains if "half_shift_in_se" in c]

    # Pair the halves of each walker before estimating scatter across seeds.
    # An identical nonzero shift has no estimable standardized displacement.
    average = se = standardized = common = p = None
    if all("late_minus_early" in c for c in chains):
        paired = replica_statistics([c["late_minus_early"] for c in chains],
                                    [c["seed"] for c in chains])
        average, se = paired["mean"], paired["se"]
        if se:
            standardized = average / se
            common = abs(average) > 3 * se
            p = student_t_two_sided(standardized, paired["n"] - 1)
        elif paired["n"] > 1 and paired["minimum"] == paired["maximum"]:
            common = average != 0
    return dict(drift_seeds=flagged, tested_chains=len(shifts),
                mean_half_shift=average, half_shift_se=se,
                mean_half_shift_in_se=standardized, mean_half_shift_p=p,
                common_drift=common,
                largest_abs_half_shift_in_se=max(shifts, default=None))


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
    if cached is None:
        rows = ordered_rows(values, series_tool, discard=discard, lag_unit=lag_unit)
    else:
        rows = [_reuse(row, trace[discard:], seed, discard, lag_unit)
                for row, trace, seed in zip(cached, values, seeds)]
    chains = [dict(row, seed=seed) for row, seed in zip(rows, seeds)]

    means = [c["mean"] for c in chains]
    # Collect the reasons that hold without a calibrated test first.
    stats = replica_statistics(means, seeds, chains=chains, screen=False)
    structural = list(stats["reasons"])
    extremes = {key: stats.get(key) for key in SCREEN}
    between = stats["se"]
    if between is None:
        # Keep the raw scatter for diagnosis even when mixing is unresolved.
        between = replica_statistics(means, seeds)["se"]
    rhat = split_rhat(values[:, discard:])
    if rhat is None:
        structural.append("Split R-hat unavailable")
    elif rhat > limit:
        structural.append("Split R-hat exceeds the specified limit")
    diagnostic = dict(_drift(chains), **extremes)
    shared = diagnostic["common_drift"] and diagnostic["half_shift_se"] is not None
    if diagnostic["common_drift"] and not shared:
        structural.append("Identical nonzero half-to-half shifts across chains")
    if len(seeds) > 1 and None in extremes.values():
        structural.append("Family-wise replica screen unavailable")
    # Keep each calibrated p-value so that a larger report can allow for
    # every test it contains. This report alone warns at three sigma each.
    tests = dict(mean_half_shift=diagnostic["mean_half_shift_p"],
                 **{key: test and test["p"] for key, test in extremes.items()})
    local = {key: SCREEN[key] for key, test in extremes.items()
             if test and test["p"] < SIGNIFICANCE}
    if shared:
        local["mean_half_shift"] = "Mean half-to-half shift exceeds three SE across chains"
    reasons = structural + list(local.values())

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
                diagnostic=diagnostic, tests=tests, local_warnings=list(local),
                structural=structural, per_chain=chains)


def walker_seeds(seeds):
    """Validate the ordered stream labels shared by all observables."""
    seeds = list(seeds)
    if (not seeds or any(isinstance(s, bool) or not isinstance(s, (int, np.integer))
                         for s in seeds) or len(set(seeds)) != len(seeds)):
        raise ValueError("Provide one distinct integer seed per chain")
    return list(map(int, seeds))


def reversal_test(report):
    """Test coherent half-chain shifts across jointly measured observables.

    Independent stationary reversible paths are invariant to independently
    reversing each entire path. Reverse every quantity from one walker
    together. The studentizing denominator is invariant to reversal.
    This test has no power against one isolated unsigned outlier and
    cannot establish mixing. Call only for time-symmetric visit schedules.
    """
    seeds = walker_seeds(report["seeds"])
    size = len(seeds)
    columns = []
    for series in (report, report.get("adjusted")):
        if series is None:
            continue
        if series["seeds"] != seeds:
            raise ValueError("Mismatched walkers in reversal test")
        for item in series["observables"].values():
            rows = item["per_chain"]
            if [r["seed"] for r in rows] != seeds:
                raise ValueError("Reordered walkers in reversal test")
            if any("late_minus_early" not in r for r in rows):
                return dict(status="inconclusive", p=None)
            columns.append([r["late_minus_early"] for r in rows])
    shifts = np.asarray(columns, dtype=float).T
    if not columns or not np.isfinite(shifts).all():
        raise ValueError("Expected finite paired differences")
    peak = np.abs(shifts).max(axis=0)
    active = peak > 0
    if size < 2 or not active.any():
        return dict(status="inconclusive", p=None)
    shifts = shifts[:, active] / peak[active]
    shifts /= np.sqrt((shifts**2).sum(axis=0))

    def statistic(signs):
        return np.abs(np.einsum("ij,jk->ik", signs, shifts)).max(axis=1)

    observed = float(statistic(np.ones((1, size)))[0])
    # The absolute maximum is invariant under a simultaneous reversal.
    # Enumerate up to 2^15 orientations, then sample with a fixed seed.
    exact = size <= 16
    repeats = 1 << (size - 1) if exact else 65535
    rng = np.random.default_rng(1729)
    extreme = 0
    for start in range(0, repeats, 512):
        stop = min(start + 512, repeats)
        signs = np.ones((stop-start, size))
        if exact:
            bits = (np.arange(start, stop)[:, None] >> np.arange(size - 1)) & 1
        else:
            bits = rng.integers(2, size=(stop-start, size-1), dtype=np.int8)
        signs[:, 1:] -= 2 * bits
        extreme += int(np.count_nonzero(statistic(signs) >= observed))
    p = extreme / repeats if exact else (1 + extreme) / (1 + repeats)
    return dict(status="estimated", statistic=observed, p=p, exact=exact,
                orientations=repeats, random_seed=None if exact else 1729,
                quantities=len(columns), varying=int(active.sum()))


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
                      rhat_limit=RHAT_LIMIT, ordered_results=None):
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
                lag_unit=lag_unit, rhat_limit=float(rhat_limit),
                significance=familywise(calibrated_tests(results)), observables=results)


def calibrated_tests(observables, prefix=""):
    """Label the p-value of every calibrated test in one set of observables."""
    return {f"{prefix}{name}.{key}": p for name, item in observables.items()
            for key, p in item["tests"].items()}


def structural_reasons(observables, prefix=""):
    """Label every reason that holds without a calibrated test."""
    return [f"{prefix}{name}: {reason}" for name, item in observables.items()
            for reason in item["structural"]]

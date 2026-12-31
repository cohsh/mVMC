"""Independent fixed-state precision checks for matched walker blocks."""
from collections.abc import Mapping
import math
from numbers import Real

import numpy as np

from control_variates import QUANTITIES, fit_dof
from diagnose import replica_statistics
from ensemble import walker_seeds


MIN_BLOCKS = 32
_GUARD = 4
_ARMS = ("base", "candidate", "raw")
_WINDOWS = ("main", "late")
_PAIRS = {
    "candidate_minus_base": ("candidate.main", "base.main"),
    "candidate_minus_raw": ("candidate.main", "raw.main"),
    "base_late_minus_main": ("base.late", "base.main"),
    "candidate_late_minus_main": ("candidate.late", "candidate.main"),
}


def _keys(record, keys):
    if not isinstance(record, Mapping) or set(record) != set(keys):
        raise ValueError("Unexpected or missing panel fields")


def split_warnings(screens, limit):
    """Return warning identities in acquisition order, even after JSON key sorting."""
    warnings = []
    for i, screen in enumerate(screens):
        _keys(screen, _ARMS)
        for arm in ("base", "raw", "candidate"):
            _keys(screen[arm], _WINDOWS)
            for window in _WINDOWS:
                values = screen[arm][window]
                _keys(values, QUANTITIES)
                for key in QUANTITIES:
                    value = values[key]
                    if value is not None and (isinstance(value, bool) or not isinstance(value, Real)
                                              or not math.isfinite(value) or value < 0):
                        raise ValueError("Invalid split R-hat")
                    if value is None or value > limit:
                        warnings.append([i, arm, window, key])
    return warnings


def _validate(blocks, targets):
    _keys(targets, QUANTITIES)
    for value in targets.values():
        if (isinstance(value, bool) or not isinstance(value, Real)
                or not math.isfinite(value) or value <= 0):
            raise ValueError("Expected a positive finite target per quantity")
    for block in blocks:
        _keys(block, ("seed", *_ARMS))
        for arm in _ARMS:
            _keys(block[arm], _WINDOWS)
            for window in _WINDOWS:
                _keys(block[arm][window], QUANTITIES)
    if not blocks:
        return dict.fromkeys(_ARMS, 0)
    firsts = {arm: np.asarray(blocks[0][arm]["main"][QUANTITIES[0]]) for arm in _ARMS}
    if any(first.ndim != 1 for first in firsts.values()):
        raise ValueError("Expected one mean per walker")
    # The control may use its own number of walkers. The adjusted means
    # come from slopes fitted across the same walkers as the raw ones.
    counts = {arm: first.size for arm, first in firsts.items()}
    if counts["raw"] != counts["candidate"]:
        raise ValueError("Expected the same walkers before and after adjustment")
    fit_dof(counts["candidate"])
    width = max(counts.values())
    starts = sorted(walker_seeds(b["seed"] for b in blocks))
    if (starts[0] <= 0 or starts[-1] + width > 2**31
            or any(b - a < width for a, b in zip(starts, starts[1:]))):
        raise ValueError("Overlapping or invalid seed ranges")
    return counts


def _block_statistics(block, name, counts):
    first = int(block["seed"])
    stats = {}
    for arm in _ARMS:
        seeds = range(first, first + counts[arm])
        for window in _WINDOWS:
            values = np.asarray(block[arm][window][name])
            if values.shape != (counts[arm],) or values.dtype.kind not in "iuf":
                raise ValueError("Expected one real mean per walker")
            stats[f"{arm}.{window}"] = replica_statistics(values, seeds)
    return stats


def _guarded(values, seeds):
    stats = replica_statistics(values, seeds)
    center, se = stats["mean"], stats["se"]
    upper = abs(center) + _GUARD * se if se else None
    if upper is not None and not math.isfinite(upper):
        raise ValueError("Unrepresentable panel statistic")
    return dict(mean=center, se=se, upper=upper)


def _quantity(blocks, seeds, counts, name, target):
    rows = [_block_statistics(block, name, counts) for block in blocks]
    reasons, arms, comparisons = [], {}, {}
    means = {key: [row[key]["mean"] for row in rows] for key in rows[0]}
    for key in means:
        if any(not row[key]["se"] for row in rows):
            reasons.append(f"Unresolved walker scatter in {key}")
    for arm in ("base", "candidate"):
        key = f"{arm}.main"
        # The SD of block means measures the spread of one complete run.
        # The SE of their grand mean would shrink with the panel size.
        runs = replica_statistics(means[key], seeds)
        sd = runs["se"] * math.sqrt(len(rows)) if runs["se"] else None
        if sd is None or sd > target:
            reasons.append(f"{arm} block mean SD unresolved or above target")
        errors = [row[key]["se"] for row in rows]
        variance = (_guarded([se**2 for se in errors], seeds) if all(errors)
                    else dict(mean=None, se=None, upper=None))
        upper = math.sqrt(variance["upper"]) if variance["upper"] is not None else None
        if upper is None or upper > target:
            reasons.append(f"{arm} predicted SE unresolved or above target")
        arms[arm] = dict(mean=runs["mean"], block_mean_sd=sd, predicted_se_upper=upper,
                         mean_se_squared=variance["mean"], se_of_se_squared=variance["se"])
    for label, (a, b) in _PAIRS.items():
        check = _guarded([x - y for x, y in zip(means[a], means[b])], seeds)
        if check["upper"] is None or check["upper"] > target:
            reasons.append(f"{label} unresolved or outside tolerance")
        comparisons[label] = check
    return dict(target=target, arms=arms, comparisons=comparisons, reasons=reasons)


def assess_panel(blocks, targets):
    """Check one fixed state using independent blocks of paired walkers.

    The four-SE guards are descriptive normal approximations. This panel
    cannot certify a speedup or clear warnings on individual trajectories.
    """
    blocks = list(blocks)
    counts = _validate(blocks, targets)
    reasons, quantities = [], {}
    if len(blocks) < MIN_BLOCKS:
        reasons.append(f"At least {MIN_BLOCKS} independent blocks required")
    seeds = [block["seed"] for block in blocks]
    if blocks:
        for name in QUANTITIES:
            result = _quantity(blocks, seeds, counts, name, float(targets[name]))
            quantities[name] = result
            reasons.extend(f"{name}: {reason}" for reason in result["reasons"])
    report = dict(status="inconclusive" if reasons else "consistent", reasons=reasons,
                  blocks=len(blocks), walkers=counts["candidate"], guard_se=_GUARD,
                  quantities=quantities)
    if counts["base"] != counts["candidate"]:
        report["control_walkers"] = counts["base"]
    return report

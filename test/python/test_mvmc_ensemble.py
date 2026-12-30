"""Controlled ordered traces for fixed-state ensemble diagnostics."""
import json
import math
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "skills/mvmc-sampling/scripts"))
from ensemble import diagnose_ensemble


def main(estimator):
    seeds = [11, 17, 23, 29]
    pattern = np.tile(np.repeat([1., -1.], 4), 8)
    offsets = np.array([-2., -1., 1., 2.]) / 32
    stationary = pattern + offsets[:, None]

    def inspect(data, **kwargs):
        report = diagnose_ensemble({"energy": data}, seeds, estimator, **kwargs)
        json.dumps(report, allow_nan=False)
        return report["observables"]["energy"]

    # Analytical variance and Geyer scale for this periodic test signal.
    report = diagnose_ensemble({"energy": stationary, "spin": -2 * stationary},
                               np.array(seeds), estimator)
    assert report["status"] == "estimated" and report["visits_per_chain"] == 64
    energy = report["observables"]["energy"]
    assert energy["mean"] == 0 and energy["diagnostic"]["drift_seeds"] == []
    assert energy["diagnostic"]["mean_half_shift"] == 0
    assert energy["diagnostic"]["common_drift"] is False
    assert math.isclose(energy["se"], offsets.std(ddof=1) / 2)
    assert math.isclose(energy["within_chain_se"]**2, (65 / 32) / 63 / 4)
    assert math.isclose(energy["tau_int_median"], 65 / 64)
    assert math.isclose(energy["effective_samples"], 4 * 2048 / 65)
    expected = math.sqrt(31 / 32 + np.repeat(offsets, 2).var(ddof=1) * 31 / 32)
    assert math.isclose(energy["split_rhat"], expected)
    assert math.isclose(report["observables"]["spin"]["se"], 2 * energy["se"])

    # Reuse in-memory diagnostics with no executable available.
    cached = {"energy": energy["per_chain"]}
    reused = diagnose_ensemble({"energy": stationary}, seeds, None, ordered_results=cached)
    assert reused["observables"]["energy"] == energy
    for arrays, ids, options in [
            ({"energy": stationary}, [1, 2, 3, 3], {}),
            ({"energy": stationary, "spin": stationary[:, :-1]}, seeds, {}),
            ({"energy": stationary.astype(complex)}, seeds, {}),
            ({"energy": np.full_like(stationary, np.nan)}, seeds, {}),
            ({"energy": stationary + 1}, seeds, dict(ordered_results=cached)),
            ({"energy": stationary}, seeds[::-1], dict(ordered_results=cached)),
            ({"energy": stationary}, seeds, dict(ordered_results=cached, lag_unit="bin"))]:
        with np.testing.assert_raises(ValueError):
            diagnose_ensemble(arrays, ids, None, **options)

    warm = np.column_stack((np.full(len(seeds), 50), stationary))
    retained = inspect(warm, discard=1)
    assert retained["status"] == "estimated" and retained["se"] == energy["se"]
    assert all(c["discard"] == 1 and c["n"] == 64 for c in retained["per_chain"])
    single = diagnose_ensemble({"energy": stationary[:1]}, seeds[:1], estimator)
    assert single["status"] == "inconclusive" and single["observables"]["energy"]["se"] is None

    slow = np.repeat([1., -1., 1., -1.], 64) + offsets[:, None]
    for bad in [stationary[:, :6], np.ones_like(stationary), slow]:
        item = inspect(bad)
        assert item["status"] == "inconclusive" and item["reasons"]
        assert item["se"] is None and item["effective_samples"] is None
        assert all(c["reasons"] for c in item["per_chain"])

    drift = stationary.copy()
    drift[1, 32:] -= 10
    suspect = inspect(drift)
    assert suspect["status"] == "inconclusive" and suspect["se"] is None
    assert suspect["between_chain_se"] is not None
    assert suspect["diagnostic"]["drift_seeds"] == [seeds[1]]
    assert suspect["diagnostic"]["tested_chains"] == len(seeds)
    assert suspect["diagnostic"]["gaussian_bonferroni_reference"] < .01
    warning = suspect["per_chain"][1]
    assert warning["seed"] == seeds[1] and warning["half_shift_in_se"] < -3
    assert warning["equilibration"] == "possible drift" and warning["reasons"]

    # Each shift is small compared with the uncertainty of one walker.
    def weak_shifts(steps):
        traces = stationary.copy()
        traces[:, 32:] += np.array(steps)[:, None] / 32
        item = inspect(traces)
        assert all(c["status"] == "estimated" for c in item["per_chain"])
        assert item["diagnostic"]["drift_seeds"] == [] and item["split_rhat"] <= 1.01
        return item

    shared = weak_shifts([-2, -3, -3, -4])
    diagnostic = shared["diagnostic"]
    assert shared["status"] == "inconclusive" and shared["se"] is None
    assert len(shared["reasons"]) == 1 and diagnostic["common_drift"]
    assert diagnostic["mean_half_shift"] == -3 / 32
    assert math.isclose(diagnostic["half_shift_se"], math.sqrt(2 / 3) / 64)
    assert math.isclose(diagnostic["mean_half_shift_in_se"], -3 * math.sqrt(6))
    identical = weak_shifts([1, 1, 1, 1])
    assert identical["status"] == "inconclusive" and identical["diagnostic"]["common_drift"]
    assert identical["diagnostic"]["mean_half_shift_in_se"] is None
    boundary = weak_shifts([1, 1, 1, 3])
    assert boundary["diagnostic"]["mean_half_shift_in_se"] == 3
    assert boundary["status"] == "estimated"

    trapped = stationary.copy()
    trapped[0] += 10
    mixed = inspect(trapped)
    assert mixed["diagnostic"]["drift_seeds"] == [] and mixed["split_rhat"] > 1.01
    assert mixed["se"] is None and mixed["between_chain_se"] > 3 * mixed["within_chain_se"]
    assert all(c["status"] == "estimated" for c in mixed["per_chain"])


if __name__ == "__main__":
    main(*sys.argv[1:])

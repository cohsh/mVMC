"""Controlled ordered traces for fixed-state ensemble diagnostics."""
import json
import math
from pathlib import Path
from statistics import NormalDist, median
import subprocess
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "skills/mvmc-sampling/scripts"))
from ensemble import diagnose_ensemble, reversal_test
from control_variates import CONTROLS, QUANTITIES, adjust_means, adjust_observables, fit_controls
from panel_statistics import assess_panel, split_warnings


def check_panel():
    targets = dict.fromkeys(QUANTITIES, .125)
    blocks = []
    centers = (np.arange(32) % 4 - 1.5) / 32
    scales = np.tile([.125, .25], 16)
    for i, (center, scale) in enumerate(zip(centers, scales)):
        delta = (-1)**i / 64
        walkers = center + scale * np.array([1., -1.] * 4)

        def windows(offset):
            return {window: {k: (walkers + offset + shift).tolist() for k in QUANTITIES}
                    for window, shift in (("main", 0), ("late", delta))}

        blocks.append(dict(seed=1 + 16*i, pilot_seed=9 + 16*i, base=windows(0),
                           candidate=windows(delta), raw=windows(-delta)))
    screens = [{arm: {window: dict.fromkeys(QUANTITIES, 1.5)
                      for window in ("main", "late")} for arm in ("base", "raw", "candidate")}]
    restored = json.loads(json.dumps(screens, sort_keys=True))
    expected = split_warnings(screens, 1.01)
    assert len(expected) == 18 and expected == split_warnings(restored, 1.01)
    assert expected[0] == [0, "base", "main", "energy_per_site"] and expected[6][1] == "raw"
    restored[0]["base"]["main"]["energy_per_site"] = 1.0
    assert split_warnings(restored, 1.01) == expected[1:]
    del restored[0]["candidate"]
    with np.testing.assert_raises(ValueError):
        split_warnings(restored, 1.01)
    report = assess_panel(blocks, targets)
    json.dumps(report, allow_nan=False)
    assert report["status"] == "consistent" and report["walkers"] == 8
    energy = report["quantities"]["energy_per_site"]
    base = energy["arms"]["base"]
    # For eight balanced +/- scale samples the variance of the mean is scale²/7.
    variances = scales**2 / 7
    assert math.isclose(base["predicted_se_upper"]**2,
                        variances.mean() + 4 * variances.std(ddof=1) / math.sqrt(32))
    assert math.isclose(base["block_mean_sd"], centers.std(ddof=1))
    contrasts = energy["comparisons"]
    assert math.isclose(contrasts["candidate_minus_raw"]["upper"], 4 / (32 * math.sqrt(31)))
    assert assess_panel(blocks[:2], targets)["status"] == "inconclusive"
    assert assess_panel(blocks, dict(targets, energy_per_site=.08))["status"] == "inconclusive"

    for change in [dict(seed=2), dict(pilot_seed=8), dict(seed=16), dict(seed=True)]:
        with np.testing.assert_raises(ValueError):
            assess_panel([blocks[0], dict(blocks[1], **change)], targets)
    # Constant paired changes and a reproducible late-window bias both veto
    # a panel even when all individual runs have small sampling uncertainty.
    for block in blocks:
        block["raw"]["main"]["energy_per_site"] = block["candidate"]["main"]["energy_per_site"]
        late = block["candidate"]["late"]
        late["double_occupancy"] = [v + .125 for v in late["double_occupancy"]]
        block["base"]["main"]["staggered_z2"] = [1.] * 8
    flagged = assess_panel(blocks, targets)
    assert flagged["status"] == "inconclusive" and flagged["reasons"]
    assert all(item["reasons"] for item in flagged["quantities"].values())
    for invalid in [[0.] * 7, [float("inf")] * 8]:
        blocks[0]["raw"]["late"]["energy_per_site"] = invalid
        with np.testing.assert_raises(ValueError):
            assess_panel(blocks[:2], targets)


def check_controls():
    # Orthogonal walker contrasts with a known residual orthogonal to the
    # three design columns. The large within-walker fluctuations cancel only
    # when each walker contributes one mean to the regression.
    seeds = np.arange(11, 19)
    signs = 2 * ((np.arange(8)[:, None] >> np.arange(3)) & 1) - 1
    means = signs * [.25, 4, 2] + [2, -3, 1]
    residual = signs[:, 0] * signs[:, 1]
    slopes = np.array([[2., .5, 0.], [-1., 0., 1.], [0., .25, -3.]])
    noise = np.tile([8., -8.], 8)
    controls = {k: x[:, None] + noise for k, x in zip(CONTROLS, means.T)}
    pilot = {k: np.repeat((y + residual + 7)[:, None], len(noise), axis=1)
             for k, y in zip(QUANTITIES, (means @ slopes).T)}
    fit = json.loads(json.dumps(fit_controls(pilot, controls, seeds), allow_nan=False))
    assert fit["pilot_seeds"] == seeds.tolist() and fit["residual_dof"] == 4
    assert fit["rank"] == 3 and math.isclose(fit["condition_number"], 1)
    for k, column in zip(QUANTITIES, slopes.T):
        np.testing.assert_allclose([fit["coefficients"][k][c] for c in CONTROLS],
                                   column, atol=1e-12)

    # Independent production data have nonzero empirical control means.
    fresh = [21, 22, 23, 24]
    x = np.arange(4 * 16 * 3).reshape(4, 16, 3) / 16
    baseline = np.arange(64).reshape(4, 16) / 32
    new_controls = {k: x[:, :, j] for j, k in enumerate(CONTROLS)}
    raw = {k: baseline + x @ slopes[:, j] for j, k in enumerate(QUANTITIES)}
    adjusted = adjust_observables(raw, new_controls, fresh, json.loads(json.dumps(fit, sort_keys=True)))
    assert tuple(adjusted) == QUANTITIES
    summary = adjust_means({k: float(v.mean()) for k, v in raw.items()},
                           {k: float(v.mean()) for k, v in new_controls.items()}, fresh, fit)
    for k in QUANTITIES:
        np.testing.assert_allclose(summary[k], adjusted[k].mean(), atol=1e-12)
        np.testing.assert_allclose(adjusted[k], baseline, atol=1e-12)
        assert not np.shares_memory(raw[k], adjusted[k])
    for ids in ([11, 22, 23, 24], [21, 22, 23, 23]):
        with np.testing.assert_raises(ValueError):
            adjust_observables(raw, new_controls, ids, fit)
    with np.testing.assert_raises(ValueError):
        adjust_observables(raw, new_controls, fresh, dict(fit, rank=2))
    for invalid in [controls["charge"], np.full((8, 16), np.nan),
                    np.ones((8, 16)), np.ones((8, 15)), controls["spin"].astype(complex)]:
        with np.testing.assert_raises(ValueError):
            fit_controls(pilot, dict(controls, spin=invalid), seeds)
    for walkers, visits in [(4, 16), (8, 8)]:
        with np.testing.assert_raises(ValueError):
            fit_controls({k: v[:walkers, :visits] for k, v in pilot.items()},
                         {k: v[:walkers, :visits] for k, v in controls.items()}, seeds[:walkers])
    fit["coefficients"]["energy_per_site"]["spin"] = float("inf")
    with np.testing.assert_raises(ValueError):
        adjust_observables(raw, new_controls, fresh, fit)


def check_reversals():
    def report(values):
        seeds = list(range(len(values)))
        def column(data):
            rows = [dict(seed=i, late_minus_early=x) for i, x in enumerate(data)]
            return dict(per_chain=rows)
        return dict(seeds=seeds, observables=dict(energy=column(values), spin=column(-2*values)))
    # Reversing both columns together preserves their perfect correlation.
    same = report(np.ones(8))
    joint = reversal_test(dict(same, adjusted=same))
    assert joint["exact"] and joint["p"] == 2/256 and joint["quantities"] == 4
    assert reversal_test(report(np.array([1., -1.]*4)))["p"] == 1
    assert reversal_test(report(np.zeros(8)))["p"] is None
    assert reversal_test(report(np.array([10., 0, 0, 0])))["p"] == 1
    large = report(np.ones(32))
    first = reversal_test(large)
    assert first == reversal_test(large) and not first["exact"] and 0 < first["p"] < .001
    large["observables"]["spin"]["per_chain"].reverse()
    with np.testing.assert_raises(ValueError):
        reversal_test(large)


def check_batch(estimator):
    from diagnose import ordered, ordered_rows

    rng = np.random.default_rng(19)
    rows = rng.normal(size=(4, 69))
    rows[1, 35:] += 7
    rows[2] = 0
    rows[3, 2:35] = 1
    # Independent walkers, a nonzero transient and odd length. A constant
    # half must not hide the finite diagnostics of unrelated walkers.
    batch = ordered_rows(rows, estimator, discard=2)
    single = [ordered(x, estimator, discard=2) for x in rows]
    # Eight parts of eight visits, four in each half of 33 retained visits.
    starts = [2, 10, 18, 26, 36, 44, 52, 60]
    for row, trace in zip(batch, rows):
        np.testing.assert_allclose(row.pop("parts"), [trace[s:s+8].mean() for s in starts],
                                   rtol=0, atol=1e-15)
    assert all("parts" not in row for row in single)
    # A lone series is decided at three of its own standard errors. A batch
    # only labels the same shift and leaves the decision to its family.
    shifted = batch[1]
    assert shifted["equilibration"] == "possible drift" and shifted["half_shift_in_se"] > 3
    assert len(single[1]["reasons"]) == len(shifted["reasons"]) + 1
    assert dict(shifted, reasons=single[1]["reasons"], se=None, tau_int=None,
                effective_samples=None, status="inconclusive") == single[1]
    assert batch[:1] + batch[2:] == single[:1] + single[2:]
    args = [str(estimator), "--rows", "2", "69"]
    data = rows[:2].tobytes()
    result = subprocess.run(args, input=data, stdout=subprocess.PIPE, check=True)
    assert len(result.stdout.splitlines()) == 2
    rows[1, 7] = np.inf
    for command, payload in [(args, data[:-1]), (args, data+b"x"), (args, rows[:2].tobytes()),
                             (args[:2]+["0", "69"], b""), (args[:2]+[str(2**64), "69"], b"")]:
        failed = subprocess.run(command, input=payload, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        assert failed.returncode != 0


def check_family():
    from diagnose import PARTS, SIGNIFICANCE, extreme_replica, familywise, replica_statistics

    combined = familywise(dict(a=.5, b=None, c=.001))
    assert combined == dict(tests=2, smallest="c", smallest_p=.001, p=.002)
    assert familywise(dict(a=.75, b=.5))["p"] == 1 and familywise(dict(a=None))["p"] is None

    whole = np.ones(PARTS)
    late = np.repeat([-1., 1.], PARTS // 2)
    # Two replicas at +1 and -1. One of 256 choices keeps eight leading parts.
    leading = extreme_replica([whole, -whole], [3, 5], whole)
    assert leading["p"] == 4 / 256 and leading["seed"] == 3 and leading["tail"] == "high"
    assert math.isclose(leading["standardized"], math.sqrt(8))
    # Nine choices lead in at least seven parts.
    once = np.array([1.] * 7 + [-1.])
    assert extreme_replica([once, -once], [3, 5], whole)["p"] == 4 * 9 / 256
    # The signed sum compares the late half with the early half.
    assert extreme_replica([late, -late], [3, 5], late) == leading
    assert extreme_replica([late, -late], [3, 5], whole)["p"] == 1
    # Three replicas keep one order throughout. Eight parts resolve it.
    ordered = extreme_replica(np.outer([0., 1., 2.], whole), [3, 5, 7], whole)
    assert ordered["p"] == 6 / 3**8 < SIGNIFICANCE and ordered["seed"] == 7
    assert extreme_replica(np.ones((3, PARTS)), [3, 5, 7], whole)["p"] == 1

    # 144 replicas whose parts hold the same ideal Gaussian sample in a
    # different order. No replica keeps its rank from part to part.
    count = 144
    seeds = list(range(count))
    ideal = np.array([NormalDist().inv_cdf((i + .5) / count) for i in range(count)])
    table = np.stack([ideal[(step * np.arange(count) + 7 * step * step) % count]
                      for step in (1, 5, 7, 11, 13, 17, 19, 23)], axis=1)
    free = extreme_replica(table, seeds, whole)
    assert free["p"] > .5 and abs(free["standardized"]) < 3
    # Take the replica whose last six parts are the most ordinary.
    plain = int(np.argsort(table[:, 2:].sum(axis=1))[count // 2])
    # A persistent offset of 1.75 part deviations is five deviations of the
    # replica mean. The same total in two parts could be anyone's draw.
    for parts, flagged in ((8, True), (4, True), (2, False)):
        moved = table.copy()
        moved[plain, -parts:] += 1.75 * 8 / parts
        test = extreme_replica(moved, seeds, whole)
        assert test["seed"] == plain and test["tail"] == "high"
        assert (test["p"] < SIGNIFICANCE) == flagged
    # Two parts beyond every other value meet in one replica once in 144
    # arrangements. Their size adds nothing.
    moved = table.copy()
    moved[plain, :2] = 1e9
    assert .005 < extreme_replica(moved, seeds, whole)["p"] < .01
    moved[plain] = 1e9
    stuck = extreme_replica(moved, seeds, whole)
    assert math.isclose(stuck["p"], 2 * count * float(count)**-8) and stuck["seed"] == plain

    def rows(values):
        return [dict(n=64, status="estimated", reasons=[], se=1., parts=list(row)) for row in values]

    stats = replica_statistics(table.mean(axis=1), seeds, chains=rows(table))
    assert stats["status"] == "estimated" and not stats["reasons"]
    assert stats["extreme_mean"] == free and stats["extreme_shift"]["p"] > .5
    moved = table.copy()
    moved[plain, 4:] += 30
    stats = replica_statistics(moved.mean(axis=1), seeds, chains=rows(moved))
    assert stats["status"] == "inconclusive" and stats["se"] is None
    assert stats["reasons"] == [f"Most extreme {label} exceeds the family-wise three-sigma level"
                                for label in ("replica mean", "half-to-half shift")]
    assert stats["extreme_shift"]["seed"] == stats["extreme_mean"]["seed"] == plain
    # Chains diagnosed one at a time carry no parts and no family test.
    alone = replica_statistics(table.mean(axis=1), seeds, chains=[
        dict(n=64, status="estimated", reasons=[], se=1.)] * count)
    assert "extreme_mean" not in alone and alone["status"] == "estimated"


def check_calibration(estimator):
    import calibrate

    rng = np.random.default_rng(5)
    # Inefficiency three means a lag-one correlation of one half for either shape.
    for shape, variance in (("gaussian", 1), ("square", 2)):
        values, scale = calibrate.walkers(rng, 4096, 64, 3., shape)
        assert values.shape == (4096, 64)
        centered = values - values.mean()
        lag = (centered[:, 1:] * centered[:, :-1]).mean() / centered.var()
        assert abs(lag - .5) < .02 and abs(values.var() / variance - 1) < .05
        assert abs(values.mean(axis=1).std() / scale - 1) < .04
    base = np.zeros((16, 8))
    for defect, expected in (("offset", [3.] * 8), ("jump", [0.] * 4 + [6.] * 4)):
        values = base.copy()
        calibrate.disturb(values, 1., defect, 3.)
        assert values[0].tolist() == expected and not values[1:].any()
    calibrate.disturb(base, 1., "drift", 3.)
    assert (base[:, :4] == 1.5).all() and not base[:, 4:].any()

    options = ["--series-tool", str(estimator), "--chains", "12", "--visits", "256",
               "--observable", "3", "gaussian", "--observable", "3", "square", "--trials", "3"]
    clean = calibrate.main(options)
    json.dumps(clean, allow_nan=False)
    assert clean == calibrate.main(options + ["--jobs", "2"])
    assert clean["trials"] == 3 and clean["settings"]["defect"] is None
    assert set(clean["observables"]) == {"gaussian-3", "square-3"}
    stuck = calibrate.main(options + ["--defect", "offset", "40"])
    assert stuck["inconclusive"] == stuck["family"] == 3
    for item in stuck["observables"].values():
        assert item["tests"]["extreme_mean"] == 3 and item["tests"]["extreme_shift"] == 0
    for bad in (["--chains", "0"], ["--observable", "1", "gaussian"], ["--defect", "tilt", "1"],
                ["--observable", "3", "gaussian"]):
        with np.testing.assert_raises(ValueError):
            calibrate.main(options + bad)


def main(estimator):
    check_batch(estimator)
    check_family()
    check_calibration(estimator)
    check_panel()
    check_reversals()
    check_controls()
    seeds = [11, 17, 23, 29]
    pattern = np.tile(np.repeat([1., -1.], 4), 8)
    offsets = np.array([-2., -1., 1., 2.]) / 32
    # Each part of eight visits holds one period. A balanced sign per part
    # varies the part means without moving any half or whole-chain mean.
    signs = np.array([[1, -1, 1, -1, 1, -1, 1, -1], [1, 1, -1, -1, 1, 1, -1, -1],
                      [1, -1, -1, 1, 1, -1, -1, 1], [1, 1, -1, -1, -1, -1, 1, 1]])
    stationary = pattern + offsets[:, None] + np.repeat(signs, 8, axis=1) / 4

    def inspect(data, **kwargs):
        report = diagnose_ensemble({"energy": data}, seeds, estimator, **kwargs)
        json.dumps(report, allow_nan=False)
        return report["observables"]["energy"]

    report = diagnose_ensemble({"energy": stationary, "spin": -2 * stationary},
                               np.array(seeds), estimator)
    assert report["status"] == "estimated" and report["visits_per_chain"] == 64
    # Constant zero shifts leave no common-shift test. Two tests remain each.
    assert report["significance"] == dict(tests=4, smallest="energy.extreme_mean",
                                          smallest_p=1., p=1.)
    energy = report["observables"]["energy"]
    assert energy["mean"] == 0 and energy["diagnostic"]["drift_seeds"] == []
    assert energy["diagnostic"]["mean_half_shift"] == 0
    assert energy["diagnostic"]["common_drift"] is False
    assert energy["tests"] == dict(mean_half_shift=None, extreme_mean=1., extreme_shift=1.)
    assert energy["local_warnings"] == []
    chains = energy["per_chain"]
    np.testing.assert_array_equal([c["parts"] for c in chains], offsets[:, None] + signs / 4)
    assert math.isclose(energy["se"], offsets.std(ddof=1) / 2)
    assert math.isclose(energy["within_chain_se"], math.sqrt(sum(c["se"]**2 for c in chains)) / 4)
    assert energy["tau_int_median"] == median(c["tau_int"] for c in chains)
    assert math.isclose(energy["effective_samples"],
                        16 / sum(1 / c["effective_samples"] for c in chains))
    # Every half has variance (1 + 1/16) * 32/31 around its unchanged mean.
    expected = math.sqrt(31 / 32 + np.repeat(offsets, 2).var(ddof=1) * 31 / 34)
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
    # One choice in 256 repeats the four displaced parts. Four replicas
    # cannot attribute them to one replica at three sigma. Split R-hat and
    # the listed replica keep the warning.
    extreme = suspect["diagnostic"]["extreme_shift"]
    assert extreme["seed"] == seeds[1] and extreme["tail"] == "low"
    assert suspect["tests"]["extreme_shift"] == extreme["p"] and .0027 < extreme["p"] < 8 / 256
    assert suspect["local_warnings"] == [] and suspect["split_rhat"] > 1.01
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
    # Three degrees of freedom. The fixed three-SE rule stays the stricter one.
    assert shared["tests"]["mean_half_shift"] == diagnostic["mean_half_shift_p"] > .005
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
    # One replica leads every part. No shift singles it out.
    assert mixed["diagnostic"]["extreme_mean"]["seed"] == seeds[0]
    assert mixed["tests"]["extreme_mean"] == 8 / 4**8 and mixed["tests"]["extreme_shift"] == 1
    assert mixed["local_warnings"] == ["extreme_mean"]


if __name__ == "__main__":
    main(*sys.argv[1:])

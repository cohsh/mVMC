"""Controlled ordered traces for fixed-state ensemble diagnostics."""
import json
import math
from pathlib import Path
from statistics import NormalDist, median
import subprocess
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "skills/mvmc-sampling/scripts"))
from diagnose import SCREEN
from student_t import student_t_two_sided
from ensemble import diagnose_ensemble, reversal_test, structural_reasons
from control_variates import CONTROLS, QUANTITIES, adjust_means, adjust_observables, cross_fit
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

        blocks.append(dict(seed=1 + 8*i, base=windows(0),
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
    assert "control_walkers" not in report and assess_panel([], targets)["walkers"] == 0

    # A control with six of the walkers. Its variance of the mean is scale²/5.
    def fewer(block):
        return {window: {k: v[:6] for k, v in values.items()} for window, values in block["base"].items()}

    uneven = [dict(block, base=fewer(block)) for block in blocks]
    mixed = assess_panel(uneven, targets)
    assert mixed["status"] == "consistent" and (mixed["walkers"], mixed["control_walkers"]) == (8, 6)
    narrow = mixed["quantities"]["energy_per_site"]
    variances = scales**2 / 5
    assert math.isclose(narrow["arms"]["base"]["predicted_se_upper"]**2,
                        variances.mean() + 4 * variances.std(ddof=1) / math.sqrt(32))
    assert narrow["arms"]["candidate"] == energy["arms"]["candidate"]
    assert narrow["comparisons"] == energy["comparisons"]
    # The seed ranges follow the larger count. The slopes need the candidate's walkers.
    wide = [dict(block, seed=1 + 6*i) for i, block in enumerate(uneven)]
    short = [dict(block, raw=fewer(block)) for block in blocks]
    for invalid in (wide, short):
        with np.testing.assert_raises(ValueError):
            assess_panel(invalid, targets)

    # The second block starts where the eight walkers of the first one end.
    for change in [dict(seed=2), dict(seed=8), dict(seed=True), dict(pilot_seed=17)]:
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
    # Eight walkers. Each fit on seven of them keeps four independent controls.
    seeds = list(range(11, 19))
    rng = np.random.default_rng(7)
    x = rng.standard_normal((8, 4)) * [.25, 4, 2, .5] + [2, -3, 1, -1]
    slopes = np.array([[2., .5, 0.], [-1., 0., 1.], [0., .25, -3.], [1.5, -2., .25]])
    offsets = np.array([7., -2., .5])

    def table(y):
        return {**dict(zip(QUANTITIES, y.T)), **dict(zip(CONTROLS, x.T))}

    def rows(fit, walker):
        return [[fit["coefficients"][k][c][walker] for k in QUANTITIES] for c in CONTROLS]

    # Every fit recovers an exact linear relation and leaves its offsets.
    exact = table(offsets + x @ slopes)
    fit = json.loads(json.dumps(cross_fit(exact, np.array(seeds)), allow_nan=False))
    assert fit["seeds"] == seeds and fit["residual_dof"] == 2 and fit["condition_number"] >= 1
    for i in range(8):
        np.testing.assert_allclose(rows(fit, i), slopes, atol=1e-10)
    for k, values in adjust_means(exact, seeds, fit).items():
        np.testing.assert_allclose(values, offsets[QUANTITIES.index(k)], atol=1e-10)

    # With residuals the slopes of a walker solve the normal equations of the others.
    y = offsets + x @ slopes + rng.standard_normal((8, 3))
    noisy = table(y)
    fit = cross_fit(noisy, seeds)
    for i in range(8):
        keep = np.arange(8) != i
        xc = x[keep] - x[keep].mean(axis=0)
        expected = np.linalg.solve(xc.T @ xc, xc.T @ (y[keep] - y[keep].mean(axis=0)))
        np.testing.assert_allclose(rows(fit, i), expected, rtol=1e-10, atol=1e-12)
    adjusted = adjust_means(noisy, seeds, json.loads(json.dumps(fit, sort_keys=True)))
    assert tuple(adjusted) == QUANTITIES
    for j, k in enumerate(QUANTITIES):
        own = np.array([np.asarray(rows(fit, i))[:, j] @ x[i] for i in range(8)])
        np.testing.assert_allclose(adjusted[k], y[:, j] - own, atol=1e-12)
    # The values of a walker never enter its own slopes.
    moved = {k: v.copy() for k, v in noisy.items()}
    for values in moved.values():
        values[3] += 5
    other = cross_fit(moved, seeds)
    assert rows(other, 3) == rows(fit, 3)
    assert all(not np.isclose(rows(other, i), rows(fit, i)).any() for i in range(8) if i != 3)

    # A trace is adjusted at every visit with the slopes of its walker.
    wiggle = rng.standard_normal((8, 6))
    wiggle -= wiggle.mean(axis=1, keepdims=True)
    traces = {k: v[:, None] + (j + 1) * wiggle for j, (k, v) in enumerate(noisy.items())}
    raw = {k: traces[k] for k in QUANTITIES}
    controls = {k: traces[k] for k in CONTROLS}
    series = adjust_observables(raw, controls, seeds, fit)
    for j, k in enumerate(QUANTITIES):
        np.testing.assert_allclose(series[k].mean(axis=1), adjusted[k], atol=1e-12)
        own = sum(b * controls[c][2] for b, c in zip(np.asarray(rows(fit, 2))[:, j], CONTROLS))
        np.testing.assert_allclose(series[k][2], raw[k][2] - own, atol=1e-12)
        assert not np.shares_memory(raw[k], series[k])

    # The square of a skewed control has a true mean of one. Slopes fitted on
    # all walkers follow each control mean and bias the adjusted mean. Slopes
    # fitted on the other walkers do not. For Gaussian controls and residuals
    # of unit variance, m walkers and p controls give each adjusted walker the
    # variance 1 + p/(m - p - 3), and the walker scatter reports it.
    rng = np.random.default_rng(23)
    count, trials, p = 16, 400, len(CONTROLS)
    ids = list(range(count))
    crossed, shared, linear, reported = np.empty((4, trials))
    for t in range(trials):
        skewed = rng.exponential(size=(count, p)) - 1
        square = skewed[:, 0]**2
        means = {**dict.fromkeys(QUANTITIES, square), **dict(zip(CONTROLS, skewed.T))}
        crossed[t] = adjust_means(means, ids, cross_fit(means, ids))["energy_per_site"].mean()
        centered = skewed - skewed.mean(axis=0)
        common = np.linalg.lstsq(centered, square - square.mean(), rcond=None)[0]
        shared[t] = square.mean() - skewed.mean(axis=0) @ common
        normal = rng.standard_normal((count, p))
        response = 2 + normal @ [1., -2., .5, 1.5] + rng.standard_normal(count)
        means = {**dict.fromkeys(QUANTITIES, response), **dict(zip(CONTROLS, normal.T))}
        walkers = adjust_means(means, ids, cross_fit(means, ids))["double_occupancy"]
        linear[t], reported[t] = walkers.mean(), walkers.var(ddof=1) / count

    def error(estimates):
        return estimates.std(ddof=1) / math.sqrt(trials)

    assert abs(crossed.mean() - 1) < 3 * error(crossed)
    assert shared.mean() - 1 < -5 * error(shared)
    assert abs(linear.mean() - 2) < 3 * error(linear)
    variance = (1 + p / (count - p - 3)) / count
    assert abs(reported.mean() / variance - 1) < .05
    assert abs(reported.mean() / linear.var(ddof=1) - 1) < .15

    # One fit needs seven walkers and four independent controls in every subset.
    with np.testing.assert_raises(ValueError):
        cross_fit({k: v[:6] for k, v in noisy.items()}, seeds[:6])
    assert cross_fit({k: v[:7] for k, v in noisy.items()}, seeds[:7])["residual_dof"] == 1
    lone = np.zeros(8)
    lone[0] = 1
    for invalid in [noisy["charge"], 2 * noisy["charge"] - noisy["kinetic"], np.ones(8), lone,
                    np.full(8, np.nan), noisy["spin"].astype(complex), noisy["spin"][:7],
                    np.tile(noisy["spin"], (2, 1)).T]:
        with np.testing.assert_raises(ValueError):
            cross_fit(dict(noisy, spin=invalid), seeds)
    for bad in [{k: v for k, v in noisy.items() if k != "spin"}, dict(noisy, other=noisy["spin"])]:
        with np.testing.assert_raises(ValueError):
            cross_fit(bad, seeds)
    for ids in (seeds[::-1], [21, *seeds[1:]], [seeds[1], *seeds[1:]]):
        with np.testing.assert_raises(ValueError):
            adjust_means(noisy, ids, fit)
    for change in [dict(residual_dof=4), dict(condition_number=.5), dict(condition_number=1e9),
                   dict(condition_number=None), dict(coefficients={})]:
        with np.testing.assert_raises(ValueError):
            adjust_means(noisy, seeds, dict(fit, **change))
    for slopes in [1., [1.] * 7, [1.] * 7 + [float("inf")], [1.] * 7 + [True], np.ones(8)]:
        broken = json.loads(json.dumps(fit))
        broken["coefficients"]["energy_per_site"]["spin"] = slopes
        with np.testing.assert_raises(ValueError):
            adjust_observables(raw, controls, seeds, broken)
    with np.testing.assert_raises(ValueError):
        adjust_observables(raw, dict(controls, spin=controls["spin"][:, :5]), seeds, fit)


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
    from diagnose import (PARTS, SIGNIFICANCE, combined, extreme_replica, familywise,
                          replica_statistics, walker_shift_check)

    family = familywise(dict(a=.5, b=None, c=.001))
    assert family == dict(tests=2, smallest="c", smallest_p=.001, p=.002)
    assert familywise(dict(a=.75, b=.5))["p"] == 1 and familywise(dict(a=None))["p"] is None
    # A third of the level stands out among two tests and not among four.
    small = SIGNIFICANCE / 3
    assert combined([], dict(a=small, b=.5, c=None)) == (
        ["a exceeds the family-wise three-sigma level"],
        dict(tests=2, smallest="a", smallest_p=small, p=2 * small))
    reasons, family = combined(["late"], dict(a=small, b=.5, c=.5, d=.5))
    assert reasons == ["late"] and family["p"] == 4 * small
    assert combined([], dict(a=None))[0] == ["No calibrated test is available"]

    def walkers(means, first=3):
        return dict(seeds=list(range(first, first + 2 * len(means), 2)),
                    observables=dict(energy=dict(per_chain=[dict(mean=m) for m in means])))

    still = walkers([0.] * 4)
    same = walker_shift_check(still, still)
    assert same["reasons"] == same["structural"] == [] and same["tests"] == dict(energy=None)
    assert same["quantities"]["energy"]["status"] == "unchanged"
    # A mean of 2 with SE sqrt(1/6). Three degrees of freedom leave p near 0.016.
    moved = walker_shift_check(still, walkers([1., 2., 3., 2.]), "shift")
    assert moved["reasons"] == ["Mean shift exceeds three SE for energy"] and not moved["structural"]
    assert moved["tests"]["energy"] == moved["quantities"]["energy"]["p"]
    assert .016 < moved["tests"]["energy"] < .017
    fixed = walker_shift_check(still, walkers([1.] * 4), "shift")
    assert fixed["structural"] == fixed["reasons"] == [
        "Unresolved uncertainty in nonzero shift for energy"] and fixed["tests"] == dict(energy=None)
    # Four and six walkers share no pairing. Their variances of the mean are
    # 1/6 and 1/15. The approximate 5.4 degrees of freedom round down to five.
    few, many = walkers([-1., 0., 0., 1.]), walkers([2., 3., 3., 3., 3., 4.])
    apart = walker_shift_check(few, many, "shift")
    item = apart["quantities"]["energy"]
    assert item["n"] == [4, 6] and item["mean"] == 3 and math.isclose(item["se"], math.sqrt(7 / 30))
    assert math.isclose(apart["tests"]["energy"], student_t_two_sided(3 / math.sqrt(7 / 30), 5))
    assert apart["reasons"] == ["Mean shift exceeds three SE for energy"] and not apart["structural"]
    back = walker_shift_check(many, few, "shift")
    assert back["quantities"]["energy"]["mean"] == -3 and back["tests"] == apart["tests"]
    level = walker_shift_check(few, walkers([0.] * 6), "shift")
    assert level["structural"] == ["Unresolved uncertainty in nonzero shift for energy"]
    # Equal counts must share their seeds.
    with np.testing.assert_raises(ValueError):
        walker_shift_check(still, walkers([0.] * 4, 5))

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
    # Take the replica whose largest part is the smallest. No other replica
    # comes close, so the choice does not depend on how a platform rounds.
    spread = np.abs(table).max(axis=1)
    plain = int(spread.argmin())
    assert np.sort(spread)[1] - spread[plain] > .1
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
    assert stats["reasons"] == list(SCREEN.values()) and list(SCREEN) == ["extreme_mean", "extreme_shift"]
    assert stats["extreme_shift"]["seed"] == stats["extreme_mean"]["seed"] == plain
    # Without the screen the tests remain for a report that judges them together.
    kept = replica_statistics(moved.mean(axis=1), seeds, chains=rows(moved), screen=False)
    assert kept["status"] == "estimated" and not kept["reasons"] and kept["se"] > 0
    assert all(kept[key] == stats[key] for key in SCREEN)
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
    # Every trial falls below every level for the displaced walker only.
    levels = len(calibrate.LEVELS)
    assert stuck["inconclusive"] == 3 and stuck["family"] == [3] * levels
    for item in stuck["observables"].values():
        assert item["tests"]["extreme_mean"] == [3] * levels
        assert item["tests"]["extreme_shift"] == [0] * levels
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
    assert energy["local_warnings"] == energy["structural"] == []
    assert structural_reasons(report["observables"]) == []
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
    assert suspect["structural"] == suspect["reasons"] == [
        "At least one chain has unresolved mixing", "Split R-hat exceeds the specified limit"]
    assert structural_reasons(dict(spin=suspect), "raw ") == [
        "raw spin: At least one chain has unresolved mixing",
        "raw spin: Split R-hat exceeds the specified limit"]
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
    # The shared shift is a calibrated test. Nothing else is wrong here.
    assert shared["local_warnings"] == ["mean_half_shift"] and shared["structural"] == []
    assert diagnostic["mean_half_shift"] == -3 / 32
    assert math.isclose(diagnostic["half_shift_se"], math.sqrt(2 / 3) / 64)
    assert math.isclose(diagnostic["mean_half_shift_in_se"], -3 * math.sqrt(6))
    # Three degrees of freedom. The fixed three-SE rule stays the stricter one.
    assert shared["tests"]["mean_half_shift"] == diagnostic["mean_half_shift_p"] > .005
    identical = weak_shifts([1, 1, 1, 1])
    assert identical["status"] == "inconclusive" and identical["diagnostic"]["common_drift"]
    assert identical["diagnostic"]["mean_half_shift_in_se"] is None
    assert identical["structural"] == identical["reasons"] == [
        "Identical nonzero half-to-half shifts across chains"]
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
    assert mixed["structural"] == ["Replica scatter exceeds the within-chain prediction",
                                   "Split R-hat exceeds the specified limit"]
    assert mixed["reasons"] == mixed["structural"] + [SCREEN["extreme_mean"]]


if __name__ == "__main__":
    main(*sys.argv[1:])

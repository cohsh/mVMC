"""Inspect mVMC acceptance, SR histories, ordered series or independent runs."""
import argparse
from functools import reduce
import json
import math
import os
from pathlib import Path
import re
import shutil
from statistics import mean, stdev
import subprocess
import sys

import numpy as np

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "skills/mvmc-analysis/scripts"))
sys.path.insert(0, str(ROOT / "test/python"))
from mvmc_data import read_energy, read_energy_bin, read_srinfo, read_table
from regression import CONTROLS, chain_reports, modpara_values, read_time
from student_t import student_t_two_sided

# Two-sided Gaussian tail beyond three standard deviations.
SIGNIFICANCE = math.erfc(3 / math.sqrt(2))


def familywise(tests):
    """Bound the chance that the smallest of several p-values arises by chance.

    The Bonferroni bound holds for any dependence between the tests.
    Unavailable tests carry None and do not count.
    """
    known = {key: p for key, p in tests.items() if p is not None}
    if not known:
        return dict(tests=0, smallest=None, smallest_p=None, p=None)
    key = min(known, key=known.get)
    return dict(tests=len(known), smallest=key, smallest_p=known[key],
                p=min(1.0, len(known) * known[key]))


def combined(structural, tests):
    """Decide a report that combines several calibrated tests.

    Reasons beyond the tests stand on their own. The tests count together.
    The smallest p-value is compared with the three-sigma level after
    allowing for every test, so sound reports with many tests are flagged
    as rarely as a single test would be.
    """
    significance = familywise(tests)
    reasons = list(structural)
    if significance["p"] is None:
        reasons.append("No calibrated test is available")
    elif significance["p"] < SIGNIFICANCE:
        reasons.append(f"{significance['smallest']} exceeds the family-wise three-sigma level")
    return reasons, significance


# Equal consecutive parts of each chain compared by the family-wise screen.
# A replica displaced during half of its chain then stands out in four.
PARTS = 8
# Numerical resolution of the screen. Part means are rounded to GRID steps
# per typical spread and count as equally extreme beyond REACH spreads.
GRID, REACH = 64, 16
# Reason given when the screen singles out a replica.
SCREEN = dict(extreme_mean="Most extreme replica mean exceeds the family-wise three-sigma level",
              extreme_shift="Most extreme half-to-half shift exceeds the family-wise three-sigma level")


def extreme_replica(parts, seeds, signs):
    """Test the replica with the most extreme signed sum over its chain parts.

    Independent replicas share one distribution in each part. When the
    parts of a chain are also independent of each other, any choice of one
    value per part is as likely as an observed replica. Count the choices
    at least as extreme as the largest and the smallest observed sum, then
    allow for both tails and for the selection among replicas. The count
    is exact for the rounded values and assumes no distributional shape.
    An unusual part alone does not single out a replica, since any
    replica could have drawn it.
    """
    data = np.asarray(parts, dtype=float) * signs
    replicas = len(data)
    spreads = data.std(axis=0)
    spread = float(np.median(spreads)) or float(spreads.max())
    if not spread:
        return dict(seed=None, tail=None, standardized=None, p=1.0)
    steps = np.rint((data - np.median(data, axis=0)) * (GRID / spread))
    steps = np.clip(steps, -GRID * REACH, GRID * REACH).astype(np.int64)
    steps -= steps.min(axis=0)
    # Number of choices for each possible sum. Small counts stay exact.
    counts = reduce(np.convolve, [np.bincount(column).astype(float) for column in steps.T])
    sums = steps.sum(axis=1)
    high, low = counts[sums.max():].sum(), counts[:sums.min() + 1].sum()
    worst = int(np.argmax(sums) if high <= low else np.argmin(sums))
    # Location and scale of one random choice, for a readable distance.
    scale = math.sqrt(float(steps.var(axis=0).sum()))
    return dict(seed=int(seeds[worst]), tail="high" if high <= low else "low",
                standardized=(float(sums[worst]) - float(steps.mean(axis=0).sum())) / scale,
                p=min(1.0, 2 * replicas * float(min(high, low)) / float(replicas)**steps.shape[1]))


def replica_statistics(means, seeds, *, chains=(), screen=True):
    """Estimate sampling uncertainty across independent equal-budget replicas.

    Without screen, keep both family-wise tests and leave the decision to
    a report that judges them together with its other tests.
    """
    values = list(map(float, means))
    seeds = list(seeds)
    if (not values or len(values) != len(seeds) or len(set(seeds)) != len(seeds)
            or any(not isinstance(seed, (int, np.integer)) for seed in seeds)):
        raise ValueError("Provide one distinct seed per replica")
    if any(not math.isfinite(v) for v in values):
        raise ValueError("Nonfinite replica estimate")
    summary = dict(n=len(values), mean=mean(values), minimum=min(values),
                   maximum=max(values), se=None, status="inconclusive", reasons=[])
    if len(values) < 2:
        summary["reasons"].append("Only one independent estimate")
    elif min(values) == max(values):
        summary["reasons"].append("Identical estimates cannot establish mixing")
    else:
        summary.update(se=stdev(values) / math.sqrt(len(values)), status="estimated")
    if chains:
        if len(chains) != len(values):
            raise ValueError("Missing diagnostics for some replica means")
        if len({c["n"] for c in chains}) != 1:
            raise ValueError("Use equal-length traces for the replica comparison")
        if any(c["status"] != "estimated" or c["reasons"] or c["se"] is None for c in chains):
            summary["reasons"].append("At least one chain has unresolved mixing")
            summary.update(status="inconclusive", se=None)
        elif summary["se"] is not None:
            expected = math.sqrt(math.fsum(c["se"] ** 2 for c in chains)) / len(chains)
            summary["within_chain_se"] = expected
            if summary["se"] > 3 * expected:
                summary["reasons"].append("Replica scatter exceeds the within-chain prediction")
                summary["status"] = "attention"
        # Judge the replicas as one family. A fixed limit for each replica
        # would flag nearly every large stationary ensemble.
        table = [c.get("parts") for c in chains]
        if None not in table:
            late = np.repeat([-1.0, 1.0], PARTS // 2)
            for key, signs in (("extreme_mean", abs(late)), ("extreme_shift", late)):
                summary[key] = test = extreme_replica(table, seeds, signs)
                if screen and test["p"] < SIGNIFICANCE:
                    summary["reasons"].append(SCREEN[key])
                    summary.update(status="inconclusive", se=None)
    return summary


def acceptance(path):
    return acceptance_rows(read_time(path))


def acceptance_rows(rows):
    moves = {}
    for name in rows[0]:
        if not name.startswith("n_"):
            continue
        move = name[2:]
        trials = sum(row[name] for row in rows)
        # OutputTime prints rounded fractions, so the combined rate is approximate.
        weighted = math.fsum(row[name] * row["acc_" + move] for row in rows)
        moves[move] = dict(trials=trials, rate=weighted / trials if trials else None,
                           zero_rate_steps=sum(row[name] > 0 and row["acc_" + move] == 0
                                               for row in rows))
    attempted = [m for m in moves.values() if m["trials"]]
    reasons = []
    if not attempted:
        reasons.append("No proposals recorded")
    elif not any(m["rate"] for m in attempted):
        reasons.append("All reported rates are zero. Check sector connectivity and rounding.")
    return dict(steps=len(rows), moves=moves, reasons=reasons,
                status="attention" if reasons else "descriptive")


def read_sr_history(history, *, energy=None, time_log=None, cg=None,
                    expected_steps=None, max_update=None):
    """Return diagnostics and the same energy records used to compute them."""
    table, has_info = read_srinfo(history, cg=cg)
    n = len(table)
    if expected_steps is not None and expected_steps <= 0:
        raise ValueError("Expected step count must be positive")
    active = table[:, 1]
    update = np.abs(table[:, 6])
    issues = {}

    def flag(reason, mask):
        found = np.flatnonzero(mask)
        if found.size:
            issues[reason] = dict(count=int(found.size), first_step=int(found[0]) + 1)
        return int(found.size)

    flag("No active parameters", active == 0)
    flag("Active dimension changed", np.r_[False, np.diff(active) != 0])
    flag("Zero update with active parameters", (update == 0) & (active > 0))
    flag("Negative reported minimum", table[:, 5] < 0)
    negative_info = None
    if has_info:
        negative_info = flag("CG failure or fallback, inspect stderr", table[:, 8] < 0)
    if max_update is not None:
        flag("Update exceeds requested bound", update > max_update)
    peak = int(np.argmax(update))
    result = dict(steps=n, active_min=int(min(active)), active_max=int(max(active)),
                  max_diag_cut=int(max(table[:, 3])), largest_update=float(update[peak]),
                  peak_step=peak + 1, peak_coordinate=int(table[peak, 7]), issues=issues,
                  cg_negative_info_steps=negative_info, convergence="undetermined", reasons=[])
    if expected_steps is not None and n != expected_steps:
        result["reasons"].append("SR record count differs from the requested step count")
    records = None
    if energy is not None:
        records = read_energy(energy)
        values = records[:, 0]
        if len(values) != n:
            result["reasons"].append("Energy and SR record counts differ")
        result.update(energy_records=len(values), first_energy=float(values[0]),
                      last_energy=float(values[-1]), minimum_energy=float(min(values)))
        if n == len(values) and n >= 2:
            window = n // 2
            result.update(window_steps=window,
                          energy_shift=float(mean(values[-window:]) - mean(values[:window])),
                          early_update_median=float(np.median(update[:window])),
                          late_update_median=float(np.median(update[-window:])))
    if time_log is not None:
        result["acceptance"] = rates = acceptance(time_log)
        result["reasons"].extend(rates["reasons"])
        if n != rates["steps"]:
            result["reasons"].append("Acceptance and SR record counts differ")
    result["status"] = "attention" if issues or result["reasons"] else "descriptive"
    return result, records


def _geyer_rows(rows, executable):
    """Use the same C estimator for a scalar pipe and a native double matrix."""
    count, n = rows.shape
    if count > 1:
        proc = subprocess.run([str(executable), "--rows", str(count), str(n)],
                              input=np.ascontiguousarray(rows, dtype=np.float64).tobytes(),
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if not proc.returncode:
            lines = proc.stdout.splitlines()
            if len(lines) != count:
                raise ValueError("Incomplete Geyer batch")
            return [json.loads(line) for line in lines]
        # Old pinned builds only accept the original one-argument protocol.
        if proc.stderr.strip() != b"Usage: mvmc_series COUNT < values.txt":
            raise ValueError(proc.stderr.decode(errors="replace").strip() or "Geyer estimation failed")
    results = []
    for values in rows:
        proc = subprocess.run([str(executable), str(n)], universal_newlines=True,
                              input="\n".join(map(repr, map(float, values))),
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if proc.returncode:
            raise ValueError(proc.stderr.strip() or "Geyer estimation failed")
        results.append(json.loads(proc.stdout))
    return results


def _estimates(rows, executable):
    n = rows.shape[1]
    output = []
    pending = []
    for i, values in enumerate(rows):
        result = dict(n=n, mean=float(mean(values)), se=None, tau_int=None,
                      effective_samples=None, status="inconclusive", reasons=[])
        if n < 8:
            result["reasons"].append("Fewer than eight ordered observations")
        elif np.all(values == values[0]):
            result["reasons"].append("Constant series. Check for a frozen chain or an exact observable.")
        else:
            pending.append(i)
        output.append(result)
    if not pending:
        return output
    active = rows if len(pending) == len(rows) else rows[pending]
    for i, stats in zip(pending, _geyer_rows(active, executable)):
        result = output[i]
        g = stats["g"]
        if stats["n"] != n or g < 1 or not math.isfinite(g):
            raise ValueError("Invalid estimator response")
        if stats["variance"] <= 0 or stats["positive_pairs"] * 2 >= n:
            result["reasons"].append("Autocorrelation scale unresolved")
        elif n / g < 8:
            result["reasons"].append("Fewer than eight effective observations")
        else:
            result.update(tau_int=g / 2, effective_samples=n / g,
                          se=math.sqrt(stats["variance"] / (n - 1) * g),
                          status="estimated")
    return output


def estimate(values, executable):
    """Call the same Geyer initial-positive estimator used for Power-Lanczos."""
    return _estimates(np.asarray(values, dtype=float)[None, :], executable)[0]


def ordered(values, series_tool, *, discard=0, lag_unit="sample"):
    """Diagnose one ordered trace or sequence of fixed-state bin means."""
    values = np.asarray(values, dtype=float)
    if values.ndim != 1:
        raise ValueError("Expected one ordered series")
    result, = ordered_rows(values[None, :], series_tool, discard=discard, lag_unit=lag_unit)
    if result["equilibration"] == "possible drift":
        # A lone series has no ensemble to compare with.
        result["reasons"].append("Large half-to-half shift. Check longer warmup and independent starts.")
        result.update(se=None, tau_int=None, effective_samples=None, status="inconclusive")
    return result


def ordered_rows(rows, series_tool, *, discard=0, lag_unit="sample"):
    """Estimate full and split traces without crossing walker boundaries.

    A shift above three of its own standard errors only labels a row.
    Pass the rows to replica_statistics to judge an ensemble as a family.
    """
    rows = np.asarray(rows, dtype=float)
    if rows.ndim != 2 or not len(rows) or not np.isfinite(rows).all():
        raise ValueError("Expected one finite value per observation")
    if not 0 <= discard < rows.shape[1]:
        raise ValueError("Discard must leave at least one observation")
    rows = rows[:, discard:]
    results = _estimates(rows, series_tool)
    for result in results:
        result.update(discard=discard, lag_unit=lag_unit, equilibration="undetermined")
    half = rows.shape[1] // 2
    if not half:
        return results
    first = _estimates(rows[:, :half], series_tool)
    last = _estimates(rows[:, -half:], series_tool)
    # Equal consecutive parts inside each half for the family-wise screen.
    length = half // (PARTS // 2) if len(rows) > 1 else 0
    if length:
        starts = [origin + k * length for origin in (0, rows.shape[1] - half)
                  for k in range(PARTS // 2)]
        means = np.stack([rows[:, s:s+length].mean(axis=1) for s in starts], axis=1)
        for result, row in zip(results, means):
            result["parts"] = row.tolist()
    for result, early, late in zip(results, first, last):
        difference = late["mean"] - early["mean"]
        result.update(half_length=half, late_minus_early=difference)
        if early["se"] and late["se"]:
            scale = math.hypot(early["se"], late["se"])
            result["half_shift_in_se"] = difference / scale
            if abs(difference) > 3 * scale:
                result["equilibration"] = "possible drift"
        else:
            result["reasons"].append("Insufficient variation or length for the split comparison")
            result["status"] = "inconclusive"
    return results


def one_bin(path):
    return float(read_energy_bin(path)[0, 0])


def walker_quantities(traces, sites):
    """Convert each total energy to energy per site and retain square densities."""
    if sites <= 0:
        raise ValueError("Expected a positive site count")
    result = dict(energy_per_site=np.asarray(traces["energy"], dtype=float) / sites)
    if "double_occupancy" in traces:
        for name in ("double_occupancy", "staggered_z2"):
            result[name] = np.asarray(traces[name], dtype=float)
    return result


def walker_means(history, sites):
    """Convert the solver's own sums over each walker into means per visit."""
    sums = history["walkers"]
    visits = sums["visits"]
    if sites <= 0 or visits <= 0:
        raise ValueError("Expected positive site and visit counts")
    means = dict(energy_per_site=np.asarray(sums["energy"], dtype=float) / (visits * sites),
                 double_occupancy=np.asarray(sums["doubles"], dtype=float) / (visits * sites),
                 staggered_z2=np.asarray(sums["staggered2"], dtype=float) / (4.0 * sites * sites * visits))
    means.update({name: np.asarray(sums[name], dtype=float) / visits for name in CONTROLS})
    return means


def walker_shift_check(first, second, label="correction"):
    """Check the change of each mean from one set of walkers to another.

    Sets with the same seeds are compared walker by walker. Sets of
    different sizes have no pairing. Their means are then compared as
    independent samples with separate variances and the degrees of
    freedom rounded down.
    """
    if first["observables"].keys() != second["observables"].keys():
        raise ValueError("Expected the same quantities")
    paired = first["seeds"] == second["seeds"]
    if not paired and len(first["seeds"]) == len(second["seeds"]):
        raise ValueError("Expected paired seeds for equal walker counts")
    quantities, structural, local, tests = {}, [], [], {}
    for name, original in first["observables"].items():
        sides = ((original["per_chain"], first["seeds"]),
                 (second["observables"][name]["per_chain"], second["seeds"]))
        if any(len(rows) != len(seeds) for rows, seeds in sides):
            raise ValueError("Unequal walker records")
        if paired:
            shifts = [b["mean"] - a["mean"] for a, b in zip(sides[0][0], sides[1][0])]
            stats = replica_statistics(shifts, first["seeds"])
            dof = stats["n"] - 1
        else:
            a, b = (replica_statistics([row["mean"] for row in rows], seeds) for rows, seeds in sides)
            stats = dict(n=[a["n"], b["n"]], mean=b["mean"] - a["mean"], se=None,
                         status="inconclusive", reasons=[])
            if a["se"] and b["se"]:
                left, right = a["se"]**2, b["se"]**2
                stats.update(se=math.sqrt(left + right), status="estimated")
                dof = int((left + right)**2 / (left**2 / (a["n"] - 1) + right**2 / (b["n"] - 1)))
        tests[name] = None
        if paired and stats["minimum"] == stats["maximum"] == 0:
            stats.update(status="unchanged", reasons=[])
        elif stats["se"] is None:
            structural.append(f"Unresolved uncertainty in nonzero {label} for {name}")
        else:
            tests[name] = stats["p"] = student_t_two_sided(stats["mean"] / stats["se"], dof)
            if abs(stats["mean"]) > 3 * stats["se"]:
                local.append(f"Mean {label} exceeds three SE for {name}")
        quantities[name] = stats
    # The structural reasons hold without the calibrated tests.
    return dict(reasons=structural + local, structural=structural, tests=tests,
                quantities=quantities)


def chain_ensemble(work, count, series_tool, *, discard=0, square=None, local_parts=None,
                   attempts=None, controls=False, fit=None):
    """Read one fixed-state run and diagnose each retained walker observable.

    With controls, adjust every walker with slopes fitted on the others.
    Pass the fit recorded with a timed run to reuse exactly those slopes.
    """
    from ensemble import diagnose_ensemble

    fields = modpara_values(work / "modpara.def")
    if fields["NVMCCalMode"] != "1":
        raise ValueError("Ensemble diagnostics require a fixed wave function")
    settings = dict(square=square, local_parts=local_parts, attempts=attempts)
    settings = {key: value for key, value in settings.items() if value is not None}
    controls = controls or fit is not None
    options = dict(settings, control=True) if controls else settings
    traces = chain_reports(work, count, series_tool=None, trace=True, **options)
    sites = int(fields["Nsite"])
    observables = walker_quantities(traces, sites)
    seeds = traces["seeds"]
    if controls:
        from control_variates import adjust_observables, cross_fit

        series = traces["controls"]
        # The parser checks each equal-budget bin against the solver's sums.
        # Recompute only when the retained interval differs from the full run.
        if discard:
            means = {k: np.asarray(v, dtype=float)[:, discard:].mean(axis=1)
                     for k, v in {**observables, **series}.items()}
            observed = {k: float(np.asarray(v)[:, discard:].mean()) for k, v in series.items()}
        else:
            means = walker_means(traces, sites)
            observed = {k: mean(row["control_means"][k] for row in traces["steps"]) for k in series}
        if fit is None:
            fit = cross_fit(means, seeds)
        values = adjust_observables(observables, series, seeds, fit)
    report = diagnose_ensemble(observables, seeds, series_tool, discard=discard)
    if controls:
        adjusted = diagnose_ensemble(values, seeds, series_tool, discard=discard)
        report.update(adjusted=adjusted, control_means=observed, fit=fit,
                      correction_check=walker_shift_check(report, adjusted))
    return dict(report, sites=sites, **settings)


def diagnose(args):
    if args.mode == "acceptance":
        return acceptance(args.time_log)
    if args.mode == "ensemble":
        from ensemble import reversal_test
        if args.controls and not args.square:
            raise ValueError("Control variates require --square")
        report = chain_ensemble(args.work, args.chains, args.series_tool, discard=args.discard,
                                square=args.square, local_parts=args.local_parts,
                                attempts=args.attempts, controls=args.controls)
        if args.controls:
            if report["adjusted"]["reasons"] or report["correction_check"]["reasons"]:
                report["status"] = "inconclusive"
                report["reasons"] = [*report["reasons"], *report["adjusted"]["reasons"],
                                     *report["correction_check"]["reasons"]]
        if args.discard == 0:
            report["reversal"] = reversal_test(report)
        return report
    if args.mode == "sr":
        report, _ = read_sr_history(args.history, energy=args.energy, time_log=args.time_log,
                                    expected_steps=args.expected_steps, max_update=args.max_update)
        return report
    if len(set(p.resolve() for p in args.files)) != len(args.files):
        raise ValueError("Repeated input files")
    if args.mode == "bins":
        labels = [re.fullmatch(r"(.+)_out_(\d+)\.dat", path.name)
                  for path in args.files]
        if any(labels):
            if not all(labels):
                raise ValueError("Cannot order mixed named and unnamed bins")
            indices = [int(label[2]) for label in labels]
            if (len({(p.resolve().parent, label[1]) for p, label in zip(args.files, labels)}) != 1
                    or any(right != left + 1 for left, right in zip(indices, indices[1:]))):
                raise ValueError("Expected consecutive bins from one run in chronological order")
        result = ordered([one_bin(path) for path in args.files], args.series_tool,
                         discard=args.discard, lag_unit="bin")
    else:
        chains = []
        if args.mode == "replicas":
            values = [one_bin(path) for path in args.files]
        else:
            series = [read_table(path, 1)[:, 0] for path in args.files]
            if len(series) == 1:
                chains = [ordered(series[0], args.series_tool, discard=args.discard)]
                if args.seeds is None:
                    return check_precision(chains[0], args.target_se)
            else:
                # Several equal-length chains are judged together as one family.
                chains = ordered_rows(series, args.series_tool, discard=args.discard)
            values = [chain["mean"] for chain in chains]
        if args.seeds is None:
            raise ValueError("Multiple chains require distinct --seeds")
        result = replica_statistics(values, args.seeds, chains=chains)
        result.update(seeds=args.seeds, estimates=values)
        if chains:
            result["chains"] = chains
    return check_precision(result, args.target_se)


def check_precision(result, target):
    if target is not None:
        result.update(target_se=target, precision="undetermined")
        if result["status"] == "estimated":
            if result["se"] > target:
                result.update(precision="more sampling needed", status="attention")
            else:
                result["precision"] = "within requested SE"
    return result


def positive(text):
    value = float(text)
    if not math.isfinite(value) or value <= 0:
        raise argparse.ArgumentTypeError("Choose a positive finite value")
    return value


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="mode")
    for mode, help_text in (
            ("sr", "SR diagnostics with optional energy and time histories"),
            ("acceptance", "Trial-weighted rates from one time log"),
            ("ensemble", "Ordered walker traces from one fixed-state run"),
            ("trace", "One scalar column per file, one fixed-state chain per file"),
            ("bins", "Consecutive ordinary energy files from one fixed-state run"),
            ("replicas", "One ordinary energy file per independent matched run")):
        command = commands.add_parser(mode, help=help_text)
        command.add_argument("--json", action="store_true", help="Emit compact JSON")
        if mode == "acceptance":
            command.add_argument("time_log", type=Path)
        elif mode == "ensemble":
            command.add_argument("work", type=Path, help="Directory containing modpara.def and run.log")
            command.add_argument("--chains", type=int, required=True, help="Expected walker count")
            command.add_argument("--square", type=int, metavar="L",
                                 help="Check square observables for even L and site = x + L*y")
            command.add_argument("--controls", action="store_true",
                                 help="Adjust each walker with controls fitted on the other walkers")
            command.add_argument("--local-parts", type=int,
                                 help="Expected local parts in a mixed update (0 to 15)")
            command.add_argument("--attempts", type=int,
                                 help="Mixed-update attempts per walker interval, including warmup")
        elif mode == "sr":
            command.add_argument("history", type=Path)
            command.add_argument("--energy", type=Path)
            command.add_argument("--time-log", type=Path)
            command.add_argument("--expected-steps", type=int)
            command.add_argument("--max-update", type=positive)
        else:
            command.add_argument("files", type=Path, nargs="+")
            command.add_argument("--target-se", type=positive)
            if mode != "bins":
                command.add_argument("--seeds", type=int, nargs="+", required=mode == "replicas")
        if mode in ("ensemble", "trace", "bins"):
            default = Path(os.getenv("BUILD_DIR", "build")) / "tool/mvmc_series"
            command.add_argument("--series-tool", type=Path,
                                 default=default if default.exists() else
                                 Path(shutil.which("mvmc_series") or default))
            command.add_argument("--discard", type=int, default=0,
                                 help="Remove leading records per chain or ordered bin sequence")
    args = parser.parse_args()
    if not args.mode:
        parser.error("Select a diagnostic")
    try:
        report = dict(mode=args.mode, **diagnose(args))
        if args.json:
            print(json.dumps(report, allow_nan=False))
        else:
            for key, value in report.items():
                print("{} = {}".format(key, json.dumps(value, allow_nan=False)))
    except (OSError, ValueError, ArithmeticError, KeyError) as exc:
        if args.json:
            print(json.dumps(dict(status="error", error=str(exc)), allow_nan=False))
        else:
            print(str(exc), file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())

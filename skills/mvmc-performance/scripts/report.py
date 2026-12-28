"""Compare equal-budget fixed-state replica sets, using a matched workload ID."""
import argparse
import json
import math
from pathlib import Path
import statistics
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "skills/mvmc-sampling/scripts"))
from diagnose import one_bin, replica_statistics


def positive(value, field, integer=False):
    if (isinstance(value, bool) or not isinstance(value, (int,) if integer else (int, float))
            or not math.isfinite(value) or value <= 0):
        raise ValueError("Invalid " + field)
    return value


def precision_cost(seconds, se, target):
    """Estimate the serial cost of independent repetitions at a target SE."""
    positive(seconds, "elapsed time")
    positive(target, "target standard error")
    if se is None:
        return dict(seconds_times_se_squared=None, projected_seconds=None)
    positive(se, "standard error")
    return dict(seconds_times_se_squared=seconds * se**2,
                projected_seconds=seconds * (se / target)**2)


def elapsed_ratio(first, current, same_binary_fixed_work=False):
    """Only attribute speedup to workers for a single, fixed-work binary."""
    speedup = first["wall_seconds"] / current["wall_seconds"]
    efficiency = (speedup * first["workers"] / current["workers"]
                  if same_binary_fixed_work else None)
    return dict(speedup=speedup, parallel_efficiency=efficiency)


def summarize(base, case, target, paths):
    ranks = positive(case["ranks"], "MPI ranks", True)
    threads = positive(case["threads"], "threads per rank", True)
    times, memory, means, seeds = [], [], [], []
    for item in case["replicas"]:
        cost, energy = [(base / item[key]).resolve() for key in ("cost", "energy")]
        if cost in paths or energy in paths or energy == cost:
            raise ValueError("Reused measurement or energy file")
        paths.update((cost, energy))
        usage = json.loads(cost.read_text())
        if usage["exit_code"] != 0 or usage.get("status", "completed") != "completed":
            raise ValueError("Failed runs cannot enter a speed comparison")
        times.append(positive(usage["wall_seconds"], "elapsed time"))
        memory.append(positive(usage["max_rss_bytes"], "local process peak RSS", True))
        means.append(one_bin(energy))
        seeds.append(positive(item["seed"], "seed", True))
    stats = replica_statistics(means, seeds)
    seconds = sum(times)
    se = stats["se"]
    result = dict(name=case["name"], ranks=ranks, threads=threads,
                  workers=ranks * threads, replicas=stats, seeds=seeds,
                  wall_seconds=seconds, median_seconds=statistics.median(times),
                  max_local_rss_bytes=max(memory), speedup=None, parallel_efficiency=None,
                  **precision_cost(seconds, se, target))
    return result


def compare(manifest, target):
    spec = json.loads(manifest.read_text())
    if not isinstance(spec["workload"], str) or not spec["workload"].strip():
        raise ValueError("Supply a shared workload identifier")
    positive(spec["samples_per_replica"], "samples per replica", True)
    paths = set()
    runs = [summarize(manifest.parent, c, target, paths) for c in spec["cases"]]
    if not runs or len({c["name"] for c in runs}) != len(runs):
        raise ValueError("Supply uniquely named cases")
    first = runs[0]
    reasons = []
    if spec.get("independent_fixed_state") is not True:
        reasons.append("Independence and a common frozen state were not confirmed")
    if len(runs) < 2:
        reasons.append("A comparison needs at least two cases")
    for run in runs:
        if set(run["seeds"]) != set(first["seeds"]):
            reasons.append("The case seed sets differ")
        reasons.extend(run["replicas"]["reasons"])
    if reasons:
        for run in runs:
            run["projected_seconds"] = run["seconds_times_se_squared"] = None
            if spec.get("independent_fixed_state") is not True:
                run["replicas"].update(status="inconclusive", se=None)
    else:
        for run, case in zip(runs, spec["cases"]):
            matched = (case.get("binary_id") and
                       case["binary_id"] == spec["cases"][0].get("binary_id") and
                       spec.get("fixed_work") is True)
            run.update(elapsed_ratio(first, run, matched))
    return dict(status="inconclusive" if reasons else "estimated",
                reasons=sorted(set(reasons)), workload=spec["workload"],
                samples_per_replica=spec["samples_per_replica"],
                target_energy_se=target, cases=runs,
                scope="Serial sum of independent replica times. Projected cost assumes inverse-variance scaling at fixed cost per replica. No bias or mixing certification.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--target-se", type=float, required=True, help="Absolute SE of total energy")
    args = parser.parse_args()
    try:
        report = compare(args.manifest, positive(args.target_se, "target standard error"))
        print(json.dumps(report, allow_nan=False, indent=2))
    except (ValueError, KeyError, OSError, TypeError, ArithmeticError) as exc:
        print(json.dumps({"status": "error", "message": str(exc)}))
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())

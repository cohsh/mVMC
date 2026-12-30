"""Audit paired CPU and CUDA walkers outside the timed solver processes."""
import numpy as np

from device_cg import device_summary
from diagnose import replica_statistics
from observables import agree
from provenance import require
from regression import measurement_steps_key
from report import precision_cost
from results import ARMS


def energy_precision(report, elapsed, policy, comparable):
    """Only the first scored fixed-state run contributes independent estimates."""
    ordered = report["ordered"]
    stats = replica_statistics([item["mean"] for item in ordered], report["seeds"], chains=ordered)
    if stats["n"] < policy["minimum_replicas"]:
        stats["reasons"].append("Too few independent runs")
    if not comparable:
        stats["reasons"].append("Unmatched paired trial")
    if stats["reasons"]:
        stats["status"] = "inconclusive"
    # No target error is specified. Retain the cost coefficient only.
    cost = precision_cost(elapsed, None if stats["reasons"] else stats["se"], target=1.0)
    return dict(stats, seeds=report["seeds"], per_chain=ordered,
                assumption="Independent equilibrated walkers at one fixed state and equal budgets",
                seconds_times_se_squared=cost["seconds_times_se_squared"])


def summarize_chains(plan, pairs):
    """Require the same work and compare all energy traces, including warmup runs."""
    case, = plan["cases"]
    seed, = case["seeds"]
    count = plan["chains"]
    fixed = case["stage"] == "measurement"
    fields = case["fields"]
    steps = fields[measurement_steps_key(fields)]
    green = sum(key in case for key in ("green", "density")) if fixed else 0
    sr_rows = 0 if fixed else 1 + case["expect"]["NPara"]
    scored = [p for p in pairs if p["round"] >= 0]
    require(scored, "Missing measured chain trials")
    seeds = list(range(seed, seed + count))
    reasons = []
    completed = 0
    max_error = 0.0
    for pair in pairs:
        cpu, gpu = (pair[arm]["chains"] for arm in ARMS)
        for arm, report in zip(ARMS, (cpu, gpu)):
            require(report["seeds"] == seeds and len(report["steps"]) == steps,
                    "Changed chain count, seeds or steps")
            require(all(s["samples"] == fields["NVMCSample"] and s["green"] == green and
                        s["sr_rows"] == sr_rows for s in report["steps"]), "Changed chain workload")
            require(pair[arm]["acceptance"]["moves"]["hop"]["trials"] ==
                    sum(s["proposals"] for s in report["steps"]), "Inconsistent trial count")
        for left, right in zip(cpu["steps"], gpu["steps"]):
            if left["backend"] != "cpu" or right["backend"] != "cuda":
                reasons.append("Incomplete chain offload")
            elif pair["round"] >= 0:
                completed += 1
            if any(left[k] != right[k] for k in ("proposals", "accepted_by_chain", "refreshes")):
                reasons.append("Different walker histories")
        left, right = (dict(energy=np.asarray(r["energy"])) for r in (cpu, gpu))
        error = agree(left, right, plan["policy"])["energy"]
        max_error = max(max_error, error["max_abs"])
        if error["tolerance_fraction"] > 1:
            reasons.append("Different walker energies")

    result = device_summary(plan, pairs, steps, completed, reasons)
    result.update(chains=count, max_chain_energy_difference=max_error)
    for arm in ARMS:
        rows = [step for pair in scored for step in pair[arm]["chains"]["steps"]]
        summary = result["arms"][arm]
        summary["chains"] = {key: sum(s[key] for s in rows)
                             for key in ("samples", "proposals", "accepted", "refreshes", "h2d", "d2h")}
        if fixed:
            result.setdefault("precision", {})[arm] = energy_precision(
                scored[0][arm]["chains"], summary["wall_seconds"], plan["policy"], not result["reasons"])
    return result

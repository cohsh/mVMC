"""Audit paired CPU and CUDA walkers outside the timed solver processes."""
import numpy as np

from device_cg import device_summary
from diagnose import replica_statistics
from observables import agree
from provenance import require
from regression import measurement_steps_key
from report import precision_cost
from results import ARMS
from workloads import green_requests


def energy_precision(report, elapsed, policy, comparable, target=None):
    """Only the first scored fixed-state run contributes independent estimates."""
    ordered = report["ordered"]
    stats = replica_statistics([item["mean"] for item in ordered], report["seeds"], chains=ordered)
    if stats["n"] < policy["minimum_replicas"]:
        stats["reasons"].append("Too few independent runs")
    if not comparable:
        stats["reasons"].append("Unmatched paired trial")
    if stats["reasons"]:
        stats["status"] = "inconclusive"
    se = None if stats["reasons"] else stats["se"]
    cost = precision_cost(elapsed, se, target=1.0 if target is None else target)
    if target is not None:
        reached = None if se is None else se <= target
        if reached is False:
            stats["reasons"].append("Target not reached")
        stats.update(target=target, reached=reached, status="reached" if reached else "inconclusive",
                     measured_seconds=elapsed if reached else None, projected_seconds=cost["projected_seconds"])
    return dict(stats, seeds=report["seeds"], per_chain=ordered,
                assumption="Independent equilibrated walkers at one fixed state and equal budgets",
                seconds_times_se_squared=cost["seconds_times_se_squared"])


def same_moves(left, right, traced):
    acceptance = "accepted_by_chain" if traced else "accepted"
    return all(left[key] == right[key] for key in ("proposals", acceptance, "refreshes"))


def summarize_chains(plan, pairs):
    """Check all step counters and every requested trace, including warmup runs."""
    from campaign import host_chain_settings
    from hubbard_sr import ordered_arms
    case, = plan["cases"]
    ordered = ordered_arms(case)
    seed, = case["seeds"]
    count = plan["chains"]
    fixed = case["stage"] == "measurement"
    fields = case["fields"]
    steps = fields[measurement_steps_key(fields)]
    green = sum(map(len, green_requests(case).values())) if fixed else 0
    target = case.get("targets", {}).get("energy")
    sr_rows = 0 if fixed else 1 + case["expect"]["NPara"]
    scored = [p for p in pairs if p["round"] >= 0]
    require(scored, "Missing measured chain trials")
    seeds = list(range(seed, seed + count))
    reasons = []
    completed = 0
    max_error = 0.0
    for pair in pairs:
        traced = "MVMC_CHAIN_TRACE" in host_chain_settings(count, case, pair["round"])
        cpu, gpu = (pair[arm]["chains"] for arm in ARMS)
        for arm, report in zip(ARMS, (cpu, gpu)):
            ordering = case.get("training", {}).get("ordered")
            if ordering and any(step.get("ordered") != int(ordered[arm]) for step in report["steps"]):
                reasons.append("Incorrect SR summation mode")
            if arm == "candidate" and any(step.get("resident") == 0 for step in report["steps"]):
                reasons.append("Incomplete resident SR")
            if ordering == "parameter":
                solver = pair[arm]["solver"]
                if solver.get("counts") != {"direct": steps}:
                    reasons.append("Incomplete direct parameter-space SR")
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
            if not same_moves(left, right, traced):
                reasons.append("Different walker histories")
        if not traced:
            require(all("energy" not in r for r in (cpu, gpu)), "Unexpected timed training trace")
            continue
        left, right = (dict(energy=np.asarray(r["energy"])) for r in (cpu, gpu))
        error = agree(left, right, plan["policy"])["energy"]
        max_error = max(max_error, error["max_abs"])
        if error["tolerance_fraction"] > 1:
            reasons.append("Different walker energies")

    result = device_summary(plan, pairs, steps, completed, reasons)
    result.update(chains=count, max_chain_energy_difference=max_error)
    if case.get("training"):
        result["chain_trace_scope"] = "warmup only"
    if case.get("all_one_body"):
        result["all_one_body"] = True
    for arm in ARMS:
        rows = [step for pair in scored for step in pair[arm]["chains"]["steps"]]
        summary = result["arms"][arm]
        summary["chains"] = {key: sum(s[key] for s in rows)
                             for key in ("samples", "proposals", "accepted", "refreshes", "h2d", "d2h")}
        if case.get("training"):
            summary["chains"]["host_starts"] = sum(s.get("host_starts", 0) for s in rows)
        if any(step.get("replayed") for step in rows):
            summary["chains"]["replayed"] = sum(s.get("replayed", 0) for s in rows)
        if any("resident" in step for step in rows):
            summary["chains"]["resident_steps"] = sum(s.get("resident", 0) for s in rows)
        if fixed:
            result.setdefault("precision", {})[arm] = energy_precision(
                scored[0][arm]["chains"], summary["wall_seconds"], plan["policy"], not result["reasons"], target)
    if fixed and target is not None and not all(s["reached"] for s in result["precision"].values()):
        # Preserve the separate fixed-work check, including any regression.
        result["status"] = "inconclusive"
    return result

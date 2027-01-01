"""Replay complete matched rounds without rerunning a solver."""
from collections import defaultdict
import math
from statistics import median

from provenance import candidate_settings, check_toolkit, commit_id, digest, reference_id, require, save, toolkit
from metadata_schema import ENVIRONMENT, PLACEMENT, UNKNOWN, load_unique, validate
from regression import sha256_file
from diagnose import replica_statistics
from report import elapsed_ratio, precision_cost
from run_checkpoint import checked_cost
from workloads import opportunities

ARMS = ("base", "candidate")


def dispersion(values, *, stage=False):
    shared, _ = toolkit()
    stats = shared.summarize(values, allow_missing=stage)
    require(stats is not None, "Missing stage observation")
    return dict(median=stats["median"], mad=stats["mad"], values=values)


def budget(base, candidate, limit, *, paired):
    """Only contemporaneous rounds have a matching order. Across runs,
    bound the decision over every pairing without adding any samples."""
    shared, _ = toolkit()
    policy = "paired" if paired else "historical"
    check = shared.compare_metric(base, candidate, policy=policy, limit=limit, all_pairs=not paired)
    return dict(status=check["status"], limit=check["limit"],
                candidate_over_base=check[policy + "_candidate_over_baseline"])


def combine(statuses):
    shared, _ = toolkit()
    return shared.combine(statuses) if statuses else "invalid"


class NumericalMismatch(ValueError):
    """Paired outputs exceeded a registered tolerance."""


def measurement_method(plan):
    if any(case.get("concurrent_seeds") for case in plan["cases"]):
        return "paired-concurrent-seeds-wait4"
    return "paired-alternating-wait4"


def check_pairs(plan, block, trials):
    seeds = block["seeds"]
    expected = [(r, seed, list(arms)) for r, arms in opportunities(plan) for seed in seeds]
    actual = [(p["round"], p["seed"], p["order"]) for p in trials]
    require(actual == expected and len(set(seeds)) == len(seeds), "Missing, reordered or duplicate pair")
    inputs = {entry["seed"]: entry["input_id"] for entry in block["inputs"]}
    require(set(inputs) == set(seeds), "Mismatched input and seed inventories")
    maxima = {}
    for pair in trials:
        require(pair["input_id"] == inputs[pair["seed"]], "Input identity changed")
        for arm in ARMS:
            checked_cost(pair[arm]["cost"])
        if block["stage"] == "generation":
            require(pair["base"]["output_id"] == pair["candidate"]["output_id"]
                    == trials[0]["base"]["output_id"], "Generated files differ")
            continue
        require(pair["candidate"].get("options", []) == plan.get("candidate_options", [])
                and not pair["base"].get("options"), "Solver options changed across measurements")
        require(pair["base"]["acceptance"]["steps"] == pair["candidate"]["acceptance"]["steps"],
                "Different numbers of completed steps")
        if block.get("concurrent_seeds"):
            require(pair["base"]["cost"]["cpu"] == pair["candidate"]["cost"]["cpu"],
                    "Replica moved between physical cores")
        if block.get("all_spin"):
            require(pair["base"]["counters_id"] == pair["candidate"]["counters_id"],
                    "Different per-bin proposal counts or recorded acceptance fractions")
        if plan["suite"] == "mixing":
            counts = pair["candidate"]["inversions"]
            require("errors" not in pair and 0 <= counts["accepted"] <= counts["attempts"],
                    "Invalid mixing diagnostic")
            continue
        require(pair["errors"], "No observable comparisons")
        for key, error in pair["errors"].items():
            if not 0 <= error["tolerance_fraction"] <= 1:
                raise NumericalMismatch(f"Numerical mismatch in {key}")
            name = key.split("_")[0]
            maxima[name] = max(maxima.get(name, 0), error["max_abs"])
    return maxima


def scored_groups(policy, trials):
    """Keep the replicas of each scored round together, excluding warmups."""
    return [[pair for pair in trials if pair["round"] == r] for r in range(policy["repeats"])]


def timer_samples(rounds):
    """Sum rank-zero work over replicas, retaining every repetition."""
    return {k: [math.fsum(t["timers"][k] for t in group) for group in rounds]
            for k in rounds[0][0]["timers"]}


def summarize_arm(block, groups, arm):
    rounds = [[p[arm] for p in group] for group in groups]
    times = []
    for group in rounds:
        costs = [t["cost"] for t in group]
        if block.get("concurrent_seeds"):
            elapsed = costs[0]["ensemble_seconds"]
            require(len({c["cpu"] for c in costs}) == len(group) and
                    all(c["ensemble_seconds"] == elapsed >= c["wall_seconds"] for c in costs),
                    "Inconsistent concurrent measurements")
        else:
            elapsed = math.fsum(c["wall_seconds"] for c in costs)
        times.append(elapsed)
    wall = dispersion(times)
    rss = dispersion([max(t["cost"]["max_rss_bytes"] for t in group) for group in rounds])
    result = dict(wall=wall, peak_rss=rss, wall_seconds=wall["median"],
                  workers=block["ranks"] * block["threads"], rss_scope=rounds[0][0]["cost"]["rss_scope"])
    if block["stage"] == "generation":
        return result
    result["timers"] = {k: dispersion(values, stage=True)["median"]
                        for k, values in timer_samples(rounds).items()}
    result["proposals"] = [sum(move["trials"] for t in group
                               for move in t["acceptance"]["moves"].values()) for group in rounds]
    result["acceptance"] = [t["acceptance"] for t in rounds[0]]
    result["means"] = {name: [t["means"][name] for t in rounds[0]] for name in rounds[0][0]["means"]}
    if block["stage"] == "optimization":
        result["sr"] = rounds[0][0]["sr"]
    return result


def uncertainty(block, groups, arm, elapsed, policy):
    # Only the first scored execution contributes physics. Repeating the same
    # random streams estimates timing noise and creates no new information.
    first = [pair[arm] for pair in groups[0]]
    summary = {}
    for name, target in block.get("targets", {}).items():
        observed = [t["ordered"][name] for t in first if name in t.get("ordered", {})]
        stats = replica_statistics([t["means"][name] for t in first], block["seeds"],
                                   chains=observed)
        se = stats["se"]
        reasons = list(stats["reasons"])
        if len(first) < policy["minimum_replicas"]:
            reasons.append("Too few independent runs")
        usable_se = None if reasons else se
        if se is not None and se > target:
            reasons.append("Target not reached")
        good = [d for d in observed if d["effective_samples"] is not None]
        complete = len(good) == len(first)
        summary[name] = dict(stats, target=target, reasons=reasons,
                             status="inconclusive" if reasons else "reached",
                             tau_int_bins=median(d["tau_int"] for d in good) if complete else None,
                             effective_bins=math.fsum(d["effective_samples"] for d in good) if complete else None,
                             ordered_chains=len(observed),
                             measured_seconds=None if reasons else elapsed,
                             **precision_cost(elapsed, usable_se, target))
    return summary


def ratios(base, candidate):
    speed = elapsed_ratio(base, candidate)["speedup"]
    return speed, 1 - candidate["peak_rss"]["median"] / base["peak_rss"]["median"]


def evaluate(plan, block, trials):
    maxima = check_pairs(plan, block, trials)
    policy = plan["policy"]
    groups = scored_groups(policy, trials)
    arms = {key: summarize_arm(block, groups, key) for key in ARMS}
    base, candidate = arms.values()
    precision = {}
    placement = None
    if block["stage"] != "generation":
        placement = validate(block["placement"], PLACEMENT)
        require(base["proposals"] == candidate["proposals"], "Different local proposal budgets")
        require(len(set(base["proposals"])) == 1, "Nonrepeatable proposal counts")
        if block.get("targets"):
            precision = {k: uncertainty(block, groups, k, arms[k]["wall_seconds"], policy)
                         for k in ARMS}
    if plan["suite"] == "mixing" and placement is not None:
        # Different kernels consume different draws. Compare uncertainties
        # at the measured budget, never a paired trajectory or work ratio.
        require(precision and set(block["targets"]) == {"energy", "density", "green"},
                "Incomplete mixing targets")
        for arm, stats in precision.items():
            for name, item in stats.items():
                require(item["ordered_chains"] == len(block["seeds"]), "Missing ordered chains")
                traces = [p[arm]["series"][name] for p in groups[0]]
                require(all(len(t) == block["fields"]["NDataQtySmp"] for t in traces),
                        "Incomplete observable trace")
                item["bin_ranges"] = [[min(t), max(t)] for t in traces]
        candidate["inversions"] = {
            key: sum(pair["candidate"]["inversions"][key] for pair in groups[0])
            for key in ("attempts", "accepted")}
        return dict(name=block["name"], stage=block["stage"], arms=arms, precision=precision,
                    placement=placement, status="inconclusive",
                    holds=["trajectory"], reasons=["Different samplers. No fixed-work ratio."])
    ratio, saving = ratios(base, candidate)
    paired = "reused" not in plan
    timing = budget(base["wall"]["values"], candidate["wall"]["values"],
                    policy["relative_time_budget"], paired=paired)
    memory = budget(base["peak_rss"]["values"], candidate["peak_rss"]["values"],
                    policy["relative_memory_budget"], paired=paired)
    row = dict(name=block["name"], stage=block["stage"], arms=arms, max_abs=maxima,
               wall_ratio=ratio, memory_reduction=saving,
               time_check=timing, memory_check=memory, reasons=[], holds=[], precision=precision)

    def hold(code, message):
        row["holds"].append(code)
        row["reasons"].append(message)

    if placement is not None:
        row["placement"] = placement
        if plan["suite"] == "scaling" and UNKNOWN in (
                block["placement"]["threads_observed"], block["placement"]["cores_used"]):
            hold("placement", "Worker placement unresolved")
    if block["stage"] == "optimization":
        if any(a["sr"]["convergence"] != "converged" for a in arms.values()):
            hold("convergence", "Fixed step count does not certify SR convergence")
    if any(t["reasons"] for stats in precision.values() for t in stats.values()):
        hold("precision", "Precision or mixing unresolved")
    if "dimer" in block:
        exact = dict(groups[0][0]["candidate"]["exact"])
        exact["identity_residual"] = max(pair[arm]["exact"]["identity_residual"]
                                         for pair in trials for arm in ARMS)
        estimate = row["precision"]["candidate"]["energy"]
        exact["measured_minus_trial"] = estimate["mean"] - exact["trial"]
        if estimate["se"] is None or abs(exact["measured_minus_trial"]) > 4 * estimate["se"]:
            hold("accuracy", "Check the sampled dimer against its exact expectation")
        row["reference_energy"] = exact
    checks = [timing["status"], memory["status"]]
    if "inconclusive" in checks:
        row["holds"].append("noise")
    row["status"] = combine(checks + (["inconclusive"] if row["holds"] else []))
    return row


def scaling(blocks, results):
    """Compare layouts within each executable and a single fixed chain."""
    anchors = {}
    for row in results:
        if row["stage"] == "generation" or row["status"] == "invalid":
            continue
        block = blocks[row["name"]]
        anchor = anchors.setdefault(block["workload"], row)
        first = blocks[anchor["name"]]
        try:
            require(first["ranks"] == first["threads"] == 1, "Missing serial scaling point")
            require(first["seeds"] == block["seeds"], "Different random streams")
            for ref, current in zip(first["inputs"], block["inputs"]):
                for field, allowed in (("parameters", "NSplitSize"), ("files", "modpara.def")):
                    def invariant(data):
                        return {k: v for k, v in data[field].items() if k != allowed}
                    require(invariant(ref) == invariant(current), "Changed strong-scaling workload")
            for arm in ARMS:
                ref, here = anchor["arms"][arm], row["arms"][arm]
                require(ref["proposals"] == here["proposals"], "Changed proposal count")
                if not (row["reasons"] or anchor["reasons"]):
                    here["scaling"] = elapsed_ratio(ref, here, True)
        except ValueError as exc:
            row.update(status="invalid", reasons=[str(exc)], holds=["repeatability"])
            row.pop("arms", None)


def replay(plan, pairs, candidate_id=None):
    check_toolkit(plan)
    by_name = defaultdict(list)
    for pair in pairs:
        by_name[pair["name"]].append(pair)
    for name, environment in plan["environments"].items():
        validate(environment, ENVIRONMENT)
        require(name == "env-" + digest(environment)[:24], "Environment identity changed")
    base, candidate = [plan["builds"][a] for a in ARMS]
    expected = reference_id(plan["policy"], plan["reference"], plan["expected"])
    require(base["revision"] == expected, "Unmatched reference")
    target = commit_id(candidate["revision"])
    require(target == plan.get("target", target), "Measured revision differs from the plan")
    if candidate_id is not None:
        require(target == commit_id(candidate_id), "Different candidate revision")
    require(base["environment_id"] in plan["environments"], "Missing environment")
    require(all(base[k] == candidate[k] for k in ("environment_id", "submodules", "linkage")),
            "Incompatible configurations")
    blocks = {}
    for case in plan["cases"]:
        key = case.get("generation")
        if key and key not in blocks:
            source_id = case.get("standard_id")
            if source_id is None and by_name[key]:
                source_id = by_name[key][0]["input_id"]
            blocks[key] = dict(name=key, stage="generation", seeds=[None], ranks=1, threads=1,
                               inputs=[dict(seed=None, input_id=source_id)])
        blocks[case["name"]] = case
    require(not set(by_name).difference(blocks), "Unplanned work")
    results = []
    for key, block in blocks.items():
        try:
            require("failure" not in block, block.get("failure", "Incomplete workload"))
            row = evaluate(plan, block, by_name[key])
        except (ValueError, TypeError, KeyError, IndexError, ArithmeticError) as exc:
            code = "numerics" if isinstance(exc, NumericalMismatch) else "incomplete"
            row = dict(name=key, stage=block["stage"], status="invalid",
                       reasons=[str(exc)], holds=[code])
        results.append(row)
    if plan["suite"] == "scaling":
        scaling(blocks, results)
    summary = dict(status=combine([r["status"] for r in results]), cases=results,
                   suite=plan["suite"], version=plan["policy"]["version"], recipe_id=plan["recipe_id"],
                   reference=plan["reference"], base=base["revision"], candidate=candidate["revision"],
                   method=measurement_method(plan), environment_id=candidate["environment_id"])
    if "candidate_options" in plan:
        candidate_settings(plan["candidate_options"])
        summary["candidate_options"] = plan["candidate_options"]
    if "reused" in plan:
        require(plan["reference"] == "upstream", "Only upstream trials can be reused")
        summary.update(method="stored-upstream-wait4", reused=plan["reused"])
    return summary


def markdown(result):
    role = ("Direct comparison with upstream" if result["reference"] == "upstream"
            else "Supplementary comparison with the " + result["reference"] + " control")
    if "reused" in result:
        role = ("Stored upstream measurements from " + result["reused"]["finished"]
                + ". Time and memory checks consider every combination of recorded rounds")
    lines = [f"# mVMC {result['suite']} {result['version']}", "",
             f"{role}. Base \x60{result['base']}\x60, candidate \x60{result['candidate']}\x60.",
             "", "Times are medians in seconds. Peak RSS is in MiB. A ratio above one means a shorter run.",
             "", "| Case | Base | Candidate | Time ratio | Base RSS | Candidate RSS | Decision |",
             "|---|---:|---:|---:|---:|---:|---|"]
    if result.get("candidate_options"):
        lines[3:3] = ["", "Requested candidate options (diagnostic run) " +
                       ", ".join(result["candidate_options"]) + "."]
    notes = []
    if result["suite"] == "mixing":
        notes.append("The candidate uses charge inversion. The two samplers follow different trajectories.")
    for row in result["cases"]:
        values = "— | — | — | — | —"
        if "arms" in row:
            a, b = (row["arms"][k] for k in ARMS)
            ratio = f"{row['wall_ratio']:.3f}" if "wall_ratio" in row else "—"
            values = (f"{a['wall_seconds']:.6f} | {b['wall_seconds']:.6f} | {ratio} | "
                      f"{a['peak_rss']['median']/2**20:.2f} | {b['peak_rss']['median']/2**20:.2f}")
        lines.append(f"| {row['name']} | {values} | {row['status']} |")
        if row["reasons"]:
            notes.append(f"- {row['name']} — " + ". ".join(row["reasons"]))
    if result["suite"] == "mixing":
        for row in result["cases"]:
            for arm, estimates in row.get("precision", {}).items():
                for name, item in estimates.items():
                    se = "unresolved" if item["se"] is None else f"{item['se']:.5g}"
                    notes.append(f"- {arm} {name} — mean {item['mean']:.6g}, SE {se}, "
                                 f"target {item['target']}, {item['status']}")
    return "\n".join(lines + [""] + notes) + "\n"


def recorded_plan(out):
    completed = load_unique(out / "completed.json")
    require(completed["plan_digest"] == sha256_file(out / "plan.json"), "Changed plan")
    plan = load_unique(out / "plan.json")
    path = out / "trials.jsonl"
    require(sha256_file(path) == plan["trials_digest"], "Changed trials")
    return plan


def recorded_pairs(out):
    shared, _ = toolkit()
    with (out / "trials.jsonl").open() as stream:
        for line in stream:
            record = shared.load_json(line)
            yield from record.get("replicas", [record])


def report(out, candidate_id=None):
    result = replay(recorded_plan(out), recorded_pairs(out), candidate_id)
    save(out / "report.json", result)
    (out / "report.md").write_text(markdown(result))
    return result

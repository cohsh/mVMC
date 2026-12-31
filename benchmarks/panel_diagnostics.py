"""Recheck every walker in a completed precision panel on a CPU."""
from concurrent.futures import ProcessPoolExecutor
from itertools import repeat

import numpy as np

from chain_precision import panel_report, panel_values, panel_windows, reversal_warning
from control_variates import QUANTITIES
from diagnose import SIGNIFICANCE, familywise
from ensemble import calibrated_tests, diagnose_ensemble, reversal_test
from metadata_schema import load_unique
from provenance import check_toolkit, digest, protocol, require
from regression import chain_reports, sha256_file
from results import ARMS, recorded_pairs, recorded_plan
from run_checkpoint import checkpoint, tree_digest, verified_pilot


def _audit_block(item, root, case, tool, out):
    index, trial = item
    panel = case["panel"]
    offset = index * panel["stride"]
    block = trial["windows"]
    require(trial["round"] == index and trial["order"] == ["pilot", *ARMS] and
            trial["seed"] == block["seed"] == case["seed"] + offset and
            trial["pilot_seed"] == block["pilot_seed"] == case["control_pilot"]["seed"] + offset,
            "Unexpected validation block or seeds")
    paths = {key: root / f"block-{index}-{key}" for key in trial["order"]}
    for key in ARMS:
        require(tree_digest(paths[key]) == trial["artifacts"][key], "Changed validation artifacts")
    count = case["chains"]
    fit = verified_pilot(paths["pilot"], trial, "pilot",
                         range(block["pilot_seed"], block["pilot_seed"] + count))
    stats, flags = {}, {}
    atol = protocol("v2")["absolute_tolerance"]
    for key in ARMS:
        mixed = key == "candidate"
        r = chain_reports(paths[key], count, square=case["size"], control=mixed,
                          local_parts=case["local_parts"] if mixed else None)
        seeds = r["seeds"]
        require(seeds == list(range(block["seed"], block["seed"] + count)) and
                r["steps"] == [trial[key]["counters"]] and r["steps"][0]["backend"] == "cuda",
                "Unexpected walker identities or counters")
        arms = panel_values(r, case["size"]**2, trial[key]["means"], fit if mixed else None)
        for arm, data in arms.items():
            stats[arm], flags[arm] = {}, {}
            for label, window in panel_windows(panel["extra"]):
                sample = {q: a[:, window] for q, a in data.items()}
                report = diagnose_ensemble(sample, seeds, tool)
                require(report["visits_per_chain"] == case["visits"][key],
                        "Changed validation budget")
                flags[arm][label] = {}
                for q, row in report["observables"].items():
                    observed = [walker["mean"] for walker in row["per_chain"]]
                    require(np.allclose(observed, block[arm][label][q], rtol=0, atol=atol),
                            "Ordered walker means disagree with validation panel")
                    flags[arm][label][q] = row["diagnostic"]["drift_seeds"]
                stats[arm][label] = report
        del r, arms, sample, data
    tests = {}
    for arm in ARMS:
        for label, report in stats[arm].items():
            joint = dict(stats["raw"][label], adjusted=report) if arm == "candidate" else report
            report["reversal"] = reversal_test(joint)
            if reversal_warning(report["reversal"]):
                report["status"] = "inconclusive"
                report["reasons"].append("Coherent shift in the joint reversal test")
            # The arms share seeds. Double the p-value as in the timed study.
            p = report["reversal"]["p"]
            tests[f"{arm}.{label}.reversal"] = None if p is None else min(1.0, 2*p)
    rows = [(arm, label, row) for arm, v in stats.items() for label, row in v.items()]
    for arm, label, row in rows:
        tests.update(calibrated_tests(row["observables"], f"{arm}.{label}."))
    target = out / f"block-{index}.json"
    checkpoint(target, stats)
    return dict(flags=flags, reports=sha256_file(target), tests=tests,
                unresolved=sum(row["status"] != "estimated" for _, _, row in rows),
                # Reasons beyond the calibrated tests cannot be chance alone.
                structural=sum(any(len(item["reasons"]) > len(item["local_warnings"])
                                   for item in row["observables"].values()) for _, _, row in rows))


def _counts(items, arm, key):
    # Windows overlap. Count the intersection by stream without treating
    # repeated warnings as independent events.
    pairs = [(set(t["flags"][arm]["main"][key]), set(t["flags"][arm]["late"][key]))
             for t in items]
    return dict(main=sum(len(a) for a, _ in pairs), late=sum(len(b) for _, b in pairs),
                both=sum(len(a & b) for a, b in pairs))


def audit(directory, series_tool, jobs, output):
    """Verify the saved journal and write fresh diagnostics outside its tree."""
    root, out, tool = (p.resolve() for p in (directory, output, series_tool))
    require(jobs >= 1 and root not in out.parents and root != out, "Invalid workers or report path")
    plan = recorded_plan(root)
    check_toolkit(plan)
    require(plan["suite"] == "chain-panel", "Expected a completed validation panel")
    case, = plan["cases"]
    trials = list(recorded_pairs(root))
    require(len(trials) == case["panel"]["blocks"], "Missing validation blocks")
    panel = panel_report([t["windows"] for t in trials], [t["split_rhat"] for t in trials],
                         case["targets"])
    require(panel == load_unique(root / "panel.json"), "Changed panel summary")
    out.mkdir(parents=True, mode=0o700)
    identity = sha256_file(tool)
    with ProcessPoolExecutor(max_workers=min(jobs, len(trials))) as pool:
        items = list(pool.map(_audit_block, enumerate(trials), repeat(root), repeat(case),
                              repeat(tool), repeat(out)))
    require(sha256_file(tool) == identity and recorded_plan(root) == plan, "Changed audit inputs")
    counts = {arm: {q: _counts(items, arm, q) for q in QUANTITIES} for arm in (*ARMS, "raw")}
    unresolved = sum(t["unresolved"] for t in items)
    structural = sum(t["structural"] for t in items)
    # Each ensemble report applies three-sigma tests on its own. Many
    # reports then exceed that level by chance. Decide the audit on the
    # smallest p-value after allowing for every test in every block.
    significance = familywise({f"block-{i}.{key}": p for i, t in enumerate(items)
                               for key, p in t["tests"].items()})
    clear = significance["p"] is not None and significance["p"] >= SIGNIFICANCE
    status = ("estimated" if clear and not structural and panel["status"] == "consistent"
              else "inconclusive")
    result = dict(status=status, panel_status=panel["status"], blocks=len(items), chains=case["chains"],
                  plan=digest(plan), estimator=identity, unresolved_ensembles=unresolved,
                  structural_ensembles=structural, significance=significance,
                  warnings=counts, reports=[item["reports"] for item in items])
    checkpoint(out / "audit.json", result)
    return result

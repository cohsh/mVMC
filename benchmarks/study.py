"""Compare completed benchmark campaigns without modifying the trial records."""
from pathlib import Path

import numpy as np

from history import catalog, public_row
from metadata_schema import ID, record_schema, validate
from observables import agree
from pages import OBS, fmt, statistics_rows, stats
from report import elapsed_ratio
from provenance import digest, require, save
from results import ARMS, budget, combine, recorded_pairs, recorded_plan, replay


def load_run(directory, number):
    plan = recorded_plan(directory)
    require(plan['suite'] != 'mixing', 'Use report for separate sampling trajectories')
    report = replay(plan, recorded_pairs(directory))
    fixed, names, standard, _ = catalog(report["suite"], report["version"])
    require(plan["recipe_id"] == digest(fixed) and plan["policy"] == fixed["policy"],
            "Unrecognized protocol")
    blocks = {block["name"]: block for block in plan["cases"]}
    require(len(blocks) == len(plan["cases"]) == len(fixed["cases"]) and
            all(all(blocks[c["name"]][k] == v for k, v in c.items()) for c in fixed["cases"]),
            "Changed case definitions")
    builds = plan["builds"]
    for build in builds.values():
        validate(build["source_digest"], ID)
        for exe in ("vmc.out", "vmcdry.out"):
            validate(build["binaries"][exe], ID)
    validate(plan["engine"]["skills/mvmc-performance/scripts/measure.py"], ID)
    info = {k: report[k] for k in ("suite", "version", "base", "candidate", "reference", "method", "status")}
    info.update(run=number, options=sorted(report.get("candidate_options", [])))
    source = validate(plan["reused"]["plan"], ID) if "reused" in plan else digest(plan)
    schema = record_schema(names, (), {})["rows"][0]
    rows, means = {}, {}
    for result in report["cases"]:
        name = result["name"]
        block = blocks.get(name, {}) if result["status"] != "invalid" else {}
        row = validate(public_row(result, block, standard), schema)
        rows[name] = row
        if block:
            require([entry["seed"] for entry in block["inputs"]] == block["seeds"] and
                    all(entry["initial"] == entry["files"]["initial.def"] == row["input"]["trial_state"]
                        and entry["input_id"] == digest(entry["files"]) for entry in block["inputs"]),
                    "Changed stream identities")
            layout = row["input"]["placement"]
            require(layout["blas_threads"] == plan["policy"]["blas_threads"] and
                    all(layout[k] == block[k] and layout[k + "_observed"] in (block[k], "unknown")
                        for k in ("ranks", "threads")), "Layout mismatch")
            list(statistics_rows(row))  # Verify observable names and targets before reporting.
            means[name] = {arm: {key: np.asarray(values) for key, values in
                                  result["arms"][arm]["means"].items()} for arm in ARMS}
    # The full build records, masks, diagnostics and engine manifests stay local.
    return dict(info=info, rows=rows, control=source, means=means, blocks=blocks,
                cpu_known=plan["environments"][report["environment_id"]]["cpu"] != "unknown",
                policy=plan["policy"], builds=builds, engine=plan["engine"])


def mismatch(left, right, name):
    """A stored measurement must trace to the same original control."""
    a, b = left["info"], right["info"]
    x, y = left["rows"][name], right["rows"][name]
    if "invalid" in (x["status"], y["status"]):
        return "invalid measurement"
    if left["policy"] != right["policy"] or left["engine"] != right["engine"]:
        return "different protocol or measurement tools"
    if left["builds"]["candidate"]["environment_id"] != right["builds"]["candidate"]["environment_id"]:
        return "different environment"
    if not left["cpu_known"] or not right["cpu_known"]:
        return "unidentified CPU"
    if a["reference"] != b["reference"] or left["builds"]["base"] != right["builds"]["base"]:
        return "different reference build"
    if left["builds"]["candidate"] != right["builds"]["candidate"]:
        return "different candidate build"
    placement = x["input"]["placement"]
    if placement != y["input"]["placement"]:
        return "different worker placement"
    if left["blocks"][name]["inputs"] != right["blocks"][name]["inputs"]:
        return "different input or initial state"
    if any(i["method"] == "stored-upstream-wait4" for i in (a, b)):
        if left["control"] != right["control"] or x["base"] != y["base"]:
            return "different stored control"
    if x["candidate"]["proposals"] != y["candidate"]["proposals"]:
        return "different sampling work"
    for arm in ARMS:
        try:
            errors = agree(left["means"][name][arm], right["means"][name][arm], left["policy"])
        except ValueError:
            return "incompatible observables"
        if not errors or any(v["tolerance_fraction"] > 1 for v in errors.values()):
            return "seed means outside tolerance"
    return None


def phase_labels(stage):
    """Keep top-level rank-zero timers distinct from nested costs."""
    optimize = stage == "optimization"
    main = {3: "sampling", 4: "measurement", 5: "SR solve", 20: "trial state", 21: "averaging"}
    detail = {34: "sampling rebuild", 40: "measurement rebuild", 41: "local energy",
              42: "derivatives" if optimize else "Green functions",
              43: "SR moments" if optimize else "Lanczos", 61: "hop Pfaffian", 63: "hop inverse",
              66: "exchange Pfaffian", 68: "exchange inverse"}
    if optimize:
        detail.update({45: "stored SR product", 51: "SR kernel"})
    return main, detail


def phases(row):
    main, detail = phase_labels(row["stage"])
    times = [{t["number"]: t["seconds"] for t in row[k]["timers"]} for k in ARMS]

    def largest(labels):
        keys = [k for k in labels if times[1].get(k, 0) > 0]
        if keys:
            key = max(keys, key=times[1].get)
            return dict(name=labels[key], timer=key, before=times[0].get(key), after=times[1][key])
    return dict(main=largest(main), detail=largest(detail))


def comparison(run, name, previous=None):
    row = run["rows"][name]
    info = run["info"]
    data = dict(run=info["run"], name=name, stage=row["stage"], status=row["status"],
                from_run=previous["info"]["run"] if previous else None,
                reasons=list(row["holds"]))
    if row["input"]:
        fields = row["input"]
        layout = fields["placement"]
        data.update({k: fields[k] for k in ("sites", "parameters", "samples", "steps", "bins",
                                            "sr", "projections")})
        data.update({k: layout[k] for k in ("ranks", "threads", "ranks_observed", "threads_observed")})
        data["replicas"] = len(fields["seeds"])
    if previous:
        reason = mismatch(previous, run, name)
        if reason:
            return dict(data, status="invalid", reasons=[reason])
        old = previous["rows"][name]
        row = dict(row, base=old["candidate"])
        checks = {}
        for key, metric in (("time", "wall_seconds"), ("memory", "peak_rss_bytes")):
            limit = run["policy"]["relative_" + key + "_budget"]
            checks[key + "_check"] = budget(row["base"][metric], row["candidate"][metric],
                                            limit, paired=False)["status"]
        holds = (set(old["holds"]) | set(row["holds"])) - {"noise"}
        if "inconclusive" in checks.values():
            holds.add("noise")
        data.update(reasons=sorted(holds),
                    status=combine(list(checks.values()) + (["inconclusive"] if holds else [])))
        row.update(checks)
    if data["status"] == "invalid":
        return data
    if row["base"]["rss_scope"] != row["candidate"]["rss_scope"]:
        return dict(data, status="invalid", reasons=["different memory scopes"])
    if not run["cpu_known"]:
        data["reasons"].append("unidentified CPU")
    if row["input"] and "unknown" in (data["ranks_observed"], data["threads_observed"]):
        data["reasons"].append("unconfirmed worker count")
    provisional = any(note in data["reasons"] for note in ("unidentified CPU", "unconfirmed worker count"))
    if provisional:
        data["status"] = "inconclusive"
    before, after, ratio, saved = stats(row)
    data.update(wall_ratio=ratio, memory_reduction=saved, rss_scope=row["candidate"]["rss_scope"],
                time_check=row["time_check"], memory_check=row["memory_check"],
                bottleneck=phases(row), precision=[], provisional=provisional)
    for side, arm, values in (("before", "base", before), ("after", "candidate", after)):
        data[side] = dict(seconds=values["wall_seconds"], mad=values["wall"]["mad"],
                          rss_bytes=values["peak_rss"]["median"],
                          speedup=row[arm]["speedup"], efficiency=row[arm]["efficiency"])
    if not previous:
        data.update(differences=row["differences"], reference_energy=row["reference_energy"])
    for observable, a, b in statistics_rows(row):
        ratios = {}
        for metric in ("measured_seconds", "projected_seconds"):
            if a[metric] and b[metric]:
                ratios[metric] = elapsed_ratio(dict(wall_seconds=a[metric]),
                                               dict(wall_seconds=b[metric]))["speedup"]
        data["precision"].append(dict(observable=observable, before=a, after=b, ratios=ratios))
    return data


def label(row):
    source = row.get("from_run")
    return f"{source or 'control'} → {row['run']}"


def markdown(summary):
    lines = ["# Benchmark study", "", f"Overall status **{summary['status']}**.", "",
             "| Run | Suite | Reference | Candidate | Requested options | Method | Environment |",
             "|---:|---|---|---|---|---|---:|"]
    for run in summary["runs"]:
        if "reason" in run:
            lines.append(f"| {run['run']} | {run['reason']} | — | — | — | — | — |")
            continue
        options = " + ".join(run["options"]) or "default"
        lines.append(f"| {run['run']} | {run['suite']} {run['version']} | {run['reference']} "
                     f"{run['base'][:10]} | {run['candidate'][:10]} | {options} | "
                     f"{run['method']} | {run['environment']} |")
    lines += ["", "## Fixed work", "",
              "Control rows compare the two builds. Numbered comparisons isolate requested options "
              "across separate runs of the same build. A request does not establish activation. "
              "Separate runs, including stored controls, use every pairing of rounds for budget checks. "
              "Mixed outcomes remain inconclusive. Ratios are descriptive when a check is on hold.",
              "", "Times are medians ± median absolute deviations in seconds. RSS is the median peak "
              "in MiB per process or largest rank. MPI and OpenMP counts are requested values. "
              "Samples are per bin or optimization step. "
              "Max |Δ| covers each run against its control. Between runs the additional numerical "
              "check compares per-seed means, including final energy for optimization.",
              "", "| Runs | Case | Sites | Parameters | Samples | MPI × OMP | Before | After | "
              "Speedup | RSS before | RSS after | Saved | Max abs. Δ | Status |",
              "|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|"]
    precision, timers, scaling = [], [], []
    for row in summary["comparisons"]:
        prefix = f"| {label(row)} | {row['name']} |"
        size = " — | — | — | — |"
        if "sites" in row:
            size = (f" {row['sites']} | {row['parameters']} | {row['samples']} | "
                    f"{row['ranks']} × {row['threads']} |")
        costs = " — |" * 7
        if "before" in row:
            a, b = row["before"], row["after"]
            if a["speedup"] is not None and b["speedup"] is not None:
                scaling.append(prefix + f" {row['ranks']} × {row['threads']} | "
                               + " | ".join(f"{fmt(x[k])}" for x in (a, b)
                                            for k in ("speedup", "efficiency")) + " |")
            maximum = max((d["maximum"] for d in row.get("differences", [])), default=None)
            costs = (f" {fmt(a['seconds'])} ± {fmt(a['mad'])} | {fmt(b['seconds'])} ± {fmt(b['mad'])} | "
                     f"{row['wall_ratio']:.3f} | {a['rss_bytes']/2**20:.2f} | "
                     f"{b['rss_bytes']/2**20:.2f} | {row['memory_reduction']:.1%} | {fmt(maximum)} |")
            for level, phase in row["bottleneck"].items():
                if phase:
                    timers.append(prefix + f" {level} | {phase['name']} [{phase['timer']}] | "
                                  f"{fmt(phase['before'])} | {fmt(phase['after'])} |")
            for p in row["precision"]:
                a, b = p["before"], p["after"]
                precision.append(prefix + f" {OBS[p['observable']]} | {fmt(a['target'])} | " +
                                 " | ".join(f"{fmt(a[k])} → {fmt(b[k])}" for k in
                                            ("se", "tau_int_bins", "effective_bins",
                                             "measured_seconds", "projected_seconds")) + " |")
        note = ", ".join([row["status"], *row["reasons"]])
        lines.append(prefix + size + costs + f" {note} |")
    if scaling:
        lines += ["", "## Strong scaling", "",
                  "Each speedup uses that executable's one-worker control. Efficiency is a fraction.",
                  "", "| Runs | Case | MPI × OMP | Before speedup | Efficiency | After speedup | Efficiency |",
                  "|---|---|---:|---:|---:|---:|---:|", *scaling]
    lines += ["", "## Regressions", ""]
    lines += [f"- {label(r)}, {r['name']} — {', '.join(r['metrics'])}"
              + (" (provisional, verify placement)." if r["provisional"] else ".")
              for r in summary["regressions"]] or ["No repeatable budget overrun was recorded."]
    lines += ["", "## Largest recorded phases", "",
              "Rank-zero timers overlap. Main and detail rows are ranked separately by after time.",
              "", "| Runs | Case | Level | Timer | Before (s) | After (s) |", "|---|---|---|---|---:|---:|",
              *timers, "", "## Time to target precision", "",
              "Measured time covers the full set of seeds reaching the target standard error. "
              "Projections assume independent replication and inverse-variance scaling. "
              "A dash indicates insufficient evidence. Only cases with registered targets appear.",
              "", "| Runs | Case | Observable | Target SE | SE | Median τ (bins) | Sum of chain ESS (bins) | "
              "Measured (s) | Projected (s) |",
              "|---|---|---|---:|---:|---:|---:|---:|---:|", *precision]
    return "\n".join(lines) + "\n"


def summarize(directories, out):
    runs, info, rows, environments = [], [], [], {}
    for number, path in enumerate(directories, 1):
        try:
            run = load_run(Path(path), number)
        except (ValueError, OSError, KeyError, TypeError, IndexError, ArithmeticError):
            info.append(dict(run=number, status="invalid", reason="Incomplete or inconsistent campaign"))
            continue
        env = run["builds"]["candidate"]["environment_id"]
        run["info"]["environment"] = environments.setdefault(env, len(environments) + 1)
        info.append(run["info"])
        runs.append(run)
        rows.extend(comparison(run, name) for name in run["rows"])

    require(info, "Supply at least one campaign")
    for run in runs:
        options = set(run["info"]["options"])
        if not options:
            continue
        sources = [other for other in runs if other["info"]["suite"] == run["info"]["suite"]
                   and set(other["info"]["options"]) < options]
        for name, r in run["rows"].items():
            if r["stage"] == "generation":
                continue
            for source in sources:
                if name in source["rows"]:
                    rows.append(comparison(run, name, source))
                else:
                    rows.append(dict(run=run["info"]["run"], name=name, stage=r["stage"],
                                     from_run=source["info"]["run"], status="invalid",
                                     reasons=["missing comparison workload"]))
            if not any(not other["info"]["options"] for other in sources):
                rows.append(dict(run=run["info"]["run"], name=name, stage=r["stage"],
                                 from_run="default", status="inconclusive", reasons=["missing default run"]))

    regressions = []
    for row in rows:
        metrics = [k for k in ("time", "memory") if row.get(k + "_check") == "regression"]
        if metrics:
            regressions.append(dict(name=row["name"], run=row["run"], from_run=row["from_run"],
                                    metrics=metrics, provisional=row["provisional"]))
    # Index the original rows. Pooling workloads would mix models and controls.
    profiles = {}
    for index, row in enumerate(rows):
        if row["from_run"] is not None or "sites" not in row:
            continue
        for key in ("sites", "parameters", "samples", "ranks", "threads"):
            profiles.setdefault(key, {}).setdefault(str(row[key]), []).append(index)
    statuses = [r["status"] for r in rows] + ["invalid" for r in info if r["status"] == "invalid"]
    result = dict(schema=1, status=combine(statuses), profiles=profiles,
                  runs=info, comparisons=rows, regressions=regressions)
    out = Path(out)
    out.mkdir(mode=0o700, parents=True, exist_ok=True)
    save(out / "study.json", result)
    (out / "study.md").write_text(markdown(result))
    return result

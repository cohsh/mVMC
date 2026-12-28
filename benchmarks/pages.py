"""Build the repository and Pages views from a single verified history."""
import re

from history import HISTORY, catalog, load_history
from provenance import ROOT, commit_id, output, protocol, require
from results import ARMS, combine, dispersion, ratios

REPO = "https://github.com/cohsh/mVMC"
BLOB = REPO + "/blob/develop/"
STATUS = {"within_budget": "Within budget", "regression": "Regression",
          "inconclusive": "Inconclusive", "invalid": "Not comparable"}
OBS = {"energy": "Total energy", "green": "One-body Green function",
       "density": "Density correlation", "spin": "Spin structure factor",
       "double_occupancy": "Double occupancy", "final_energy": "Final optimization energy"}


def case_title(name):
    text = re.sub(r"(?<=\d)x(?=\d)", "×", name)
    text = re.sub(r"-r(\d+)-t(\d+)$", r" · \1 × \2", text)
    return (text.replace("hubbard", "Hubbard").replace("heisenberg", "Heisenberg")
            .replace("kondo", "Kondo").replace("-cg", " SR-CG").replace("-direct", " direct SR")
            .replace("-opt", " optimization").replace("-fixed", " fixed state")
            .replace("Hubbard-", "Hubbard ").replace("-complex", " complex").replace("-singular", " singular")
            .replace("-regular", " regular").replace("backflow", "BackFlow")
            .replace("lanczos", "Lanczos"))


def labels(record):
    _, _, _, generators = catalog(record["suite"], record["version"])
    titles = {r["name"]: case_title(r["name"]) for r in record["rows"]}
    for key, workload in generators.items():
        model = re.sub(r"-(?:opt|direct|cg|fixed)$", "", workload)
        titles[key] = case_title(model) + " input"
    return titles


def stats(row):
    left, right = [{"wall": dispersion(row[key]["wall_seconds"]),
                     "peak_rss": dispersion(row[key]["peak_rss_bytes"])} for key in ARMS]
    for side in (left, right):
        side.update(wall_seconds=side["wall"]["median"], mib=side["peak_rss"]["median"]/2**20)
    speed, saved = ratios(left, right)
    return left, right, speed, saved


def fmt(x):
    return "—" if x is None else f"{x:.5g}"


def statistics_rows(row):
    if row["status"] == "invalid":
        return
    left, right = (row[k]["statistics"] for k in ARMS)
    require(len(left) == len(right), "Different observable counts")
    for a, b in zip(left, right):
        require(a["observable"] == b["observable"] and a["target"] == b["target"],
                "Different observables or target precision")
        if a["target"] is not None:
            yield a["observable"], a, b


def compiler_text(env):
    return ", ".join(f"{key} {c['kind']} {c['version']}" for key, c in env["compilers"].items())


def library_text(env):
    return ", ".join(f"{key.upper()} ({lib['provider']}) {lib['version']}"
                     if key.upper() != lib["provider"].upper() else f"{lib['provider']} {lib['version']}"
                     for key, lib in env["libraries"].items() if lib["evidence"] != "unknown")


def select_results(records, target, policy):
    """Select by measured revision before comparing completion times."""
    current = {}
    for file, data in records:
        if data["candidate"]["revision"] != target or data["version"] != policy["version"]:
            continue
        key = (data["suite"], data["environment"], data["reference"], data["base"]["revision"])
        if key in current:
            previous = current[key][1]["finished_utc"]
            require(previous != data["finished_utc"], "Ambiguous measurement order")
            if previous > data["finished_utc"]:
                continue
        current[key] = (file, data)
    primary, supplementary = [], []
    for file, data in current.values():
        if data["reference"] == "upstream":
            require(data["base"]["revision"] == policy["upstream"], "Unexpected upstream revision")
            primary.append((file, data))
        else:
            supplementary.append((file, data))
    coverage = {}
    for suite in ("standard", "smoke", "large", "scaling"):
        runs = [d for _, d in primary if d["suite"] == suite]
        complete = all(d["rows"] and all(r["status"] != "invalid" for r in d["rows"]) for d in runs)
        coverage[suite] = "not measured" if not runs else "measured" if complete else "incomplete"
    primary.sort(key=lambda item: item[1]["suite"] != "standard")
    return primary, supplementary, coverage


def compare_table(record, env, filename):
    a, b = [record[k]["revision"] for k in ARMS]
    cc = env["compilers"]["C"]
    titles = labels(record)
    control = "Upstream 1.5.0" if record["reference"] == "upstream" else record["reference"].title()
    lines = [f"**{record['suite'].title()} {record['version']}** · {record['date']} UTC · "
             f"{control} [{a[:10]}]({REPO}/commit/{a}) → "
             f"fork [{b[:10]}]({REPO}/commit/{b}) · {env['cpu']} · {cc['kind']} {cc['version']} · "
             f"Block update build {env['blocked']} · [Environment](docs/data/environments/{record['environment']}.json) · "
             f"[Data](docs/data/{filename})", "",
             "| Case | Speedup | Base s | Fork s | Base MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |",
             "|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|"]
    for row in sorted(record["rows"], key=lambda item: item["stage"] == "generation"):
        work = layout = "—"
        if row["stage"] == "generation":
            work, layout = "1 input", "1 × 1"
        if row["input"]:
            c = row["input"]
            work = (f"{c['steps']} × {c['samples']}" if c["steps"] else
                    f"{len(c['seeds'])} × {c['bins']} × {c['samples']}")
            layout = f"{c['placement']['ranks']} × {c['placement']['threads']}"
        cells = "— | — | — | — | — | — | —"
        if row["status"] != "invalid":
            x, y, speed, saved = stats(row)
            maximum = max((d["maximum"] for d in row["differences"]), default=None)
            difference = "Identical" if row["stage"] == "generation" else fmt(maximum)
            cells = (f"{speed:.3f}× | {fmt(x['wall_seconds'])} | {fmt(y['wall_seconds'])} | "
                     f"{x['mib']:.2f} | {y['mib']:.2f} | {saved:+.1%} | {difference}")
        decision = STATUS[row["status"]]
        if row["status"] == "regression":
            failed = [title for key, title in (("time_check", "time"), ("memory_check", "RSS"))
                      if row[key] == "regression"]
            decision += " (" + ", ".join(failed) + ")"
        elif (row["status"] == "inconclusive" and
              row["time_check"] == row["memory_check"] == "within_budget"):
            if row["holds"] == ["convergence"]:
                decision = "Convergence open"
            elif row["holds"] == ["precision"]:
                decision = "Precision open"
        lines.append(f"| {titles[row['name']]} | {cells} | {work} | {layout} | {decision} |")
    return "\n".join(lines)


def detailed(records, active, environments):
    costs, precision, scaling, exact, history = [], [], [], [], []
    for filename, record in active:
        titles = labels(record)
        env_id = record["environment"]
        env = environments[env_id]
        costs += [f"**{record['suite'].title()} · [{record['reference']}](docs/data/{filename})** "
                  f"({record['date']} UTC). {env['physical_cores']} cores, {env['sockets']} sockets, "
                  f"{env['memory_mib']} MiB, {env['os']} {env['os_version']}, {env['architecture']}. "
                  f"{compiler_text(env)}. {library_text(env)}.", "",
                  "| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |",
                  "|:---|---:|---:|---:|:---|:---|"]
        for row in record["rows"]:
            title = f"[{titles[row['name']]}](docs/data/{filename}) · {record['reference']} · {env_id[4:12]}"
            if row["status"] == "invalid":
                costs.append(f"| {title} | — | — | — | Not comparable | Not comparable |")
                continue
            x, y, _, saved = stats(row)
            times = [f"{fmt(t['wall_seconds'])} ± {fmt(t['wall']['mad'])}" for t in (x, y)]
            costs.append(f"| {title} | {times[0]} | {times[1]} | {100*saved:+.1f}% | "
                         f"{STATUS[row['time_check']]} | {STATUS[row['memory_check']]} |")
            if row["candidate"]["speedup"] is not None:
                scaling.append(f"| {title} | {fmt(row['candidate']['speedup'])}× | "
                               f"{fmt(row['candidate']['efficiency'])} |")
            if row["reference_energy"]:
                ref = row["reference_energy"]
                exact.append(f"| {title} | {fmt(ref['ground'])} | {fmt(ref['trial'])} | "
                             f"{fmt(ref['measured_minus_trial'])} | {fmt(ref['identity_residual'])} |")
            for name, a, b in statistics_rows(row):
                precision.append(f"| {title} · {OBS[name]} | {fmt(b['target'])} | "
                                 f"{fmt(a['se'])} → {fmt(b['se'])} | "
                                 f"{fmt(a['measured_seconds'])} → {fmt(b['measured_seconds'])} | "
                                 f"{fmt(a['projected_seconds'])} → {fmt(b['projected_seconds'])} | "
                                 f"{fmt(b['tau_int_bins'])} | {fmt(b['effective_bins'])} |")
        costs.append("")
    for file, d in reversed(records):
        env_id = d["environment"]
        machine = environments[env_id]["cpu"]
        decision = STATUS[combine([r["status"] for r in d["rows"]])]
        history.append(f"- [{d['finished_utc']} · {d['suite']} {d['version']} · {d['reference']} · "
                       f"{d['base']['revision'][:10]} → {d['candidate']['revision'][:10]}](docs/data/{file}) "
                       f"· [{machine}](docs/data/environments/{env_id}.json) — {decision}")
    lines = ["## Timing variability and memory", "",
             "The table includes input generation. MAD is the median absolute deviation. "
             "Negative memory savings indicate higher usage. The two budget checks describe "
             "repeatability at fixed work. SR convergence requires separate evidence.", "", *costs,
             "## Time to precision", "",
             "Measured time covers a complete set of independent replicas reaching the target "
             "standard error (SE). A dash denotes insufficient evidence. The earliest stopping time "
             "is unknown. Projected times assume inverse-variance scaling. Repeated timings add "
             "no independent samples. Autocorrelation time and effective sample size (ESS) use bins.", "",
             "| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |",
             "|:---|---:|---:|---:|---:|---:|---:|", *precision, ""]
    if scaling:
        lines += ["## Parallel scaling", "", "Each speedup uses one worker with the same binary and work.",
                  "", "| Case and layout | Speedup | Efficiency |", "|:---|---:|---:|", *scaling, ""]
    if exact:
        lines += ["## Projected dimer", "", "See the [independent reference](skills/mvmc-validation/references/dimer.md).",
                  "", "| Case | Ground energy | Trial energy | Sample − trial | Identity residual |",
                  "|:---|---:|---:|---:|---:|", *exact, ""]
    return "\n".join(lines + ["## Measurement history", "", *history])


def site_text(summary, changes):
    # GitHub Pages renders this document as Markdown. Only tables scroll.
    def site_link(match):
        url = match[1]
        if url.startswith("docs/data/"):
            url = url[5:]
        elif not url.startswith("https://"):
            url = BLOB + url
        return "](" + url + ")"

    bullets = [line for line in changes.splitlines() if line.startswith("- ")]
    require(bullets, "Missing upstream changes")
    body = ("## Benchmark results\n\n"
            "Unofficial C fork of [mVMC](https://github.com/issp-center-dev/mVMC). "
            "[Repository](https://github.com/cohsh/mVMC) · [Conditions and history](BENCHMARKS.md) · "
            "[Reproduction](benchmarks/README.md)\n\n" + summary +
            "\n\n## Key changes from upstream\n\n" + "\n".join(bullets) + "\n")
    return """---
layout: null
title: mVMC benchmark results
---
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>mVMC benchmark results</title>
<style>
body { max-width: 78rem; margin: 1rem auto; padding: 0 1rem; background: white; color: black; font: 16px/1.5 system-ui, sans-serif }
h2 { font-size: 1.2rem; margin: 1em 0 .4em }
table { display: block; overflow-x: auto; border-collapse: collapse; font-variant-numeric: tabular-nums }
td, th { border: 1px solid #aaa; padding: .3em .55em; white-space: nowrap }
</style>

""" + re.sub(r"\]\(([^)]+)\)", site_link, body)


def render(candidate_id, repo, extra_revisions=()):
    target = commit_id(candidate_id)
    require(output("git", "rev-parse", "--verify", "refs/heads/develop", cwd=repo) == target,
            "Refresh the develop revision before rendering the current comparison")
    policy = protocol()
    records, environments = load_history([target, *extra_revisions])
    primary, supplementary, coverage = select_results(records, target, policy)

    def tables_for(group):
        return [compare_table(r, environments[r["environment"]], name) for name, r in group]

    tables = tables_for(primary)
    if coverage["standard"] != "measured":
        tables.insert(0, f"**Standard vs upstream for [{target[:10]}]({REPO}/commit/{target})"
                         f" — {coverage['standard']}.**")
    missing = [s for s, state in coverage.items() if s != "standard" and state != "measured"]
    if missing:
        tables.append("Upstream coverage for this revision — " +
                      ", ".join(f"{s} ({coverage[s]})" for s in missing) + ".")
    tables.append("Work is steps × samples for SR, or seeds × bins × samples for measurements. "
                  "Both binaries ran in alternating order. Times are medians. Speedup is base time divided by fork time. RSS is the peak per "
                  "process or the largest rank peak. A reported Δ means the paired outputs met "
                  "the numerical tolerances. Fixed SR steps do not establish convergence. "
                  "See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.")
    summary = "\n\n".join(tables)
    details = detailed(records, primary + supplementary, environments)
    if supplementary:
        details = ("## Supplementary controls\n\nThese comparisons isolate individual changes. "
                   "Only the upstream tables measure cumulative performance.\n\n" +
                   "\n\n".join(tables_for(supplementary)) + "\n\n" + details)
    report = ("# Latest Benchmark Results\n\n[Reproduction](benchmarks/README.md) · "
              "[Changes from upstream](HIGHLIGHTS.md) · [History](#measurement-history)\n\n"
              "## Fixed work against upstream mVMC 1.5.0\n\n" + summary + "\n\n" + details + "\n")
    entry = ROOT / "docs/index.md"
    require(set(entry.parent.glob("*")) <= {entry, HISTORY} and not entry.is_symlink(),
            "Unexpected Pages content")
    page = site_text(summary, (ROOT / "HIGHLIGHTS.md").read_text())
    (ROOT / "BENCHMARKS.md").write_text(report)
    entry.parent.mkdir(exist_ok=True)
    entry.write_text(page)
    return dict(candidate=target, **coverage)

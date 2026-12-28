"""Build the repository and Pages views from a single verified history."""
from collections import defaultdict
import re

from scatter import scatter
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
    plan, _, _, generators = catalog(record["suite"], record["version"])
    titles = {r["name"]: case_title(r["name"]) for r in record["rows"]}
    for case in plan["cases"]:
        if case["name"].endswith("-opt") and case["name"] in titles:
            titles[case["name"]] += " (SR-CG)" if case["fields"]["NSRCG"] else " (direct SR)"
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
    groups = defaultdict(list)
    for key, compiler in env["compilers"].items():
        groups[compiler["kind"], compiler["version"]].append("C++" if key == "CXX" else key)
    return ", ".join(f"{kind} {version} ({'/'.join(names)})"
                     for (kind, version), names in groups.items())


def library_text(env, record):
    groups = defaultdict(list)
    for key, lib in env["libraries"].items():
        if lib["evidence"] == "unknown" and key not in ("mpi", "blas", "lapack", "openmp"):
            continue
        provider, version = lib["provider"], lib["version"]
        if key == "pfapack" and version == "unknown" and lib["evidence"] == "bundled":
            version = record["base"]["dependencies"]["src/pfapack"][:10]
        label = "OpenMP" if key == "openmp" else key.upper()
        if key == "mpi" and provider == "unknown" and record["suite"] != "scaling":
            # Non-scaling suites run the binary directly, without an MPI launcher.
            version = "not launched"
        if provider == "unknown":
            provider = label
        groups[provider, version].append(label)
    parts = []
    for (provider, version), names in groups.items():
        roles = [name for name in names if name.lower() not in provider.lower().split()]
        prefix = "/".join(roles) + " " if roles else ""
        parts.append(f"{prefix}{provider} {version}")
    return ", ".join(parts)


def device_title(record, env):
    # Visible accelerators alone do not make a CPU run a GPU benchmark.
    placements = [r["input"]["placement"] for r in record["rows"] if r["input"]]
    cpu = re.sub(r" (?:[0-9]+-Core Processor|CPU @ .*)$", "", env["cpu"].replace("(R)", ""))
    if any(p["gpu_count"] not in (0, "unknown") for p in placements):
        products = {gpu["product"] for gpu in env["gpus"]}
        return (products.pop() if len(products) == 1 else "GPU model unknown") + " · " + cpu
    return cpu if cpu != "unknown" else "CPU model unknown"


def environment_text(record, env):
    memory = env["memory_mib"]
    ram = f"{memory/1024:.1f} GiB" if memory != "unknown" else "unknown memory"
    threads = {r["input"]["placement"]["blas_threads"] for r in record["rows"] if r["input"]}
    blas = str(threads.pop()) if len(threads) == 1 else "see data"
    return (f"{env['sockets']} sockets, {env['physical_cores']} cores, {ram} · "
            f"{compiler_text(env)} · {library_text(env, record)} · "
            f"BLAS threads {blas} · Block updates {env['blocked']}")


def select_results(records, target, policy):
    """Select by measured revision before comparing completion times."""
    current, history = {}, {}
    for file, data in records:
        measured = data["candidate"]["revision"] == target and data["version"] == policy["version"]
        if data["reference"] == "upstream":
            require(data["base"]["revision"] == policy["upstream"], "Unexpected upstream revision")
        elif not measured:
            continue
        bucket = current if measured else history
        key = (data["suite"], data["environment"], data["reference"], data["base"]["revision"],
               tuple(data.get("candidate_options", [])))
        if key in bucket:
            previous = bucket[key][1]["finished_utc"]
            require(previous != data["finished_utc"], "Ambiguous measurement order")
            if previous > data["finished_utc"]:
                continue
        bucket[key] = (file, data)
    primary, supplementary = [], []
    for file, data in current.values():
        if data["reference"] == "upstream":
            primary.append((file, data))
        else:
            supplementary.append((file, data))
    coverage = {}
    for suite in ("standard", "smoke", "large", "scaling"):
        runs = [d for _, d in primary if d["suite"] == suite and not d.get("candidate_options")]
        complete = all(d["rows"] and all(r["status"] != "invalid" for r in d["rows"]) for d in runs)
        coverage[suite] = "not measured" if not runs else "measured" if complete else "incomplete"
    primary.sort(key=lambda item: (item[1]["suite"] != "standard",
                                   bool(item[1].get("candidate_options"))))
    # Older direct trials stay visible for other machines. They supply no coverage.
    previous = [entry for key, entry in history.items() if key not in current]
    previous.sort(key=lambda x: x[1]["finished_utc"], reverse=True)
    return primary, supplementary, coverage, previous


def option_label(record):
    options = record.get("candidate_options")
    return " · Requested on fork **" + ", ".join(options) + "**" if options else ""


def caption(record, env, filename, archived):
    a, b = [record[k]["revision"] for k in ARMS]
    role = "Historical · " if archived else ""
    control = "Upstream 1.5.0" if record["reference"] == "upstream" else record["reference"].title()
    return (f"{environment_text(record, env)}\n\n"
            f"{role}**{record['suite'].title()} {record['version']}**{option_label(record)} · {record['date']} UTC · "
            f"{control} [{a[:10]}]({REPO}/commit/{a}) → "
            f"fork [{b[:10]}]({REPO}/commit/{b}) · [Environment](docs/data/environments/{record['environment']}.json) · "
            f"[Data](docs/data/{filename})")


def tables_by_device(entries):
    """Keep each measurement in its own table under its processor heading."""
    grouped = defaultdict(list)
    for model, description, body in entries:
        grouped[model].append(description + "\n\n" + body)
    return "\n\n".join(f"### {model}\n\n" + "\n\n".join(items) for model, items in grouped.items())


def compare_table(record, points=None):
    titles = labels(record)
    lines = [f"| Case | Speedup | {record['reference'].title()} s | Fork s | "
             f"{record['reference'].title()} MiB | Fork MiB | RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |",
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
            if points is not None:
                points.append((titles[row["name"]], x["wall_seconds"], y["wall_seconds"], speed))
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
    timings, targets, layouts, dimers, history = [], [], [], [], []
    for model, description, record in active:
        titles = labels(record)
        env = environments[record["environment"]]
        description += f" · {env['os']} {env['os_version']}, {env['architecture']}"
        costs, precision, scaling, exact = [], [], [], []
        for row in record["rows"]:
            title = titles[row["name"]]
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
        for tables, rows, header, borders in (
            (timings, costs, "| Case | Base s ± MAD | Fork s ± MAD | RSS saved | Time check | Memory check |",
             "|:---|---:|---:|---:|:---|:---|"),
            (targets, precision,
             "| Observable | Target SE | SE base → fork | Measured s base → fork | Projected s base → fork | Fork τ | Fork ESS |",
             "|:---|---:|---:|---:|---:|---:|---:|"),
            (layouts, scaling, "| Case and layout | Speedup | Efficiency |", "|:---|---:|---:|"),
            (dimers, exact, "| Case | Ground energy | Trial energy | Sample − trial | Identity residual |",
             "|:---|---:|---:|---:|---:|"),
        ):
            if rows:
                tables.append((model, description, "\n".join([header, borders, *rows])))

    for file, d in reversed(records):
        env_id = d["environment"]
        machine = device_title(d, environments[env_id])
        decision = STATUS[combine([r["status"] for r in d["rows"]])]
        history.append(f"- [{d['finished_utc']} · {d['suite']} {d['version']} · {d['reference']}{option_label(d)} · "
                       f"{d['base']['revision'][:10]} → {d['candidate']['revision'][:10]}](docs/data/{file}) "
                       f"· [{machine}](docs/data/environments/{env_id}.json) — {decision}")
    lines = ["## Timing variability and memory", "",
             "Tables include input generation. MAD is the median absolute deviation. "
             "Negative memory savings indicate higher usage. The two budget checks describe "
             "repeatability at fixed work. SR convergence requires separate evidence.", "", tables_by_device(timings), "",
             "## Time to precision", "",
             "Measured time covers a complete set of independent replicas reaching the target "
             "standard error (SE). A dash denotes insufficient evidence. The earliest stopping time "
             "is unknown. Projected times assume inverse-variance scaling. Repeated timings add "
             "no independent samples. Autocorrelation time and effective sample size (ESS) use bins.", "",
             tables_by_device(targets), ""]
    if layouts:
        lines += ["## Parallel scaling", "", "Each speedup uses one worker with the same binary and work.",
                  "", tables_by_device(layouts), ""]
    if dimers:
        lines += ["## Projected dimer", "", "See the [independent reference](skills/mvmc-validation/references/dimer.md).",
                  "", tables_by_device(dimers), ""]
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
body { max-width: 82rem; margin: 1rem auto; padding: 0 1rem; background: white; color: black; font: 16px/1.5 system-ui, sans-serif }
h2 { font-size: 1.2rem; margin: 1em 0 .4em }
h3 { font-size: 1.05rem; margin: 1em 0 .3em }
p { margin: .45em 0 }
.timing { overflow-x: auto; margin: .5em 0 }
.timing svg { display: block; font: 14px system-ui, sans-serif; font-variant-numeric: tabular-nums }
table { display: block; overflow-x: auto; border-collapse: collapse; font-variant-numeric: tabular-nums }
td, th { border: 1px solid #aaa; padding: .3em; white-space: nowrap }
</style>

""" + re.sub(r"\]\(([^)]+)\)", site_link, body)


def render(candidate_id, repo, extra_revisions=()):
    target = commit_id(candidate_id)
    require(output("git", "rev-parse", "--verify", "refs/heads/develop", cwd=repo) == target,
            "Refresh the develop revision before rendering the current comparison")
    policy = protocol()
    records, environments = load_history([target, *extra_revisions])
    primary, supplementary, coverage, previous = select_results(records, target, policy)

    historical = {name for name, _ in previous}

    def describe(group):
        for name, record in group:
            env = environments[record["environment"]]
            yield device_title(record, env), caption(record, env, name, name in historical), record

    def tables_for(group):
        return tables_by_device((model, text, compare_table(record)) for model, text, record in group)

    direct = list(describe(primary + previous))
    controls = list(describe(supplementary))
    rows, figures = [], []
    for model, text, record in direct:
        points = []
        table = compare_table(record, points)
        rows.append((model, text, table))
        figures.append((model, text, scatter(points) + "\n\n" + table))
    tables = [tables_by_device(rows)] if direct else []
    if any(record.get("candidate_options") for _, _, record in direct + controls):
        tables.append("[Experimental options](benchmarks/README.md#isolate-an-experimental-algorithm) "
                      "apply only to eligible cases. Unmarked tables use defaults. "
                      "Coverage counts default runs only.")
    missing = [f"{s} ({state})" for s, state in coverage.items() if state != "measured"]
    if missing:
        tables.append(f"Upstream coverage for [{target[:10]}]({REPO}/commit/{target}) — " +
                      ", ".join(missing) + ".")
    tables.append("Work is steps × samples for SR, or seeds × bins × samples for measurements. "
                  "MPI × OMP gives requested processes × threads. "
                  "Times are alternating-run medians. Speedup compares the two times in the same row. "
                  "RSS is the peak per "
                  "process or the largest rank peak. A reported Δ means the paired outputs met "
                  "the numerical tolerances. Fixed SR steps do not establish convergence. "
                  "See [time to precision](BENCHMARKS.md#time-to-precision) for independent replicas.")
    summary = "\n\n".join(tables)
    details = detailed(records, direct + controls, environments)
    if supplementary:
        details = ("## Supplementary controls\n\nThese comparisons isolate individual changes. "
                   "Only the upstream tables measure cumulative performance.\n\n" +
                   tables_for(controls) + "\n\n" + details)
    report = ("# Latest Benchmark Results\n\n[Reproduction](benchmarks/README.md) · "
              "[Changes from upstream](HIGHLIGHTS.md) · [History](#measurement-history)\n\n"
              "## Fixed work against upstream mVMC 1.5.0\n\n" + summary + "\n\n" + details + "\n")
    entry = ROOT / "docs/index.md"
    require(set(entry.parent.glob("*")) <= {entry, HISTORY} and not entry.is_symlink(),
            "Unexpected Pages content")
    if direct:
        tables[0] = tables_by_device(figures)
    page = site_text("\n\n".join(tables), (ROOT / "HIGHLIGHTS.md").read_text())
    (ROOT / "BENCHMARKS.md").write_text(report)
    entry.parent.mkdir(exist_ok=True)
    entry.write_text(page)
    return dict(candidate=target, **coverage)

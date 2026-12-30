"""Build the repository and Pages views from a single verified history."""
from collections import defaultdict
import re

from scatter import scatter
from history import HISTORY, catalog, load_history
from provenance import CORE_SUITES, PUBLIC_SUITES, ROOT, commit_id, output, protocol, require
from results import ARMS, dispersion, ratios

REPO = "https://github.com/cohsh/mVMC"
BLOB = REPO + "/blob/develop/"
PAGES = "https://cohsh.github.io/mVMC/"
STATUS = {"within_budget": "Within budget", "regression": "Regression",
          "inconclusive": "Inconclusive", "invalid": "Not comparable"}
OBS = {"energy": "Total energy", "green": "One-body Green function",
       "density": "Density correlation", "spin": "Spin structure factor",
       "double_occupancy": "Double occupancy", "final_energy": "Final optimization energy"}

# Fixed before inspecting timings. Never fill an absent case with another
# workload or replace an unsuccessful measurement with an earlier attempt.
FEATURED = (
    ("standard", "hubbard-4x2-opt"),
    ("standard", "hubbard-6x6-direct"),
    ("large", "hubbard-8x8-direct"),
    ("large", "hubbard-8x8-cg"),
    ("large", "hubbard-8x8-fixed"),
    ("models", "hubbard-triangular-6x6"),
    ("models", "hubbard-twist-6x6"),
    ("models", "kondo-square-6x6"),
    ("models", "heisenberg-kagome-30"),
    ("models", "kitaev-honeycomb-12"),
)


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
    model_titles = {c["workload"]: c["title"] for c in plan["cases"] if "title" in c}
    for case in plan["cases"]:
        if case["workload"] in model_titles:
            titles[case["name"]] = model_titles[case["workload"]]
        if case["name"].endswith("-opt") and case["name"] in titles:
            titles[case["name"]] += " (SR-CG)" if case["fields"]["NSRCG"] else " (direct SR)"
    for key, workload in generators.items():
        model = re.sub(r"-(?:opt|direct|cg|fixed)$", "", workload)
        titles[key] = model_titles.get(workload, case_title(model)) + " input"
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
    """Display one latest attempt per suite and environment, regardless of options."""
    latest, defaults = {}, {}
    for file, data in records:
        if data["reference"] != "upstream":
            continue
        require(data["base"]["revision"] == policy["upstream"], "Unexpected upstream revision")
        if data["candidate"]["revision"] != target or data["version"] != policy["version"]:
            continue
        key = data["suite"], data["environment"]
        # A newer experiment can replace the visible table, but it cannot
        # establish default coverage or conceal an invalid default attempt.
        for bucket in ([latest] if data.get("candidate_options") else [latest, defaults]):
            if key in bucket:
                previous = bucket[key][1]["finished_utc"]
                require(previous != data["finished_utc"], "Ambiguous measurement order")
                if previous > data["finished_utc"]:
                    continue
            bucket[key] = file, data

    coverage = {}
    for suite in CORE_SUITES:
        runs = [d for (name, _), (_, d) in defaults.items() if name == suite]
        complete = all(d["rows"] and all(r["status"] != "invalid" for r in d["rows"]) for d in runs)
        coverage[suite] = "not measured" if not runs else "measured" if complete else "incomplete"
    order = {suite: index for index, suite in enumerate(PUBLIC_SUITES)}
    return sorted(latest.values(), key=lambda item: order[item[1]["suite"]]), coverage


def option_label(record):
    options = record.get("candidate_options")
    return " · Requested on fork **" + ", ".join(options) + "**" if options else ""


def caption(sources, env):
    filename, record = sources[0]
    a, b = [record[k]["revision"] for k in ARMS]
    note = ""
    if record["method"] == "paired-concurrent-seeds-wait4":
        note = (" · All site pairs, 64 momenta. Elapsed time for 12 concurrent chains "
                "on distinct cores. Layout and peak RSS are per process.")
    suite = record["suite"].title()
    links = f"[Data](docs/data/{filename})"
    dates = ", ".join(sorted({data["date"] for _, data in sources}))
    if len(sources) > 1:
        suite = "Selected cases"
        links = " · ".join(f"[{data['suite'].title()}](docs/data/{name})" for name, data in sources)
    return (f"{environment_text(record, env)}{note}\n\n"
            f"**{suite} {record['version']}**{option_label(record)} · {dates} UTC · "
            f"Upstream 1.5.0 [{a[:10]}]({REPO}/commit/{a}) → "
            f"fork [{b[:10]}]({REPO}/commit/{b}) · [Environment](docs/data/environments/{record['environment']}.json) · "
            f"{links}")


def tables_by_device(entries):
    """Keep each measurement in its own table under its processor heading."""
    grouped = defaultdict(list)
    for model, description, body in entries:
        grouped[model].append(description + "\n\n" + body)
    return "\n\n".join(f"### {model}\n\n" + "\n\n".join(items) for model, items in grouped.items())


def comparison_rows(record):
    titles = labels(record)
    for row in sorted(record["rows"], key=lambda item: item["stage"] == "generation"):
        title = titles[row["name"]]
        point = None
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
            point = (title, x["wall_seconds"], y["wall_seconds"], speed)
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
        line = f"| {title} | {cells} | {work} | {layout} | {decision} |"
        yield row, title, line, point


def comparison_table(lines):
    return "\n".join(["| Case | Speedup | Upstream s | Fork s | Upstream MiB | Fork MiB | "
                      "RSS saved | Max abs. Δ | Work | MPI × OMP | Decision |",
                      "|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|", *lines])


def site_group(model, record):
    """Only combine compatible runs after the revision and suite version checks."""
    return (model, record["environment"], tuple(record.get("candidate_options", ())),
            record["method"], *(record[arm]["solver"] for arm in ARMS))


def site_comparison(suites):
    """Reuse the full report's rows and medians, including negative results."""
    chosen, notes = {}, defaultdict(list)
    slow_inputs = 0
    for suite, rows in suites:
        for row, title, line, point in rows:
            key = suite, row["name"]
            if key in FEATURED:
                require(key not in chosen, "Duplicate featured case")
                chosen[key] = line, point
            elif point is None:
                notes["Not comparable"].append(title)
            elif row["status"] == "regression":
                notes["Regression"].append(f"{title} ({point[3]:.3f}×)")
            elif point[3] < 1:
                if row["stage"] == "generation":
                    slow_inputs += 1
                else:
                    notes["Slower"].append(f"{title} ({point[3]:.3f}×)")

    ordered = [chosen[key] for key in FEATURED if key in chosen]
    parts = []
    if ordered:
        parts.append(scatter([point for _, point in ordered if point]))
        parts.append(comparison_table([line for line, _ in ordered]))
    if slow_inputs:
        unit = "comparison" if slow_inputs == 1 else "comparisons"
        notes["Slower"].append(f"input generation ({slow_inputs} {unit})")
    if notes:
        parts.append(" ".join(f"**{label}** — {', '.join(items)}." for label, items in notes.items()))
    parts.append("[All cases, input timings and open checks](BENCHMARKS.md)")
    return "\n\n".join(part for part in parts if part)


def detailed(active, environments):
    timings, targets, layouts, dimers = [], [], [], []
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
    return "\n".join(lines).rstrip()


def site_text(summary, changes):
    # GitHub Pages renders this document as Markdown. Only tables scroll.
    def site_link(match):
        url = match[1]
        if url.startswith("docs/data/"):
            # A relative link can be rewritten with the build service's
            # internal base URL instead of the public project URL.
            url = PAGES + url[5:]
        elif not url.startswith("https://"):
            url = BLOB + url
        return "](" + url + ")"

    bullets = [line for line in changes.split("\n## ", 1)[0].splitlines() if line.startswith("- ")]
    require(bullets, "Missing upstream changes")
    body = ("## Benchmark results\n\n"
            "Unofficial C fork of [mVMC](https://github.com/issp-center-dev/mVMC). "
            "[Repository](https://github.com/cohsh/mVMC) · [Full results](BENCHMARKS.md) · "
            "[Reproduction](benchmarks/README.md)\n\n" + summary +
            "\n\n## Key changes from upstream\n\n" + "\n".join(bullets) +
            "\n\n[All highlights and supporting measurements](HIGHLIGHTS.md)\n")
    return """---
layout: null
title: mVMC benchmark results
---
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>mVMC benchmark results</title>
<style>
body { max-width: 82rem; margin: 1rem auto; padding: 0 1rem; background: white; color: black; font: 16px/1.5 system-ui, sans-serif }
@media (max-width: 26rem) { body { padding: 0 .5rem } }
h2 { font-size: 1.2rem; margin: 1em 0 .4em }
h3 { font-size: 1.05rem; margin: 1em 0 .3em }
p { margin: .45em 0 }
.timing { overflow-x: auto; margin: .5em 0 }
.timing svg { display: block; font: 14px system-ui, sans-serif; font-variant-numeric: tabular-nums }
table { display: block; overflow-x: auto; border-collapse: collapse; font-variant-numeric: tabular-nums }
td, th { border: 1px solid #aaa; padding: .3em; white-space: nowrap }
td:first-child { white-space: normal; min-width: 11rem }
</style>

""" + re.sub(r"\]\(([^)]+)\)", site_link, body)


def render(candidate_id, repo, extra_revisions=(), *, refresh=False):
    target = commit_id(candidate_id)
    require(output("git", "rev-parse", "--verify", "refs/heads/develop", cwd=repo) == target,
            "Refresh the develop revision before rendering the current comparison")
    policy = protocol()
    records, environments = load_history([target, *extra_revisions])
    if refresh:
        # A presentation refresh can only redisplay the published archive.
        # Keep its measured ID and never grant coverage to a newer revision.
        require(output("git", "rev-parse", f"{target}:docs/data", cwd=repo) ==
                output("git", "rev-parse", "HEAD:docs/data", cwd=ROOT) and
                not output("git", "status", "--porcelain", "--", "docs/data", cwd=ROOT),
                "Refresh requires the unchanged published archive")
        measured = next((d["candidate"]["revision"] for _, d in reversed(records)
                         if d["reference"] == "upstream"), None)
        require(measured, "No published upstream comparison")
        output("git", "merge-base", "--is-ancestor", measured, target, cwd=repo)
        changes = output("git", "diff", "--name-only", measured, target, cwd=repo)
        require(all(name.endswith(".md") or name.startswith(("docs/data/", "test/")) or
                    name in ("benchmarks/pages.py", "benchmarks/bench.py")
                    for name in changes.splitlines()), "A changed solver requires a new comparison")
        target = measured
    selected, coverage = select_results(records, target, policy)
    direct, rows, groups = [], [], defaultdict(list)
    for name, record in selected:
        env = environments[record["environment"]]
        model = device_title(record, env)
        text = caption([(name, record)], env)
        direct.append((model, text, record))
        cases = list(comparison_rows(record))
        rows.append((model, text, comparison_table([line for _, _, line, _ in cases])))
        groups[site_group(model, record)].append((name, record, cases))
    tables = [tables_by_device(rows)] if direct else []
    if any(record.get("candidate_options") for _, _, record in direct):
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
    details = detailed(direct, environments)
    report = ("# Latest Benchmark Results\n\n[Reproduction](benchmarks/README.md) · "
              "[Changes from upstream](HIGHLIGHTS.md) · [Measurement archive](docs/data/)\n\n"
              "## Fixed work against upstream mVMC 1.5.0\n\n" + summary + "\n\n" + details + "\n")
    entry = ROOT / "docs/index.md"
    require(set(entry.parent.glob("*")) <= {entry, HISTORY} and not entry.is_symlink(),
            "Unexpected Pages content")
    if groups:
        figures = []
        for (model, env_id, *_), group in groups.items():
            text = caption([(name, data) for name, data, _ in group], environments[env_id])
            body = site_comparison([(data["suite"], cases) for _, data, cases in group])
            figures.append((model, text, body))
        tables[0] = tables_by_device(figures)
    page = site_text("\n\n".join(tables), (ROOT / "HIGHLIGHTS.md").read_text())
    (ROOT / "BENCHMARKS.md").write_text(report)
    entry.parent.mkdir(exist_ok=True)
    entry.write_text(page)
    return dict(candidate=target, **coverage)

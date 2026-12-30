"""Expand a versioned suite and prepare one immutable Expert input per stream."""
import math
import re
import shutil

from provenance import ROOT, digest, protocol, public_suites, read, require, toolkit
from check_input import check
from regression import (copy_defs, modpara_values, read_definition_count, sha256_file, sha256_text,
                        update_modpara, write_initial_parameter)


def recipe(version, suite):
    if suite != "mixing":
        require(suite in public_suites(version), f"Unsupported {suite} suite for {version}")
    if suite == "spin-correlations":
        import spin_correlations
        return spin_correlations.recipe(recipe(version, "standard"), recipe(version, "smoke"))
    if suite == "mixing":
        require(version == "v2", "The mixing diagnostic requires the v2 fixed state")
        plan = recipe(version, "large")
        case, = [c for c in plan["cases"] if c["name"] == "hubbard-8x8-fixed"]
        case["fields"].update(NDataQtySmp=128, NVMCSample=8)
        case.update(replicas=True, seeds=plan["policy"]["seeds"],
                    targets=dict(energy=0.8, green=0.015, density=0.015))
        plan.update(suite=suite, cases=[case], sampler="MVMC_CHARGE_INVERSION")
        return plan
    directory = ROOT / "benchmarks" / ("v2" if suite == "models" else "v1")
    policy = protocol(version)
    description = read(directory / (suite + ".json"))
    require(len(set(policy["seeds"])) == len(policy["seeds"]) >= policy["minimum_replicas"],
            "Replica seeds must be distinct and sufficient")
    require(policy["warmups"] > 0 and policy["repeats"] >= 4 and not policy["repeats"] % 2,
            "Need a warmup and balanced pairs of measured rounds")
    patterns, cases = {}, []
    for entry in description["cases"]:
        parent = patterns[entry["inherit"]] if "inherit" in entry else description.get("defaults", {})
        case = dict(parent, **entry)
        for key in ("fields", "expect", "standard"):
            if key == "standard" and key not in case:
                continue
            case[key] = dict(parent.get(key, {}), **entry.get(key, {}))
        name = case["name"]
        require(name not in patterns and re.fullmatch("[a-z0-9-]+", name), "Invalid case name")
        # Full site-by-site pair matrices use the same seed across solvers,
        # measured streams and scaling layouts.
        if "orbital_seed" in policy and "standard" in case:
            case["orbital_seed"] = policy["orbital_seed"]
        patterns[name] = case
        for ranks, threads in description.get("layouts", [[1, 1]]):
            require(ranks > 0 and threads > 0, "Invalid rank or thread count")
            label = f"{name}-r{ranks}-t{threads}" if "layouts" in description else name
            fields = dict(policy["expert"], **case["fields"])
            fields.update(NSplitSize=ranks, NVMCCalMode=int(case["stage"] == "measurement"))
            require(not fields["NSRCG"] or ranks == 1, "SR-CG requires NSplitSize=1")
            seeds = policy["seeds"] if case.get("replicas") else [policy["single_seed"]]
            cases.append(dict(case, name=label, workload=name, ranks=ranks,
                              threads=threads, fields=fields, seeds=seeds))
    require(cases and len({c["name"] for c in cases}) == len(cases), "Ambiguous suite")
    return dict(suite=suite, policy=policy, cases=cases)


def standard_input(case):
    """Edit existing keys explicitly. Only named numeric additions are allowed."""
    lines = (ROOT / case["input"]).read_text().splitlines(keepends=True)
    edits = dict(case.get("standard", {}))
    additions = case.get("add", {})
    seen = set()
    for i, line in enumerate(lines):
        name, separator, _ = line.partition("=")
        name = name.strip()
        if not separator or name.startswith(("//", "#")):
            continue
        key = name.casefold()
        require(key not in seen, f"Duplicate Standard key {name}")
        seen.add(key)
        if name in edits:
            value = edits.pop(name)
            lines[i] = "" if value is None else f"{name} = {value}\n"
    require(not edits, f"Unmatched Standard settings {sorted(edits)}")
    for name, value in additions.items():
        require(name in {"V", "J", "J'", "Jx", "Jy", "Jz", "phase0", "ComplexType", "Gamma"}
                and name.casefold() not in seen and type(value) in (int, float) and math.isfinite(value),
                f"Invalid Standard addition {name}")
        if lines and not lines[-1].endswith("\n"):
            lines.append("\n")
        lines.append(f"{name} = {value}\n")
    return "".join(lines)


def check_interactions(directory, counts):
    """Check the active Expert tables, including spin and bond multiplicities."""
    entries = modpara_values(directory / "namelist.def")
    for key, expected in counts.items():
        require(key in entries, f"Missing Hamiltonian term {key}")
        keyword = "NTransfer" if key == "Trans" else "N" + key
        count = read_definition_count(directory / entries[key], keyword)
        require(count == expected, f"Unexpected {key} count {count}, expected {expected}")


def generator_id(text):
    identity = sha256_text(text)
    return "generate-" + identity[:12], identity


def input_files(directory):
    paths = list(directory.glob("*.def"))
    geometry = directory / "geometry.dat"
    if geometry.is_file():
        paths.append(geometry)
    require((directory / "namelist.def").is_file(), "Missing Expert namelist")
    return {path.name: sha256_file(path) for path in paths}


def copy_input(template, work):
    work.mkdir()
    copy_defs(template, work)
    if (template / "geometry.dat").is_file():
        shutil.copyfile(template / "geometry.dat", work / "geometry.dat")


def green_requests(case):
    """Return the ordered Expert labels used for both input and output checks."""
    requests = {key: [case[key]] for key in ("green", "density") if key in case}
    if case.get("all_one_body"):
        sites = range(case["expect"]["Nsite"])
        requests["green"] = [[i, spin, j, spin] for i in sites for spin in (0, 1) for j in sites]
    return requests


def select_operators(case, directory):
    from runtest_greenr2k import read_index_file, write_index_file
    requests = green_requests(case)
    for field, name in (("green", "greenone.def"), ("density", "greentwo.def")):
        path = directory / name
        header, rows = read_index_file(path)
        require(case[field] in rows, f"Missing {field} operator")
        write_index_file(path, header, requests[field], header[1].split()[0])


def prepare(case, seed, directory, template, checker):
    initial = directory / "initial.def"
    fields = dict(case["fields"], RndSeed=seed)
    fixtures = ROOT / "test/python"
    if "dimer" in case:
        from runtest_projected_dimer import dimer, projected_pairs
        phase = 1j if case["expect"]["complex_arithmetic"] else 1
        pair = projected_pairs()[case["dimer"]] * phase
        dimer.prepare(directory, fields["NVMCSample"], seed, pair_matrix=pair,
                      n_mp_trans=2, optimize=[0, 0, 0, 1])
    elif "backflow" in case:
        from runtest_bf_drift_log import prepare as backflow
        require(not directory.exists(), "BackFlow work directory exists")
        path = backflow(fixtures, case["backflow"], directory, {}, nonidentity=True)
        (directory / path).rename(initial)
    elif "expert" in case:
        fixture = fixtures / "data" / case["expert"]
        copy_input(fixture, directory)
        shutil.copyfile(fixture / "zqp_opt.dat", initial)
    else:
        copy_input(template, directory)
        if "interactions" in case:
            check_interactions(directory, case["interactions"])
        if case.get("training"):
            from hubbard_sr import initialize
            initialize(directory, case)
        else:
            write_initial_parameter(initial, directory, orbital_seed=case.get("orbital_seed"),
                                    complex_pairs=case.get("complex_pairs", False))
    if case.get("all_spin"):
        from spin_correlations import write_operators
        write_operators(directory)
    elif case.get("selected_green"):
        select_operators(case, directory)
    params = directory / "modpara.def"
    update_modpara(params, fields)
    values = modpara_values(params)
    require(all(float(values[k]) == v for k, v in fields.items()), "Expert override mismatch")
    if case.get("kpath"):
        with (directory / "geometry.dat").open("a") as f:
            f.write(case["kpath"])
    # Both sides use the same reader, including comparisons to older solvers.
    report = check(checker, directory, expert=directory / "namelist.def", initial=initial)
    require(report["status"] == "passed", "Input rejected: " + " ".join(report["diagnostics"]))
    settings = report["settings"]
    if "backflow" in case:
        require(settings["NProjBF"] > 0, "Expected active BackFlow parameters")
    expected = dict(case["expect"], **fields)
    # The Expert reader expands the NSRCG=2 shorthand before --check.
    if fields["NSRCG"] == 2:
        expected.update(NSRCG=1, useDiagScale=1)
    for key, value in expected.items():
        if key in case["expect"] or key in settings or key in ("NSRCG", "useDiagScale"):
            require(settings.get(key) == value,
                    f"Unexpected {key}: {settings.get(key)}, expected {value}")
    require(settings["NSplitSize"] == case["ranks"], "Expected one Markov chain")
    files = input_files(directory)
    return dict(seed=seed, settings=settings, files=files, input_id=digest(files),
                initial=files["initial.def"], parameters=values)


def opportunities(plan):
    """List planned work once for execution and replay, including warmups."""
    policy = plan["policy"]
    shared, _ = toolkit()
    for round_id, order in shared.schedule(policy["repeats"], policy["warmups"], "baseline"):
        arms = tuple("base" if side == "baseline" else side for side in order)
        yield round_id, ("candidate",) if "reused" in plan else arms

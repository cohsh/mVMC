"""Compare fixed GPU measurement budgets with untimed diagnostic replays."""
from datetime import datetime, timezone
import os
from pathlib import Path
from shutil import copytree
from tempfile import TemporaryDirectory
from time import perf_counter

from campaign import (engine_files, environment, finish, match_conditions, require_solver_unset,
                      solver_command, timed)
import numpy as np

from control_variates import QUANTITIES, adjust_means, adjust_observables, cross_fit, fit_dof
from diagnose import (SIGNIFICANCE, chain_ensemble, combined, replica_statistics, walker_means,
                      walker_quantities, walker_shift_check)
from ensemble import RHAT_LIMIT, calibrated_tests, reversal_test, split_rhat, structural_reasons
from environment import hardware, placement
from metadata_schema import load_unique
from provenance import describe_build, digest, encoded, protocol, require
from regression import chain_reports, read_timers, update_modpara
from report import positive, precision_cost
from results import ARMS, budget, dispersion, recorded_pairs, recorded_plan
from run_checkpoint import (Journal, analysis_tools, checked_cost, checkpoint, exclusive,
                            tree_digest)
from square_observables import prepare_square, read_square
from workloads import copy_input, input_files, opportunities


def add_parser(actions):
    p = actions.add_parser("chain-precision", help="Compare fixed-state GPU samplers at preset budgets")
    p.add_argument("template", type=Path, help="Frozen Expert directory with initial.def and geometry.dat")
    p.add_argument("--control-build", type=Path, required=True)
    p.add_argument("--control-pin", type=Path)
    for key in ("size", "seed", "chains", "threads", "local-parts", "warmup"):
        p.add_argument("--" + key, type=int, required=True)
    p.add_argument("--control-chains", type=int, metavar="COUNT",
                   help="Walkers of the control when its layout differs from --chains")
    p.add_argument("--visits", type=int, nargs=2, required=True, metavar=("CONTROL", "MIXED"))
    p.add_argument("--targets", type=float, required=True, nargs=3, metavar=("ENERGY", "DOUBLE", "SPIN"))
    p.add_argument("--controls", action="store_true",
                   help="Adjust each mixed-arm walker with control variates fitted on the other walkers")
    p.add_argument("--validation-panel", type=int, nargs=2, metavar=("BLOCKS", "EXTRA"),
                   help="Untimed diagnostic with independent seed blocks and a later observation window")
    p.add_argument("--control-panel", type=Path, metavar="DIR",
                   help="Link the control blocks of a completed panel after repeating the first one")
    p.add_argument("--repeats", type=int, default=6)
    p.add_argument("--resume", action="store_true")
    return p


def walker_counts(chains, control=None):
    """Walkers of each arm. The control follows the mixed arm unless it has its own count."""
    return dict(base=chains if control is None else control, candidate=chains)


def assess(stats, targets, elapsed):
    """Require each available error estimate to meet its own physical target.

    A reason that holds without a calibrated test leaves the error
    unresolved. The comparison judges the calibrated tests together.
    """
    reasons = []
    costs = {}
    for key in QUANTITIES:
        v = stats["observables"][key]
        goal = positive(targets[key], "target SE")
        errors = (None if v["structural"] else v["between_chain_se"], v["within_chain_se"])
        se = None if None in errors else max(errors)
        if se is None or se > goal:
            reasons.append(f"Unresolved or excessive uncertainty in {key}")
        costs[key] = dict(target=goal, se=se, **precision_cost(elapsed, se, goal))
    return dict(status="inconclusive" if reasons else "reached", reasons=reasons,
                quantities=costs, measured_seconds=None if reasons else elapsed)


def _control_record(path, history, sites, replay):
    # The journal binds the saved slopes and their cost to the trial tree. A
    # second solve could round differently even for identical walker sums.
    if not replay:
        start = perf_counter()
        seeds = history["seeds"]
        means = walker_means(history, sites)
        fit = cross_fit(means, seeds)
        estimate = {}
        for key, values in adjust_means(means, seeds, fit).items():
            stats = replica_statistics(values.tolist(), seeds)
            estimate[key] = dict(mean=stats["mean"], se=stats["se"])
        checkpoint(path, dict(fit=fit, estimate=estimate, seconds=perf_counter() - start))
    saved = load_unique(path)
    require(saved["fit"]["seeds"] == history["seeds"], "Changed walkers")
    return dict(fit=saved["fit"], adjusted=saved["estimate"],
                fit_seconds=positive(saved["seconds"], "control fit"))


def _trial(args, template, build, arm, work, policy, replay, traced, *, traces=None):
    local = args.local_parts if arm == "candidate" else None
    controls = local is not None and args.controls
    count = walker_counts(args.chains, args.control_chains)[arm]
    env = dict(environment(policy, args.threads), MVMC_CHAINS=str(count), MVMC_CHAIN_BACKEND="cuda")
    if local is not None:
        env["MVMC_CHAIN_LOCAL"] = str(local)
    if traced or controls:
        env["MVMC_CHAIN_SQUARE"] = str(args.size)
    if controls:
        env["MVMC_CHAIN_CONTROL"] = "1"
    if traced:
        env["MVMC_CHAIN_TRACE"] = "1"
    if not replay:
        copy_input(template, work)
    require(input_files(work) == input_files(template), "Different fixed-state inputs")
    cost = checked_cost(load_unique(work / "cost.json")) if replay else timed(work, solver_command(build), env)
    layout = placement(dict(ranks=1, threads=args.threads), [(work / "run.log").read_text()],
                       policy, dict(complex_arithmetic=False), [])
    require(layout["threads_observed"] == layout["cores_used"] == args.threads,
            "Could not verify OpenMP placement")
    history = chain_reports(work, count, trace=traced, counters_only=not traced,
                            local_parts=local, square=args.size if traced or controls else None,
                            control=controls)
    step, = history["steps"]
    require(step["backend"] == "cuda", "GPU batch did not complete")
    result = dict(cost=cost, placement=dict(layout, gpu_assignment=[0], gpu_count=1), counters=step)
    if controls and not traced:
        # A timed run yields its own estimate from the walker sums alone.
        result.update(_control_record(work / "fit.json", history, args.size**2, replay))
    result["means"] = read_square(work, args.size)
    if traces is not None:
        traces.update(history)
    return result


def _inputs(directory, args, samples, seed):
    copy_input(args.template, directory)
    require((directory / "initial.def").is_file(), "Missing frozen variational parameters")
    update_modpara(directory / "modpara.def",
                   dict(NDataIdxStart=1, NDataQtySmp=1, NVMCWarmUp=args.warmup, RndSeed=seed,
                        NVMCSample=samples), require_existing=True)
    prepare_square(directory, args.size)
    return input_files(directory)


def panel_settings(args):
    """Reserve one interval of seeds for each block of paired walkers."""
    if args.validation_panel is None:
        return None
    count, extra = args.validation_panel
    require(args.controls and count >= 2 and extra > 0 and min(args.visits) >= 16,
            "Validation needs controls, at least two blocks and a positive warmup extension")
    # Both arms start each block at the same seed. Step by the larger count.
    width = max(walker_counts(args.chains, args.control_chains).values())
    require(args.seed + count*width <= 2**31, "Seed range exhausted")
    return dict(blocks=count, extra=extra, stride=width)


def panel_windows(extra):
    require(type(extra) is int and extra > 0, "Expected a positive warmup extension")
    return (("main", slice(None, -extra)), ("late", slice(extra, None)))


def panel_values(history, sites, means, extra, controls):
    """Cut both equal windows of one arm and adjust each one on its own.

    Verify the ordinary density contractions first. Every window is an
    estimate of its own, so fit its slopes on that window's walker means.
    """
    raw = walker_quantities(history, sites)
    check_trace({q: float(v.mean()) for q, v in raw.items()}, means)
    windows = panel_windows(extra)
    cut = {key: {q: v[:, window] for q, v in raw.items()} for key, window in windows}
    if not controls:
        return dict(base=cut)
    seeds = history["seeds"]
    adjusted = {}
    for key, window in windows:
        series = {c: np.asarray(v, dtype=float)[:, window] for c, v in history["controls"].items()}
        fit = cross_fit({k: v.mean(axis=1) for k, v in {**cut[key], **series}.items()}, seeds)
        adjusted[key] = adjust_observables(cut[key], series, seeds, fit)
    return dict(raw=cut, candidate=adjusted)


def _window_means(windows):
    """Keep the whole trajectory. Each estimate uses the same visit count."""
    return ({key: {k: v.mean(axis=1).tolist() for k, v in values.items()}
             for key, values in windows.items()},
            {key: {k: split_rhat(v) for k, v in values.items()} for key, values in windows.items()})


def _control_conditions(plan):
    """Everything that fixes the control walkers of a panel, whatever the candidate."""
    case, = plan["cases"]
    return dict(build=plan["builds"]["base"], policy=plan["policy"], files=case["files"]["base"],
                walkers=walker_counts(case["chains"], case.get("control_chains"))["base"],
                visits=case["visits"]["base"], panel={k: case["panel"][k] for k in ("extra", "stride")},
                **{k: case[k] for k in ("size", "seed", "threads", "warmup")})


def stored_control(directory, plan):
    """Open a completed panel whose control this panel would only repeat."""
    root = directory.resolve()
    prior = recorded_plan(root)
    require(prior["suite"] == plan["suite"] == "chain-panel" and
            prior["cases"][0]["panel"]["blocks"] >= plan["cases"][0]["panel"]["blocks"] and
            encoded(_control_conditions(prior)) == encoded(_control_conditions(plan)),
            "Stored panel has another control, input, layout or seeds")
    return dict(root=root, plan=prior, trials=list(recorded_pairs(root)))


def validate_panel(args, plan, builds, templates, out, journal, stored=None):
    """Estimate run-to-run scatter from fresh walkers, never from timing pairs.

    The control walkers do not depend on the candidate. With a stored panel
    the present device repeats the first control block. Its walker means and
    counters must agree with the record in every digit before the other
    control blocks are linked instead of repeated.
    """
    case, = plan["cases"]
    panel = case["panel"]
    records, screens = [], []
    layout = None
    for index in range(panel["blocks"]):
        seed = args.seed + index*panel["stride"]
        block = dict(seed=seed)
        paths = [out / f"block-{index}-{k}" for k in ARMS]
        trial = dict(round=index, order=ARMS, seed=seed)
        replay = journal.begin(trial, paths)
        screen = {}
        for key, path in zip(ARMS, paths):
            template = templates[key]
            update_modpara(template / "modpara.def", dict(RndSeed=seed), require_existing=True)
            history = {}
            linked = stored is not None and key == "base" and index > 0
            if linked and not replay:
                source = stored["root"] / path.name
                require(tree_digest(source) == stored["trials"][index]["artifacts"][key],
                        "Changed stored control")
                copytree(source, path, copy_function=os.link)
            trial[key] = _trial(args, template, builds[key], key, path, plan["policy"],
                                replay or linked, True, traces=history)
            if layout is None:
                layout = trial[key]["placement"]
            require(layout == trial[key]["placement"] and history["seeds"][0] == seed,
                    "Unmatched validation block")
            values = panel_values(history, args.size**2, trial[key]["means"], panel["extra"],
                                  key == "candidate")
            for name, windows in values.items():
                block[name], screen[name] = _window_means(windows)
            del history, values
        trial.update(windows=block, split_rhat=screen)
        if stored is not None:
            old = stored["trials"][index]
            require(encoded([trial["base"]["counters"], trial["base"]["means"], block["base"]]) ==
                    encoded([old["base"]["counters"], old["base"]["means"], old["windows"]["base"]]),
                    "Control differs from the stored panel")
        journal.commit(trial, paths)
        records.append(block)
        screens.append(screen)
    return panel_report(records, screens, case["targets"])


def panel_report(records, screens, targets):
    from panel_statistics import assess_panel, split_warnings
    require(len(records) == len(screens), "Missing validation screens")
    assessment = assess_panel(records, targets)
    warnings = split_warnings(screens, RHAT_LIMIT)
    reasons = list(assessment["reasons"])
    if warnings:
        reasons.append("Unresolved or excessive split R-hat in validation windows")
    return dict(status="inconclusive" if reasons else "consistent", reasons=reasons,
                assessment=assessment, split_rhat=screens, split_warnings=warnings)


def check_trace(values, means):
    """Compare all raw walker means with the independent density contraction."""
    tolerance = protocol("v2")["absolute_tolerance"]
    for key, value in means.items():
        require(abs(values[key] - value) <= tolerance,
                "Ordered observations disagree with ordinary density or energy output")


def _observer(build):
    tools = analysis_tools(build)
    require("mvmc_series" in tools, "Build the candidate mvmc_series before starting a timing study")
    return dict(mvmc_series=tools["mvmc_series"])


def run(args):
    require_solver_unset()
    counts = walker_counts(args.chains, args.control_chains)
    require(min(args.warmup, args.threads, args.seed, *args.visits) > 0 and
            min(counts.values()) >= 4 and 0 <= args.local_parts < 16 and args.repeats >= 2,
            "Invalid chain parameters or insufficient replicas")
    require(os.environ.get("CUDA_VISIBLE_DEVICES") == "0", "Select device zero for both arms")
    if args.controls:
        fit_dof(args.chains)
    panel = panel_settings(args)
    require(args.control_panel is None or panel is not None, "Only a validation panel reuses a control")
    targets = dict(zip(QUANTITIES, args.targets))
    for value in targets.values():
        positive(value, "target SE")
    builds = dict(base=args.control_build.resolve(), candidate=args.build.resolve())
    pins = dict(base=args.control_pin, candidate=args.pin)
    system, environments = hardware(), {}

    def identify():
        return {k: describe_build(b, environments, system, pins[k], cuda=True) for k, b in builds.items()}

    desc = identify()
    observer = {} if panel else _observer(builds["candidate"])
    policy = dict(blas_threads=1, warmups=1, repeats=args.repeats)
    out = args.out.resolve()
    if not args.resume:
        out.mkdir(mode=0o700, parents=True)
    with exclusive(out, args.resume), TemporaryDirectory(dir=out.parent) as tmp:
        match_conditions(desc, environments, out, args.resume)
        templates = {k: Path(tmp) / k for k in ARMS}
        extra = panel["extra"] if panel else 0
        files = {k: _inputs(templates[k], args, counts[k] * (n + extra), args.seed)
                 for k, n in zip(ARMS, args.visits)}
        case = dict(size=args.size, seed=args.seed, chains=args.chains, threads=args.threads,
                    warmup=args.warmup, visits=dict(zip(ARMS, args.visits)), local_parts=args.local_parts,
                    targets=targets, files=files)
        if counts["base"] != counts["candidate"]:
            case["control_chains"] = counts["base"]
        if args.controls:
            case["controls"] = "leave-one-walker-out"
        if panel:
            case["panel"] = panel
            policy.update(warmups=0, repeats=0)
        plan = dict(suite="chain-panel" if panel else "chain-precision",
                    cases=[case], policy=policy, builds=desc,
                    observer=observer,
                    environments=environments, engine=engine_files(), recipe_id=digest(case),
                    started=datetime.now(timezone.utc).isoformat())
        stored = stored_control(args.control_panel, plan) if args.control_panel else None
        if stored:
            plan["reused"] = dict(plan=digest(stored["plan"]), finished=stored["plan"]["finished"])
        verify = args.resume and (out / "completed.json").exists()
        journal = Journal(out, plan, args.resume, verify_only=verify)
        if panel:
            result = validate_panel(args, plan, builds, templates, out, journal, stored)
        else:
            scored = measure_budgets(args, plan, builds, templates, out, journal)
        journal.finish()
        require(system == hardware() and desc == identify(), "Changed build or measurement environment")
        if not verify:
            finish(out, plan)
        if not panel:
            require(observer == _observer(builds["candidate"]), "Changed estimator during timing")
            result = summarize(args, builds["candidate"], out, targets, scored)
            require(observer == _observer(builds["candidate"]), "Changed estimator during analysis")
        path = out / ("panel.json" if panel else "precision.json")
        if path.exists():
            require(load_unique(path) == result, "Changed precision report")
        else:
            checkpoint(path, result)
        return result


def measure_budgets(args, plan, builds, templates, out, journal):
    policy = plan["policy"]
    scored, anchors = [], {}
    layout = None
    # An additional traced run of each build provides the independent
    # density contraction and the ordered diagnostics of its own walkers.
    schedule = [*opportunities(plan), ("trace", ARMS)]
    for turn, order in schedule:
        traced = turn == "trace"
        paths = [out / f"{turn}-{k}" for k in order]
        pair = dict(round=turn, order=order)
        replay = journal.begin(pair, paths)
        for k, path in zip(order, paths):
            v = _trial(args, templates[k], builds[k], k, path, policy, replay, traced)
            if layout is None:
                layout = v["placement"]
            history = (v["counters"]["accepted"], v["counters"]["refreshes"], v["means"],
                       v["counters"].get("control_means"), v["counters"].get("walkers"))
            require(layout == v["placement"] and anchors.setdefault(k, history) == history,
                    "Changed placement, counters or numerical results on replay")
            pair[k] = v
        journal.commit(pair, paths)
        if not traced and turn >= 0:
            # Timers are diagnostic. Read them from the checked artifacts
            # outside the timed interval and keep them out of the journal.
            for k, path in zip(order, paths):
                timer = path / "output/zvo_CalcTimer.dat"
                pair[k]["timers"] = {str(i): t for i, t in read_timers(timer).items()} if timer.exists() else {}
            scored.append(pair)
    return scored


def summarize(args, build, out, targets, pairs):
    require(len(pairs) == args.repeats, "Unexpected number of measured pairs")
    counts = walker_counts(args.chains, args.control_chains)
    summaries, diagnostics = {}, {}
    # Reasons that hold on their own, then every calibrated test of the
    # comparison. The tests are judged together at the end.
    structural, tests = [], {}

    def include(label, check):
        structural.extend(check["structural"])
        tests.update({f"{label}.{q}": p for q, p in check["tests"].items()})

    for k in ARMS:
        controls = k == "candidate" and args.controls
        first = pairs[0][k]
        # Every estimate pays for its own fit.
        fits = [p[k]["fit_seconds"] if controls else 0 for p in pairs]
        wall = dispersion([p[k]["cost"]["wall_seconds"] + fit for p, fit in zip(pairs, fits)])
        memory = dispersion([p[k]["cost"]["max_rss_bytes"] for p in pairs])
        if controls:
            require(all(p[k]["fit"] == first["fit"] and p[k]["adjusted"] == first["adjusted"]
                        for p in pairs), "Changed control fit between repeated measurements")
        work = out / f"trace-{k}"
        stats = chain_ensemble(work, counts[k], build / "tool/mvmc_series", square=args.size,
                               local_parts=args.local_parts if k == "candidate" else None,
                               fit=first["fit"] if controls else None)
        check_trace({q: stats["observables"][q]["mean"] for q in QUANTITIES}, first["means"])
        diagnostics[k] = stats
        # A single bin at constant spacing is time symmetric.
        reversal = reversal_test(stats)
        tests[f"{k}.reversal"] = reversal["p"]
        measured = stats
        if controls:
            require(stats["control_means"] == first["counters"]["control_means"],
                    "Changed control means between timing and replay")
            measured = stats["adjusted"]
            structural.extend(structural_reasons(stats["observables"], "Unadjusted "))
            tests.update(calibrated_tests(stats["observables"], "unadjusted."))
            include("correction", stats["correction_check"])
            shift = walker_shift_check(diagnostics["base"], measured, "adjusted paired shift")
            include("adjusted paired shift", shift)
            corrected = {q: first["adjusted"][q]["mean"] for q in QUANTITIES}
            require(all(abs(measured["observables"][q]["mean"] - corrected[q]) <=
                        protocol("v2")["absolute_tolerance"] for q in QUANTITIES),
                    "Adjusted traces differ from the corrected production output")
        structural.extend(structural_reasons(measured["observables"], f"{k} "))
        tests.update(calibrated_tests(measured["observables"], f"{k}."))
        assessment = assess(measured, targets, wall["median"])
        summaries[k] = dict(time=wall, rss=memory, means=first["means"],
                            precision=assessment, reversal=reversal)
        if "timers" in first:
            summaries[k]["timers"] = [p[k]["timers"] for p in pairs]
        if controls:
            summaries[k].update(fit_seconds=dispersion(fits),
                                production_time=dispersion([p[k]["cost"]["wall_seconds"] for p in pairs]),
                                adjusted_means=corrected,
                                adjusted_se={q: first["adjusted"][q]["se"] for q in QUANTITIES},
                                paired_check=shift)
        structural.extend(f"{k} {r}" for r in assessment["reasons"])
    shifts = walker_shift_check(diagnostics["base"], diagnostics["candidate"], "paired shift")
    include("paired shift", shifts)
    reasons, significance = combined(structural, tests)
    times = [summaries[k]["time"] for k in ARMS]
    ratio = times[0]["median"] / times[1]["median"]
    return dict(status="inconclusive" if reasons else "reached", reasons=reasons,
                significance=significance,
                # Tests beyond three sigma on their own. They decide only together.
                local_warnings=[key for key, p in tests.items()
                                if p is not None and p < SIGNIFICANCE],
                arms=summaries, diagnostics=diagnostics, paired_check=shifts,
                fixed_visits=not args.controls and args.visits[0] == args.visits[1],
                raw_elapsed_ratio=ratio, qualified_budget_ratio=None if reasons else ratio,
                paired_timing=None if reasons else budget(*(t["values"] for t in times), .5, paired=True))

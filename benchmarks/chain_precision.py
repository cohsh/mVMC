"""Compare fixed GPU measurement budgets with untimed diagnostic replays."""
from datetime import datetime, timezone
import os
from pathlib import Path
from tempfile import TemporaryDirectory
from time import perf_counter

from campaign import (engine_files, environment, finish, match_conditions, require_solver_unset,
                      solver_command, timed)
from control_variates import QUANTITIES, adjust_means, adjust_observables, pilot_dof
from diagnose import chain_ensemble, fit_walker_controls, paired_walker_check, walker_quantities
from ensemble import RHAT_LIMIT, reversal_test, split_rhat
from environment import hardware, placement
from metadata_schema import load_unique
from provenance import describe_build, digest, protocol, require
from regression import chain_reports, update_modpara
from report import positive, precision_cost
from results import ARMS, budget, dispersion
from run_checkpoint import Journal, analysis_tools, checked_cost, checkpoint, exclusive
from square_observables import prepare_square, read_square
from workloads import copy_input, input_files, opportunities


def add_parser(actions):
    p = actions.add_parser("chain-precision", help="Compare fixed-state GPU samplers at preset budgets")
    p.add_argument("template", type=Path, help="Frozen Expert directory with initial.def and geometry.dat")
    p.add_argument("--control-build", type=Path, required=True)
    p.add_argument("--control-pin", type=Path)
    for key in ("size", "seed", "chains", "threads", "local-parts", "warmup"):
        p.add_argument("--" + key, type=int, required=True)
    p.add_argument("--visits", type=int, nargs=2, required=True, metavar=("CONTROL", "MIXED"))
    p.add_argument("--targets", type=float, required=True, nargs=3, metavar=("ENERGY", "DOUBLE", "SPIN"))
    p.add_argument("--control-pilot", type=int, nargs=2, metavar=("SEED", "VISITS"),
                   help="Fit independent mixed-arm control variates and charge the pilot once per estimate")
    p.add_argument("--validation-panel", type=int, nargs=2, metavar=("BLOCKS", "EXTRA"),
                   help="Untimed diagnostic with independent seed blocks and a later observation window")
    p.add_argument("--repeats", type=int, default=6)
    p.add_argument("--resume", action="store_true")
    return p


def assess(stats, targets, elapsed):
    """Require each available error estimate to meet its own physical target."""
    reasons = list(stats["reasons"])
    costs = {}
    for key in QUANTITIES:
        v = stats["observables"][key]
        goal = positive(targets[key], "target SE")
        errors = (v["se"], v["within_chain_se"])
        se = None if None in errors else max(errors)
        if se is None or se > goal:
            reasons.append(f"Unresolved or excessive uncertainty in {key}")
        costs[key] = dict(target=goal, se=se, **precision_cost(elapsed, se, goal))
    return dict(status="inconclusive" if reasons else "reached", reasons=reasons,
                quantities=costs, measured_seconds=None if reasons else elapsed)


def _pilot_record(path, history, sites, start, replay):
    # The journal binds the saved fit and cost to the pilot tree. A
    # second solve could round differently even for identical traces.
    if not replay:
        fit = fit_walker_controls(history, sites)
        checkpoint(path, dict(fit=fit, seconds=perf_counter() - start))
    saved = load_unique(path)
    fit = saved["fit"]
    require(fit["pilot_seeds"] == history["seeds"] and
            fit["visits_per_chain"] == len(history["energy"][0]), "Changed pilot walkers")
    return dict(fit=fit, fit_seconds=positive(saved["seconds"], "pilot processing"))


def _trial(args, template, build, arm, work, policy, replay, traced, *, pilot=False, traces=None):
    local = args.local_parts if arm == "candidate" else None
    controls = local is not None and args.control_pilot is not None
    env = dict(environment(policy, args.threads), MVMC_CHAINS=str(args.chains), MVMC_CHAIN_BACKEND="cuda")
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
    start = perf_counter()
    history = chain_reports(work, args.chains, trace=traced, counters_only=not traced,
                            local_parts=local, square=args.size if traced or controls else None,
                            control=controls)
    step, = history["steps"]
    require(step["backend"] == "cuda", "GPU batch did not complete")
    result = dict(cost=cost, placement=dict(layout, gpu_assignment=[0], gpu_count=1), counters=step)
    if pilot:
        result.update(_pilot_record(work / "fit.json", history, args.size**2, start, replay))
    result["means"] = read_square(work, args.size)
    if traces is not None:
        traces.update(history)
    return result


def _inputs(directory, args, visits, seed):
    copy_input(args.template, directory)
    require((directory / "initial.def").is_file(), "Missing frozen variational parameters")
    update_modpara(directory / "modpara.def",
                   dict(NDataIdxStart=1, NDataQtySmp=1, NVMCWarmUp=args.warmup, RndSeed=seed,
                        NVMCSample=args.chains * visits), require_existing=True)
    prepare_square(directory, args.size)
    return input_files(directory)


def pilot_settings(args):
    if args.control_pilot is None:
        return None
    seed, visits = args.control_pilot
    require(seed > 0 and abs(seed - args.seed) >= args.chains and
            max(seed, args.seed) + args.chains <= 2**31,
            "Use disjoint representable pilot and production seeds")
    pilot_dof(args.chains, visits)
    return dict(seed=seed, visits=visits)


def panel_settings(args, pilot):
    """Reserve nonoverlapping intervals for pilot and paired production seeds."""
    if args.validation_panel is None:
        return None
    count, extra = args.validation_panel
    require(pilot and count >= 2 and extra > 0 and min(args.visits) >= 16,
            "Validation needs a pilot, at least two blocks and a positive warmup extension")
    stride = abs(pilot["seed"] - args.seed) + args.chains
    require(max(pilot["seed"], args.seed) + (count-1)*stride + args.chains <= 2**31,
            "Seed range exhausted")
    return dict(blocks=count, extra=extra, stride=stride)


def panel_windows(extra):
    require(type(extra) is int and extra > 0, "Expected a positive warmup extension")
    return (("main", slice(None, -extra)), ("late", slice(extra, None)))


def panel_values(history, sites, means, fit):
    """Verify the ordinary density contractions before applying corrections."""
    raw = walker_quantities(history, sites)
    check_trace({q: float(v.mean()) for q, v in raw.items()}, means)
    if fit is None:
        return dict(base=raw)
    return dict(raw=raw, candidate=adjust_observables(raw, history["controls"], history["seeds"], fit))


def _window_means(values, extra):
    """Keep the whole trajectory. Each estimate uses the same visit count."""
    result, split = {}, {}
    for key, window in panel_windows(extra):
        result[key] = {k: v[:, window].mean(axis=1).tolist() for k, v in values.items()}
        split[key] = {k: split_rhat(v[:, window]) for k, v in values.items()}
    return result, split


def validate_panel(args, plan, builds, templates, out, journal):
    """Estimate run-to-run scatter from fresh walkers, never from timing pairs."""
    case, = plan["cases"]
    panel = case["panel"]
    records, screens = [], []
    layout = None
    for index in range(panel["blocks"]):
        start = index*panel["stride"]
        seed = args.seed + start
        pilot_seed = case["control_pilot"]["seed"] + start
        block = dict(seed=seed, pilot_seed=pilot_seed)
        order = ("pilot", *ARMS)
        paths = [out / f"block-{index}-{k}" for k in order]
        trial = dict(round=index, order=order, seed=seed, pilot_seed=pilot_seed)
        replay = journal.begin(trial, paths)
        screen = {}
        for key, path in zip(order, paths):
            pilot = key == "pilot"
            arm = "candidate" if pilot else key
            template = templates[key]
            first = pilot_seed if pilot else seed
            update_modpara(template / "modpara.def", dict(RndSeed=first), require_existing=True)
            history = {}
            trial[key] = _trial(args, template, builds[arm], arm, path, plan["policy"],
                                replay, True, pilot=pilot, traces=history)
            if layout is None:
                layout = trial[key]["placement"]
            require(layout == trial[key]["placement"] and history["seeds"][0] == first,
                    "Unmatched validation block")
            fit = trial["pilot"]["fit"] if key == "candidate" else None
            values = panel_values(history, args.size**2, trial[key]["means"], fit)
            if not pilot:
                for name in values:
                    block[name], screen[name] = _window_means(values[name], panel["extra"])
            del history, values
        trial.update(windows=block, split_rhat=screen)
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
    require(min(args.chains, args.warmup, args.threads, args.seed, *args.visits) > 0 and
            args.chains >= 4 and 0 <= args.local_parts < 16 and args.repeats >= 2,
            "Invalid chain parameters or insufficient replicas")
    require(os.environ.get("CUDA_VISIBLE_DEVICES") == "0", "Select device zero for both arms")
    pilot = pilot_settings(args)
    panel = panel_settings(args, pilot)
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
        files = {k: _inputs(templates[k], args, n + extra, args.seed) for k, n in zip(ARMS, args.visits)}
        case = dict(size=args.size, seed=args.seed, chains=args.chains, threads=args.threads,
                    warmup=args.warmup, visits=dict(zip(ARMS, args.visits)), local_parts=args.local_parts,
                    targets=targets, files=files)
        if pilot:
            templates["pilot"] = Path(tmp) / "pilot"
            case["control_pilot"] = dict(pilot, files=_inputs(templates["pilot"], args, **pilot))
        if panel:
            case["panel"] = panel
            policy.update(warmups=0, repeats=0)
        plan = dict(suite="chain-panel" if panel else "chain-precision",
                    cases=[case], policy=policy, builds=desc,
                    observer=observer,
                    environments=environments, engine=engine_files(), recipe_id=digest(case),
                    started=datetime.now(timezone.utc).isoformat())
        verify = args.resume and (out / "completed.json").exists()
        journal = Journal(out, plan, args.resume, verify_only=verify)
        if panel:
            result = validate_panel(args, plan, builds, templates, out, journal)
        else:
            scored, training = measure_budgets(args, plan, builds, templates, out, journal)
        journal.finish()
        require(system == hardware() and desc == identify(), "Changed build or measurement environment")
        if not verify:
            finish(out, plan)
        if not panel:
            require(observer == _observer(builds["candidate"]), "Changed estimator during timing")
            result = summarize(args, builds["candidate"], out, targets, scored, training)
            require(observer == _observer(builds["candidate"]), "Changed estimator during analysis")
        path = out / ("panel.json" if panel else "precision.json")
        if path.exists():
            require(load_unique(path) == result, "Changed precision report")
        else:
            checkpoint(path, result)
        return result


def measure_budgets(args, plan, builds, templates, out, journal):
    policy = plan["policy"]
    pilot = args.control_pilot
    scored, anchors = [], {}
    layout = None
    # An additional current-binary replay provides the independent
    # density contraction and ordered diagnostics for both schedules.
    schedule = [*opportunities(plan), ("trace", ARMS)]
    training = None
    if pilot:
        schedule.insert(0, ("pilot", ("candidate",)))
    for turn, order in schedule:
        traced = turn in ("trace", "pilot")
        paths = [out / f"{turn}-{k}" for k in order]
        pair = dict(round=turn, order=order)
        replay = journal.begin(pair, paths)
        for k, path in zip(order, paths):
            build = builds["candidate" if traced else k]
            template = templates["pilot" if turn == "pilot" else k]
            v = _trial(args, template, build, k, path, policy, replay, traced, pilot=turn == "pilot")
            if layout is None:
                layout = v["placement"]
            if turn == "pilot":
                training = v
            history = (v["counters"]["accepted"], v["counters"]["refreshes"], v["means"],
                       v["counters"].get("control_means"))
            key = "pilot" if turn == "pilot" else k
            require(layout == v["placement"] and anchors.setdefault(key, history) == history,
                    "Changed placement, counters or numerical results on replay")
            pair[k] = v
        journal.commit(pair, paths)
        if not traced and turn >= 0:
            scored.append(pair)
    return scored, training


def reversal_warning(test):
    # The arms share seeds, so account for both without assuming independence.
    return test["p"] is not None and 2*test["p"] <= 0.0027


def summarize(args, build, out, targets, pairs, training=None):
    require(len(pairs) == args.repeats, "Unexpected number of measured pairs")
    summaries, diagnostics = {}, {}
    reasons = []
    for k in ARMS:
        pilot = training if k == "candidate" else None
        overhead = pilot["cost"]["wall_seconds"] + pilot["fit_seconds"] if pilot else 0
        pilot_rss = pilot["cost"]["max_rss_bytes"] if pilot else 0
        wall = dispersion([p[k]["cost"]["wall_seconds"] + overhead for p in pairs])
        memory = dispersion([max(p[k]["cost"]["max_rss_bytes"], pilot_rss) for p in pairs])
        work = out / f"trace-{k}"
        stats = chain_ensemble(work, args.chains, build / "tool/mvmc_series", square=args.size,
                               local_parts=args.local_parts if k == "candidate" else None,
                               fit=pilot["fit"] if pilot else None)
        check_trace({q: stats["observables"][q]["mean"] for q in QUANTITIES}, pairs[0][k]["means"])
        diagnostics[k] = stats
        # A single bin at constant spacing is time symmetric.
        reversal = reversal_test(stats)
        if reversal_warning(reversal):
            reasons.append(f"{k} coherent shift in the joint reversal test")
        measured = stats
        if pilot:
            require(stats["control_means"] == pairs[0][k]["counters"]["control_means"],
                    "Changed control means between timing and replay")
            measured = stats["adjusted"]
            reasons.extend(f"Unadjusted {r}" for r in stats["reasons"])
            reasons.extend(stats["correction_check"]["reasons"])
            shift = paired_walker_check(diagnostics["base"], measured, "adjusted paired shift")
            reasons.extend(shift["reasons"])
            corrected = adjust_means(pairs[0][k]["means"], stats["control_means"], stats["seeds"], pilot["fit"])
            require(all(abs(measured["observables"][q]["mean"] - corrected[q]) <=
                        protocol("v2")["absolute_tolerance"] for q in QUANTITIES),
                    "Adjusted traces differ from the corrected production output")
        assessment = assess(measured, targets, wall["median"])
        summaries[k] = dict(time=wall, rss=memory, means=pairs[0][k]["means"],
                            precision=assessment, reversal=reversal)
        if pilot:
            summaries[k].update(pilot_seconds=overhead, fit=pilot["fit"],
                                production_time=dispersion([p[k]["cost"]["wall_seconds"] for p in pairs]),
                                adjusted_means=corrected, paired_check=shift)
        reasons.extend(f"{k} {r}" for r in assessment["reasons"])
    shifts = paired_walker_check(diagnostics["base"], diagnostics["candidate"], "paired shift")
    reasons.extend(shifts["reasons"])
    times = [summaries[k]["time"] for k in ARMS]
    ratio = times[0]["median"] / times[1]["median"]
    return dict(status="inconclusive" if reasons else "reached", reasons=reasons,
                arms=summaries, diagnostics=diagnostics, paired_check=shifts,
                fixed_visits=training is None and args.visits[0] == args.visits[1],
                raw_elapsed_ratio=ratio, qualified_budget_ratio=None if reasons else ratio,
                paired_timing=None if reasons else budget(*(t["values"] for t in times), .5, paired=True))

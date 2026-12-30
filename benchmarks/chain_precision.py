"""Compare fixed GPU measurement budgets with untimed diagnostic replays."""
from datetime import datetime, timezone
import math
import os
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np

from campaign import (engine_files, environment, finish, match_conditions, require_solver_unset,
                      solver_command, timed)
from diagnose import chain_ensemble
from environment import hardware, placement
from metadata_schema import load_unique
from provenance import describe_build, digest, protocol, require
from regression import chain_reports, update_modpara
from report import positive, precision_cost
from results import ARMS, budget, dispersion
from run_checkpoint import Journal, analysis_tools, checked_cost, checkpoint, exclusive
from square_observables import prepare_square, read_square
from workloads import copy_input, input_files, opportunities

QUANTITIES = ("energy_per_site", "double_occupancy", "staggered_z2")


def add_parser(actions):
    p = actions.add_parser("chain-precision", help="Compare fixed-state GPU samplers at preset budgets")
    p.add_argument("template", type=Path, help="Frozen Expert directory with initial.def and geometry.dat")
    p.add_argument("--control-build", type=Path, required=True)
    p.add_argument("--control-pin", type=Path)
    for key in ("size", "seed", "chains", "threads", "local-parts", "warmup"):
        p.add_argument("--" + key, type=int, required=True)
    p.add_argument("--visits", type=int, nargs=2, required=True, metavar=("CONTROL", "MIXED"))
    p.add_argument("--targets", type=float, required=True, nargs=3, metavar=("ENERGY", "DOUBLE", "SPIN"))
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


def _trial(args, template, build, arm, work, policy, replay, traced):
    local = args.local_parts if arm == "candidate" else None
    env = dict(environment(policy, args.threads), MVMC_CHAINS=str(args.chains), MVMC_CHAIN_BACKEND="cuda")
    if local is not None:
        env["MVMC_CHAIN_LOCAL"] = str(local)
    if traced:
        env.update(MVMC_CHAIN_TRACE="1", MVMC_CHAIN_SQUARE=str(args.size))
    if not replay:
        copy_input(template, work)
    require(input_files(work) == input_files(template), "Different fixed-state inputs")
    cost = checked_cost(load_unique(work / "cost.json")) if replay else timed(work, solver_command(build), env)
    layout = placement(dict(ranks=1, threads=args.threads), [(work / "run.log").read_text()],
                       policy, dict(complex_arithmetic=False), [])
    require(layout["threads_observed"] == layout["cores_used"] == args.threads,
            "Could not verify OpenMP placement")
    step, = chain_reports(work, args.chains, trace=traced, counters_only=not traced,
                          local_parts=local, square=args.size if traced else None)["steps"]
    require(step["backend"] == "cuda", "GPU batch did not complete")
    return dict(cost=cost, placement=dict(layout, gpu_assignment=[0], gpu_count=1),
                counters=step, means=read_square(work, args.size))


def _inputs(directory, args, visits):
    copy_input(args.template, directory)
    require((directory / "initial.def").is_file(), "Missing frozen variational parameters")
    update_modpara(directory / "modpara.def",
                   dict(NDataIdxStart=1, NDataQtySmp=1, NVMCWarmUp=args.warmup, RndSeed=args.seed,
                        NVMCSample=args.chains * visits), require_existing=True)
    prepare_square(directory, args.size)
    return input_files(directory)

def run(args):
    require_solver_unset()
    require(min(args.chains, args.warmup, args.threads, args.seed, *args.visits) > 0 and
            args.chains >= 4 and 0 <= args.local_parts < 16 and args.repeats >= 2,
            "Invalid chain parameters or insufficient replicas")
    require(os.environ.get("CUDA_VISIBLE_DEVICES") == "0", "Select device zero for both arms")
    targets = dict(zip(QUANTITIES, args.targets))
    for value in targets.values():
        positive(value, "target SE")
    builds = dict(base=args.control_build.resolve(), candidate=args.build.resolve())
    pins = dict(base=args.control_pin, candidate=args.pin)
    system, environments = hardware(), {}

    def identify():
        return {k: describe_build(b, environments, system, pins[k], cuda=True) for k, b in builds.items()}

    desc = identify()
    policy = dict(blas_threads=1, warmups=1, repeats=args.repeats)
    out = args.out.resolve()
    if not args.resume:
        out.mkdir(mode=0o700, parents=True)
    with exclusive(out, args.resume), TemporaryDirectory(dir=out.parent) as tmp:
        match_conditions(desc, environments, out, args.resume)
        templates = {k: Path(tmp) / k for k in ARMS}
        files = {k: _inputs(templates[k], args, n) for k, n in zip(ARMS, args.visits)}
        case = dict(size=args.size, seed=args.seed, chains=args.chains, threads=args.threads,
                    warmup=args.warmup, visits=dict(zip(ARMS, args.visits)), local_parts=args.local_parts,
                    targets=targets, files=files)
        plan = dict(suite="chain-precision", cases=[case], policy=policy, builds=desc,
                    observer=analysis_tools(builds["candidate"]),
                    environments=environments, engine=engine_files(), recipe_id=digest(case),
                    started=datetime.now(timezone.utc).isoformat())
        verify = args.resume and (out / "completed.json").exists()
        journal = Journal(out, plan, args.resume, verify_only=verify)
        scored, anchors = [], {}
        layout = None
        # An additional current-binary replay provides the independent
        # density contraction and ordered diagnostics for both schedules.
        schedule = [*opportunities(plan), ("trace", ARMS)]
        for turn, order in schedule:
            traced = turn == "trace"
            paths = [out / f"{turn}-{k}" for k in order]
            pair = dict(round=turn, order=order)
            replay = journal.begin(pair, paths)
            for k, path in zip(order, paths):
                build = builds["candidate" if traced else k]
                v = _trial(args, templates[k], build, k, path, policy, replay, traced)
                if layout is None:
                    layout = v["placement"]
                history = (v["counters"]["accepted"], v["counters"]["refreshes"], v["means"])
                require(layout == v["placement"] and anchors.setdefault(k, history) == history,
                        "Changed placement, counters or numerical results on replay")
                pair[k] = v
            journal.commit(pair, paths)
            if not traced and turn >= 0:
                scored.append(pair)
        journal.finish()
        require(system == hardware() and desc == identify(), "Changed build or measurement environment")
        if not verify:
            finish(out, plan)
        result = summarize(args, builds["candidate"], out, targets, scored)
        path = out / "precision.json"
        if path.exists():
            require(load_unique(path) == result, "Changed precision report")
        else:
            checkpoint(path, result)
        return result


def summarize(args, build, out, targets, pairs):
    require(len(pairs) == args.repeats, "Unexpected number of measured pairs")
    summaries, diagnostics = {}, {}
    reasons = []
    for k in ARMS:
        wall = dispersion([p[k]["cost"]["wall_seconds"] for p in pairs])
        memory = dispersion([p[k]["cost"]["max_rss_bytes"] for p in pairs])
        work = out / f"trace-{k}"
        stats = chain_ensemble(work, args.chains, build / "tool/mvmc_series", square=args.size,
                               local_parts=args.local_parts if k == "candidate" else None)
        for key, value in pairs[0][k]["means"].items():
            require(abs(stats["observables"][key]["mean"] - value) <= protocol("v2")["absolute_tolerance"],
                    "Ordered observations disagree with ordinary density or energy output")
        diagnostics[k] = stats
        assessment = assess(stats, targets, wall["median"])
        summaries[k] = dict(time=wall, rss=memory, means=pairs[0][k]["means"], precision=assessment)
        reasons.extend(f"{k} {r}" for r in assessment["reasons"])
    # Matching seeds induce paired differences. A large shift vetoes the
    # comparison. A small shift alone cannot demonstrate equivalence.
    for key in QUANTITIES:
        a, b = (np.asarray([c["mean"] for c in diagnostics[k]["observables"][key]["per_chain"]])
                for k in ARMS)
        diff = a - b
        if abs(diff.mean()) > 3 * diff.std(ddof=1) / math.sqrt(len(diff)):
            reasons.append(f"Large paired shift in {key}")
    times = [summaries[k]["time"] for k in ARMS]
    ratio = times[0]["median"] / times[1]["median"]
    return dict(status="inconclusive" if reasons else "reached", reasons=reasons,
                arms=summaries, diagnostics=diagnostics, fixed_visits=args.visits[0] == args.visits[1],
                raw_elapsed_ratio=ratio, qualified_budget_ratio=None if reasons else ratio,
                paired_timing=None if reasons else budget(*(t["values"] for t in times), .5, paired=True))

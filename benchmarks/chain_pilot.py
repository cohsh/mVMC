"""Select an OpenMP team on the host before independent paired chain trials."""
from copy import copy
from datetime import datetime, timezone
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np

from campaign import (configured, engine_files, environment, finish, host_chain_settings,
                      prepare_template, prepared_inputs, require_solver_unset, solver_command,
                      stage_solver_input, timed)
from device_cg import hop_build, selection
from environment import hardware, placement
from metadata_schema import load_unique
from observables import agree, observe
from provenance import check_toolkit, describe_build, digest, require
from regression import chain_reports
from results import dispersion, recorded_pairs, recorded_plan
from run_checkpoint import Journal, checked_cost, checkpoint, exclusive
from workloads import opportunities


def add_options(parser):
    from hubbard_sr import SIZES
    parser.add_argument("--optimize", action="store_true",
                        help="Optimize a staggered square Hubbard state for 120 direct SR steps")
    parser.add_argument("--ordered-sr", choices=("dense", "parameter", "cuda"),
                        help="Use fixed sums in training on both arms or on CUDA alone")
    parser.add_argument("--training-seed", type=int, help="First walker seed for --optimize")
    parser.add_argument("--size", type=int, choices=(4, 6, 8, *SIZES), required=True)
    parser.add_argument("--samples", type=int, required=True, help="Total samples per bin or SR step")
    parser.add_argument("--blas-threads", type=int, required=True)
    parser.add_argument("--all-one-body", action="store_true",
                        help="Measure all spin-preserving one-body entries and the selected density")
    parser.add_argument("--energy-se", type=float, help="Target standard error of the total energy")


def add_parser(actions):
    pilot = actions.add_parser("chain-pilot", help="Tune the CPU control for a fixed-state chain sweep")
    add_options(pilot)
    pilot.add_argument("--chains", type=int, required=True)
    pilot.add_argument("--threads", type=int, nargs="+", required=True, help="OpenMP teams to compare")
    pilot.add_argument("--repeats", type=int, default=3, help="Measured rounds after warmup")
    pilot.add_argument("--resume", action="store_true", help="Verify and continue the same pilot")
    pilot.set_defaults(sr=False)
    score = actions.add_parser("chain-score", help="Check a completed pilot against an independent chain trial")
    score.add_argument("pilot", type=Path)
    score.add_argument("trial", type=Path, help="The chains-N directory of a paired sweep")
    return pilot


def rank_teams(grid, trials):
    timings = {}
    for n in grid:
        rows = [t["cpu"] for t in trials if t["threads"] == n and t["round"] >= 0]
        require(rows and all(row["placement"] == rows[0]["placement"] for row in rows),
                "Inconsistent host team in pilot")
        timings[str(n)] = dict(placement=rows[0]["placement"], wall=dispersion(
            [checked_cost(row["cost"])["wall_seconds"] for row in rows]))
    return min(grid, key=lambda n: (timings[str(n)]["wall"]["median"], n)), timings


def run(args):
    require_solver_unset()
    grid = args.threads
    require(args.repeats > 0 and grid and len(set(grid)) == len(grid) and min(grid) > 0,
            "Expected positive repeats and distinct positive OpenMP team sizes")
    options = copy(args)
    options.threads = grid[0]
    plan = selection(args.size, False, gram=options, chains=args.chains)
    case, = plan["cases"]
    seed, = case["seeds"]
    build, out = args.build.resolve(), args.out.resolve()
    hop_build(build)
    system, environments = hardware(), {}
    desc = describe_build(build, environments, system, args.pin, cuda=True)
    policy = plan["policy"]
    policy["repeats"] = args.repeats
    plan.update(suite="chain-pilot", thread_grid=grid)
    plan.update(recipe_id=digest(plan), build=desc, environments=environments,
                engine=engine_files(), started=datetime.now(timezone.utc).isoformat())
    if not args.resume:
        out.mkdir(mode=0o700, parents=True)
    with exclusive(out, args.resume):
        verify = args.resume and (out / "completed.json").exists()
        journal = Journal(out, plan, args.resume, verify_only=verify)
        with TemporaryDirectory(dir=out) as tmp:
            template = Path(tmp)
            if not (out / case["name"]).exists():
                prepare_template(build, template, case, policy)
            jobs = prepared_inputs(out, case, template, build, plan, journal)
        trials, layouts = [], {}
        anchor = None
        for turn, _ in opportunities(plan):
            # Spread starting positions across the grid even for a short pilot.
            first = turn * max(1, len(grid) // args.repeats) % len(grid)
            for threads in grid[first:] + grid[:first]:
                current = dict(case, threads=threads)
                work = out / f"round-{turn}-threads-{threads}"
                trial = dict(order=["cpu"], threads=threads, round=turn,
                             seed=seed, input_id=jobs[seed]["input_id"])
                replay = journal.begin(trial, [work])
                stage_solver_input(out / case["name"], seed, work, jobs, prepared=replay)
                env = dict(environment(policy, threads), **host_chain_settings(args.chains, case, turn))
                cost = (checked_cost(load_unique(work / "cost.json")) if replay else
                        timed(work, solver_command(build), env))
                actual = placement(current, [(work / "run.log").read_text()], policy,
                                   jobs[seed]["settings"], [])
                require(actual["threads_observed"] == actual["cores_used"] == threads and
                        layouts.setdefault(threads, actual) == actual,
                        f"Could not verify placement for {threads} host threads")
                with configured(env):
                    data, values = observe(current, work, build / "tool", None, False, seed,
                                           stored=replay)
                chains = chain_reports(work, args.chains, trace="MVMC_CHAIN_TRACE" in env)
                require(all(step["backend"] == "cpu" for step in chains["steps"]),
                        "Expected host-only chain execution")
                if not case.get("training"):
                    values["chain_energy"] = np.asarray(chains["energy"])
                history = digest([[(s["accepted"], s["refreshes"]) for s in chains["steps"]],
                                  data["acceptance"]] if case.get("training") else
                                 [chains["steps"], data["counters_id"]])
                if anchor is None:
                    anchor = history, values
                errors = agree(anchor[1], values, policy)
                require(history == anchor[0] and all(e["tolerance_fraction"] <= 1
                                                    for e in errors.values()),
                        "Mismatched host trajectories")
                trial.update(cpu=dict(cost=cost, placement=actual, history=history), errors=errors)
                journal.commit(trial, [work])
                trials.append(trial)
        journal.finish()
        require(system == hardware() and desc == describe_build(build, environments, system,
                                                                args.pin, cuda=True),
                "CPU pilot conditions changed")
        best, timings = rank_teams(grid, trials)
        options.threads = best
        paired = selection(args.size, False, gram=options, chains=args.chains)
        report = dict(best_threads=best, paired_recipe_id=paired["recipe_id"],
                      timings=timings, trials=trials, chains=args.chains,
                      input_id=jobs[seed]["input_id"], revision=desc["revision"])
        if not verify:
            finish(out, plan)
        path = out / "pilot.json"
        require(not path.is_symlink(), "Unexpected pilot report link")
        if path.exists():
            require(verify and digest(load_unique(path)) == digest(report),
                    "Changed CPU pilot report")
        else:
            checkpoint(path, report)
        return report


def advantage(row, pilot_median):
    """Keep the predeclared success test separate from the regression budget."""
    reasons = list(row["reasons"])
    evidence = {}
    if not reasons:
        ratios = row["time_check"]["candidate_over_base"]
        wins = sum(value < 1 for value in ratios)
        evidence.update(wins=wins, pairs=len(ratios), wall_ratio=row["wall_ratio"])
        if len(ratios) < 6 or wins != len(ratios):
            reasons.append("Need at least six consistently faster pairs")
        base, gpu = (row["arms"][arm]["wall_seconds"] for arm in ("base", "candidate"))
        if gpu >= pilot_median:
            reasons.append("GPU median did not beat the fastest pilot median")
        left, right = (row["precision"][arm] for arm in ("base", "candidate"))
        if not all(arm.get("reached") for arm in (left, right)):
            reasons.append("Both arms must reach the declared energy precision")
        else:
            # Compare even against the faster of the two independent CPU medians.
            cpu_cost = left["seconds_times_se_squared"] * min(1.0, pilot_median / base)
            gpu_cost = right["seconds_times_se_squared"]
            evidence.update(target=left["target"], cpu_se=left["se"], gpu_se=right["se"],
                            conservative_precision_ratio=cpu_cost / gpu_cost)
            if gpu_cost >= cpu_cost:
                reasons.append("No reduction in time times squared standard error")
    return dict(gpu_advantage=not reasons, reasons=reasons, **evidence)


def score(pilot, trial):
    """Validate both journals before judging a matched, out-of-pilot comparison."""
    from device_cg import summarize
    search, plan = recorded_plan(pilot), recorded_plan(trial)
    check_toolkit(search, plan)
    require(search["suite"] == "chain-pilot" and plan["suite"] == "cuda-chains" and
            plan["cases"][0]["stage"] == "measurement", "Expected a fixed-state chain comparison")
    require(datetime.fromisoformat(search["finished"]) <= datetime.fromisoformat(plan["started"]),
            "Pilot must finish before paired measurement")
    require(search["build"] == plan["build"] and search["environments"] == plan["environments"]
            and search["chains"] == plan["chains"] and
            all(plan["engine"].get(k) == v for k, v in search["engine"].items()),
            "Different hardware, build, chain count or measurement code")
    records = list(recorded_pairs(pilot))
    stored = load_unique(pilot / "pilot.json")
    require(digest(records) == digest(stored["trials"]), "Changed pilot records")
    best, timings = rank_teams(search["thread_grid"], records)
    require(len(search["thread_grid"]) >= 2 and search["policy"]["repeats"] >= 3,
            "Need multiple host team sizes and at least three measured pilot rounds")
    require(best == stored["best_threads"] and digest(timings) == digest(stored["timings"]) and
            plan["recipe_id"] == stored["paired_recipe_id"], "Different team or recipe")
    control, = search["cases"]
    case, = plan["cases"]
    require(case["inputs"] == control["inputs"] and case["threads"] == best and
            case["placement"] == timings[str(best)]["placement"], "Different inputs or placement")
    require("energy" in case.get("targets", {}), "Missing predeclared energy precision")
    result = summarize(plan, list(recorded_pairs(trial)))
    require(digest(result) == digest(load_unique(trial / "device.json")), "Changed device report")
    median = timings[str(best)]["wall"]["median"]
    return dict(advantage(result, median), revision=result["revision"], threads=best,
                pilot_median=median, input_id=result["input_id"])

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
from provenance import describe_build, digest, require
from regression import chain_reports
from results import dispersion
from run_checkpoint import Journal, checked_cost, checkpoint, exclusive
from workloads import opportunities


def add_options(parser):
    parser.add_argument("--size", type=int, choices=(4, 6, 8, 12), required=True)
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
    return pilot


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
                env = dict(environment(policy, threads), **host_chain_settings(args.chains))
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
                chains = chain_reports(work, args.chains)
                require(all(step["backend"] == "cpu" for step in chains["steps"]),
                        "Expected host-only chain execution")
                values["chain_energy"] = np.asarray(chains["energy"])
                history = digest([chains["steps"], data["counters_id"]])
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
        timings = {str(n): dict(placement=layouts[n], wall=dispersion([
            t["cpu"]["cost"]["wall_seconds"] for t in trials if t["round"] >= 0 and t["threads"] == n
        ])) for n in grid}
        best = min(grid, key=lambda n: (timings[str(n)]["wall"]["median"], n))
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

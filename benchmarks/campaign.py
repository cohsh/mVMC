"""Run each arm in an empty directory. Only the requested executable is timed."""
import json
import os
from contextlib import contextmanager
import subprocess
import sys
from datetime import datetime, timezone

from provenance import (ROOT, SOLVER_OPTIONS, candidate_settings, commit_id, describe_build, digest,
                        encoded, reference_id, require, save)
from baseline import Stored
from environment import hardware, placement
from history import archived, verify_streams
from workloads import (copy_input, generator_id, input_files, opportunities,
                       prepare, recipe, standard_input)
from observables import agree, observe
from regression import mpi_command, sha256_file

MEASURE = ROOT / "skills/mvmc-performance/scripts/measure.py"


def environment(policy, threads):
    env = dict(OMP_NUM_THREADS=str(threads), OMP_DYNAMIC="FALSE",
               OMP_PROC_BIND="close", OMP_PLACES="cores",
               OMP_DISPLAY_AFFINITY="TRUE", OMP_AFFINITY_FORMAT="MVMC_TEAM %n %N %A",
               MKL_DYNAMIC="FALSE", MVMC_TEST_REPORT_SIZE="1")
    for name in ("MKL_NUM_THREADS", "OPENBLAS_NUM_THREADS", "BLIS_NUM_THREADS",
                 "VECLIB_MAXIMUM_THREADS"):
        env[name] = str(policy["blas_threads"])
    return env


@contextmanager
def configured(settings):
    previous = {name: os.environ.get(name) for name in settings}
    os.environ.update(settings)
    try:
        yield
    finally:
        for name, value in previous.items():
            if value is None:
                os.environ.pop(name, None)
            else:
                os.environ[name] = value


def timed(work, command, env):
    # Keep the sampler's peak RSS independent of arrays held by the analysis process.
    with configured(env):
        proc = subprocess.run([sys.executable, str(MEASURE), "--cwd", str(work),
                           "--log", str(work / "run.log"), "--", *map(str, command)],
                          stdout=subprocess.PIPE, text=True)
    cost = json.loads(proc.stdout)
    save(work / "cost.json", cost)
    require(proc.returncode == 0 and cost.get("exit_code") == 0,
            f"Command failed in {work.name} (exit {cost.get('exit_code')})")
    require(cost["wall_seconds"] > 0 and cost["max_rss_bytes"] > 0, "Invalid cost")
    return cost


def generate(out, text, builds, plan, append, name, block, stored):
    """Benchmark one generation per distinct Standard input, outside solver runs."""
    parent = out / name
    parent.mkdir()
    expected = None
    env = environment(plan["policy"], 1)
    for round_id, arms in opportunities(plan):
        pair = dict(name=name, round=round_id, seed=None, order=arms, input_id=block)
        if stored:
            pair["base"] = stored.trial(pair)
            expected = pair["base"]["output_id"]
        for arm in arms:
            work = parent / f"{round_id}-{arm}"
            work.mkdir()
            (work / "StdFace.def").write_text(text)
            cost = timed(work, [builds[arm] / "src/mVMC/vmcdry.out", "StdFace.def"], env)
            identity = digest(input_files(work))
            if expected is None:
                expected = identity
            require(identity == expected, "Generated Expert inputs differ")
            pair[arm] = dict(cost=cost, output_id=identity)
        append(pair)
    return work


def simulations(out, case, template, builds, plan, append, anchors, stored):
    parent = out / case["name"]
    parent.mkdir()
    jobs = {}
    for seed in case["seeds"]:
        folder = parent / f"input-{seed}"
        jobs[seed] = prepare(case, seed, folder, template, builds["candidate"])
    require(len({x["initial"] for x in jobs.values()}) == 1, "Different initial states")
    save(parent / "inputs.json", jobs)
    case["inputs"] = list(jobs.values())
    verify_streams(archived(), plan, case)
    if stored:
        stored.check_case(case)
    env = environment(plan["policy"], case["threads"])
    options = plan.get("candidate_options", [])
    settings = candidate_settings(options)
    tools = builds["candidate"] / "tool"
    for round_id, arms in opportunities(plan):
        for seed in case["seeds"]:
            pair = dict(name=case["name"], round=round_id, seed=seed, order=arms,
                        input_id=jobs[seed]["input_id"])
            values = {}
            if stored:
                pair["base"] = stored.trial(pair)
                values["base"] = stored.observations(pair, case, tools, jobs[seed]["files"])
            for arm in arms:
                work = parent / f"{round_id}-{seed}-{arm}"
                copy_input(parent / f"input-{seed}", work)
                require(input_files(work) == jobs[seed]["files"], "Changed inputs")
                command = [str(builds[arm] / "src/mVMC/vmc.out"), "-e", "namelist.def", "initial.def"]
                ranks = case["ranks"]
                if plan["suite"] == "scaling":
                    wrapper = [sys.executable, str(MEASURE), "--cwd", ".", "--rank",
                               "--log", "rank.log", "--", *command]
                    launcher = os.getenv("MVMC_MPIEXEC", "").replace("{threads}", str(case["threads"]))
                    command = mpi_command(ranks, wrapper, launcher=launcher or None)
                cost = timed(work, command, dict(env, **settings) if arm == "candidate" else env)
                rank_files = sorted(work.glob("rank.*.json"))
                records = [json.loads(p.read_text()) for p in rank_files]
                if plan["suite"] == "scaling":
                    require(len(records) == ranks, "Missing rank costs")
                    cost["launcher_rss_bytes"] = cost["max_rss_bytes"]
                    cost["max_rss_bytes"] = max(r["max_rss_bytes"] for r in records)
                    cost["rss_scope"] = "largest rank, not aggregate"
                    cost["rank_wall_seconds"] = [r["wall_seconds"] for r in records]
                logs = [p.with_suffix(".log").read_text(errors="replace") for p in rank_files]
                if not logs:
                    logs = [(work / "run.log").read_text(errors="replace")]
                layout = placement(case, logs, plan["policy"], jobs[seed]["settings"], records)
                require(layout == case.setdefault("placement", layout), "Placement differs across trials")
                with configured(env):
                    data, values[arm] = observe(case, work, tools, None, round_id == 0, seed)
                # Use the same random stream across repeat timings. Scaling
                # layouts and equivalent dimer representations share an anchor.
                key = (case["workload"], seed, arm)
                if "dimer" in case:
                    key = ("dimer", case["expect"]["complex_arithmetic"], seed, arm)
                if round_id >= 0:
                    first = anchors.setdefault(key, values[arm])
                    repeated = agree(first, values[arm], plan["policy"])
                    require(all(v["tolerance_fraction"] <= 1 for v in repeated.values()),
                            "Mismatch across repetitions, layouts or equivalent states")
                pair[arm] = dict(data, cost=cost)
                if arm == "candidate" and options:
                    pair[arm]["options"] = options
            pair["errors"] = agree(values["base"], values["candidate"], plan["policy"])
            append(pair)


def start(args, out):
    require(not any(name in os.environ for name, _ in SOLVER_OPTIONS.values()),
            "Unset experimental solver variables and use --candidate-option")
    candidate_settings(args.candidate_option)
    plan = recipe(args.version, args.suite)
    builds = dict(candidate=args.candidate.resolve())
    policy = plan["policy"]
    expected = reference_id(policy, args.reference, args.base_id)
    target = commit_id(args.candidate_id)
    pins = dict(base=args.base_pin, candidate=args.candidate_pin)
    system = hardware()
    environments = {}
    stored = None
    if args.reuse_upstream:
        require(args.reference == "upstream" and args.base_pin is None,
                "Stored controls are only available for the pinned upstream release")
        stored = Stored(args.reuse_upstream, digest(plan), expected)
        require(stored.timer == sha256_file(MEASURE), "Different timing tool")
        environments.update(stored.environments)
    else:
        builds["base"] = args.base.resolve()
    descriptions = {arm: describe_build(build, environments, system, pins[arm])
                    for arm, build in builds.items()}
    if stored:
        descriptions["base"] = stored.build
    require(descriptions["base"]["revision"] == expected, "Wrong reference revision")
    require(descriptions["candidate"]["revision"] == target, "Wrong candidate revision")
    left, right = descriptions["base"], descriptions["candidate"]
    a, b = [environments[x["environment_id"]] for x in (left, right)]
    differences = sorted(k for k in a if a[k] != b[k])
    for field in ("linkage", "submodules"):
        if left[field] != right[field]:
            differences.append(field)
    if differences:
        save(out / "mismatch.json", dict(builds=descriptions, environments=environments,
                                        differences=differences, status="invalid"))
        raise ValueError("Conditions differ: " + ", ".join(differences))
    engine = {str(path.relative_to(ROOT)): sha256_file(path)
              for pattern in ("benchmarks/*.py", "test/python/*.py", "skills/*/scripts/*.py")
              for path in ROOT.glob(pattern)}
    plan.update(reference=args.reference, expected=expected, target=target, builds=descriptions,
                started=datetime.now(timezone.utc).isoformat(), environments=environments,
                engine=engine, recipe_id=digest(plan))
    if args.candidate_option:
        plan["candidate_options"] = sorted(args.candidate_option)
    if stored:
        plan["reused"] = stored.identity
    save(out / "plan.json", plan)
    templates, anchors = {}, {}
    with (out / "trials.jsonl").open("x") as stream:
        def append(pair):
            stream.write(encoded(pair) + "\n")
            stream.flush()

        for case in plan["cases"]:
            print("Running " + case["name"], file=sys.stderr, flush=True)
            try:
                template = None
                if "input" in case:
                    text = standard_input(case)
                    name, identity = generator_id(text)
                    case.update(generation=name, standard_id=identity)
                    if text not in templates:
                        templates[text] = generate(out, text, builds, plan, append, name, identity, stored)
                    template = templates[text]
                simulations(out, case, template, builds, plan, append, anchors, stored)
                if plan["suite"] != "scaling" and "dimer" not in case:
                    anchors.clear()
            except (OSError, ValueError, RuntimeError, AssertionError, KeyError,
                    subprocess.CalledProcessError) as exc:
                case["failure"] = str(exc)
                print(f"{case['name']} failed: {exc}", file=sys.stderr)
            save(out / "plan.json", plan)
    for arm, build in builds.items():
        require(descriptions[arm] == describe_build(build, environments, system, pins[arm]), "Build changed during run")
    require(system == hardware(), "Environment changed during run")
    plan.update(finished=datetime.now(timezone.utc).isoformat(),
                trials_digest=sha256_file(out / "trials.jsonl"))
    save(out / "plan.json", plan)
    save(out / "completed.json", dict(plan_digest=sha256_file(out / "plan.json")))

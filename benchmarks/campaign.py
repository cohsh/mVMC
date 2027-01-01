"""Run each arm in an empty directory. Only the requested executable is timed."""
import json
import time
from concurrent.futures import ThreadPoolExecutor
import os
from contextlib import contextmanager
from pathlib import Path
import subprocess
import sys
from datetime import datetime, timezone
from tempfile import TemporaryDirectory

from provenance import (ROOT, SOLVER_OPTIONS, candidate_settings, commit_id, describe_build, digest,
                        encoded, reference_id, require, save, toolkit)
from baseline import Stored
from environment import hardware, placement, topology
from history import archived, verify_streams
from metadata_schema import load_unique
from run_checkpoint import Journal, analysis_tools, checked_cost, checkpoint, exclusive, tree_digest
from workloads import (copy_input, generator_id, input_files, opportunities,
                       prepare, recipe, standard_input)
from check_input import check
from observables import agree, observe, trajectory
from regression import (chain_reports, charge_inversions, cuda_hops, cuda_sr, mpi_command,
                        require_cuda_unset, sha256_file, sr_solvers, sr_visits)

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


def timed(work, command, env, *, cpu=None):
    # Keep the sampler's peak RSS independent of arrays held by the analysis process.
    with configured(env):
        prefix = [] if cpu is None else ["taskset", "-c", str(cpu)]
        proc = subprocess.run([*prefix, sys.executable, str(MEASURE), "--cwd", str(work),
                           "--log", str(work / "run.log"), "--", *map(str, command)],
                          stdout=subprocess.PIPE, text=True)
    cost = json.loads(proc.stdout)
    save(work / "cost.json", cost)
    require(proc.returncode == 0 and cost.get("exit_code") == 0,
            f"Command failed in {work.name} (exit {cost.get('exit_code')})")
    return checked_cost(cost)


def verified_walkers(work, count, threads, policy, backend, *, settings=None, **options):
    """Bind one direct solver's observed team to its complete walker history."""
    require(backend in ("cpu", "cuda"), "Expected a CPU or CUDA walker run")
    layout = placement(dict(ranks=1, threads=threads), [(work / "run.log").read_text()],
                       policy, settings if settings is not None else dict(complex_arithmetic=False), [])
    require(layout["ranks_observed"] == 1 and layout["threads_observed"] == layout["cores_used"] == threads,
            "Could not verify walker placement")
    history = chain_reports(work, count, **options)
    require(history["steps"] and all(step["backend"] == backend for step in history["steps"]),
            "Unexpected walker backend or incomplete offload")
    if backend == "cuda":
        require(os.environ.get("CUDA_VISIBLE_DEVICES") == "0", "Expected one visible device at index zero")
        layout.update(gpu_assignment=[0], gpu_count=1)
    return layout, history


def prepare_template(build, template, case, policy):
    """Generate and check the Standard input outside the timed trials."""
    standard = template / "StdFace.def"
    standard.write_text(standard_input(case))
    with configured(environment(policy, case["threads"])):
        require(check(build, template, standard=standard)["status"] == "passed",
                "Failed to generate a valid benchmark template")


def generate(out, text, builds, plan, journal, name, block, stored):
    """Benchmark one generation per distinct Standard input, outside solver runs."""
    parent = out / name
    if not journal.replaying:
        parent.mkdir(exist_ok=True)
    require(parent.is_dir() and not parent.is_symlink(), "Missing generation directory")
    expected = None
    env = environment(plan["policy"], 1)
    for round_id, arms in opportunities(plan):
        pair = dict(name=name, round=round_id, seed=None, order=arms, input_id=block)
        paths = [parent / f"{round_id}-{arm}" for arm in arms]
        replay = journal.begin(pair, paths)
        if stored:
            pair["base"] = stored.trial(pair)
            expected = pair["base"]["output_id"]
        for arm, work in zip(arms, paths):
            if replay:
                require((work / "StdFace.def").read_text() == text, "Changed Standard input")
                cost = checked_cost(load_unique(work / "cost.json"))
            else:
                work.mkdir()
                (work / "StdFace.def").write_text(text)
                cost = timed(work, [builds[arm] / "src/mVMC/vmcdry.out", "StdFace.def"], env)
            identity = digest(input_files(work))
            if expected is None:
                expected = identity
            require(identity == expected, "Generated Expert inputs differ")
            pair[arm] = dict(cost=cost, output_id=identity)
        journal.commit(pair, paths)
    return work


def prepared_inputs(out, case, template, checker, plan, journal):
    """Install all seeds together, or verify the previously checked inputs."""
    parent = out / case["name"]
    require(not parent.is_symlink(), "Unexpected input directory link")
    if parent.exists():
        require(not (parent / "inputs.json").is_symlink(), "Unexpected manifest link")
        manifests = load_unique(parent / "inputs.json")
        require(set(manifests) == {str(seed) for seed in case["seeds"]}, "Changed seed inventory")
        jobs = {seed: manifests[str(seed)] for seed in case["seeds"]}
        require(encoded(list(jobs.values())) == encoded(case["inputs"]), "Changed input manifest")
        for seed, entry in jobs.items():
            folder = parent / f"input-{seed}"
            require(not folder.is_symlink(), "Unexpected input link")
            files = input_files(folder)
            require(entry["seed"] == seed and entry["files"] == files
                    and entry["initial"] == files["initial.def"]
                    and entry["input_id"] == digest(files), "Changed prepared inputs")
    else:
        require(not journal.replaying and "placement" not in case, "Missing prepared inputs")
        with TemporaryDirectory(dir=out) as tmp:
            stage = Path(tmp) / case["name"]
            stage.mkdir()
            jobs = {seed: prepare(case, seed, stage / f"input-{seed}", template, checker)
                    for seed in case["seeds"]}
            save(stage / "inputs.json", jobs)
            inputs = list(jobs.values())
            require(case.setdefault("inputs", inputs) == inputs, "Changed prepared inputs")
            checkpoint(out / "plan.json", plan)
            stage.rename(parent)
    require(len({x["initial"] for x in jobs.values()}) == 1, "Different initial states")
    verify_streams(archived(), plan, case)
    return jobs


def solver_command(build):
    return [str(build / "src/mVMC/vmc.out"), "-e", "namelist.def", "initial.def"]


def replica_cores(case):
    """Use distinct physical cores in the allocation, in fixed seed order."""
    if not case.get("concurrent_seeds"):
        return {}
    require(case["ranks"] == case["threads"] == 1 and hasattr(os, "sched_getaffinity"),
            "Concurrent replicas need one Linux CPU per serial process")
    available = os.sched_getaffinity(0)
    physical = {}
    for cpu, core, socket, _ in topology():
        if cpu in available:
            physical.setdefault((socket, core), cpu)
    require(len(physical) >= len(case["seeds"]), "Insufficient physical cores for replicas")
    return dict(zip(case["seeds"], physical.values()))


def stage_solver_input(parent, seed, work, jobs, *, prepared=False):
    if not prepared:
        copy_input(parent / f"input-{seed}", work)
    require(input_files(work) == jobs[seed]["files"], "Changed inputs")


def measure_replicas(directories, parent, jobs, builds, cores, env, settings):
    """Time each complete ensemble, including launch and solver output.
    The next arm starts only after every process in this arm has exited.
    """
    with ThreadPoolExecutor(max_workers=len(cores)) as workers:
        for arm, paths in directories.items():
            for seed, work in paths.items():
                stage_solver_input(parent, seed, work, jobs)
            command = solver_command(builds[arm])
            # Install the common environment only on the main thread.
            with configured(dict(env, **settings) if arm == "candidate" else env):
                start = time.monotonic()
                futures = {seed: workers.submit(timed, work, command, {}, cpu=cores[seed])
                           for seed, work in paths.items()}
                costs = {seed: job.result() for seed, job in futures.items()}
                elapsed = time.monotonic() - start
            for seed, work in paths.items():
                save(work / "cost.json", dict(costs[seed], ensemble_seconds=elapsed, cpu=cores[seed]))


def trial_groups(case, parent, jobs, builds, plan, journal, env, settings):
    """Checkpoint simultaneous replicas together so a restart never mixes rounds."""
    cores = replica_cores(case)
    groups = [case["seeds"]] if cores else [[seed] for seed in case["seeds"]]
    for round_id, arms in opportunities(plan):
        for seeds in groups:
            pairs = [dict(name=case["name"], round=round_id, seed=seed, order=arms,
                          input_id=jobs[seed]["input_id"], preparation=digest(jobs[seed]))
                     for seed in seeds]
            directories = {arm: {s: parent / f"{round_id}-{s}-{arm}" for s in seeds}
                           for arm in arms}
            paths = [work for batch in directories.values() for work in batch.values()]
            record = dict(replicas=pairs) if cores else pairs[0]
            replay = journal.begin(record, paths)
            if cores and not replay:
                measure_replicas(directories, parent, jobs, builds, cores, env, settings)
            for pair in pairs:
                seed = pair["seed"]
                yield pair, [directories[a][seed] for a in arms], replay, cores
            journal.commit(record, paths)


def host_chain_settings(count, case, turn):
    settings = dict(MVMC_CHAINS=str(count), MVMC_CHAIN_BACKEND="cpu")
    if case.get("training"):
        settings["OMP_WAIT_POLICY"] = "PASSIVE"
        from hubbard_sr import ordered_arms
        if ordered_arms(case)["base"]:
            settings["MVMC_SR_FIXED_SUM"] = "1"
            if case["training"]["ordered"] == "parameter":
                settings["MVMC_SR_SOLVER"] = "direct"
    if turn < 0 or not case.get("training"):
        settings["MVMC_CHAIN_TRACE"] = "1"
    return settings


def simulations(out, case, template, builds, plan, journal, anchors, stored):
    parent = out / case["name"]
    jobs = prepared_inputs(out, case, template, builds["candidate"], plan, journal)
    if stored:
        previous = case.get("placement")
        stored.check_case(case)
        require(previous is None or previous == case["placement"], "Changed stored placement")
        if previous is None:
            require(not journal.replaying, "Missing stored placement")
            checkpoint(out / "plan.json", plan)
    env = environment(plan["policy"], case["threads"])
    options = plan.get("candidate_options", [])
    settings = candidate_settings(options)
    device = plan.get("cuda_sr")
    chains = plan.get("chains")
    if plan.get("cuda_gram"):
        env.update(plan["cuda_gram"], MVMC_SR_SOLVER="sample", MVMC_CUDA_GRAM="cpu")
    if chains:
        from regression import chain_reports
        from hubbard_sr import ordered_arms
        settings["MVMC_CHAIN_BACKEND"] = "cuda"
        if ordered_arms(case)["candidate"]:
            settings["MVMC_SR_FIXED_SUM"] = "1"
    elif plan.get("hops"):
        control = plan["hops"]["control"]
        phase = plan["hops"]["phase"]
        if control in ("ordered", "previous"):
            env["MVMC_CUDA_HOPS"] = phase if control == "previous" else "cpu"
        settings["MVMC_CUDA_HOPS"] = phase
    elif plan.get("cuda_gram"):
        settings["MVMC_CUDA_GRAM"] = "1"
    elif device:
        settings["MVMC_CUDA_SR"] = "benchmark"
    mixing = plan["suite"] == "mixing"
    if mixing:
        settings["MVMC_CHARGE_INVERSION"] = "1"
    tools = builds["candidate"] / "tool"
    for pair, paths, replay, cores in trial_groups(case, parent, jobs, builds, plan,
                                                  journal, env, settings):
        seed, round_id, arms = pair["seed"], pair["round"], pair["order"]
        if chains:
            env = dict(environment(plan["policy"], case["threads"]),
                       **host_chain_settings(chains, case, round_id))
        measured = replay or bool(cores)
        values = {}
        if stored:
            pair["base"] = stored.trial(pair)
            with configured(env):
                values["base"] = stored.observations(pair, case, tools, jobs[seed]["files"])
        for arm, work in zip(arms, paths):
            stage_solver_input(parent, seed, work, jobs, prepared=measured)
            command = solver_command(builds[arm])
            ranks = case["ranks"]
            if not replay and plan["suite"] == "scaling":
                wrapper = [sys.executable, str(MEASURE), "--cwd", ".", "--rank",
                           "--log", "rank.log", "--", *command]
                launcher = os.getenv("MVMC_MPIEXEC", "").replace("{threads}", str(case["threads"]))
                command = mpi_command(ranks, wrapper, launcher=launcher or None)
            if measured:
                cost = checked_cost(load_unique(work / "cost.json"))
                if cores:
                    require(cost["cpu"] == cores[seed], "Replica placement changed")
            else:
                cost = timed(work, command, dict(env, **settings) if arm == "candidate" else env)
            rank_files = sorted(work.glob("rank.*.json"))
            records = [load_unique(p) for p in rank_files]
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
            if cores:
                if layout["thread_masks"]:
                    require(layout["thread_masks"] == [[cores[seed]]], "Thread escaped its core")
                layout["thread_masks"] = [[cpu] for cpu in cores.values()]
            if not replay and "placement" not in case:
                case["placement"] = layout
                checkpoint(out / "plan.json", plan)
            require(layout == case.get("placement"), "Placement differs across trials")
            with configured(env):
                data, values[arm] = observe(case, work, tools, None, round_id == 0, seed,
                                            stored=replay)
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
            if arm == "candidate" and "fixed-real" in options:
                data["fixed_real_selected"] = any("MVMC_FIXED_REAL selected" in log for log in logs)
            if arm == "candidate" and mixing:
                data["inversions"] = charge_inversions(work)
                if "stream-fixed" in options or "checked-fixed" in options:
                    mode = "MVMC_STREAM_CHECKED" if "checked-fixed" in options else "MVMC_STREAM_FIXED"
                    visits = sr_visits(work)
                    require(visits["mode"] == mode, "Fixed streaming inactive")
                    data["visits"] = visits
            pair[arm] = dict(data, cost=cost)
            if chains:
                pair[arm]["chains"] = chain_reports(
                    work, chains, trace="MVMC_CHAIN_TRACE" in env,
                    series_tool=tools / "mvmc_series" if round_id == 0 else None)
            if "MVMC_SR_SOLVER" in env:
                pair[arm]["solver"] = sr_solvers(work)
            elif device and not chains:
                pair[arm]["cuda_sr"] = cuda_sr(work)
            if plan.get("hops"):
                pair[arm]["hops"] = cuda_hops(work)
            if arm == "candidate" and options:
                pair[arm]["options"] = options
        if device:
            directories = dict(zip(arms, paths))
            comparison = trajectory(directories["base"], directories["candidate"], device)
            pair["errors"] = comparison.pop("errors")
            pair["trajectory"] = comparison
        elif not mixing:
            pair["errors"] = agree(values["base"], values["candidate"], plan["policy"])


def require_solver_unset():
    require_cuda_unset()
    require("MVMC_CHARGE_INVERSION" not in os.environ,
            "Unset MVMC_CHARGE_INVERSION for matched-trajectory benchmarks")
    require(not any(name in os.environ for name, _ in SOLVER_OPTIONS.values()),
            "Unset experimental solver variables and use --candidate-option")


def start(args, out):
    require_solver_unset()
    resume = getattr(args, "resume", False)
    with exclusive(out, resume):
        if getattr(args, "device_trial", False):
            from device_cg import measure
            return measure(args, out)
        run(args, out, resume)


def engine_files():
    files = {str(path.relative_to(ROOT)): sha256_file(path)
             for pattern in ("benchmarks/*.py", "test/python/*.py", "skills/*/scripts/*.py")
             for path in ROOT.glob(pattern)}
    files["speedup-toolkit"] = toolkit()[1]
    return files


def match_conditions(descriptions, environments, out, resume):
    """Compare the actual environments, linked libraries and dependency pins."""
    left, right = descriptions["base"], descriptions["candidate"]
    a, b = [environments[x["environment_id"]] for x in (left, right)]
    differences = sorted(k for k in a if a[k] != b[k])
    for field in ("linkage", "submodules"):
        if left[field] != right[field]:
            differences.append(field)
    if differences:
        if not resume:
            save(out / "mismatch.json", dict(builds=descriptions, environments=environments,
                                            differences=differences, status="invalid"))
        raise ValueError("Conditions differ: " + ", ".join(differences))


def run(args, out, resume):
    candidate_settings(args.candidate_option)
    plan = recipe(args.version, args.suite)
    if args.suite == "mixing":
        require(set(args.candidate_option) <= {"stream-fixed", "checked-fixed"},
                "Only fixed streaming may accompany the mixing diagnostic")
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
        stored = getattr(args, "_stored", None) or Stored(args.reuse_upstream, digest(plan), expected)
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
    match_conditions(descriptions, environments, out, resume)
    engine = engine_files()
    plan.update(reference=args.reference, expected=expected, target=target, builds=descriptions,
                started=datetime.now(timezone.utc).isoformat(), environments=environments,
                engine=engine, recipe_id=digest(plan))
    if args.candidate_option:
        plan["candidate_options"] = sorted(args.candidate_option)
    if stored:
        plan["reused"] = stored.identity
    sources, templates, anchors = {}, {}, {}
    for case in plan["cases"]:
        if "input" in case:
            text = standard_input(case)
            name, identity = generator_id(text)
            require(sources.setdefault(name, text) == text, "Ambiguous Standard input")
            case.update(generation=name, standard_id=identity)
        for key in ("backflow", "expert"):
            if key in case:
                directory = ROOT / "test/python/data" / case[key]
                engine[str(directory.relative_to(ROOT))] = tree_digest(directory)
    for name, identity in analysis_tools(builds["candidate"]).items():
        key = "tool/" + name
        if stored:
            historical = getattr(stored, "engine", {})
            require(historical.get(key, identity) == identity, "Stored analysis executable differs")
        engine[key] = identity

    verify_only = (resume and getattr(args, "action", None) == "auto"
                   and (out / "completed.json").exists())
    journal = Journal(out, plan, resume, verify_only=verify_only)
    for case in plan["cases"]:
        print("Running " + case["name"], file=sys.stderr, flush=True)
        try:
            name = case.get("generation")
            if name and name not in templates:
                templates[name] = generate(out, sources[name], builds, plan, journal, name,
                                           case["standard_id"], stored)
            simulations(out, case, templates.get(name), builds, plan, journal, anchors, stored)
            if plan["suite"] != "scaling" and "dimer" not in case:
                anchors.clear()
        except (OSError, ValueError, RuntimeError, AssertionError, KeyError,
                subprocess.CalledProcessError) as exc:
            # A failed replay must leave the original evidence untouched.
            if resume and not journal.measuring:
                raise
            case["failure"] = str(exc)
            print(f"{case['name']} failed: {exc}", file=sys.stderr)
            checkpoint(out / "plan.json", plan)
            if resume:
                raise
    journal.finish()
    for arm, build in builds.items():
        require(descriptions[arm] == describe_build(build, environments, system, pins[arm]), "Build changed during run")
    require(system == hardware(), "Environment changed during run")
    if verify_only:
        return
    finish(out, plan)


def finish(out, plan):
    if "finished" not in plan:
        plan.update(finished=datetime.now(timezone.utc).isoformat(),
                    trials_digest=sha256_file(out / "trials.jsonl"))
        checkpoint(out / "plan.json", plan)
    checkpoint(out / "completed.json", dict(plan_digest=sha256_file(out / "plan.json")))

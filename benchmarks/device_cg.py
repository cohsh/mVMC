"""Time CPU and CUDA measurements and SR trajectories in independent solver processes."""
from collections import Counter
from datetime import datetime, timezone
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from campaign import (configured, engine_files, environment, finish, match_conditions, prepare_template,
                      simulations, solver_command, stage_solver_input, timed)
from history import archived, verify_streams
from metadata_schema import load_unique
from observables import trajectory
from regression import (HOP_COUNTS, cmake_enabled, cmake_fields, cuda_sr, hop_transfer_fields,
                        measurement_steps_key, sha256_file, sr_solvers)
from environment import hardware, placement
from provenance import check_toolkit, describe_build, digest, require, toolkit
from report import positive
from results import (ARMS, NumericalMismatch, budget, check_pairs, combine, dispersion, ratios,
                     recorded_pairs, recorded_plan, summarize_arm)
from run_checkpoint import Journal, analysis_tools, checkpoint, exclusive
from workloads import prepare, recipe


def selection(size, diagonal, *, gram=None, chains=None):
    ensemble = chains is not None
    plan = recipe("v2", "standard" if size == 6 and not ensemble else "large")
    identity = digest(plan)
    training = ensemble and getattr(gram, "optimize", False)
    fixed = not (gram.sr or training) if ensemble else getattr(gram, "fixed", False)
    if fixed:
        case, = [c for c in plan["cases"] if c["stage"] == "measurement"]
        case["check_counters"] = True
    else:
        case, = [c for c in plan["cases"] if c["stage"] == "optimization" and
                 c["fields"]["NSRCG"] == (0 if ensemble else 1)]
    if size >= 12 or ensemble:
        case["standard"].update(L=size, W=size, Lsub=size, Wsub=size, nelec=size**2)
        case["expect"].update(Nsite=size**2, electrons=size**2, NPara=size**2 * (3 * size**2 + 1) // 2)
        if not fixed and not ensemble:
            case["fields"]["NSROptCGMaxIter"] = 0
        suffix = "cg"
    if diagonal and not fixed and not ensemble:
        case["fields"]["NSRCG"] = 2
    if gram:
        require(min(gram.samples, gram.threads, gram.blas_threads) > 0,
                "Expected positive sample and thread counts")
        case["fields"]["NVMCSample"] = gram.samples
        case["threads"] = gram.threads
        suffix = "gram"
        plan["policy"]["blas_threads"] = gram.blas_threads
        if ensemble:
            require(chains > 0 and gram.samples % chains == 0,
                    "Each chain count must be positive and divide the sample count")
            plan["chains"] = chains
            case["fields"].update(NSPGaussLeg=1, NStore=0, NExUpdatePath=0, NVMCWarmUp=32)
            case["expect"]["NQPFull"] = 1
            suffix = "fixed-chains" if fixed else "sr-chains"
            require(training or size <= 12, "Larger chain grids require --optimize")
            if training:
                from hubbard_sr import configure
                configure(case, gram, chains)
                suffix = "optimization"
            else:
                require(getattr(gram, "training_seed", None) is None and
                        not getattr(gram, "ordered_sr", None), "Training options require --optimize")
            if getattr(gram, "all_one_body", False):
                require(fixed, "--all-one-body requires a fixed state")
                case["all_one_body"] = True
            if getattr(gram, "energy_se", None) is not None:
                require(fixed, "--energy-se requires a fixed state")
                case["targets"] = dict(energy=positive(gram.energy_se, "total energy SE target"))
        elif not fixed:
            plan["cuda_gram"] = dict(MVMC_SR_FIXED_SUM="1", MVMC_SR_GRAM_REFINE="1")
        if not ensemble and hasattr(gram, "phase"):
            previous = getattr(gram, "previous_build", None)
            plan["hops"] = dict(phase=gram.phase, control="previous" if previous else gram.control)
            suffix = "fixed-hops" if fixed else "hops"
    if size >= 12 or gram:
        case["name"] = case["workload"] = f"hubbard-{size}x{size}-{suffix}"
    if size >= 12 or diagonal or gram:
        # Derived experiments must never stand in for a fixed CPU suite.
        suite = "cuda-chains" if ensemble else "cuda-hops" if fixed else "cuda-sr"
        plan.update(suite=suite, cases=[case])
        identity = digest(plan)
    plan.update(cases=[case], recipe_id=identity)
    if not fixed:
        plan["cuda_sr"] = "v2"
    return plan


def hop_build(build):
    # Compare path-bearing flags locally without embedding them in the report.
    options = cmake_fields(build, {"MVMC_CUDA_HOPS", "PFAFFIAN_BLOCKED", "MVMC_CUDA_ORDERED",
                                   "CMAKE_CUDA_COMPILER", "CMAKE_CUDA_ARCHITECTURES",
                                   "CMAKE_CUDA_FLAGS", "CMAKE_CUDA_FLAGS_RELEASE"})
    require(cmake_enabled(options.get("MVMC_CUDA_HOPS", "OFF")),
            "Hop comparison requires MVMC_CUDA_HOPS=ON")
    require(not cmake_enabled(options.get("PFAFFIAN_BLOCKED", "OFF")),
            "Use immediate updates for the paired hop comparison")
    return options


def measure(args, out):
    options = args if hasattr(args, "samples") else None
    if args.action != "cuda-chains":
        return measure_case(args, out, selection(args.size, args.diagonal, gram=options))
    counts = args.chains
    require(counts and len(counts) == len(set(counts)), "Expected distinct chain counts")
    plans = [selection(args.size, False, gram=args, chains=count) for count in counts]
    request = dict(counts=counts, recipes=[plan["recipe_id"] for plan in plans], toolkit=toolkit()[1])
    manifest = out / "sweep.json"
    # The enclosing exclusive() holds an empty lock file. Each count owns
    # its own trial journal so an interruption cannot mix different grids.
    lock = out / "trials.jsonl"
    require(not lock.stat().st_size, "Expected a chain sweep directory")
    if manifest.exists():
        require(args.resume and not manifest.is_symlink() and load_unique(manifest) == request,
                "Changed chain sweep")
    else:
        require(set(out.iterdir()) == {lock}, "Missing chain sweep manifest")
        checkpoint(manifest, request)

    summary = out / "chains.json"
    require(not summary.is_symlink(), "Unexpected chain summary link")
    completed = load_unique(summary) if summary.exists() else None
    result = dict(counts=counts, runs={}, status="invalid")
    conditions = None
    for plan in plans:
        label = str(plan["chains"])
        directory = out / ("chains-" + label)
        require(not directory.is_symlink(), "Unexpected link in chain sweep")
        if completed is not None:
            require((directory / "completed.json").is_file(), "Missing completed chain trials")
        directory.mkdir(mode=0o700, exist_ok=args.resume)
        with exclusive(directory, args.resume):
            row = measure_case(args, directory, plan)
        case, = plan["cases"]
        identity = digest([plan["build"], plan["ordinal"], plan["engine"],
                           case["inputs"], case["placement"]])
        if conditions is None:
            conditions = identity
        require(conditions == identity, "Chain sweep inputs, build or placement differ")
        result["runs"][label] = row
    result["status"] = combine([row["status"] for row in result["runs"].values()])
    if completed is not None:
        require(digest(result) == digest(completed), "Chain sweep report differs from verified trials")
    else:
        checkpoint(summary, result)
    return result


def measure_case(args, out, plan):
    build = args.build.resolve()
    builds = dict.fromkeys(ARMS, build)
    case, = plan["cases"]
    environments = {}
    system = hardware()
    visible = os.environ.get("CUDA_VISIBLE_DEVICES")
    require(visible.isdecimal() if visible is not None else system["visible_gpus"] == 1,
            "Expose one GPU using a single numeric CUDA ordinal")
    description = describe_build(build, environments, system, args.pin, cuda=True)
    plan.update(build=description, environments=environments, engine=engine_files(),
                started=datetime.now(timezone.utc).isoformat(),
                ordinal=int(visible) if visible is not None else 0)
    validation = args.action == "cuda-sr-validate"
    if plan.get("hops") or plan.get("chains"):
        options = hop_build(build)
    if plan.get("chains") and case["stage"] == "measurement":
        series = analysis_tools(build).get("mvmc_series")
        require(series, "Build mvmc_series before comparing fixed-state chains")
        plan["engine"]["tool/mvmc_series"] = series
    if plan.get("hops"):
        if args.previous_build:
            previous = builds["base"] = args.previous_build.resolve()
            require(previous != build, "Expected two different builds")
            require(hop_build(previous) == options, "Different CUDA build settings")
            plan["previous"] = describe_build(previous, environments, system, args.previous_pin,
                                              cuda=True)
            match_conditions(dict(base=plan["previous"], candidate=description),
                             environments, out, args.resume)
        else:
            require(not args.previous_pin, "Use --previous-pin with --previous-build")
    if validation:
        options = cmake_fields(build, {"MVMC_CUDA_ORDERED"})
        require(cmake_enabled(options.get("MVMC_CUDA_ORDERED", "OFF")),
                "Validation requires a build with MVMC_CUDA_ORDERED=ON")
        plan["unit_tolerance"] = args.unit_tol
    verify = args.resume and (out / "completed.json").exists()
    if not validation:
        journal = Journal(out, plan, args.resume, verify_only=verify)
    with TemporaryDirectory(dir=out) as tmp:
        template = Path(tmp)
        if not (out / case["name"]).exists():
            prepare_template(build, template, case, plan["policy"])
        if validation:
            result = validate_products(build, out, plan, template)
        else:
            simulations(out, case, template, builds, plan, journal, {}, None)
            journal.finish()
    require(system == hardware() and
            description == describe_build(build, environments, system, args.pin, cuda=True),
            "Device benchmark conditions changed")
    if "tool/mvmc_series" in plan["engine"]:
        require(plan["engine"]["tool/mvmc_series"] == analysis_tools(build).get("mvmc_series"),
                "Changed series analysis tool")
    if "previous" in plan:
        require(options == hop_build(build) == hop_build(previous) and
                plan["previous"] == describe_build(previous, environments, system, args.previous_pin,
                                                   cuda=True), "Previous GPU control changed")
    if validation:
        checkpoint(out / "plan.json", plan)
        checkpoint(out / "validation.json", result)
        return result
    if not verify:
        finish(out, plan)
    result = summarize(recorded_plan(out), list(recorded_pairs(out)))
    checkpoint(out / "device.json", result)
    return result


def validate_products(build, out, plan, template):
    """Isolate the reduction order without changing the fixed-work controls."""
    case, = plan["cases"]
    seed, = case["seeds"]
    env = environment(plan["policy"], case["threads"])
    with configured(env):
        job = prepare(case, seed, out / f"input-{seed}", template, build)
    case["inputs"] = [job]
    verify_streams(archived(), plan, case)

    def solve(label, **settings):
        work = out / label
        stage_solver_input(out, seed, work, {seed: job})
        timed(work, solver_command(build), dict(env, **settings))
        host = placement(case, [(work / "run.log").read_text()], plan["policy"], job["settings"], [])
        require(host == plan.setdefault("host_placement", host), "Different host placement")
        return work

    # The sample-space solve uses a different factorization of the same
    # shifted system. Only the first update has a common starting state.
    sample = solve("sample", MVMC_SR_SOLVER="sample")
    reference = sr_solvers(sample)
    require(reference.get("counts") == {"sample": case["fields"]["NSROptItrStep"]},
            "Sample-space reference unavailable")
    profiles = {}
    deviations = {}
    solutions = {}
    version = plan["cuda_sr"]
    for ordered, name in ((False, "blas"), (True, "ordered")):
        locations, reports = {}, {}
        for arm, switch in (("cpu", "0"), ("gpu", "benchmark"), ("probe", "1")):
            label = f"{name}-{arm}"
            work = solve(label, MVMC_CUDA_SR=switch, MVMC_SR_ORDERED=str(int(ordered)),
                         MVMC_SR_UNIT_TOL=str(int(plan["unit_tolerance"])))
            reports[arm] = cuda_sr(work)
            expected = case["fields"]["NSROptItrStep"] if plan["unit_tolerance"] else 0
            require(len(reports[arm].get("rhs_scales", [])) == expected,
                    "Requested CG tolerance mode was not observed")
            locations[arm] = work
            if arm != "probe":
                comparison = trajectory(sample, work, version)
                first = comparison["state_differences"]["pre_update"]
                require(comparison["same_initial_records"], "Different starting state or first sample")
                deviations[label] = first["after_first_step"]
                # Factorization has no CG iterations. Compare every saved
                # state, energy moment and sampling counter at fixed tolerance.
                errors = {k: comparison["errors"][k]
                          for k in ("energies", "parameters", "pre_update")}
                counter = comparison["first_counter_difference"]
                solutions[label] = dict(errors=errors, first_counter_difference=counter,
                                        matches=counter is None and all(
                                            e["first_row"] is None for e in errors.values()))
        profile = compare_profile(case, locations, reports, version, ordered)
        profile["sample_agreement"] = all(solutions[f"{name}-{a}"]["matches"] for a in ("cpu", "gpu"))
        profiles[name] = profile
    control = trajectory(out / "blas-cpu", out / "ordered-cpu", version)
    original = trajectory(out / "blas-cpu", out / "ordered-gpu", version)
    matches = (all(p["matches"] and p["sample_agreement"] for p in profiles.values()) and
               control["matches"] and original["matches"])
    return dict(input_id=job["input_id"], profiles=profiles, cpu_order_change=control,
                ordered_gpu_against_blas_cpu=original, sample_space=reference,
                unit_tolerance=plan["unit_tolerance"],
                first_update_against_sample_space=deviations, sample_trajectories=solutions,
                status="matched" if matches else "inconclusive")


def compare_profile(case, locations, reports, version, ordered):
    """A replay can explain drift but cannot certify an independent solve."""
    steps = case["fields"]["NSROptItrStep"]
    require(all(r.get("ordered_steps", 0) == (steps if ordered else 0)
                for r in reports.values()), "Requested SR product order was not observed")
    require(reports["cpu"]["mode"] == "unreported", "Unexpected device activity on CPU")
    if ordered:
        require(len({r["lanes"] for r in reports.values()}) == 1, "Different reduction widths")
    gpu = reports["gpu"]
    probe = reports["probe"]
    complete = (gpu.get("device_steps") == steps and "steps" in probe and
                len(probe["steps"]) == steps and
                all("first_product" in s and s["result"] in ("accepted", "trajectory")
                    for s in probe["steps"]))
    for report in (gpu, probe):
        check_product_mode(case, report)
    comparison = trajectory(locations["cpu"], locations["gpu"], version)
    outputs = ("zvo_out_001.dat", "zvo_var_001.dat", "zvo_SRinfo.dat", "zqp_opt.dat")
    hashes = {name: [sha256_file(directory / "output" / f) for f in outputs]
              for name, directory in locations.items()}
    replay = trajectory(locations["cpu"], locations["probe"], version)
    require(replay["matches"] and hashes["cpu"] == hashes["probe"],
            "Verification replay changed CPU output")
    identical = hashes["cpu"] == hashes["gpu"]
    matched = complete and comparison["matches"]
    if ordered:
        matched = (matched and identical and probe["matched"] == steps and
                   all(s["first_product"]["max_abs"] == 0 for s in probe["steps"]))
    return dict(matches=matched, independent=comparison, identical_files=identical,
                complete=complete, execution=reports)


def check_product_mode(case, trial):
    for step in trial.get("steps", []):
        if "scaled" in step:
            require(step["scaled"] == (case["fields"]["NSRCG"] == 2) and
                    step["parts"] == 1 + case["expect"]["complex_arithmetic"],
                    "Unexpected GPU preconditioner or scalar type")


def hop_steps(pair, run, steps):
    """Require actual offload in every requested phase, including warmup."""
    left, right = (pair[arm]["hops"] for arm in ARMS)
    native = run["control"] == "native"
    require((left["mode"] == "unreported") == native, "Unexpected hop control")
    if right["mode"] == "unreported":
        return 0
    ok = [True] * steps
    for phase in ("sample", "measure"):
        requested = run["phase"] in ("both", phase)
        backend = "device" if requested else "host"
        require(len(right[phase]) == steps and (native or len(left[phase]) == steps),
                "Incomplete hop comparison")
        for i, row in enumerate(right[phase]):
            if row[backend] != row["calls"] or (requested and not row["device"]):
                ok[i] = False
            if not native:
                control = left[phase][i]
                expected = backend if run["control"] == "previous" else "host"
                if control[expected] != control["calls"] or any(
                        row[k] != control[k] for k in ("calls", "terms", "skipped")):
                    ok[i] = False
    return sum(ok)


def device_summary(plan, pairs, steps, complete, reasons, gpu_arms=("candidate",)):
    """Apply the same numerical and timing checks to all paired device trials."""
    case, = plan["cases"]
    try:
        check_pairs(plan, case, pairs)
    except NumericalMismatch as error:
        reasons.append(str(error))
    for pair in pairs:
        if case["stage"] == "measurement":
            if pair["base"]["counters_id"] != pair["candidate"]["counters_id"]:
                reasons.append("Different sampling counters")
        elif not pair["trajectory"]["matches"]:
            reasons.append("Different trajectories")
    groups = [[p] for p in pairs if p["round"] >= 0]
    arms = {arm: summarize_arm(case, groups, arm) for arm in ARMS}
    base, candidate = arms.values()
    if len(set(base["proposals"] + candidate["proposals"])) != 1:
        reasons.append("Different proposal counts")
    base["placement"] = case["placement"]
    for arm in gpu_arms:
        arms[arm]["placement"] = dict(case["placement"], gpu_count=1 if complete else "unknown",
                                      gpu_assignment=[0] if complete else [])
    result = dict(name=case["name"], arms=arms, status="inconclusive", wall_ratio=None,
                  device_steps=complete, expected_steps=len(groups) * steps,
                  reasons=sorted(set(reasons)), convergence="undetermined",
                  input_id=case["inputs"][0]["input_id"], revision=plan["build"]["revision"])
    if not reasons:
        result["wall_ratio"], result["host_memory_reduction"] = ratios(base, candidate)
        timing = budget(base["wall"]["values"], candidate["wall"]["values"],
                        plan["policy"]["relative_time_budget"], paired=True)
        result.update(status=timing["status"], time_check=timing)
    return result


def summarize(plan, pairs):
    check_toolkit(plan)
    if "chains" in plan:
        from chain_analysis import summarize_chains
        return summarize_chains(plan, pairs)
    case, = plan["cases"]
    reasons = []
    fields = case["fields"]
    steps = fields[measurement_steps_key(fields)]
    gram = plan.get("cuda_gram")
    hops = plan.get("hops")
    completed = 0
    for pair in pairs:
        if hops:
            count = hop_steps(pair, hops, steps)
            if count != steps:
                reasons.append("Incomplete hop execution")
            if pair["round"] >= 0:
                completed += count
            if case["stage"] == "measurement":
                continue
        if gram:
            for arm, backend in (("base", "cpu"), ("candidate", "cpu" if hops else "device")):
                runs = pair[arm]["solver"].get("gram_steps", [])
                if len(runs) != steps or any(
                        r.get("gram") != backend or r["method"] != "sample" or
                        r["order"] != case["fields"]["NVMCSample"] * (1 + case["expect"]["complex_arithmetic"])
                        for r in runs):
                    reasons.append("Incomplete Gram execution")
            continue
        require(pair["base"]["cuda_sr"]["mode"] == "unreported", "GPU active in CPU control")
        trial = pair["candidate"]["cuda_sr"]
        if trial.get("device_steps") != steps or trial["cg"]["failed_or_retried"]:
            reasons.append("Incomplete GPU execution")
        check_product_mode(case, trial)
    scored = [p for p in pairs if p["round"] >= 0]
    if hops:
        complete = completed
    elif gram:
        attempts = [s for p in scored for s in p["candidate"]["solver"].get("gram_steps", [])]
        key = "gram"
        complete = sum(s.get(key) == "device" for s in attempts)
    else:
        trials = [p["candidate"]["cuda_sr"] for p in scored]
        complete = sum(t.get("device_steps", 0) for t in trials)
        attempts = [step for trial in trials for step in trial.get("steps", [])]
        key = "result"
    previous = hops and hops["control"] == "previous"
    gpu_arms = ARMS if previous else ("candidate",)
    result = device_summary(plan, pairs, steps, complete, reasons, gpu_arms)
    arms = result["arms"]
    if gram:
        for arm, summary in arms.items():
            reports = [p[arm]["solver"].get("gram_steps", []) for p in scored]
            if all(len(rows) == steps and all("gram" in s for s in rows) for rows in reports):
                summary["gram_seconds"] = dispersion(
                    [sum(s["gram_seconds"] for s in rows) for rows in reports], stage=True)
                summary["max_workspace_bytes"] = max(s["workspace_bytes"] for rows in reports for s in rows)
    if hops:
        for arm in gpu_arms:
            # Older controls may predate transfer counters. Never infer
            # their traffic or mix schemas within a single build.
            reports = [p[arm]["hops"] for p in pairs]
            if not previous:
                reports.extend(p["base"]["hops"] for p in pairs)
            counters = HOP_COUNTS + hop_transfer_fields(reports)
            for phase in ("sample", "measure"):
                rows = [s for p in scored for s in p[arm]["hops"].get(phase, [])]
                if rows:
                    totals = {k: sum(r[k] for r in rows) for k in counters}
                    totals["max_workspace_bytes"] = max(r["workspace_bytes"] for r in rows)
                    arms[arm].setdefault("hops", {})[phase] = totals
        if previous:
            result["previous_revision"] = plan["previous"]["revision"]
        result.update(hops=hops, outcomes=dict(completed=complete, incomplete=result["expected_steps"]-complete))
    else:
        residuals = [s["residual"] for s in attempts if s.get(key) == "device"]
        result.update(outcomes=dict(Counter(s.get(key, "skipped") for s in attempts)),
                      max_device_residual=max(residuals, default=None))
    return result

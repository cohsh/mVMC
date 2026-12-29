"""Time the CPU and CUDA SR-CG trajectories in independent solver processes."""
from collections import Counter
from datetime import datetime, timezone
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from campaign import configured, engine_files, environment, finish, simulations
from check_input import check
from environment import hardware
from provenance import describe_build, digest, require
from results import (ARMS, NumericalMismatch, budget, check_pairs, ratios, recorded_pairs,
                     recorded_plan, summarize_arm)
from run_checkpoint import Journal, checkpoint
from workloads import recipe, standard_input


def selection(size, diagonal):
    plan = recipe("v2", "standard" if size == 6 else "large")
    identity = digest(plan)
    case, = [c for c in plan["cases"] if c["fields"]["NSRCG"] == 1]
    if size == 12:
        case["standard"].update(L=size, W=size, Lsub=size, Wsub=size, nelec=size**2)
        case["expect"].update(Nsite=size**2, electrons=size**2, NPara=31176)
        case["fields"]["NSROptCGMaxIter"] = 0
        case["name"] = case["workload"] = "hubbard-12x12-cg"
    if diagonal:
        case["fields"]["NSRCG"] = 2
    if size == 12 or diagonal:
        # Derived experiments must never stand in for a fixed CPU suite.
        plan.update(suite="cuda-sr", cases=[case])
        identity = digest(plan)
    plan.update(cases=[case], recipe_id=identity, cuda_sr="v2")
    return plan


def measure(args, out):
    build = args.build.resolve()
    plan = selection(args.size, args.diagonal)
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
    verify = args.resume and (out / "completed.json").exists()
    journal = Journal(out, plan, args.resume, verify_only=verify)
    with TemporaryDirectory(dir=out) as tmp:
        template = Path(tmp)
        if not (out / case["name"]).exists():
            standard = template / "StdFace.def"
            standard.write_text(standard_input(case))
            with configured(environment(plan["policy"], case["threads"])):
                require(check(build, template, standard=standard)["status"] == "passed",
                        "Failed to generate a valid SR-CG template")
        simulations(out, case, template, dict.fromkeys(ARMS, build), plan, journal, {}, None)
    journal.finish()
    require(system == hardware() and
            description == describe_build(build, environments, system, args.pin, cuda=True),
            "Device benchmark conditions changed")
    if not verify:
        finish(out, plan)
    result = summarize(recorded_plan(out), list(recorded_pairs(out)))
    checkpoint(out / "device.json", result)
    return result


def summarize(plan, pairs):
    case, = plan["cases"]
    reasons = []
    try:
        check_pairs(plan, case, pairs)
    except NumericalMismatch as error:
        reasons.append(str(error))
    steps = case["fields"]["NSROptItrStep"]
    for pair in pairs:
        require(pair["base"]["cuda_sr"]["mode"] == "unreported", "GPU active in CPU control")
        trial = pair["candidate"]["cuda_sr"]
        if trial.get("device_steps") != steps or trial["cg"]["failed_or_retried"]:
            reasons.append("Incomplete GPU execution")
        for step in trial.get("steps", []):
            if step["result"] == "device":
                require(step["scaled"] == (case["fields"]["NSRCG"] == 2) and
                        step["parts"] == 1 + case["expect"]["complex_arithmetic"],
                        "Unexpected GPU preconditioner or scalar type")
        if not pair["trajectory"]["matches"]:
            reasons.append("Different trajectories")
    scored = [p for p in pairs if p["round"] >= 0]
    groups = [[p] for p in scored]
    arms = {arm: summarize_arm(case, groups, arm) for arm in ARMS}
    base, candidate = arms.values()
    if len(set(base["proposals"] + candidate["proposals"])) != 1:
        reasons.append("Different proposal counts")
    trials = [p["candidate"]["cuda_sr"] for p in scored]
    complete = sum(t.get("device_steps", 0) for t in trials)
    attempts = [step for trial in trials for step in trial.get("steps", [])]
    residuals = [step["residual"] for step in attempts if step["result"] == "device"]
    base["placement"] = case["placement"]
    candidate["placement"] = dict(case["placement"], gpu_count=1 if complete else "unknown",
                                  gpu_assignment=[0] if complete else [])
    result = dict(name=case["name"], arms=arms, status="inconclusive", wall_ratio=None,
                  device_steps=complete, expected_steps=len(scored) * steps,
                  outcomes=dict(Counter(s["result"] for s in attempts)),
                  max_device_residual=max(residuals, default=None),
                  reasons=sorted(set(reasons)), convergence="undetermined",
                  input_id=case["inputs"][0]["input_id"], revision=plan["build"]["revision"])
    if not reasons:
        result["wall_ratio"], result["host_memory_reduction"] = ratios(base, candidate)
        timing = budget(base["wall"]["values"], candidate["wall"]["values"],
                        plan["policy"]["relative_time_budget"], paired=True)
        result.update(status=timing["status"], time_check=timing)
    return result

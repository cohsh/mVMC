"""A real half-filled Hubbard training trajectory, separate from the fixed CPU suites."""
from math import isqrt

import numpy as np

from provenance import require
from regression import parse_norbitalidx


SIZES = (12, 14, 16)
CHECKPOINTS = (0, 72, 120)
OBSERVERS = 48
INITIAL_WARMUP = 256


def ordered_arms(case):
    """The CUDA-only experiment keeps the ordinary host as the performance control."""
    mode = case.get("training", {}).get("ordered")
    return dict(base=mode in ("dense", "parameter"), candidate=bool(mode))


def configure(case, args, chains):
    require(args.size in SIZES and not args.sr, f"--optimize requires size in {SIZES} and excludes --sr")
    seed = getattr(args, "training_seed", None)
    if seed is not None:
        require(0 < seed <= 2**31 - chains, "Invalid training seed range")
        case["seeds"] = [seed]
    case["standard"].update(Lsub=2, Wsub=2)
    case.update(add={"phase0": 180}, training=dict(field=1.0, noise=1.e-4))
    case["fields"].update(NSROptItrStep=120, NSROptItrSmp=1, NStore=1, DSROptStepDt=0.02)
    # Four up-spin origins in the subcell, one orbital per displacement.
    # Reflection classes exclude the origin, replaced by one on-site term.
    case["expect"]["NPara"] = 4*args.size**2 + (args.size//2 + 1)**2
    if getattr(args, "ordered_sr", None):
        case["training"]["ordered"] = args.ordered_sr
        if args.ordered_sr == "parameter":
            case["fields"]["NSRCG"] = 2


def occupied_product(directory, lattice, field):
    """Multiply occupied projectors for opposite staggered fields on the signed hopping graph."""
    n = lattice.nsite
    kinetic = np.zeros((2, n, n))
    for i, s, j, t, value, imag in np.loadtxt(directory / "trans.def", skiprows=5):
        require(s == t and not imag, "Expected real spin-conserving hopping")
        kinetic[int(s), int(i), int(j)] -= value
    h, partner = kinetic
    require(np.array_equal(h, h.T) and np.array_equal(h, partner), "Inconsistent spin sectors")
    staggered = np.diag([(-1)**sum(lattice.coordinates(i)) for i in range(n)])
    result = np.eye(n)
    for mass in (-field, field):
        levels, vectors = np.linalg.eigh(h + mass * staggered)
        require(levels[n//2-1] < 0 < levels[n//2], "Gapless starting determinant")
        occupied = vectors[:, :n//2]
        result = result @ (occupied @ occupied.T)
    return result


def initialize(directory, case):
    """Use the generated signed orbital map and one Jastrow class per reflected displacement."""
    from grandcanonical_ap_oracle import AP, P, Lattice, jastrow_classes
    from nbodyg_exact_oracle import write_initial
    from runtest_bf import write_orbital_opt_flags
    from runtest_varbin import write_def

    size = case["standard"]["L"]
    lattice = Lattice((size, size), (AP, P))
    n = lattice.nsite
    write_def(directory, "gutzwilleridx.def", "NGutzwillerIdx", 1,
              [f"{i} 0" for i in range(n)] + ["0 1"], 0)
    classes, count = jastrow_classes(lattice)
    # Number by first encounter. Fix the longest displacement to remove
    # the constant shift of the pair interaction at fixed particle number.
    order = {}
    rows = [f"{i} {j} {order.setdefault(label, len(order))}" for (i, j), label in classes.items()]
    fixed = order[classes[0, lattice.site((size//2, size//2))]]
    rows.extend(f"{i} {int(i != fixed)}" for i in range(count))
    write_def(directory, "jastrowidx.def", "NJastrowIdx", count, rows, 0)
    path = directory / "orbitalidx.def"
    total = parse_norbitalidx(path)
    pairs = occupied_product(directory, lattice, case["training"]["field"])
    values = np.full(total, np.nan)
    mapping = np.loadtxt(path, dtype=int, skiprows=5, max_rows=n*n)
    require(mapping.shape == (n*n, 4), "Incomplete signed orbital map")
    for i, j, slot, sign in mapping:
        require(0 <= i < n and 0 <= j < n and 0 <= slot < total and abs(sign) == 1,
                "Invalid orbital entry")
        value = sign * pairs[i, j]
        require(np.isnan(values[slot]) or abs(values[slot] - value) < 1.e-10,
                "Initial pair matrix violates a signed orbital tie")
        if np.isnan(values[slot]):
            values[slot] = value
    require(np.isfinite(values).all(), "Unmapped orbital")
    write_orbital_opt_flags(path, n, total, 1)
    rng = np.random.Generator(np.random.PCG64(case["orbital_seed"]))
    values += case["training"]["noise"] * rng.normal(size=total)
    write_initial(directory, [0.] * (1 + count) + list(values))


def progress(points, sites):
    """Apply per-site energy criteria to independent frozen-state ensembles."""
    from math import hypot
    if not all(point["reached"] for point in points):
        return dict(status="inconclusive", reasons=["Unresolved sampling or energy error"])
    first, middle, last = points
    # Conservative screening margins in units of estimated standard error.
    # These limits describe this fixture alone.
    def margin(point):
        return 2.4 * hypot(point["se"], last["se"])

    improvement = (first["mean"] - last["mean"] - margin(first)) / sites
    shift = (abs(middle["mean"] - last["mean"]) + margin(middle)) / sites
    reasons = []
    if improvement <= .04:
        reasons.append("Insufficient energy decrease")
    if shift > .003:
        reasons.append("Late energy change unresolved or too large")
    if (last["mean"] + 2.4 * last["se"]) / sites > -.84:
        reasons.append("Final energy target unresolved")
    return dict(status="inconclusive" if reasons else "plateau", reasons=reasons,
                improvement_lower=improvement, late_shift_upper=shift)


def observation_budget(sites, samples, warmup):
    """Validate the per-bin budget before starting either observation arm."""
    require(warmup >= INITIAL_WARMUP, "Do not shorten the checkpoint warmup")
    require(samples > 0 and samples % OBSERVERS == 0, "Expected equal nonempty walker budgets")
    require((samples + OBSERVERS*warmup)*sites < 2**31, "Checkpoint proposal count overflow")
    return dict(NVMCSample=samples, NVMCWarmUp=warmup)


def frozen(build, source, work, step, seed, budget, backend):
    """Remeasure one checkpoint with new random streams outside all optimization timings."""
    from campaign import environment, host_chain_settings, solver_command, timed
    from chain_analysis import energy_precision
    from observables import observe
    from regression import chain_reports, modpara_values, update_modpara
    from workloads import copy_input, input_files, recipe, select_operators

    plan = recipe("v2", "large")
    case, = (c for c in plan["cases"] if c["stage"] == "measurement")
    copy_input(source, work)
    if step:
        out = source / "output"
        # Row k+1 contains the normalized state after k updates.
        text = ((out / "zqp_opt.dat").read_text() if step == 120 else
                (out / "zvo_var_001.dat").read_text().splitlines()[step] + "\n")
        (work / "initial.def").write_text(text)
    select_operators(case, work)
    case["fields"].update(budget, RndSeed=seed, NSPGaussLeg=1)
    update_modpara(work / "modpara.def", case["fields"], require_existing=True)
    env = dict(environment(plan["policy"], 48), **host_chain_settings(OBSERVERS, case, 0))
    env["MVMC_CHAIN_BACKEND"] = backend
    cost = timed(work, solver_command(build), env)
    tools = build / "tool"
    report = chain_reports(work, OBSERVERS, series_tool=tools / "mvmc_series")
    require(all(row["backend"] == backend for row in report["steps"]), "Unexpected checkpoint backend")
    data, arrays = observe(case, work, tools, None, False, seed)
    sites = int(modpara_values(work / "modpara.def")["Nsite"])
    stats = energy_precision(report, cost["wall_seconds"], plan["policy"], True, target=.001*sites)
    require(abs(stats["mean"] - data["means"]["energy"]) < 1.e-8, "Inconsistent energy traces")
    arrays["local_energy"] = np.asarray(report["energy"])
    return dict(step=step, input_files=input_files(work), means=data["means"], precision=stats,
                counters=report["steps"]), arrays


def matched_trial(cpu, gpu, description, count):
    """Link the first scored pair to its immutable timing record when present."""
    from device_cg import summarize
    from provenance import digest
    from results import recorded_pairs, recorded_plan
    from run_checkpoint import tree_digest
    from workloads import input_files

    root = cpu.parent.parent
    if not any((path.parent.parent / "plan.json").exists() for path in (cpu, gpu)):
        return None
    plan = recorded_plan(root)
    case, = plan["cases"]
    require(plan["suite"] == "cuda-chains" and case.get("training") and plan["chains"] == count,
            "Expected a training journal")
    require(plan["build"] == description, "Different training and observer builds")
    pairs = list(recorded_pairs(root))
    result = summarize(plan, pairs)
    require(not result["reasons"] and result["device_steps"] == result["expected_steps"],
            "Unverified training comparison")
    first, = (pair for pair in pairs if pair["round"] == 0)
    for arm, path in (("base", cpu), ("candidate", gpu)):
        expected = root / case["name"] / f"0-{first['seed']}-{arm}"
        require(path == expected and tree_digest(path) == first["artifacts"][arm],
                "Changed or mismatched first scored checkpoint")
    require(digest(input_files(cpu)) == first["input_id"], "Changed training input")
    return dict(input_id=first["input_id"], trials=plan["trials_digest"],
                ordered=ordered_arms(case))


def validate(args):
    from tempfile import TemporaryDirectory
    from types import SimpleNamespace
    from campaign import prepare_template, require_solver_unset
    from chain_analysis import same_moves
    from device_cg import selection
    from workloads import input_files, prepare
    from observables import agree, trajectory
    from provenance import describe_build, protocol, save
    from environment import hardware
    from regression import chain_reports, modpara_values

    require_solver_unset()
    build, out = args.build.resolve(), args.out.resolve()
    training = trajectory(args.cpu, args.gpu, "v2")
    require(training["matches"] and training["steps"] == 120, "Need matched 120-step trajectories")
    fields = modpara_values(args.cpu / "modpara.def")
    sites = int(fields["Nsite"])
    size = isqrt(sites)
    require(size in SIZES and size**2 == sites and int(fields["NSROptItrSmp"]) == 1,
            "Expected one final checkpoint of a supported square lattice")
    budget = observation_budget(sites, args.samples, args.warmup)
    first = args.observation_seed
    streams = OBSERVERS * len(CHECKPOINTS)
    require(0 < first <= 2**31 - streams, "Invalid observation seed range")
    environments = {}
    desc = describe_build(build, environments, hardware(), args.pin, cuda=True)
    sources = {"cpu": args.cpu.absolute(), "cuda": args.gpu.absolute()}
    evidence = matched_trial(sources["cpu"], sources["cuda"], desc, args.chains)
    paired_steps = []
    for backend, source in sources.items():
        history = chain_reports(source, args.chains, trace=False)
        require(all(s["backend"] == backend for s in history["steps"]), "Unexpected training backend")
        require(set(history["seeds"]).isdisjoint(range(first, first+streams)), "Reused training seed")
        paired_steps.append(history["steps"])
    orders = [{step.get("ordered", 0) for step in steps} for steps in paired_steps]
    if evidence:
        require(orders == [{int(evidence["ordered"][arm])} for arm in ("base", "candidate")],
                "Training summation modes differ from the paired plan")
    else:
        require(len(orders[0]) == 1 and orders[0] == orders[1], "Different training summation modes")
    require(all(same_moves(a, b, False) for a, b in zip(*paired_steps)), "Different training moves")
    out.mkdir(mode=0o700, parents=True)
    if evidence:
        input_id = evidence["input_id"]
    else:
        options = SimpleNamespace(optimize=True, sr=False, size=size, threads=48, blas_threads=1,
                                  training_seed=int(fields["RndSeed"]), samples=int(fields["NVMCSample"]))
        if int(fields["NSRCG"]) == 2:
            options.ordered_sr = "parameter"
        plan = selection(options.size, False, gram=options, chains=args.chains)
        case, = plan["cases"]
        with TemporaryDirectory(dir=out) as temp:
            from pathlib import Path
            template = Path(temp)
            prepare_template(build, template, case, plan["policy"])
            expected = prepare(case, options.training_seed, template / "input", template, build)
            require(input_files(args.cpu) == expected["files"], "Changed Hubbard training input")
        input_id = expected["input_id"]
    states = {backend: [] for backend in sources}
    errors = {}
    for index, step in enumerate(CHECKPOINTS):
        arrays = {}
        for backend, source in sources.items():
            point, arrays[backend] = frozen(build, source, out / f"{backend}-{step}", step,
                                            first + OBSERVERS*index, budget, backend)
            states[backend].append(point)
        errors[str(step)] = agree(arrays["cpu"], arrays["cuda"], protocol("v2"))
    status = {key: progress([point["precision"] for point in points], sites)
              for key, points in states.items()}
    for cpu, gpu in zip(states["cpu"], states["cuda"]):
        for left, right in zip(cpu["counters"], gpu["counters"]):
            require(same_moves(left, right, True),
                    "Different checkpoint sampling histories")
    passed = (all(item["status"] == "plateau" for item in status.values()) and
              all(error["tolerance_fraction"] <= 1 for block in errors.values()
                  for error in block.values()))
    result = dict(status="plateau" if passed else "inconclusive", arms=status, errors=errors,
                  training_journal=evidence["trials"] if evidence else None)
    save(out / "checkpoints.json", dict(result, states=states, training=training,
                                        observer=desc, environments=environments,
                                        training_input_id=input_id, samples_per_bin=args.samples,
                                        warmup_intervals=args.warmup))
    return result

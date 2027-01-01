"""Plan an experiment from one measured workload. Never promote a build here."""
from metadata_schema import load_unique
from provenance import digest, require, toolkit
from results import ARMS, dispersion, recorded_pairs, recorded_plan, replay, scored_groups, timer_samples
from study import phase_labels


def timer_stages(stage, timers):
    """Rank named timers independently. A nested timer can overlap its parent."""
    main, detail = phase_labels(stage)
    return {name: timers[str(key)] for key, name in {**main, **detail}.items() if str(key) in timers}


def chain_stages(rows):
    """Keep absent timers distinct from a clock reporting zero."""
    timers = {str(key): [row.get(key) for row in rows] for key in set().union(*rows)}
    return timer_stages("measurement", timers)


def rank(wall, stages, proposals=(), attempted=()):
    shared, pin = toolkit()
    usable, excluded = {}, {}
    for name, values in stages.items():
        require(len(values) == len(wall), "Stage and wall lengths differ")
        summary = shared.summarize(values, allow_missing=True)
        if summary is None:
            excluded[name] = "missing"
        elif not summary["min"]:
            excluded[name] = "zero duration"
        else:
            usable[name] = values
    require(usable, "No complete positive stage timings for this workload")
    profile = shared.profile(wall_seconds=wall, stages=usable)
    plan = shared.rank_profiles(cases={"candidate": profile}, proposals=proposals, attempted=attempted)
    return dict(plan["cases"]["candidate"], excluded=excluded, toolkit=pin)


def campaign_samples(directory, name):
    plan = recorded_plan(directory)
    trials = list(recorded_pairs(directory))
    report = replay(plan, trials)
    block, = (b for b in plan["cases"] if b["name"] == name)
    row, = (r for r in report["cases"] if r["name"] == name)
    require(row["status"] != "invalid", "Invalid comparison")
    require(not block.get("concurrent_seeds"), "Concurrent replica work is not elapsed time")
    groups = scored_groups(plan["policy"], [p for p in trials if p["name"] == name])
    samples = timer_samples([[p["candidate"] for p in group] for group in groups])
    return (row["arms"]["candidate"]["wall"]["values"], timer_stages(row["stage"], samples),
            dict(case=name, revision=report["candidate"], source=digest(plan),
                 status=row["status"], reasons=row["reasons"], method=report["method"]))


def precision_samples(path):
    record = load_unique(path)
    require(record["status"] in ("reached", "inconclusive") and
            bool(record["reasons"]) == (record["status"] == "inconclusive"), "Invalid precision status")
    base, candidate = (record["arms"][key] for key in ARMS)
    for arm in (base, candidate):
        require(dispersion(arm["time"]["values"]) == arm["time"], "Inconsistent timing summary")
    wall = candidate["time"]["values"]
    require(len(wall) == len(base["time"]["values"]), "Mismatched repetitions")
    stages = chain_stages(candidate.get("timers", []))
    # Older trials charged the fit as a separate operation on the host.
    for key, stage in (("production_time", "production"), ("fit_seconds", "fit")):
        if key in candidate:
            stages[stage] = candidate[key]["values"]
    return wall, stages, dict(source=digest(record), status=record["status"],
                              reasons=record["reasons"], method="precision report")


def review(source, case=None, proposals=None, ledger=None):
    """Read the source and the current attempt ledger afresh on each call."""
    if source.is_dir():
        require(case, "Select one case with --case")
        wall, stages, evidence = campaign_samples(source, case)
    else:
        require(case is None, "A precision report already describes one case")
        wall, stages, evidence = precision_samples(source)
    ideas = [] if proposals is None else load_unique(proposals)
    attempts = [] if ledger is None else load_unique(ledger)
    require(isinstance(attempts, list), "Expected an array of attempts")
    tried = [row["id"] for row in attempts]
    require(len(set(tried)) == len(tried), "Duplicate attempt ID")
    result = rank(wall, stages, ideas, tried)
    return dict(result, evidence=evidence, attempted=tried, proposals_digest=digest(ideas))

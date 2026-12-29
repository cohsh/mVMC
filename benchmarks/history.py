"""Create immutable, schema-checked records for the benchmark history."""
from datetime import date, datetime, timezone
from statistics import mean

from metadata_schema import ENVIRONMENT, load_unique, record_schema, validate
from provenance import (PUBLIC_SUITES, ROOT, VERSIONS, candidate_settings, commit_id, digest, protocol,
                        read, reference_id, require, save)
from results import ARMS, measurement_method, report
from workloads import generator_id, recipe, standard_input

HISTORY = ROOT / "docs/data"


def catalog(suite, version):
    require(suite in PUBLIC_SUITES, "Unknown benchmark suite")
    names_by_version = {protocol(k)["version"]: k for k in VERSIONS}
    require(version in names_by_version, "Unknown protocol version")
    plan = recipe(names_by_version[version], suite)
    names = {c["name"] for c in plan["cases"]}
    standard, generators = {}, {}
    for case in plan["cases"]:
        if "input" in case:
            name, identity = generator_id(standard_input(case))
            standard[name] = identity
            generators.setdefault(name, case["workload"])
    return plan, names | standard.keys(), standard, generators


def archived(history=HISTORY):
    for path in sorted(history.glob("*.json")):
        yield path, load_unique(path)


def stream_ids(block):
    return [s["input_id"] for s in block["inputs"]]


def verify_streams(records, plan, block):
    """Freeze the complete Expert inputs, including the initial state, per seed."""
    for _, record in records:
        if (record["suite"], record["version"]) != (plan["suite"], plan["policy"]["version"]):
            continue
        require(record["recipe"] == plan["recipe_id"], "Changed recipe requires a new version")
        for row in record["rows"]:
            if row["name"] != block["name"] or row["status"] == "invalid":
                continue
            previous = row["input"]
            require(previous["seeds"] == block["seeds"] and previous["input_ids"] == stream_ids(block),
                    "Expert inputs differ from the archived streams")


def inputs(block):
    if not block.get("inputs") or not block.get("placement"):
        return None
    sample = block["inputs"][0]
    settings, fields = sample["settings"], block["fields"]
    optimize = block["stage"] == "optimization"
    return dict(sites=settings["Nsite"], electrons=settings["electrons"],
                parameters=settings["NPara"], projections=settings["NQPFull"],
                spin_points=settings["NSPGaussLeg"], translations=settings["NMPTrans"],
                warmup=settings["NVMCWarmUp"], interval=settings["NVMCInterval"],
                samples=settings["NVMCSample"], bins=1 if optimize else fields["NDataQtySmp"],
                steps=fields["NSROptItrStep"] if optimize else 0,
                sr=("cg" if fields["NSRCG"] else "direct") if optimize else "off",
                seeds=block["seeds"], input_ids=stream_ids(block),
                trial_state=sample["initial"], placement=block["placement"])


def cost(row, key):
    if "arms" not in row:
        return None
    arm = row["arms"][key]
    scaling = arm.get("scaling", {})
    records = []
    for name, values in arm.get("means", {}).items():
        precision = row["precision"].get(key, {}).get(name, {})
        records.append(dict(observable=name, mean=mean(values), replicas=len(values),
                            status=precision.get("status", "descriptive"),
                            ordered_chains=precision.get("ordered_chains", 0),
                            **{k: precision.get(k) for k in (
                                "target", "se", "tau_int_bins", "effective_bins",
                                "measured_seconds", "projected_seconds")}))
    return dict(wall_seconds=arm["wall"]["values"], peak_rss_bytes=arm["peak_rss"]["values"],
                proposals=arm.get("proposals", []), statistics=records,
                rss_scope="largest_rank" if "largest rank" in arm["rss_scope"] else "local_process",
                timers=[dict(number=int(k), seconds=v) for k, v in arm.get("timers", {}).items()],
                speedup=scaling.get("speedup"), efficiency=scaling.get("parallel_efficiency"))


def public_row(row, block, standard):
    return dict(name=row["name"], stage=row["stage"], status=row["status"], holds=row["holds"],
                input=inputs(block), standard_input=standard.get(row["name"]),
                time_check=row.get("time_check", {}).get("status", "invalid"),
                memory_check=row.get("memory_check", {}).get("status", "invalid"),
                differences=[dict(quantity=k, maximum=v) for k, v in row.get("max_abs", {}).items()],
                reference_energy=row.get("reference_energy"),
                **{k: cost(row, k) for k in ARMS})


def check_record(data, revisions, dependencies):
    plan, names, standard, _ = catalog(data["suite"], data["version"])
    validate(data, record_schema(names, revisions, dependencies, data["schema"]))
    if data["schema"] == 2:
        options = data["candidate_options"]
        require(options and options == sorted(options), "Missing or unordered candidate options")
        candidate_settings(options)
    end = datetime.strptime(data["finished_utc"], "%Y-%m-%dT%H:%M:%SZ")
    require(date.fromisoformat(data["date"]) <= end.date(), "Inconsistent measurement dates")
    require(measurement_method(plan) == data["method"], "Measurement method changed")
    require(digest(plan) == data["recipe"], "Unrecognized workload definition")
    policy = plan["policy"]
    require(len(data["rows"]) == len(names) and {r["name"] for r in data["rows"]} == names,
            "Incomplete case inventory")
    for key, source in (("repetitions", "repeats"), ("warmups", "warmups"),
                        ("atol", "absolute_tolerance"), ("rtol", "relative_tolerance"),
                        ("wall_budget", "relative_time_budget"), ("memory_budget", "relative_memory_budget")):
        require(data[key] == policy[source], "Protocol changed")
    reference_id(policy, data["reference"], data["base"]["revision"])
    for row in data["rows"]:
        require(row["standard_input"] == standard.get(row["name"]), "Changed Standard input")
        if row["status"] == "invalid":
            continue
        for arm in ARMS:
            require(row[arm] is not None and
                    len(row[arm]["wall_seconds"]) == len(row[arm]["peak_rss_bytes"]) == data["repetitions"],
                    "Wrong observation count")
        if row["stage"] != "generation":
            spec = next(c for c in plan["cases"] if c["name"] == row["name"])
            fields = row["input"]
            require(fields and fields["seeds"] == spec["seeds"]
                    and len(fields["input_ids"]) == len(fields["seeds"]), "Stream mismatch")
            require(fields["placement"]["ranks"] == spec["ranks"]
                    and fields["placement"]["threads"] == spec["threads"], "Layout mismatch")
    return data


def archive(directory, approved_base, approved_candidate, history=HISTORY):
    result = report(directory, approved_candidate)
    require(result["suite"] != "mixing", "Mixing diagnostics are separate from matched work")
    require("reused" not in result, "Public results require contemporaneous measurements")
    plan = load_unique(directory / "plan.json")
    revisions = [commit_id(approved_base), commit_id(approved_candidate)]
    require([result[k] for k in ARMS] == revisions, "Unapproved benchmark revisions")
    policy = plan["policy"]
    dependencies = read(ROOT / "benchmarks/v1/dependencies.json")
    _, _, standard, _ = catalog(plan["suite"], policy["version"])
    cases = {c["name"]: c for c in plan["cases"]}
    env_id = result["environment_id"]
    environment = validate(plan["environments"][env_id], ENVIRONMENT)
    builds = {}
    for key in ARMS:
        build = plan["builds"][key]
        builds[key] = dict(revision=build["revision"], version=build["version"],
                           solver=build["binaries"]["vmc.out"], generator=build["binaries"]["vmcdry.out"],
                           dependencies=build["submodules"])
    start, end = (datetime.fromisoformat(plan[key]) for key in ("started", "finished"))
    require(start.tzinfo == end.tzinfo == timezone.utc and start <= end, "Invalid measurement interval")
    record = dict(schema=1, date=start.date().isoformat(), suite=result["suite"],
                  finished_utc=end.strftime("%Y-%m-%dT%H:%M:%SZ"),
                  version=result["version"], recipe=result["recipe_id"], engine=digest(plan["engine"]),
                  reference=plan["reference"], environment=env_id, **builds,
                  method=result["method"], warmups=policy["warmups"],
                  repetitions=policy["repeats"], wall_budget=policy["relative_time_budget"],
                  memory_budget=policy["relative_memory_budget"], atol=policy["absolute_tolerance"],
                  rtol=policy["relative_tolerance"],
                  rows=[public_row(row, cases.get(row["name"], {}), standard) for row in result["cases"]])
    if result.get("candidate_options"):
        record.update(schema=2, candidate_options=result["candidate_options"])
    check_record(record, revisions, dependencies)
    records = list(archived(history))
    for block in cases.values():
        if "inputs" in block and "failure" not in block:
            verify_streams(records, plan, block)
    target = history / "environments"
    target.mkdir(parents=True, exist_ok=True)
    name = f"{record['date']}-{record['suite']}-{digest(record)[:16]}.json"
    for path, value in ((target / (env_id + ".json"), environment), (history / name, record)):
        if path.exists():
            require(load_unique(path) == value, "History entries are immutable")
        else:
            save(path, value)
    return name


def load_history(extra_revisions=(), history=HISTORY):
    """Check the entire publication directory before rendering any record."""
    policy = protocol()
    dependencies = read(ROOT / "benchmarks/v1/dependencies.json")
    approved = [policy["upstream"], policy["stable"]] + [commit_id(r) for r in extra_revisions]
    records, environments = [], {}
    allowed = {history / "environments"}
    for path, value in archived(history):
        data = check_record(value, approved, dependencies)
        require(path.name == f"{data['date']}-{data['suite']}-{digest(data)[:16]}.json",
                "Record content and name differ")
        key = data["environment"]
        env_path = history / "environments" / (key + ".json")
        env = validate(load_unique(env_path), ENVIRONMENT)
        require(key == "env-" + digest(env)[:24], "Environment content and name differ")
        environments[key] = env
        allowed.update((path, env_path))
        records.append((path.name, data))
    require(set(history.rglob("*")) == (allowed if records else set()) and
            not any(p.is_symlink() for p in allowed),
            "Missing results or unexpected files in the public data directory")
    return sorted(records, key=lambda item: item[1]["finished_utc"]), environments

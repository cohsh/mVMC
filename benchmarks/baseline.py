"""Keep a private, reusable upstream build and its original trial outputs."""
from pathlib import Path
import shutil

from environment import build_fields
from provenance import digest, read, require, save, verified_build
from regression import sha256_file
from results import recorded_pairs, recorded_plan, replay
from workloads import input_files


def conditions(plan):
    """Identify a control independently of the candidate or measurement date."""
    build = plan["builds"]["base"]
    return digest(dict(build=build, recipe=plan["recipe_id"],
                       cases=[dict(name=c["name"], placement=c["placement"],
                                   inputs=[i["input_id"] for i in c["inputs"]])
                              for c in plan["cases"]]))


def inventory(directory):
    """Hash the archived build and every retained upstream output in place."""
    roots = [directory / "upstream", *directory.glob("*/*-base")]
    files = {}
    for root in roots:
        require(root.is_dir() and not root.is_symlink(), "Missing upstream artifacts")
        for path in root.rglob("*"):
            require(not path.is_symlink(), "Unexpected link in upstream artifacts")
            if path.is_file():
                files[str(path.relative_to(directory))] = sha256_file(path)
    return digest(files)


def original(directory):
    plan = recorded_plan(directory)
    require(plan["reference"] == "upstream" and "reused" not in plan,
            "Retain a directly measured upstream control")
    return plan


def retain(directory, build, pin_path, *, result=None):
    """Preserve the build inputs and executables alongside the direct run."""
    plan = original(directory)
    if result is None:
        result = replay(plan, recorded_pairs(directory))
    require(result["status"] != "invalid", "Cannot reuse an incomplete comparison")
    base = plan["builds"]["base"]
    root, pin, binaries = verified_build(build, build_fields(build), pin_path)
    require(pin["revision"] == base["revision"] and digest(pin["files"]) == base["source_digest"]
            and pin["submodules"] == base["submodules"], "Different upstream sources")
    require({name: sha256_file(p) for name, p in binaries.items()} == base["binaries"],
            "Different upstream executables")
    dest = directory / "upstream"
    dest.mkdir(mode=0o700)
    for name in pin["files"]:
        target = dest / "source" / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(root / name, target)
    for name, binary in binaries.items():
        shutil.copy2(binary, dest / name)
    save(dest / "source-pin.json", pin)
    key = conditions(plan)
    save(directory / "retained.json", dict(conditions=key, plan=digest(plan),
                                           artifacts=inventory(directory)))
    return key


class Stored:
    """Read only a complete, matching control. Never run a stored executable."""

    def __init__(self, directory, recipe_id, expected):
        self.directory = Path(directory)
        plan = original(self.directory)
        self.build = plan["builds"]["base"]
        require(self.build["revision"] == expected and plan["recipe_id"] == recipe_id,
                "Different upstream release or workload")
        record = read(self.directory / "retained.json")
        require(record["plan"] == digest(plan) and record["conditions"] == conditions(plan),
                "Stored plan or conditions changed")
        require(record["artifacts"] == inventory(self.directory), "Stored upstream artifacts changed")
        self.environments = plan["environments"]
        self.timer = plan["engine"]["skills/mvmc-performance/scripts/measure.py"]
        self.identity = dict(conditions=record["conditions"], plan=record["plan"],
                             finished=plan["finished"])
        self.cases = {case["name"]: case for case in plan["cases"]}
        self.pairs = {(p["name"], p["round"], p["seed"]): p
                      for p in recorded_pairs(self.directory)}

    def trial(self, pair):
        saved = self.pairs[pair["name"], pair["round"], pair["seed"]]
        require(saved["input_id"] == pair["input_id"], "Different stored input")
        return saved["base"]

    def check_case(self, case):
        saved = self.cases[case["name"]]
        require(case["inputs"] == saved["inputs"], "Different stored Expert inputs")
        case["placement"] = saved["placement"]

    def observations(self, pair, case, tools, files):
        from observables import observe
        work = self.directory / case["name"] / f"{pair['round']}-{pair['seed']}-base"
        require(input_files(work) == files, "Stored trial inputs changed")
        _, arrays = observe(case, work, tools, None, False, pair["seed"], stored=True)
        return arrays

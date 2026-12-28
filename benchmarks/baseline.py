"""Keep a private, reusable upstream build and its original trial outputs."""
import json
from pathlib import Path
import shutil
from tempfile import TemporaryDirectory, mkdtemp

from environment import build_fields
from metadata_schema import load_unique
from provenance import digest, encoded, require, save, verified_build, verify_source
from regression import sha256_file
from results import recorded_pairs, recorded_plan, replay
from run_checkpoint import checkpoint, exclusive, tree_digest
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
    return tree_digest(directory, roots)


def original(directory):
    plan = recorded_plan(directory)
    require(plan["reference"] == "upstream" and "reused" not in plan,
            "Retain a directly measured upstream control")
    return plan


def base_directory(directory, pair):
    seed = "" if pair["seed"] is None else f"-{pair['seed']}"
    work = directory / pair["name"] / f"{pair['round']}{seed}-base"
    require(work.resolve().parent.parent == directory.resolve() and not work.parent.is_symlink(),
            "Unexpected upstream trial directory")
    return work


def retain(directory, build, pin_path, *, result=None):
    """Install or revalidate a control under the same lock as the measurements."""
    with exclusive(directory, resume=True):
        plan = original(directory)
        if result is None:
            result = replay(plan, recorded_pairs(directory))
        require(result["status"] != "invalid", "Cannot reuse an incomplete comparison")
        manifest = directory / "retained.json"
        require(not manifest.is_symlink(), "Unexpected retention manifest link")
        if manifest.exists():
            try:
                stored = Stored(directory, plan["recipe_id"], plan["builds"]["base"]["revision"])
                return stored.identity["conditions"]
            except json.JSONDecodeError:
                # Only an exact prefix of a verified legacy manifest can be recovered.
                pass
        with TemporaryDirectory(dir=directory) as tmp:
            return install_control(directory, build, pin_path, plan, manifest, Path(tmp).resolve())


def install_control(directory, build, pin_path, plan, manifest, stage):
    base = plan["builds"]["base"]
    root, pin, binaries = verified_build(build, build_fields(build), pin_path)
    require(pin["revision"] == base["revision"] and digest(pin["files"]) == base["source_digest"]
            and pin["submodules"] == base["submodules"], "Different upstream sources")
    # A crash can leave a completed journal without its retention manifest.
    # Verify the original trial hashes before sealing the current files.
    for pair in recorded_pairs(directory):
        if "artifacts" in pair:
            require(tree_digest(base_directory(directory, pair)) == pair["artifacts"]["base"],
                    "Changed upstream trial before retention")
    staged = stage / "upstream"
    staged.mkdir(mode=0o700)
    for name in pin["files"]:
        target = staged / "source" / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(root / name, target)
    for name, binary in binaries.items():
        shutil.copy2(binary, staged / name)
    verify_source(staged / "source", pin)
    require({name: sha256_file(staged / name) for name in binaries} == base["binaries"],
            "Different upstream executables")
    save(staged / "source-pin.json", pin)
    dest = directory / "upstream"
    require(not dest.is_symlink(), "Unexpected retention directory link")
    if dest.exists() and tree_digest(dest) != tree_digest(staged):
        require(not manifest.exists(), "Changed partially registered control")
        dest.rename(Path(mkdtemp(prefix=".interrupted-", dir=directory)) / dest.name)
    if not dest.exists():
        require(not manifest.exists(), "Missing partially registered control")
        staged.rename(dest)
    key = conditions(plan)
    record = dict(conditions=key, plan=digest(plan), artifacts=inventory(directory))
    if manifest.exists():
        expected = stage / manifest.name
        save(expected, record)
        require(expected.read_bytes().startswith(manifest.read_bytes()), "Changed retention manifest")
        manifest.rename(Path(mkdtemp(prefix=".interrupted-", dir=directory)) / manifest.name)
    checkpoint(manifest, record)
    return key


class Stored:
    """Read only a complete, matching control. Never run a stored executable."""

    def __init__(self, directory, recipe_id, expected):
        self.directory = Path(directory)
        plan = original(self.directory)
        self.build = plan["builds"]["base"]
        require(self.build["revision"] == expected and plan["recipe_id"] == recipe_id,
                "Different upstream release or workload")
        record = load_unique(self.directory / "retained.json")
        require(record["plan"] == digest(plan) and record["conditions"] == conditions(plan),
                "Stored plan or conditions changed")
        require(record["artifacts"] == inventory(self.directory), "Stored upstream artifacts changed")
        self.environments = plan["environments"]
        self.engine = plan["engine"]
        self.timer = self.engine["skills/mvmc-performance/scripts/measure.py"]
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
        work = base_directory(self.directory, pair)
        require(input_files(work) == files, "Stored trial inputs changed")
        data, arrays = observe(case, work, tools, None, pair["round"] == 0, pair["seed"], stored=True)
        saved = {k: v for k, v in self.trial(pair).items() if k != "cost"}
        # JSON object keys are strings. Convert numeric timer IDs before sorting.
        data["timers"] = {str(k): v for k, v in data["timers"].items()}
        require(encoded(data) == encoded(saved), "Stored numerical diagnostics changed")
        return arrays

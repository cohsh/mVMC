"""Durable pair boundaries for the private benchmark workspace."""
from contextlib import contextmanager
from datetime import datetime
import hashlib
import os
from pathlib import Path
from tempfile import TemporaryDirectory, mkdtemp

from metadata_schema import load_unique
from provenance import digest, encoded, require, save
from regression import sha256_file
from report import positive

ANALYSIS_TOOLS = ("greenr2k", "mvmc_series")


@contextmanager
def exclusive(directory, resume):
    """The kernel releases the journal lock if the writer is interrupted."""
    import fcntl
    empty = not any(directory.iterdir())
    if not resume:
        require(empty, "Expected a new benchmark directory")
    lock = directory / "trials.jsonl"
    require(not lock.is_symlink(), "Unexpected trial journal link")
    # A writable, regular file supports exclusive locks on network mounts.
    with lock.open("r+b" if resume and not empty else "x+b") as stream:
        fcntl.flock(stream, fcntl.LOCK_EX | fcntl.LOCK_NB)
        yield


def checkpoint(path, value):
    """Install a complete JSON document on the same filesystem."""
    with TemporaryDirectory(dir=path.parent) as folder:
        temporary = Path(folder) / path.name
        save(temporary, value)
        with temporary.open("r+b") as stream:
            os.fsync(stream.fileno())
        temporary.replace(path)


def checked_cost(cost):
    require(cost["status"] == "completed" and cost["exit_code"] == 0, "Failed command")
    positive(cost["wall_seconds"], "wall time")
    positive(cost["max_rss_bytes"], "peak RSS", True)
    return cost


def analysis_tools(directory, required=False):
    """Identify the candidate executables used outside the timed regions."""
    tools = {}
    for name in ANALYSIS_TOOLS:
        path = directory / "tool" / name
        if required or path.exists():
            require(path.is_file() and os.access(path, os.X_OK), "Missing benchmark analysis tool")
            tools[name] = sha256_file(path)
    return tools


def tree_digest(directory, roots=None):
    """Bind even outputs that have no scalar summary to the original trial."""
    files = {}
    if roots is None:
        roots = (directory,)
    for root in roots:
        require(root.is_dir() and not root.is_symlink(), "Missing artifact directory")
        for path in root.rglob("*"):
            require(not path.is_symlink(), "Unexpected link in artifacts")
            if path.is_file():
                files[str(path.relative_to(directory))] = sha256_file(path)
    return digest(files)


def verified_pilot(path, trial, key, seeds):
    """Bind the original slopes to the pilot tree and its journal entry."""
    require(tree_digest(path) == trial["artifacts"][key], "Changed pilot artifacts")
    saved = load_unique(path / "fit.json")
    arm = trial[key]
    fit = saved["fit"]
    require(fit == arm["fit"] and saved["seconds"] == arm["fit_seconds"] and
            fit["pilot_seeds"] == list(seeds) and
            fit["visits_per_chain"] * len(seeds) == arm["counters"]["samples"],
            "Mismatched archived pilot coefficients")
    return fit


def archived_pilot(path, seeds):
    """Use frozen coefficients on replay even when a new LAPACK rounds differently."""
    from results import recorded_pairs, recorded_plan
    root = path.parent
    if not (root / "plan.json").exists() and not (path / "fit.json").exists():
        return None
    plan = recorded_plan(root)
    require(plan["suite"] in ("chain-precision", "chain-panel"), "Not a walker study")
    for trial in recorded_pairs(root):
        if plan["suite"] == "chain-precision":
            key = "candidate"
            if trial["round"] != "pilot" or path.name != "pilot-candidate":
                continue
        else:
            key = "pilot"
            if path.name != f"block-{trial['round']}-pilot":
                continue
        return verified_pilot(path, trial, key, seeds)
    raise ValueError("Pilot absent from the completed journal")


class Journal:
    """Replay a strict prefix, then append only complete paired measurements."""

    def __init__(self, out, plan, resume, *, verify_only=False):
        self.path = out / "prepared.json"
        self.trials = out / "trials.jsonl"
        self.index = 0
        self.prefix = hashlib.sha256()
        self.lines = []
        self.pending = None
        self.boundary = 0
        self.finalized = False
        self.measuring = False
        plan_path = out / "plan.json"
        if verify_only:
            from results import recorded_plan
            old = recorded_plan(out)
            require(resume and self.path.is_file() and "finished" in old and
                    not (out / "mismatch.json").exists(), "Missing completed evidence")
        if not resume or not self.path.exists():
            # An interrupt may precede the very first checkpoint. No input
            # preparation or trial may have started in that case.
            require(not self.path.is_symlink() and not plan_path.is_symlink()
                    and set(out.iterdir()) <= {plan_path, self.trials}
                    and self.trials.stat().st_size == 0, "Missing checkpoint after work started")
            if plan_path.exists():
                old = load_unique(plan_path)
                plan["started"] = old["started"]
                require(encoded(plan) == encoded(old), "Changed initial benchmark conditions")
            else:
                checkpoint(plan_path, plan)
            self.identity = digest(plan)
            self.mark(None)
            return

        require(verify_only or not any((out / name).exists() for name in
                        ("completed.json", "mismatch.json", "retained.json")),
                "Only interrupted measurements can resume")
        for path in (plan_path, self.path, self.trials):
            require(path.is_file() and not path.is_symlink(), "Missing checkpoint file")
        if not verify_only:
            old = load_unique(plan_path)
        state = load_unique(self.path)
        require(set(state) == {"identity", "pairs", "digest", "pending"}, "Bad checkpoint")
        plan["started"] = old["started"]
        require(datetime.fromisoformat(plan["started"]).tzinfo is not None, "Invalid start time")
        self.identity = digest(plan)
        require(state["identity"] == self.identity, "Changed benchmark conditions")
        # Only measured data may extend the original recipe. Validate these
        # fields against the input manifests and observed placement on replay.
        for case, prior in zip(plan["cases"], old["cases"]):
            for field in ("inputs", "placement"):
                if field in prior:
                    case[field] = prior[field]
        if "finished" in old:
            require(old["trials_digest"] == sha256_file(self.trials), "Changed final trials")
            plan.update(finished=old["finished"], trials_digest=old["trials_digest"])
            self.finalized = True
        require(encoded(plan) == encoded(old), "Changed or failed benchmark plan")
        with self.trials.open("rb") as stream:
            self.lines = stream.readlines()
        require(not self.lines or self.lines[-1].endswith(b"\n"), "Partial trial record")
        count = state["pairs"]
        self.pending = state["pending"]
        require(type(count) is int and 0 <= count <= len(self.lines)
                <= count + int(self.pending is not None), "Missing or extra trials")
        prefix = hashlib.sha256()
        for line in self.lines[:count]:
            prefix.update(line)
        require(prefix.hexdigest() == state["digest"], "Changed trial prefix")
        # A process can exit after flushing a complete line but before
        # advancing the checkpoint. That line still needs a full replay.
        self.boundary = count

    @property
    def replaying(self):
        return self.index < len(self.lines)

    def mark(self, pending):
        checkpoint(self.path, dict(identity=self.identity, pairs=self.index,
                                   digest=self.prefix.hexdigest(), pending=pending))

    def begin(self, pair, directories):
        """Preserve a partial attempt. Never combine arms across attempts."""
        pending = self.pending is not None and self.index == self.boundary
        if pending:
            require(encoded(pair) == encoded(self.pending), "Changed interrupted pair")
            self.pending = None
        if self.replaying:
            return True
        require(not self.finalized, "Incomplete final trials")
        existing = [p for p in directories if p.exists() or p.is_symlink()]
        if existing:
            require(pending and existing == directories[:len(existing)],
                    "Unexpected existing trial directory")
            for path in existing:
                require(path.is_dir() and not path.is_symlink(), "Invalid partial trial")
                if (path / "cost.json").exists():
                    checked_cost(load_unique(path / "cost.json"))
            saved = Path(mkdtemp(prefix=".interrupted-", dir=existing[0].parent))
            for path in reversed(existing):
                path.rename(saved / path.name)
        self.mark(pair)
        self.measuring = True
        return False

    def commit(self, pair, paths):
        entries = pair.get("replicas", [pair])
        require(len(paths) == len(entries) * len(entries[0]["order"]), "Missing trial paths")
        for i, entry in enumerate(entries):
            entry["artifacts"] = {arm: tree_digest(work) for arm, work in
                                  zip(entry["order"], paths[i::len(entries)])}
        # Comparing canonical bytes handles integer timer keys, ordered arm
        # tuples and JSON lists without a second parser for trial records.
        line = (encoded(pair) + "\n").encode("utf-8")
        replay = self.replaying
        if replay:
            require(self.lines[self.index] == line, "Trial differs from recorded evidence")
        else:
            with self.trials.open("ab") as stream:
                stream.write(line)
                stream.flush()
                os.fsync(stream.fileno())
        self.prefix.update(line)
        self.index += 1
        if not replay:
            self.mark(None)
            self.measuring = False

    def finish(self):
        require(not self.replaying and self.pending is None, "Unplanned trial records")
        require(self.prefix.hexdigest() == sha256_file(self.trials), "Changed trials during run")

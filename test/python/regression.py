"""Shared process and fixture handling for mVMC regression tests."""
import math
import os
import random
from pathlib import Path
import re
import shlex
import shutil

# The P4-S9 evidence policy pins this module byte for byte. Reuse its
# helpers here so the historical parser and its manifest stay intact.
from generate_bounded_krylov_p4c_evidence import sha256_file, sha256_text


def definition_fields(path):
    with open(path) as source:
        for line in source:
            fields = line.split()
            if len(fields) >= 2:
                yield fields


def modpara_values(path):
    return {fields[0]: fields[1] for fields in definition_fields(path)}


def read_definition_count(path, keyword):
    for fields in definition_fields(path):
        if fields[0] == keyword:
            return int(fields[1])
    raise RuntimeError("{} is missing from {}".format(keyword, path))


def parse_norbitalidx(path):
    return read_definition_count(path, "NOrbitalIdx")


def write_initial_parameter(path, workdir, projector_scale=0.08, *, orbital_seed=None):
    """Deterministic real trial state for Standard antiparallel pairing."""
    directory = Path(workdir)
    projectors = sum(read_definition_count(directory / name, key) for name, key in (
        ("gutzwilleridx.def", "NGutzwillerIdx"), ("jastrowidx.def", "NJastrowIdx")))
    orbitals = parse_norbitalidx(directory / "orbitalidx.def")
    values = [0.0] * 6
    for i in range(projectors):
        values.extend((projector_scale * math.sin(0.31 * (i + 1)), 0.0, 0.0))
    # On a square grid of independent pair amplitudes the two harmonics
    # span at most four columns. Keep them for legacy fixtures only.
    rng = random.Random(orbital_seed) if orbital_seed is not None else None
    for i in range(orbitals):
        amplitude = (2 * rng.random() - 1 if rng is not None else
                     math.sin(0.37 * (i + 1)) + 0.23 * math.cos(0.19 * (i + 2)))
        values.extend((amplitude, 0.0, 0.0))
    Path(path).write_text(" ".join("{:.18e}".format(v) for v in values) + "\n")


def read_timers(path, required=()):
    """Read rank-zero CalcTimer entries. Nested timers overlap."""
    timers = {}
    with open(path) as source:
        for line in source:
            match = re.search(r"\[(\d+)\]\s+(\S+)\s*$", line)
            if match:
                number, value = int(match[1]), float(match[2])
                if not math.isfinite(value) or value < 0 or number in timers:
                    raise ValueError("Invalid or repeated timer {} in {}".format(number, path))
                timers[number] = value
    for number in required:
        if timers.get(number, 0) <= 0:
            raise RuntimeError("Missing or nonpositive timer {} in {}".format(number, path))
    return timers


def copy_defs(src, dst):
    for definition in Path(src).glob("*.def"):
        shutil.copy(definition, dst)


def sr_solver_steps(lines, history, samples):
    """Match each solver diagnostic to the active dimension in SRinfo."""
    records = []
    for line in lines:
        if not line.startswith("SR solver:"):
            continue
        match = re.fullmatch(
            r"SR solver: (direct|sample|cg) active=(\d+) samples=(\d+) "
            r"(?:order=(\d+) residual=(\S+)|reason=([a-z-]+))", line.rstrip())
        if not match:
            raise ValueError("Malformed SR solver report")
        method, active, count, order, value, reason = match.groups()
        i = len(records)
        if i >= len(history) or int(active) != history[i][1] or int(count) != samples:
            raise ValueError("SR solver dimensions disagree with input or SRinfo")
        record = dict(method=method, active=int(active), samples=samples)
        if reason:
            if method == "sample":
                raise ValueError("Unexpected sample solver fallback")
            record["reason"] = reason
        else:
            residual = float(value)
            expected = samples if method == "sample" else int(active)
            if (method == "cg" or int(order) != expected or
                    not 0 < expected <= min(samples, int(active)) or
                    not math.isfinite(residual) or residual < 0):
                raise ValueError("Invalid SR factor order or residual")
            record.update(order=expected, residual=residual)
        records.append(record)
    if records and len(records) != len(history):
        raise ValueError("Incomplete SR solver reports")
    return records


def sr_solvers(work):
    """Summarize an optimization using the standard output prefix."""
    from mvmc_data import read_srinfo
    fields = modpara_values(work / "modpara.def")
    history, _ = read_srinfo(work / "output/zvo_SRinfo.dat")
    if len(history) != int(fields["NSROptItrStep"]):
        raise ValueError("Incomplete SR history")
    with (work / "run.log").open() as log:
        records = sr_solver_steps(log, history, int(fields["NVMCSample"]))
    if not records:
        return {"mode": "unreported"}
    counts = {}
    for row in records:
        label = row["method"]
        if "reason" in row:
            label += "/" + row["reason"]
        counts[label] = counts.get(label, 0) + 1
    return dict(mode="reported", steps=len(records), counts=counts,
                max_residual=max((r["residual"] for r in records if "residual" in r), default=None))


def charge_inversions(work):
    """Require one counter record per bin, including warmup attempts."""
    fields = modpara_values(work / "modpara.def")
    bins = int(fields["NDataQtySmp"])
    attempts = accepted = reports = 0
    with (work / "run.log").open() as stream:
        for line in stream:
            if not line.startswith("MVMC_CHARGE_INVERSION"):
                continue
            match = re.fullmatch(r"MVMC_CHARGE_INVERSION attempts=(\d+) accepted=(\d+)", line.rstrip())
            if not match:
                raise ValueError("Malformed charge inversion report")
            count, moves = map(int, match.groups())
            if moves > count:
                raise ValueError("Inconsistent charge inversion counts")
            reports += 1
            attempts += count
            accepted += moves
    if reports != bins or bins < 1:
        raise ValueError("Incomplete charge inversion reports")
    return dict(attempts=attempts, accepted=accepted)


def cuda_batches(work):
    """Check the single-rank CUDA/CPU split against every fixed-state bin."""
    fields = modpara_values(work / "modpara.def")
    size, bins = (int(fields[key]) for key in ("NVMCSample", "NDataQtySmp"))
    total = fallback = 0
    with (work / "run.log").open() as stream:
        for line in stream:
            if not line.startswith("MVMC_CUDA_BATCH"):
                continue
            match = re.fullmatch(r"MVMC_CUDA_BATCH samples=(\d+) accelerated=(\d+) fallback=(\d+)",
                                 line.rstrip())
            if not match:
                raise ValueError("Malformed CUDA batch report")
            samples, accelerated, rejected = map(int, match.groups())
            if samples != size or samples != accelerated + rejected:
                raise ValueError("Inconsistent CUDA batch counts")
            total += samples
            fallback += rejected
    if min(bins, size) < 1 or total != size * bins:
        raise ValueError("Incomplete CUDA batch reports")
    return dict(samples=total, accelerated=total - fallback, fallback=fallback)


def sr_visits(work):
    """Audit the partition of SR or fixed-state visits in one invocation."""
    mode = None
    totals = dict(steps=0, samples=0, reused=0, shared=0, rebuilt=0)
    with (work / "run.log").open() as stream:
        for line in stream:
            if not line.startswith(("MVMC_STREAM_", "MVMC_REUSE_MEASUREMENT")):
                continue
            match = re.fullmatch(
                r"(MVMC_STREAM_SR|MVMC_STREAM_FIXED|MVMC_REUSE_MEASUREMENT) samples=(\d+) reused=(\d+)"
                r"(?: shared=(\d+))? rebuilt=(\d+)", line.rstrip())
            if not match or (mode and mode != match[1]):
                raise ValueError("Malformed or mixed visit reports")
            mode = match[1]
            if mode.startswith("MVMC_STREAM_") != (match[4] is not None):
                raise ValueError("Unexpected sharing field")
            if not totals["steps"]:
                fields = modpara_values(work / "modpara.def")
                steps_key = "NDataQtySmp" if mode == "MVMC_STREAM_FIXED" else "NSROptItrStep"
                samples, steps = (int(fields[key]) for key in ("NVMCSample", steps_key))
            count, reused, shared, rebuilt = map(int, match.groups("0")[1:])
            if count < 1 or count != samples or reused + shared + rebuilt != count:
                raise ValueError("Inconsistent visit counts")
            totals["steps"] += 1
            totals["samples"] += count
            totals["reused"] += reused
            totals["shared"] += shared
            totals["rebuilt"] += rebuilt
    if not mode:
        return {"mode": "unreported"}
    if totals["steps"] != steps:
        raise ValueError("Incomplete or repeated visit reports")
    return dict(mode=mode, **totals)


def read_time(path):
    """Read OutputTime counters, including the optional pair-spin-flip fields."""
    rows = []
    fields = ("acc_hop", "acc_ex", "acc_lsf", "n_hop", "n_ex", "n_lsf")
    with open(path) as stream:
        header = stream.readline().partition(":")[0].split()
        names = tuple(header[1:])
        if not header or header[0] != "00000" or names not in (
                fields, fields + ("acc_psf", "n_psf")):
            raise ValueError("Unsupported sampling counters in {}".format(path))
        for line in stream:
            # A timestamp can start immediately after the last count.
            parts = line.partition(":")[0].split()
            if not parts:
                continue
            if len(parts) != len(names) + 1 or int(parts[0]) != len(rows) + 1:
                raise ValueError("Missing or malformed sampling step in {}".format(path))
            row = {"step": int(parts[0])}
            for name, text in zip(names, parts[1:]):
                value = int(text) if name.startswith("n_") else float(text)
                if (not math.isfinite(value) or value < 0 or
                        (name.startswith("acc_") and value > 1)):
                    raise ValueError("Invalid {} at step {}".format(name, row["step"]))
                row[name] = value
            for name in names:
                if name.startswith("n_") and not row[name] and row["acc_" + name[2:]]:
                    raise ValueError("Nonzero acceptance without trials in {}".format(path))
            rows.append(row)
    if not rows:
        raise ValueError("No sampling steps in {}".format(path))
    return rows


def check_mpi_size(output, ranks):
    """Require a single report from rank zero of the intended communicator."""
    sizes = [line for line in output.splitlines() if line.startswith("MVMC_MPI_SIZE ")]
    if sizes != ["MVMC_MPI_SIZE {}".format(ranks)]:
        raise AssertionError("Expected {} MPI ranks, observed {}".format(ranks, sizes))


def mpi_command(procs, command, *, launcher=None):
    configured = launcher or os.environ.get("MVMC_MPIEXEC")
    if configured:
        launcher = [configured] if os.path.isfile(configured) else shlex.split(configured)
    else:
        launcher = [shutil.which("mpiexec") or shutil.which("mpirun")]
    if not launcher or not launcher[0]:
        raise RuntimeError("MPI launcher was not found")
    flag = os.environ.get("MVMC_MPIEXEC_NUMPROC_FLAG") or "-np"
    return launcher + [flag, str(procs)] + command


def solver_command(procs, command, *, launcher=None):
    """Optionally launch one-rank MPI references on systems without singleton support."""
    count = int(1 if procs is None else procs)
    if count < 1:
        raise ValueError("Expected a positive rank count")
    if count == 1 and os.environ.get("MVMC_MPI_SINGLETON", "0") != "1":
        return command
    return mpi_command(count, command, launcher=launcher)


def update_modpara(filename, updates, remove_prefixes=(), *, require_existing=False):
    """Edit Expert fields in place, dropping keys explicitly mapped to None."""
    found = set()
    lines = []
    with open(filename) as f:
        for line in f:
            words = line.split()
            if words and words[0].startswith(tuple(remove_prefixes)):
                continue
            if words and words[0] in updates:
                if updates[words[0]] is not None:
                    lines.append("{:<15} {}\n".format(words[0], updates[words[0]]))
                found.add(words[0])
            else:
                lines.append(line)

    for key, value in updates.items():
        if key not in found and require_existing:
            raise AssertionError("{} is missing from {}".format(key, filename))
        if key not in found and value is not None:
            if lines and not lines[-1].endswith("\n"):
                lines[-1] += "\n"
            lines.append("{:<15} {}\n".format(key, value))

    with open(filename, "w") as f:
        f.writelines(lines)


def prepare_expert(data, work, updates=None, ranks=1):
    """Create the case and return its command for execution in work."""
    work = Path(work)
    if work.exists():
        shutil.rmtree(work)
    work.mkdir(parents=True)
    copy_defs(data, work)
    if updates:
        update_modpara(work / "modpara.def", updates)
    command = [str(Path.cwd().parents[1] / "src/mVMC/vmc.out"), "-e", "namelist.def"]
    if (work / "initial.def").is_file():
        command.append("initial.def")
    return solver_command(ranks, command)

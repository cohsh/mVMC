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


def write_initial_parameter(path, workdir, projector_scale=0.08, *, orbital_seed=None,
                            complex_pairs=False):
    """Deterministic Standard pairing, including both equal-spin sectors when enabled."""
    directory = Path(workdir)
    projectors = sum(read_definition_count(directory / name, key) for name, key in (
        ("gutzwilleridx.def", "NGutzwillerIdx"), ("jastrowidx.def", "NJastrowIdx")))
    orbitals = parse_norbitalidx(directory / "orbitalidx.def")
    namelist = directory / "namelist.def"
    if namelist.is_file():
        for key, value, *_ in definition_fields(namelist):
            if key.casefold() == "orbitalparallel":
                orbitals += 2 * parse_norbitalidx(directory / value)
    if complex_pairs and orbital_seed is None:
        raise ValueError("Complex pair amplitudes need a fixed orbital seed")
    values = [0.0] * 6
    for i in range(projectors):
        values.extend((projector_scale * math.sin(0.31 * (i + 1)), 0.0, 0.0))
    # On a square grid of independent pair amplitudes the two harmonics
    # span at most four columns. Keep them for legacy fixtures only.
    rng = random.Random(orbital_seed) if orbital_seed is not None else None
    for i in range(orbitals):
        amplitude = (2 * rng.random() - 1 if rng is not None else
                     math.sin(0.37 * (i + 1)) + 0.23 * math.cos(0.19 * (i + 2)))
        values.extend((amplitude, 2 * rng.random() - 1 if complex_pairs else 0.0, 0.0))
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
            r"(?:order=(\d+) residual=(\S+)(?: ranks=(\d+))?(?: components=(2))?|reason=([a-z-]+))"
            r"(?: gram=(cpu|device|fallback) workspace_bytes=(\d+) gram_seconds=(\S+))?", line.rstrip())
        if not match:
            raise ValueError("Malformed SR solver report")
        method, active, count, order, value, ranks, components, reason, backend, memory, elapsed = match.groups()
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
            if ranks is not None:
                if int(ranks) < 2:
                    raise ValueError("Invalid distributed SR solver report")
                record["ranks"] = int(ranks)
            if components:
                record["components"] = int(components)
            total = samples * record.get("ranks", 1) * record.get("components", 1)
            expected = total if method == "sample" else int(active)
            if (method == "cg" or int(order) != expected or
                    not 0 < expected <= min(total, int(active)) or
                    not math.isfinite(residual) or residual < 0):
                raise ValueError("Invalid SR factor order or residual")
            record.update(order=expected, residual=residual)
        if backend:
            if (method != "sample" or ranks or reason or not 0 <= float(elapsed) < math.inf or
                    (len(history[i]) == 9 and history[i][8] != 0)):
                raise ValueError("Invalid sample-space Gram execution")
            size = 8 * expected * (int(active) + expected) if backend == "device" else 0
            if int(memory) != size:
                raise ValueError("Wrong Gram workspace size")
            record.update(gram=backend, workspace_bytes=size, gram_seconds=float(elapsed))
        records.append(record)
    if records and len(records) != len(history):
        raise ValueError("Incomplete SR solver reports")
    return records


def sr_run(work):
    from mvmc_data import read_srinfo
    fields = modpara_values(work / "modpara.def")
    history, cg = read_srinfo(work / "output/zvo_SRinfo.dat")
    if len(history) != int(fields["NSROptItrStep"]):
        raise ValueError("Incomplete SR history")
    return fields, history, cg


def cg_counts(iterations):
    return dict(steps=len(iterations), failed_or_retried=sum(i < 0 for i in iterations),
                iterations=sum(i for i in iterations if i >= 0))


def sr_solvers(work):
    """Summarize an optimization using the standard output prefix."""
    fields, history, cg = sr_run(work)
    with (work / "run.log").open() as log:
        records = sr_solver_steps(log, history, int(fields["NVMCSample"]))
    diagnostics = {}
    if cg:
        # An accepted Gram step reports zero, which is also possible for
        # CG with a zero RHS. Identify the method from the solver log.
        iterations = [int(row[8]) for i, row in enumerate(history)
                      if not records or records[i]["method"] == "cg"]
        diagnostics["cg"] = cg_counts(iterations)
    if not records:
        return dict(mode="unreported", **diagnostics)
    if any("gram" in r for r in records):
        diagnostics["gram_steps"] = records
    counts = {}
    for row in records:
        label = row["method"]
        if "reason" in row:
            label += "/" + row["reason"]
        counts[label] = counts.get(label, 0) + 1
    return dict(mode="reported", steps=len(records), counts=counts, **diagnostics,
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


def measurement_steps_key(fields):
    key = {"0": "NSROptItrStep", "1": "NDataQtySmp"}.get(str(fields["NVMCCalMode"]))
    if key not in fields or int(fields[key]) <= 0:
        raise ValueError("Expected an SR or fixed-state measurement count")
    return key


def _visit_counts(work, prefixes, schemas):
    """Check one partition of the requested samples per bin or SR step."""
    mode = None
    totals = dict(steps=0, samples=0)
    with (work / "run.log").open() as stream:
        for line in stream:
            if not line.startswith(prefixes):
                continue
            label = line.split()[0]
            if label not in schemas or (mode and mode != label):
                raise ValueError("Malformed or mixed visit reports")
            if not mode:
                mode = label
                steps_key, names = schemas[mode]
                pattern = re.compile(mode + r" samples=(\d+)" +
                                     "".join(rf" {name}=(\d+)" for name in names))
                fields = modpara_values(work / "modpara.def")
                if mode == "MVMC_CUDA_BATCH":
                    steps_key = measurement_steps_key(fields)
                samples, steps = (int(fields[key]) for key in ("NVMCSample", steps_key))
                totals.update(dict.fromkeys(names, 0))
            match = pattern.fullmatch(line.rstrip())
            if not match:
                raise ValueError("Malformed visit report")
            count, *parts = map(int, match.groups())
            if count < 1 or count != samples or sum(parts) != count:
                raise ValueError("Inconsistent visit counts")
            totals["steps"] += 1
            totals["samples"] += count
            for name, value in zip(names, parts):
                totals[name] += value
    if not mode:
        return {"mode": "unreported"}
    if totals["steps"] != steps:
        raise ValueError("Incomplete or repeated visit reports")
    return dict(mode=mode, **totals)


def cmake_fields(build, selected):
    """Read only the explicitly requested build fields."""
    cache = {}
    with (build / "CMakeCache.txt").open() as source:
        for line in source:
            name = line.partition(":")[0]
            if name in selected:
                cache[name] = line.partition("=")[2].strip()
    return cache


def cmake_enabled(value):
    return value.upper() in ("ON", "YES", "TRUE", "1")


def require_cuda_unset():
    """Only individual device trials may enable a CUDA solver path."""
    for key in ("MVMC_CUDA_BATCH", "MVMC_CUDA_SR", "MVMC_SR_ORDERED", "MVMC_SR_UNIT_TOL",
                "MVMC_CHAINS", "MVMC_CHAIN_TRACE", "MVMC_CHAIN_BACKEND",
                "MVMC_CHAIN_LOCAL", "MVMC_CHAIN_ATTEMPTS", "MVMC_CHAIN_SQUARE", "MVMC_CHAIN_CONTROL",
                "MVMC_CUDA_HOPS", "MVMC_TEST_HOP_FAILURE", "MVMC_TEST_CHAIN_REPLAY", "MVMC_TEST_CHAIN_SR_REPLAY",
                "MVMC_CUDA_GRAM", "MVMC_SR_FIXED_SUM", "MVMC_SR_GRAM_REFINE"):
        if key in os.environ:
            raise ValueError(f"Unset {key} before starting tests or CPU benchmarks")


def cuda_sr(work):
    """Distinguish device updates from CPU replays and fallbacks."""
    fields, history, cg = sr_run(work)
    records = []
    replayed = ("accepted", "trajectory")
    ordered = []
    factors = []
    probe = None
    with (work / "run.log").open() as log:
        for line in log:
            if line.startswith("MVMC_SR_UNIT_TOL"):
                scale = re.fullmatch(r"MVMC_SR_UNIT_TOL active=(\d+) scale=(\d+)", line.strip())
                if not scale or not cg or len(factors) >= len(history):
                    raise ValueError("Invalid unit tolerance report")
                active, factor = map(int, scale.groups())
                if (active != history[len(factors)][1] or active <= 0 or
                        factor != 1 << (active - 1).bit_length()):
                    raise ValueError("Unexpected CG scale")
                factors.append(factor)
                continue
            if line.startswith("MVMC_SR_ORDERED"):
                order = re.fullmatch(r"MVMC_SR_ORDERED active=(\d+) samples=(\d+) lanes=(\d+)", line.strip())
                if not order or not cg or len(ordered) >= len(history):
                    raise ValueError("Invalid fixed-order SR report")
                n, m, lanes = map(int, order.groups())
                if (n != history[len(ordered)][1] or m != int(fields["NVMCSample"]) or
                        lanes <= 0 or lanes & (lanes - 1) or (ordered and lanes != ordered[0])):
                    raise ValueError("Inconsistent fixed-order SR dimensions")
                ordered.append(lanes)
                continue
            if line.startswith("MVMC_SR_FIRST_PRODUCT"):
                item = re.fullmatch(r"MVMC_SR_FIRST_PRODUCT max_abs=(\S+) reference_max=(\S+)", line.strip())
                if not item or probe is not None:
                    raise ValueError("Invalid SR product probe")
                probe = dict(max_abs=float(item[1]), reference_max=float(item[2]))
                if not all(0 <= v < math.inf for v in probe.values()):
                    raise ValueError("Nonfinite or negative SR product probe")
                continue
            if not line.startswith("MVMC_CUDA_SR"):
                continue
            if not cg or len(records) >= len(history):
                raise ValueError("Unexpected CUDA SR report")
            row = history[len(records)]
            skipped = re.fullmatch(r"MVMC_CUDA_SR skipped=(stored|distributed|inactive)", line.strip())
            if skipped:
                if probe is not None or (skipped[1] == "inactive") != (row[1] == 0):
                    raise ValueError("CUDA SR skip disagrees with active dimension")
                records.append(dict(result=skipped[1]))
                continue
            match = re.fullmatch(
                r"MVMC_CUDA_SR active=(\d+) samples=(\d+) parts=([12]) scaled=([01]) "
                r"matrix_bytes=(\d+) workspace_bytes=(\d+) products=(\d+) iterations=(-?\d+) "
                r"residual=(\S+) max_delta=(\S+) setup_seconds=(\S+) attempt_seconds=(\S+) replay_seconds=(\S+) "
                r"result=(device|accepted|trajectory|panels|empty|setup|product|iteration|idle|residual)", line.strip())
            if not match:
                raise ValueError("Malformed CUDA SR report")
            n, m, parts, scaled, matrix, workspace, count, steps = map(int, match.groups()[:8])
            residual, delta, setup, elapsed, replay = map(float, match.groups()[8:13])
            result = match[14]
            if (n != row[1] or n <= 0 or m != int(fields["NVMCSample"]) or
                    not (0 <= setup <= elapsed < math.inf and 0 <= replay < math.inf)):
                raise ValueError("Inconsistent CUDA SR dimensions or times")
            started = result not in ("panels", "empty", "setup")
            if (matrix != (8*n*m*parts if started else 0) or
                    workspace != (matrix + 8*(2*n+m) if started else 0) or
                    (not started and (count or steps or setup))):
                raise ValueError("Inconsistent CUDA SR transfer or allocation")
            device = result == "device"
            if probe is not None and (device or count <= scaled):
                raise ValueError("Unexpected product probe in GPU solve")
            if device or result in replayed:
                if (m <= 0 or steps < 0 or count == 0 or count != steps + steps//20 + scaled or
                        not math.isfinite(residual) or residual < 0 or
                        (result != "trajectory" and steps != row[8])):
                    raise ValueError("Invalid CUDA SR solve")
            if result in replayed:
                if ((row[8] >= 0 and not 0 <= delta < math.inf) or
                        (result == "accepted" and delta != 0)):
                    raise ValueError("Invalid CUDA SR replay")
            elif replay or (device and not math.isnan(delta)):
                raise ValueError("Unexpected CUDA SR replay")
            records.append(dict(result=result, active=n, samples=m, parts=parts, scaled=scaled, products=count,
                                iterations=steps, matrix_bytes=matrix, workspace_bytes=workspace,
                                vector_bytes=16*n*count, setup_seconds=setup, attempt_seconds=elapsed,
                                replay_seconds=replay, cpu_info=None if device else int(row[8]),
                                max_delta=delta if math.isfinite(delta) else None,
                                residual=residual if math.isfinite(residual) else None))
            if probe is not None:
                records[-1]["first_product"] = probe
                probe = None
    if probe is not None:
        raise ValueError("Orphan SR product probe")
    order = dict(ordered_steps=len(ordered), lanes=ordered[0] if ordered else None)
    if factors:
        order["rhs_scales"] = factors
    if not records:
        return dict(mode="unreported", **order) if ordered or factors else {"mode": "unreported"}
    if len(records) != len(history):
        raise ValueError("Incomplete CUDA SR history")
    device_steps = sum(r["result"] == "device" for r in records)
    if device_steps and any(r["result"] in replayed for r in records):
        raise ValueError("Mixed CUDA SR device and replay reports")
    return dict(mode="MVMC_CUDA_SR", device_steps=device_steps, **order,
                matched=sum(r["result"] == "accepted" for r in records),
                cg=cg_counts([int(row[8]) for row, entry in zip(history, records)
                              if entry["result"] not in ("stored", "inactive")]), steps=records)


HOP_COUNTS = ("calls", "device", "host", "fallback", "skipped", "terms")
_HOP_TRANSFERS = ("inverse_uploads", "inverse_bytes", "reuses", "h2d_calls", "h2d_bytes",
                  "d2h_calls", "d2h_bytes", "blocking_copies")


def _counter_fields(names):
    return "".join(rf" {name}=(?P<{name}>\d+)" for name in names)


def _counters(match):
    return {k: int(v) for k, v in match.groupdict().items() if v is not None}


_CHAIN_RECORD = re.compile(r"MVMC_CHAINS backend=(cpu|cuda|fallback)" + _counter_fields(
    ("chains", "samples", "warmup", "proposals", "accepted", "refreshes", "green", "sr_rows",
     "h2d", "d2h")) + "(?:" + _counter_fields(("host_starts", "ordered")) +
    "(?:" + _counter_fields(("deferred",)) + "(?:" + _counter_fields(("replayed",)) + ")?)?)?")
_CHAIN_SR = re.compile(r"MVMC_CHAIN_SR" + _counter_fields(("resident", "h2d", "d2h")))
_CHAIN_MIX = re.compile(r"MVMC_CHAIN_MIX" + _counter_fields(("local_parts", "attempts")))
_SERIES = re.compile(r"MVMC_SERIES" + _counter_fields(("chain", "seed", "accepted")) + r" energy=(\S+)")
_SQUARE = re.compile(r"MVMC_SQUARE" + _counter_fields(("chain", "seed", "side", "electrons")) +
                     r" doubles=(?P<doubles>[0-9,]+) staggered=(?P<staggered>[-0-9,]+)")
CONTROLS = ("kinetic", "charge", "spin", "current")
_CONTROL_VALUES = "".join(rf" {key}=(?P<{key}>[-+0-9.,eE]+)" for key in CONTROLS)
_CONTROL_MEAN = re.compile("MVMC_CONTROL_MEAN" + _counter_fields(("samples",)) + _CONTROL_VALUES)
_CONTROL = re.compile("MVMC_CONTROL" + _counter_fields(("chain", "seed")) + _CONTROL_VALUES)
_WALKER_COUNTS = ("accepted", "doubles", "staggered2")
_WALKER = re.compile("MVMC_WALKER" + _counter_fields(("chain", "seed") + _WALKER_COUNTS) +
                     r" energy=(?P<energy>[-+0-9.eE]+)" + _CONTROL_VALUES)
# Sums over the visits of one walker, as the solver reports them with controls.
WALKER_SUMS = ("doubles", "staggered2", "energy") + CONTROLS


def _walker_record(records, pattern, index, seed):
    row = pattern.fullmatch(next(records, ""))
    if not row or int(row["chain"]) != index or int(row["seed"]) != seed:
        raise ValueError("Missing or reordered walker trace")
    return row


def _trace_values(text, count):
    values = list(map(float, text.split(",")))
    if len(values) != count or not all(map(math.isfinite, values)):
        raise ValueError("Incomplete or nonfinite walker data")
    return values


def _ordered_sum(values):
    """Add in the solver's order so that binary64 totals agree in every digit."""
    total = 0.0
    for value in values:
        total += value
    return total


def _walker_sums(records, seeds, visits, sites, limit):
    """Read one bin of per-walker sums and acceptance counts in walker order."""
    sums = {key: [] for key in WALKER_SUMS}
    accepted = []
    for i, seed in enumerate(seeds):
        walker = _walker_record(records, _WALKER, i, seed)
        counts = {key: int(walker[key]) for key in _WALKER_COUNTS}
        # Twice the staggered spin is even and bounded by the site count.
        if (counts["accepted"] > limit or counts["doubles"] > visits * sites
                or counts["staggered2"] % 4 or counts["staggered2"] > visits * sites * sites):
            raise ValueError("Invalid walker sums")
        accepted.append(counts["accepted"])
        for key in WALKER_SUMS:
            sums[key].append(counts[key] if key in counts else _trace_values(walker[key], 1)[0])
    return sums, accepted


def chain_reports(work, count, *, series_tool=None, trace=True, square=None,
                  local_parts=None, attempts=None, counters_only=False, control=False):
    """Verify step counters and, when requested, every individual walker trace."""
    fields = modpara_values(work / "modpara.def")
    if counters_only and (trace or series_tool is not None):
        raise ValueError("Counter-only timing cannot include series diagnostics")
    if not trace and not counters_only and int(fields["NVMCCalMode"]) != 0:
        raise ValueError("Fixed-state diagnostics require walker traces")
    steps = int(fields[measurement_steps_key(fields)])
    samples, warmup, seed, interval, sites = (int(fields[key]) for key in
        ("NVMCSample", "NVMCWarmUp", "RndSeed", "NVMCInterval", "Nsite"))
    if min(count, samples, interval, sites) < 1 or samples % count or warmup < 0:
        raise ValueError("Expected equally sized nonempty chains")
    seeds = list(range(seed, seed + count))
    energy = [[] for _ in seeds]
    if local_parts is not None and (type(local_parts) is not int or not 0 <= local_parts <= 15):
        raise ValueError("Invalid fraction of local proposals")
    if attempts is not None and (local_parts is None or type(attempts) is not int or attempts < 1):
        raise ValueError("Invalid mixed proposal count")
    per_interval = interval * sites if attempts is None else attempts
    # Always recognize controls so unexpected diagnostics invalidate a timing.
    prefixes = ("MVMC_CHAINS", "MVMC_SERIES", "MVMC_CHAIN_SR", "MVMC_CHAIN_MIX", "MVMC_CONTROL",
                "MVMC_WALKER")
    if type(control) is not bool or (control and square is None):
        raise ValueError("Control variates require a square lattice")
    if square is not None:
        if ((not trace and not control) or int(fields["NVMCCalMode"]) != 1 or not isinstance(square, int)
                or square < 2 or square % 2 or square*square != sites):
            raise ValueError("Expected fixed-state measurements on an even square lattice")
        prefixes += ("MVMC_SQUARE",)
        electrons = None
        occupancy = [[] for _ in seeds]
        staggered_z2 = [[] for _ in seeds]
        if control and trace:
            controls = {name: [[] for _ in seeds] for name in CONTROLS}
    reports = []
    with (work / "run.log").open() as log:
        records = (line.rstrip() for line in log if line.startswith(prefixes))
        for line in records:
            transfer = _CHAIN_SR.fullmatch(line)
            if transfer:
                sr = _counters(transfer)
                if (not reports or reports[-1]["backend"] != "cuda" or
                        not reports[-1].get("deferred") or "resident" in reports[-1] or
                        sr["resident"] not in (0, 1) or
                        (sr["resident"] and not min(sr["h2d"], sr["d2h"]))):
                    raise ValueError("Invalid resident SR report")
                reports[-1]["resident"] = sr["resident"]
                for direction in ("h2d", "d2h"):
                    reports[-1][direction] += sr[direction]
                continue
            match = _CHAIN_RECORD.fullmatch(line)
            if not match or len(reports) >= steps:
                raise ValueError("Malformed or unexpected chain report")
            row = _counters(match)
            recovered = max(row.get("host_starts", 0), row.get("replayed", 0))
            if (recovered > (count if match[1] == "cuda" else 0) or
                    row.get("ordered", 0) > int(bool(row["sr_rows"])) or
                    row.get("deferred", 0) > int(match[1] == "cuda" and bool(row["sr_rows"]))):
                raise ValueError("Invalid walker initialization or summation mode")
            if local_parts is not None:
                mix = _CHAIN_MIX.fullmatch(next(records, ""))
                if (not mix or int(mix["local_parts"]) != local_parts or
                        int(mix["attempts"]) != per_interval):
                    raise ValueError("Mismatched mixed proposal schedule")
                row.update(local_parts=local_parts, attempts=per_interval)
            proposals = (samples + count * warmup) * per_interval
            if control:
                row["walkers"], row["accepted_by_chain"] = _walker_sums(
                    records, seeds, samples // count, sites, proposals // count)
                means = _CONTROL_MEAN.fullmatch(next(records, ""))
                if not means or int(means["samples"]) != samples or row["sr_rows"]:
                    raise ValueError("Missing or inconsistent control means")
                row["control_means"] = {key: _trace_values(means[key], 1)[0] for key in CONTROLS}
                # The solver forms each mean from the walker sums in this order.
                for name in CONTROLS:
                    if _ordered_sum(row["walkers"][name]) / samples != row["control_means"][name]:
                        raise ValueError(f"Inconsistent {name} control mean")
                if sum(row["accepted_by_chain"]) != row["accepted"]:
                    raise ValueError("Inconsistent chain acceptance total")
            resident = (reports and reports[-1]["backend"] == "cuda" and
                        int(fields["NVMCCalMode"]) == 1 and row["sr_rows"] == 0)
            if (row["chains"] != count or row["samples"] != samples or
                    row["warmup"] != warmup or row["proposals"] != proposals or
                    not count <= row["refreshes"] <= count + row["accepted"] or
                    (match[1] != "cuda" and (row["h2d"] or row["d2h"])) or
                    (match[1] == "cuda" and (not row["d2h"] or (not resident and not row["h2d"])))):
                raise ValueError("Inconsistent chain work or transfers")
            if not trace:
                if not 0 <= row["accepted"] <= proposals:
                    raise ValueError("Invalid aggregate acceptance count")
                reports.append(dict(row, backend=match[1]))
                warmup = 1
                continue
            accepted = []
            for i, expected in enumerate(seeds):
                series = _walker_record(records, _SERIES, i, expected)
                values = _trace_values(series[4], samples // count)
                accepted.append(int(series["accepted"]))
                if accepted[-1] > proposals // count:
                    raise ValueError("Invalid chain acceptance history")
                energy[i].extend(values)
                # With controls the solver also reports each sum over these visits.
                checks = dict(energy=_ordered_sum(values)) if control else {}
                if square is not None:
                    visit = _walker_record(records, _SQUARE, i, expected)
                    if int(visit["side"]) != square or row["sr_rows"]:
                        raise ValueError("Unexpected square trace")
                    if electrons is None:
                        electrons = int(visit["electrons"])
                    if (int(visit["electrons"]) != electrons or electrons % 2 or
                            not 0 < electrons < 2*sites):
                        raise ValueError("Invalid square trace particle count")
                    doubles = visit["doubles"].split(",")
                    spins = visit["staggered"].split(",")
                    if len(doubles) != len(values) or len(spins) != len(values):
                        raise ValueError("Incomplete square trace")
                    counts = dict(doubles=0, staggered2=0)
                    for d, m in zip(map(int, doubles), map(int, spins)):
                        # Only singly occupied sites contribute to twice the
                        # staggered spin. Square before averaging over visits.
                        if not max(0, electrons-sites) <= d <= electrons//2 or m % 2 or abs(m) > electrons-2*d:
                            raise ValueError("Inconsistent double occupancy or staggered spin")
                        occupancy[i].append(d / sites)
                        staggered_z2[i].append(m*m / (4*sites*sites))
                        counts["doubles"] += d
                        counts["staggered2"] += m*m
                    if control:
                        checks.update(counts)
                if control:
                    record = _walker_record(records, _CONTROL, i, expected)
                    for name in CONTROLS:
                        samples_i = _trace_values(record[name], len(values))
                        controls[name][i].extend(samples_i)
                        checks[name] = _ordered_sum(samples_i)
                    # Both records use 17 significant digits, so every sum
                    # must match the trace exactly.
                    if any(row["walkers"][key][i] != value for key, value in checks.items()):
                        raise ValueError("Walker sums disagree with the trace")
            if control and accepted != row["accepted_by_chain"]:
                raise ValueError("Walker acceptance disagrees with the trace")
            if sum(accepted) != row["accepted"]:
                raise ValueError("Inconsistent chain acceptance total")
            reports.append(dict(row, backend=match[1], accepted_by_chain=accepted))
            warmup = 1
    if len(reports) != steps or any(s.get("deferred") and "resident" not in s for s in reports):
        raise ValueError("Incomplete chain history")
    result = dict(seeds=seeds, steps=reports)
    if control:
        # Add the bins in order. A single bin keeps the solver's own digits.
        result["walkers"] = dict(visits=steps * (samples // count), **{
            key: [(sum if key in _WALKER_COUNTS else _ordered_sum)(
                      report["walkers"][key][i] for report in reports) for i in range(count)]
            for key in WALKER_SUMS})
    if trace:
        result["energy"] = energy
    if square is not None and trace:
        result.update(double_occupancy=occupancy, staggered_z2=staggered_z2)
        if control:
            result["controls"] = controls
    if series_tool is not None and int(fields["NVMCCalMode"]) == 1:
        from diagnose import ordered_rows
        result["ordered"] = ordered_rows(energy, series_tool)
    return result


_HOP_RECORD = re.compile(r"MVMC_CUDA_HOPS phase=(sample|measure)" +
                         _counter_fields(HOP_COUNTS + ("workspace_bytes",)) +
                         "(?:" + _counter_fields(_HOP_TRANSFERS) + ")?")


def hop_transfer_fields(reports):
    """Allow legacy reports, but never silently sum partial transfer data."""
    fields = None
    for report in reports:
        for phase in ("sample", "measure"):
            for row in report.get(phase, ()):
                present = tuple(k for k in _HOP_TRANSFERS if k in row)
                if (present and present != _HOP_TRANSFERS) or (fields is not None and fields != present):
                    raise ValueError("Incomplete or mixed CUDA hop transfer records")
                fields = present
                if not fields:
                    continue
                uploads, size, reuse, sent, outgoing, received, incoming, blocking = (
                    row[k] for k in fields)
                # A failed call may have enqueued an upload or returned a
                # product that the host rejected before committing the move.
                attempts = uploads + reuse
                if (sent != uploads or blocking != received or
                        not row["device"] <= received <= attempts <= row["calls"] + row["skipped"] or
                        (reuse and (reuse >= received or not uploads or phase != "sample")) or
                        (row["host"] and attempts) or
                        not uploads * 8 <= size <= uploads * row["workspace_bytes"] or
                        (uploads and size % (8 * uploads)) or outgoing < size or
                        (not sent and outgoing) or incoming < received * 8 or
                        (not received and incoming) or incoming % 8):
                    raise ValueError("Inconsistent CUDA hop transfers")
    return fields or ()


def cuda_hops(work):
    """Match completed single-hop products to the requested bins or updates."""
    phases = {"sample": [], "measure": []}
    with (work / "run.log").open() as log:
        for line in log:
            if not line.startswith("MVMC_CUDA_HOPS"):
                continue
            match = _HOP_RECORD.fullmatch(line.strip())
            if not match:
                raise ValueError("Malformed CUDA hop record")
            phase = match[1]
            row = _counters(match)
            calls, device, host, fallback, _, terms = (row[k] for k in HOP_COUNTS)
            memory = row["workspace_bytes"]
            if (calls != device + host + fallback or terms < calls or
                    (not calls and terms) or (phase == "sample" and calls != terms) or
                    (device and not memory) or (host and (memory or fallback or device))):
                raise ValueError("Inconsistent CUDA hop counts")
            phases[phase].append(row)
    if not any(phases.values()):
        return dict(mode="unreported")
    params = modpara_values(work / "modpara.def")
    steps = int(params[measurement_steps_key(params)])
    if any(len(rows) != steps for rows in phases.values()) or any(
            r["calls"] + r["skipped"] != int(params["NVMCSample"]) for r in phases["measure"]):
        raise ValueError("Incomplete or excessive CUDA hop history")
    hop_transfer_fields([phases])
    return dict(mode="MVMC_CUDA_HOPS", **phases)


def cuda_batches(work):
    """Audit the single-rank CUDA/CPU split across measurement batches."""
    return _visit_counts(work, "MVMC_CUDA_BATCH", {
        "MVMC_CUDA_BATCH": ("NDataQtySmp", ("accelerated", "fallback")),
    })


def sr_visits(work):
    """Audit reuse in SR or fixed-state measurements."""
    streamed = ("reused", "shared", "rebuilt")
    result = _visit_counts(work, ("MVMC_STREAM_", "MVMC_REUSE_MEASUREMENT"), {
        "MVMC_STREAM_SR": ("NSROptItrStep", streamed),
        "MVMC_STREAM_FIXED": ("NDataQtySmp", streamed),
        "MVMC_STREAM_CHECKED": ("NDataQtySmp", ("reused", "shared", "checked", "rebuilt")),
        "MVMC_REUSE_MEASUREMENT": ("NSROptItrStep", ("reused", "rebuilt")),
    })
    if result["mode"] == "MVMC_REUSE_MEASUREMENT":
        result["shared"] = 0
    return result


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


def expert_model(argv, modes=()):
    """Resolve the model and optional single test mode in a CTest work tree."""
    if not (len(argv) == 2 or (len(argv) == 3 and argv[2] in modes)):
        options = " [" + "|".join(modes) + "]" if modes else ""
        print("usage: {} <model name>{}".format(argv[0], options))
        raise SystemExit(-1)
    model = argv[1]
    root = os.getcwd()
    return model, root, os.path.join(root, "data", model)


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

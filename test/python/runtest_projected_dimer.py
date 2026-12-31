"""Test equivalent regular and partially singular canonical pair states."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "skills/mvmc-validation/scripts"))
import hubbard_dimer as dimer
from nbodyg_exact_oracle import write_initial
from mvmc_data import read_energy, read_table
from regression import (chain_reports, charge_inversions, check_mpi_size, cmake_enabled, cmake_fields,
                        cuda_batches, cuda_hops, cuda_sr, read_time, sr_solvers)


SEED = 11
SAMPLES = 512
DT, SHIFT = 0.01, 0.01
ONE_ENTRY = (0, 0, 0, 1)
ALL_ENTRIES = (1, 1, 1, 1)


def check_update(work, pair, local, *, optimize=ONE_ENTRY):
    # Independent rank-one reference. With D = F00 + F11 and S = F01 + F10,
    # the derivative difference between the doublon and separated states
    # is d = (1/D, -1/S, -1/S, 1/D). The sampled indicator variance cancels.
    # For k active real directions, solve for each d_i * update_i using
    # the common denominator k + SHIFT. The scalar case also tests a global
    # complex phase and derivatives contributed by a zero Pfaffian.
    rows = read_table(work / "output/zqp_opt.dat", 3 * (2 + pair.size)).reshape(-1, 3)
    if not local.min() < rows[0, 0] < local.max():
        raise AssertionError(f"{work.name}: SR did not visit both energy levels")
    updated = (rows[2:, 0] + 1j * rows[2:, 1]).reshape(pair.shape)
    expected = pair / pair[0, 1]
    doublon, separated = expected.trace(), expected[0, 1] + expected[1, 0]
    inverse = np.array([[doublon, -separated], [-separated, doublon]])
    inverse *= np.reshape(optimize, pair.shape)
    active = sum(optimize)
    expected -= 2 * DT * (local[1] - local[0]) * inverse / (active + SHIFT)
    # Canonical rescaling also affects entries with zero update.
    expected /= expected[0, 1]
    np.testing.assert_allclose(updated / updated[0, 1], expected, rtol=0,
                               atol=dimer.IDENTITY_TOLERANCE, equal_nan=False,
                               err_msg=work.name)
    return rows


def projected_pairs():
    # Identity plus site exchange projects all inputs to the same pair
    # state. The mixed case crosses the singular boundary on each hop.
    return {
        "regular": dimer.PAIR_MATRIX,
        "singular": np.array([[2 * dimer.PAIR, 2.0], [0.0, 0.0]]),
        "mixed": np.array([[2 * dimer.PAIR, 1.0], [1.0, 0.0]]),
    }


def verified_measurement(work, local, seed, ratio=dimer.PAIR):
    summary, hops, occupations = dimer.read_measurement(work, seed, local)
    d = summary["double_occupancy"]
    if (summary["identity_residual"] > dimer.IDENTITY_TOLERANCE or
            not np.all(occupations.real > 0) or d >= 1):
        raise AssertionError((work.name, summary, occupations))
    # At each source j, one spin can hop from a separated pair and two
    # from a doublon. The row order in HOPS is by destination, then spin.
    green = hops[:, 0] + 1j * hops[:, 1]
    expected = (1 - d) * ratio + 2 * occupations[::-1] / ratio
    np.testing.assert_allclose(green.reshape(2, 2).sum(axis=1), expected, rtol=0,
                               atol=dimer.IDENTITY_TOLERANCE, err_msg=work.name)
    return summary, np.r_[summary["energy"], green, occupations]


def check_observables(work, local, ratio=dimer.PAIR):
    return verified_measurement(work, local, SEED, ratio)[1]


def run_case(solver, work, pair, procs, cg=None, path=0, *,
             samples=SAMPLES, seed=SEED, optimize=ONE_ENTRY, store=None, bins=1, translations=2,
             transfers=None, greens=None):
    # SR-CG supports independent chains only. Split a single
    # chain over all ranks for fixed-state and direct SR runs.
    settings = dict(NDataQtySmp=bins, NExUpdatePath=path, NSplitSize=1 if cg else int(procs or 1))
    if cg is not None:
        settings.update(NVMCCalMode=0, NSROptItrStep=1, NSROptItrSmp=1,
                        NSRCG=cg, DSROptStepDt=DT, DSROptStaDel=SHIFT)
    if store is not None:
        settings["NStore"] = store
    dimer.prepare(work, samples, seed, pair_matrix=pair, n_mp_trans=translations,
                  optimize=optimize, settings=settings)
    if transfers is not None:
        dimer.write_def(work, "trans.def", "NTransfer", len(transfers), transfers)
    if greens is not None:
        dimer.write_def(work, "greenone.def", "NCisAjs", len(greens),
                        [" ".join(map(str, row)) for row in greens])
    try:
        dimer.run(solver, work, procs)
        if procs:
            check_mpi_size((work / "run.log").read_text(), procs)
    except subprocess.CalledProcessError:
        print(work.name, (work / "run.log").read_text(), file=sys.stderr)
        raise


def charge_inversion(solver, directory):
    # Only the two doublons have support. Local hops cannot change the
    # configuration. With a half-probability proposal the two-state chain
    # has probabilities (1, 4)/5 and subleading eigenvalue 3/8.
    work = directory / "asymmetric"
    dimer.prepare(work, 8192, SEED, pair_matrix=np.diag([1., 2.]))
    dimer.run(solver, work)
    counts = charge_inversions(work)
    if not 0 < counts["accepted"] < counts["attempts"]:
        raise AssertionError(counts)
    hops, occupations = dimer.read_correlators(work, SEED)
    np.testing.assert_allclose(occupations, [0.2, 0.8], atol=0.05, rtol=0)
    np.testing.assert_array_equal(hops, np.zeros_like(hops))

    # Local hops now have support. The bare orbitals have equal
    # amplitudes. A site-dependent Gutzwiller factor alone sets the
    # weights to 1 and 4 for doublons and 1 for each separated state.
    work = directory / "correlated"
    pair = np.ones((2, 2))
    dimer.prepare(work, 16384, SEED, pair_matrix=pair)
    dimer.write_def(work, "gutzwilleridx.def", "NGutzwillerIdx", 2,
                    ["0 0", "1 1", "0 0", "1 0"], 0)
    with (work / "namelist.def").open("a") as stream:
        stream.write("Gutzwiller gutzwilleridx.def\n")
    write_initial(work, [0., np.log(2.), *pair.flat])
    dimer.run(solver, work)
    _, occupations = dimer.read_correlators(work, SEED)
    np.testing.assert_allclose(occupations, np.array([1., 4.])/7, atol=0.03, rtol=0)


def check_records(outputs, filenames):
    for filename in filenames:
        records = [(output / filename).read_bytes() for output in outputs]
        if not records[0] or len(set(records)) != 1:
            raise AssertionError(f"Empty or different {filename}")
    counts = [read_time(output / "zvo_time_001.dat") for output in outputs]
    if not counts[0] or any(row != counts[0] for row in counts[1:]):
        raise AssertionError(f"Sampling counters changed in {outputs}")
    return counts[0]


def fixed_records(bins):
    return [f"zvo_{field}_{index:03d}.dat" for index in range(1, bins + 1)
            for field in ("out", "var", "cisajs", "NBodyG")]


def check_cuda(solver, directory, label, pair, local, procs, *, no_device):
    cpu, gpu = (directory / f"{label}-{backend}" for backend in ("cpu", "cuda"))
    bins = 2 if label == "regular" else 1  # Refill the workspace across bins.
    for enabled, work in enumerate((cpu, gpu)):
        with patch.dict(os.environ, MVMC_CUDA_BATCH=str(enabled)):
            run_case(solver, work, pair, procs, bins=bins)
    if "MVMC_CUDA_BATCH samples=" in (cpu / "run.log").read_text():
        raise AssertionError(f"{label}: CUDA ran in the CPU control")
    summary, _ = verified_measurement(cpu, local, SEED)
    # Nonzero amplitudes and the bin normalization are powers of two. Check
    # every printed field, including operator indices and energy moments.
    check_records([cpu / "output", gpu / "output"], fixed_records(bins))

    # With unit weights the measured double occupancy counts precisely
    # the mixed-state visits for which one translated component vanishes.
    visits = SAMPLES * summary["double_occupancy"]
    doublons = round(visits)
    if not 0 < doublons < SAMPLES or abs(visits - doublons) > dimer.IDENTITY_TOLERANCE:
        raise AssertionError(f"{label}: invalid doublon count {visits}")
    expected = {"regular": 0, "singular": SAMPLES, "mixed": doublons}[label]
    samples = bins * SAMPLES
    if no_device:
        expected = samples
    counts = cuda_batches(gpu)
    total, fallback = counts["samples"], counts["fallback"]
    if total != samples or fallback != expected:
        raise AssertionError(
            f"{label}: expected {expected}/{samples} CPU fallbacks, got {fallback}/{total}")
    print(f"{label}: {total - fallback} CUDA measurements, {fallback} CPU fallbacks")


def check_cuda_sr_rebuilds(solver, directory, cases, local, procs, no_device):
    for label in ("regular", "singular"):
        for cg in (0, 1):
            work = directory / f"rebuild-{label}-{cg}"
            with patch.dict(os.environ, MVMC_CUDA_BATCH="1", MVMC_REUSE_MEASUREMENT="0"):
                run_case(solver, work, cases[label], procs, cg)
            check_update(work, cases[label], local)
            counts = cuda_batches(work)
            expected = SAMPLES if not no_device and not cg and label == "regular" else 0
            if counts["accelerated"] != expected or counts["fallback"] != SAMPLES - expected:
                raise AssertionError((work.name, counts))
            print(work.name, counts)


def check_cuda_hops(solver, directory, label, pair, local, procs, *, no_device, blocked, cg=None):
    stage = "fixed" if cg is None else "sr"
    outputs = []
    visits = {}
    modes = ["cpu", "both"]
    if label == "regular" and not (blocked or no_device) and cg is None:
        modes.append("recovery")
    for mode in modes:
        work = directory / f"hops-{stage}-{label}-{mode}"
        settings = (dict(MVMC_CUDA_HOPS="both", MVMC_TEST_HOP_FAILURE="1")
                    if mode == "recovery" else dict(MVMC_CUDA_HOPS=mode))
        with patch.dict(os.environ, OMP_NUM_THREADS="1", **settings):
            run_case(solver, work, pair, procs, cg)
        if cg is None:
            verified_measurement(work, local, SEED)
        else:
            check_update(work, pair, local)
        outputs.append(work / "output")
        reports = cuda_hops(work)
        for phase in ("sample", "measure"):
            step, = reports[phase]
            counts = (step["calls"], step["terms"], step["skipped"])
            if visits.setdefault(phase, counts) != counts:
                raise AssertionError(f"{work.name}: changed {phase} work")
            if mode == "recovery":
                expected = "fallback"
                valid = step["device"] == 1 and step["d2h_calls"] == 2
            elif mode == "cpu":
                expected = "host"
                valid = not step["device"] and not step["fallback"]
            else:
                expected = "fallback" if no_device else "device"
                valid = not step["device" if no_device else "fallback"]
            if phase == "sample" and blocked:
                # The block updater owns accepted transitions in this build.
                valid = valid and not step["calls"] and step["skipped"] > 0
            elif label == "regular":
                valid = valid and step[expected] > 0 and step["terms"] > 0
                if expected == "device":
                    valid = valid and step["blocking_copies"] == step["device"]
                    if phase == "sample":
                        valid = valid and step["reuses"] > 0 and step["inverse_uploads"] > 1
                    else:
                        valid = valid and step["inverse_uploads"] == step["device"]
            elif phase == "measure":
                # A zero component has no inverse. The other component
                # can still make the projected configuration observable.
                valid = valid and step["skipped"] > 0
            if not valid:
                raise AssertionError((work.name, phase, step))
            print(work.name, phase, step)
    files = fixed_records(1) if cg is None else [
        "zvo_out_001.dat", "zvo_var_001.dat", "zvo_SRinfo.dat", "zqp_opt.dat"]
    initial, = check_records(outputs, files)
    # Path zero has only single hops. Five printed decimal places suffice
    # to recover the accepted count for this short run, including warmup.
    accepted = round(initial["n_hop"] * initial["acc_hop"])
    calls, terms, skipped = visits["sample"]
    if not accepted or terms != calls or calls + skipped != accepted:
        raise AssertionError((stage, label, initial, visits["sample"]))


def check_control_identities(solver, directory, no_device):
    """Enumerate all two-electron states of a square with negative hoppings."""
    from runtest_varbin import prepare_case
    from regression import CONTROLS

    # One up and one down electron. The raw observables identify three
    # symmetry classes, so the oracle can check every recorded visit.
    pair = np.ones((4, 4)) + np.eye(4)
    signs = np.array([1, -1, -1, 1])

    def diagonal(i, j):
        return np.array([int(i == j)/4, (signs[i] - signs[j])**2/64])

    lookup = {}
    total = np.zeros(4)
    for i, j in np.ndindex(pair.shape):
        raw = diagonal(i, j)
        diff = np.zeros(4)
        energy = 4 * int(i == j)
        for delta in (1, 2):
            for a, b in ((i ^ delta, j), (i, j ^ delta)):
                # Explicit two-state expectation minus the current term.
                left, right = pair[i, j], pair[a, b]
                weights = np.square([left, right])
                old = np.r_[right/left/4, raw]
                other = np.r_[left/right/4, diagonal(a, b)]
                diff[:3] += np.average([old, other], weights=weights, axis=0) - old
                # Commutator with the double occupancy. The solver term
                # t r = -right/left multiplies the change of the count.
                diff[3] -= right/left * (other[1] - old[1])
                energy += right/left
        total += pair[i, j]**2 * diff
        key = (energy, *raw)
        np.testing.assert_allclose(lookup.setdefault(key, diff), diff, atol=1e-14, rtol=0)
    np.testing.assert_allclose(total, 0.0, atol=1e-14, rtol=0)
    edges = [f"{i} {s} {i ^ d} {s} -1 0" for i, s in np.ndindex(4, 2) for d in (1, 2)]

    def sample(work, backend, trace):
        prepare_case(work, complex_type=0, gutz_count=1, mode=1)
        dimer.update_modpara(work / "modpara.def", dict(Ncond=2, NVMCSample=128), require_existing=True)
        write_initial(work, [0, *pair.ravel()])
        dimer.write_def(work, "trans.def", "NTransfer", len(edges), edges)
        with patch.dict(os.environ, OMP_NUM_THREADS="1", MVMC_CHAINS="4",
                        MVMC_CHAIN_BACKEND=backend, MVMC_CHAIN_CONTROL="1",
                        MVMC_CHAIN_SQUARE="2", MVMC_CHAIN_TRACE=trace):
            dimer.run(solver, work)

    for backend in ("cpu", "cuda"):
        work = directory / f"control-{backend}"
        sample(work, backend, "1")
        # Reading the traces also checks each walker sum and mean in every digit.
        r = chain_reports(work, 4, square=2, control=True)
        expected = "fallback" if no_device and backend == "cuda" else backend
        assert all(t["backend"] == expected for t in r["steps"])
        states = list(zip(*(np.asarray(r[k]).ravel()
                            for k in ("energy", "double_occupancy", "staggered_z2"))))
        assert set(states) == set(lookup)
        actual = np.column_stack([np.asarray(r["controls"][k]).ravel() for k in CONTROLS])
        np.testing.assert_allclose(actual, [lookup[k] for k in states], atol=1e-14, rtol=0)
        # The same streams report the same sums when no trace is requested.
        plain = directory / f"control-{backend}-sums"
        sample(plain, backend, "0")
        sums = chain_reports(plain, 4, square=2, control=True, trace=False, counters_only=True)
        assert sums["walkers"] == r["walkers"] and len(r["walkers"]["energy"]) == 4
        keys = ("walkers", "accepted_by_chain", "control_means", "accepted", "backend")
        assert [[t[k] for k in keys] for t in sums["steps"]] == [[t[k] for k in keys] for t in r["steps"]]

    # Matching the sum of transfer amplitudes alone does not suffice.
    # Two extra forward terms cancel but have no matching signed multiset.
    for label, wrong, diagnostic in (
            ("magnitude", [s.replace(" -1 0", " -2 0") for s in edges], "unit-magnitude"),
            ("direction", edges + [edges[0], edges[0].replace(" -1 0", " 1 0")],
             "matching reverse transfers")):
        work = directory / f"control-{label}"
        prepare_case(work, complex_type=0, gutz_count=1, mode=1)
        dimer.write_def(work, "trans.def", "NTransfer", len(wrong), wrong)
        with patch.dict(os.environ, OMP_NUM_THREADS="1", MVMC_CHAINS="4",
                        MVMC_CHAIN_BACKEND="cpu", MVMC_CHAIN_CONTROL="1", MVMC_CHAIN_SQUARE="2"):
            with np.testing.assert_raises(subprocess.CalledProcessError):
                dimer.run(solver, work)
        assert diagnostic in (work / "run.log").read_text()


def check_square_chains(solver, directory, no_device):
    """Compare visit traces with every density product in the same two bins."""
    from runtest_varbin import prepare_case

    # A half-filled plaquette in row-major site order. Request all 64
    # ordered density products, including n_i^2 and both spin orientations.
    number = [(i, s, i, s) for s in (0, 1) for i in range(4)]
    rows = [a+b for a in number for b in number]
    edges = [f"{i} {s} {i ^ delta} {s} 1 0" for i, s, _, _ in number for delta in (1, 2)]
    signs = np.array([1, -1, -1, 1, -1, 1, 1, -1])
    # The mixed draw consumes four words per attempt. Two bins cross
    # a generator refill and retain the same walkers across the boundary.
    count, samples, parts, attempts = 4, 128, 9, 3
    reports = []
    for backend in ("cpu", "cuda"):
        work = directory / f"chains-square-{backend}"
        prepare_case(work, complex_type=0, gutz_count=1, mode=1)
        dimer.update_modpara(work / "modpara.def", dict(NDataIdxStart=1, NDataQtySmp=2, NVMCSample=samples),
                             require_existing=True)
        dimer.write_def(work, "trans.def", "NTransfer", len(edges), edges)
        dimer.write_def(work, "greentwo.def", "NCisAjsCktAltDC", len(rows),
                        [" ".join(map(str, row)) for row in rows])
        with (work / "namelist.def").open("a") as names:
            names.write("TwoBodyG greentwo.def\n")
        with patch.dict(os.environ, OMP_NUM_THREADS="1", MVMC_CHAINS=str(count),
                        MVMC_CHAIN_BACKEND=backend, MVMC_CHAIN_TRACE="1", MVMC_CHAIN_SQUARE="2",
                        MVMC_CHAIN_LOCAL=str(parts), MVMC_CHAIN_ATTEMPTS=str(attempts)):
            dimer.run(solver, work)
        report = chain_reports(work, count, square=2, local_parts=parts, attempts=attempts)
        reports.append(report)
        expected = "fallback" if no_device and backend == "cuda" else backend
        for b, step in enumerate(report["steps"]):
            if step["backend"] != expected or step["green"] != len(rows):
                raise AssertionError((work.name, step))
            out = work / "output"
            suffix = f"_{b+1:03d}.dat"
            data = dimer.read_green(out / ("zvo_cisajscktalt" + suffix))
            np.testing.assert_array_equal(data[:, :-2], rows)
            np.testing.assert_array_equal(data[:, -1], 0)
            density = data[:, -2].reshape(8, 8)
            # Contract the two-point table independently of the per-visit
            # square. Every product and its bin mean are dyadic here.
            reference = (np.trace(density[:4, 4:])/4, signs @ density @ signs / 64)
            visit = slice(b*samples//count, (b+1)*samples//count)
            means = [np.mean(np.asarray(report[key])[:, visit])
                     for key in ("double_occupancy", "staggered_z2", "energy")]
            np.testing.assert_array_equal(means[:2], reference)
            np.testing.assert_allclose(means[2], dimer.one_bin(out / ("zvo_out" + suffix)),
                                       rtol=0, atol=dimer.IDENTITY_TOLERANCE)
    cpu, gpu = reports
    for left, right in zip(cpu["steps"], gpu["steps"]):
        np.testing.assert_array_equal(left["accepted_by_chain"], right["accepted_by_chain"])
    for key in ("double_occupancy", "staggered_z2"):
        if not np.ptp(cpu[key]):
            raise AssertionError(f"Constant square diagnostic: {key}")
        np.testing.assert_array_equal(cpu[key], gpu[key])
    np.testing.assert_allclose(cpu["energy"], gpu["energy"], rtol=0, atol=dimer.IDENTITY_TOLERANCE)


def check_chain_batch(solver, directory, local, no_device, ordered):
    # The single-component state has the same analytic energy. Compare
    # four independent runs with the combined estimator on identical draws.
    histories = {}
    dense_downloads = {}

    def direct_values(work):
        values = [int(r.split("=")[1]) for r in (work / "run.log").read_text().splitlines()
                  if r.startswith("MVMC_CHAIN_DIRECT values=")]
        if not values or min(values) <= 0:
            raise AssertionError("No direct values computed")
        return sum(values)

    # Only doublons have support. The diagonal measurement needs no
    # ratios. A null draw after exhausting the destination retries
    # consumes an attempt without ever evaluating a proposed state.
    trapped = []
    for backend in ("cpu", "cuda"):
        work = directory / f"bounded-{backend}"
        with patch.dict(os.environ, OMP_NUM_THREADS="1", MVMC_CHAINS="2",
                        MVMC_CHAIN_BACKEND=backend, MVMC_CHAIN_TRACE="1"):
            run_case(solver, work, np.eye(2), None, translations=1, samples=16,
                     transfers=["0 0 0 0 1 0"], greens=[(0, 0, 0, 0)])
        report = chain_reports(work, 2)
        step, = report["steps"]
        expected = "fallback" if backend == "cuda" and no_device else backend
        if step["accepted"] or step["backend"] != expected:
            raise AssertionError((work.name, step))
        if expected == "cuda":
            count = f"MVMC_CHAIN_BOUND rejections={direct_values(work)}"
            if count not in (work / "run.log").read_text().splitlines():
                raise AssertionError("Uncertified rejection of a zero-amplitude hop")
        trapped.append(report["energy"])
    np.testing.assert_array_equal(*trapped)

    def solve(label, *, count=None, seed=SEED, samples=SAMPLES, sr=False, backend="cpu", cg=0, store=0,
              transfers=None, shift=0.0, greens=None, bins=1, fault=None):
        work = directory / ("chains-" + label)
        options = dict(OMP_NUM_THREADS="1")
        if fault:
            options[fault] = "1"
        # The host repeats every third walker of a complete ensemble.
        replayed = -(-count//3) if fault == "MVMC_TEST_CHAIN_REPLAY" else 0
        if count:
            options.update(MVMC_CHAINS=str(count), MVMC_CHAIN_BACKEND=backend, MVMC_CHAIN_TRACE="1")
        with patch.dict(os.environ, **options):
            run_case(solver, work, dimer.PAIR_MATRIX, None, cg if sr else None, samples=samples,
                     seed=seed, optimize=ALL_ENTRIES, store=store, translations=1, transfers=transfers,
                     greens=greens, bins=bins)
        if count:
            report = chain_reports(work, count)
            steps = report["steps"]
            for b, step in enumerate(steps):
                fallback = backend == "cuda" and (
                    no_device or (fault == "MVMC_TEST_HOP_FAILURE" and b == 1))
                expected = "fallback" if fallback else backend
                if step["backend"] != expected or step["sr_rows"] != (5 if sr else 0):
                    raise AssertionError((work.name, step))
                if step["replayed"] != (replayed if expected == "cuda" else 0):
                    raise AssertionError((work.name, "Unexpected walker replay", step))
                if expected == "cuda" and b and not sr:
                    reused = steps[b-1]["backend"] == "cuda" and not replayed
                    if (step["h2d"] == 0) != reused:
                        raise AssertionError((work.name, "Unexpected upload", step))
                if expected == "cuda" and sr and not cg:
                    # With more samples than rows, both direct modes return
                    # the same moments. Neither should download columns.
                    if dense_downloads.setdefault((count, b), step["d2h"]) != step["d2h"]:
                        raise AssertionError((work.name, "Unexpected SR column transfer", step))
            # A cursor error after a rejection or SFMT refill can preserve
            # the averaged observables while changing the visit order.
            energies = np.asarray(report["energy"]) - shift
            history = ([step["accepted_by_chain"] for step in steps], energies.tolist())
            if histories.setdefault((count, sr, bins), history) != history:
                raise AssertionError((work.name, "Different walker trajectories"))
            if not sr and transfers is None and greens is None:
                if not np.isin(energies, local).all():
                    raise AssertionError("Invalid dimer local energy")
                np.testing.assert_allclose(np.mean(report["energy"]),
                                           check_observables(work, local)[0], rtol=0,
                                           atol=dimer.IDENTITY_TOLERANCE)
        return work

    # The host repeats a walker that meets the exact node, and the device
    # continues from its state. The small, nonzero orbital falls below the
    # same trigger but permits a direct GPU value.
    for label, value in (("node", 0.0), ("small", 2.0**-32)):
        node = dimer.PAIR_MATRIX.copy()
        node[0, 0] = value
        outputs = []
        for mode in ("native", "cpu", "cuda"):
            w = directory / f"chains-{label}-{mode}"
            extra = {} if mode == "native" else dict(MVMC_CHAINS="1", MVMC_CHAIN_TRACE="1",
                                                     MVMC_CHAIN_BACKEND=mode)
            with patch.dict(os.environ, OMP_NUM_THREADS="1", **extra):
                run_case(solver, w, node, None, translations=1, bins=2)
            if mode == "cuda":
                expected = ("fallback", 0) if no_device else ("cuda", int(not value))
                for step in chain_reports(w, 1)["steps"]:
                    if (step["backend"], step["replayed"]) != expected:
                        raise AssertionError((w.name, step))
                if not no_device:
                    direct_values(w)
            outputs.append(w / "output")
        check_records(outputs, fixed_records(2))

    separate = [solve(f"seed-{i}", samples=SAMPLES // 4, seed=SEED+i) for i in range(4)]
    mean = np.mean([check_observables(w, local) for w in separate], axis=0)
    # Compare each solver with its native one-chain reference. The
    # first-step sampling history must agree across all storage modes.
    for sr, cg, store in ((False, 0, 0), (True, 0, 0), (True, 0, 1), (True, 1, 1), (True, 2, 0)):
        mode = f"{sr}-{cg}-{store}"
        ref = solve(f"reference-{mode}", sr=sr, cg=cg, store=store)
        files = ["zvo_out_001.dat", "zvo_var_001.dat", "zvo_SRinfo.dat", "zqp_opt.dat"] if sr else fixed_records(1)
        for count in (1, 4):
            outputs = [ref / "output"] if count == 1 else []
            for backend in ("cpu", "cuda"):
                w = solve(f"{backend}-{count}-{mode}", count=count, sr=sr, backend=backend,
                          cg=cg, store=store)
                outputs.append(w / "output")
                if count == 4 and not sr:
                    np.testing.assert_allclose(check_observables(w, local), mean, rtol=0,
                                               atol=dimer.IDENTITY_TOLERANCE)
            check_records(outputs, files)

    if ordered and not no_device:
        # The residual uses the raw columns after the centered product.
        # Force a lost column transfer to exercise full same-stream replay.
        outputs = []
        for label, backend, resident in (("host", "cpu", None), ("gram", "cuda", 1),
                                         ("replay", "cuda", 0)):
            options = dict(MVMC_SR_SOLVER="direct")
            if label == "replay":
                options["MVMC_TEST_CHAIN_SR_REPLAY"] = "1"
            with patch.dict(os.environ, **options):
                work = solve("parameter-" + label, count=8, samples=16, sr=True,
                             cg=2, store=1, backend=backend)
            step, = chain_reports(work, 8)["steps"]
            if step.get("resident") != resident:
                raise AssertionError((label, step))
            outputs.append(work / "output")
        check_records(outputs, ["zvo_out_001.dat", "zvo_var_001.dat", "zqp_opt.dat"])

    # The cardinality alone cannot identify a complete ordered matrix.
    # A duplicate label also has to retain its own output slot.
    full = [(i, spin, j, spin) for i in dimer.SITES for spin in (0, 1) for j in dimer.SITES]
    for label, rows in (("full", full), ("reverse", full[::-1]),
                        ("duplicate", full[:-1] + [full[0]])):
        outputs = [solve(f"{label}-{mode}", count=4, backend=mode, greens=rows,
                         bins=2) / "output" for mode in ("cpu", "cuda")]
        check_records(outputs, fixed_records(2))
        for b in (1, 2):
            table = dimer.read_green(outputs[1] / f"zvo_cisajs_{b:03d}.dat")
            np.testing.assert_array_equal(table[:, :4], rows)
            if label == "duplicate":
                np.testing.assert_array_equal(table[0], table[-1])
            else:
                for spin in (0, 1):
                    diagonal = (table[:, 0] == table[:, 2]) & (table[:, 1] == spin)
                    np.testing.assert_allclose(table[diagonal, -2:].sum(axis=0), [1, 0],
                                               rtol=0, atol=dimer.IDENTITY_TOLERANCE)

    if not no_device:
        # Advance on CUDA, roll back the second bin, then resume from
        # the CPU replay and reuse the new snapshot on the fourth bin.
        outputs = [solve(f"recovery-{mode}", count=4, backend=mode, greens=full, bins=4,
                         fault="MVMC_TEST_HOP_FAILURE" if mode == "cuda" else None) / "output"
                   for mode in ("cpu", "cuda")]
        check_records(outputs, fixed_records(4))

        # The device adopts the results of single walkers from the host in
        # every bin and in every form of the SR moments.
        for sr, cg, store, bins in ((False, 0, 0, 3), (True, 0, 0, 1), (True, 0, 1, 1), (True, 1, 1, 1)):
            outputs = [solve(f"replayed-{mode}-{sr}-{cg}-{store}", count=5, samples=20, backend=mode, sr=sr,
                             cg=cg, store=store, greens=None if sr else full, bins=bins,
                             fault="MVMC_TEST_CHAIN_REPLAY" if mode == "cuda" else None) / "output"
                       for mode in ("cpu", "cuda")]
            check_records(outputs, ["zvo_out_001.dat", "zvo_var_001.dat", "zvo_SRinfo.dat", "zqp_opt.dat"]
                          if sr else fixed_records(bins))

        # Split each bond into equal dyadic terms. A uniform diagonal
        # transfer of 1/4 shifts every two-electron energy by -1/2.
        # Exercise a partial warp, the packed limit and the longer list.
        for copies, diagonal in ((8, True), (512, False), (512, True)):
            rows = [f"{i} {s} {j} {t} {dimer.T / copies} 0"
                    for i, s, j, t in dimer.HOPS] * copies
            if diagonal:
                rows.extend(f"{i} {s} {i} {s} 0.25 0" for i in dimer.SITES for s in (0, 1))
            solve(f"transfers-{len(rows)}", count=4, backend="cuda",
                  transfers=rows, shift=-0.5 if diagonal else 0.0)


def check_cuda_sr(solver, directory, pair, local, procs, cg, *, no_device, ordered):
    kind, parts = ("complex", 2) if np.iscomplexobj(pair) else ("real", 1)
    suffix = "-ordered" if ordered else ""
    unit = ordered and cg == 2

    def solve(backend, mode):
        work = directory / f"{backend}-sr-{kind}-{cg}{suffix}"
        with patch.dict(os.environ, MVMC_CUDA_SR=mode, MVMC_SR_ORDERED=str(int(ordered)),
                        MVMC_SR_UNIT_TOL=str(int(unit)), MVMC_CG_PANELS="0", MVMC_SR_SOLVER="cg"):
            run_case(solver, work, pair, procs, cg, store=1)
        return work, check_update(work, pair, local), cuda_sr(work)

    control, reference, cpu = solve("cpu", "0")
    if cpu["mode"] != "unreported" or cpu.get("ordered_steps", 0) != int(ordered):
        raise AssertionError(f"{control.name}: CUDA ran in the CPU control")
    for backend, mode in (("cuda", "1"), ("device", "benchmark")):
        work, rows, report = solve(backend, mode)
        step, = report["steps"]
        files = ["zvo_out_001.dat", "zvo_SRinfo.dat"]
        if no_device:
            valid = step["result"] == "setup"
        elif mode == "benchmark":
            valid = (report["device_steps"] == 1 and step["result"] == "device" and
                     step["replay_seconds"] == 0 and step["cpu_info"] is None)
        else:
            expected = ("accepted",) if ordered else ("accepted", "trajectory")
            valid = (step["result"] in expected and step["iterations"] == step["cpu_info"] and
                     step["max_delta"] <= dimer.IDENTITY_TOLERANCE and
                     step["first_product"]["max_abs"] <= (0 if ordered else dimer.IDENTITY_TOLERANCE))
        if (not valid or report["ordered_steps"] != int(ordered) or
                len(report.get("rhs_scales", [])) != int(unit) or
                step["parts"] != parts or step["scaled"] != (cg == 2)):
            raise AssertionError((work.name, step))
        if mode == "benchmark" and not no_device and not ordered:
            # Only independently committed library products can differ in their last bits.
            np.testing.assert_allclose(rows, reference, rtol=0, atol=dimer.IDENTITY_TOLERANCE,
                                       equal_nan=False, err_msg=work.name)
        else:
            files.append("zqp_opt.dat")
        check_records([control / "output", work / "output"], files)
        print(work.name, step)


def check_sample_step(solver, work, pair, local, cg=0, **switches):
    # Seed 14 visits both energy levels in two samples. Four active real
    # entries put the real direct case at the sample selection boundary.
    with patch.dict(os.environ, MVMC_SR_SOLVER="sample" if cg else "auto-direct", **switches):
        run_case(solver, work, pair, None, cg, samples=2, seed=14, optimize=ALL_ENTRIES, store=1)
    report = sr_solvers(work)
    if report.get("counts") != {"sample": 1}:
        raise AssertionError(f"{work.name}: expected one sample-space solve")
    check_update(work, pair, local, optimize=ALL_ENTRIES)
    return report


def exercise(build, directory, *, cuda=False, no_device=False):
    solver = build / "src/mVMC/vmc.out"
    procs = os.environ.get("MVMC_MPI_PROCS")
    if procs:
        os.environ["MVMC_TEST_REPORT_SIZE"] = "1"
    local, _, _ = dimer.reference()
    cases = projected_pairs()
    if cuda or no_device:
        if procs and int(procs) != 1:
            raise ValueError("The CUDA dimer check requires a single rank")
        if no_device:
            os.environ["CUDA_VISIBLE_DEVICES"] = ""
        for label, pair in cases.items():
            check_cuda(solver, directory, label, pair, local, procs, no_device=no_device)
        check_cuda_sr_rebuilds(solver, directory, cases, local, procs, no_device)
        for cg, phase in ((0, 1), (2, 1j)):
            report = check_sample_step(solver, directory / f"gram-{cg}", phase * cases["mixed"],
                                       local, cg, MVMC_CUDA_GRAM="1", MVMC_SR_GRAM_REFINE="1")
            step, = report["gram_steps"]
            if step["gram"] != ("fallback" if no_device else "device"):
                raise AssertionError(step)
        settings = cmake_fields(build, {"MVMC_CUDA_ORDERED", "MVMC_CUDA_HOPS", "PFAFFIAN_BLOCKED"})
        if cmake_enabled(settings.get("MVMC_CUDA_HOPS", "OFF")):
            blocked = cmake_enabled(settings.get("PFAFFIAN_BLOCKED", "OFF"))
            if not blocked:
                check_control_identities(solver, directory, no_device)
                check_square_chains(solver, directory, no_device)
                check_chain_batch(solver, directory, local, no_device,
                                  cmake_enabled(settings.get("MVMC_CUDA_ORDERED", "OFF")))
            for label, pair in cases.items():
                check_cuda_hops(solver, directory, label, pair, local, procs,
                                no_device=no_device, blocked=blocked)
            check_cuda_hops(solver, directory, "regular", cases["regular"], local, procs,
                            no_device=no_device, blocked=blocked, cg=1)
        ordered = cmake_enabled(settings.get("MVMC_CUDA_ORDERED", "OFF"))
        for fixed_order in ((False, True) if ordered else (False,)):
            for phase in (1, 1j):
                for cg in (1, 2):
                    check_cuda_sr(solver, directory, phase * cases["mixed"], local, procs, cg,
                                  no_device=no_device, ordered=fixed_order)
        return
    if not procs:
        with patch.dict(os.environ, OMP_NUM_THREADS="1", MVMC_CHARGE_INVERSION="1"):
            charge_inversion(solver, directory)
        for label, pair in cases.items():
            check_sample_step(solver, directory / f"sample-{label}", pair, local)
        matched = []
        for threads in ("1", "2"):
            work = directory / f"sample-refined-{threads}"
            check_sample_step(solver, work, cases["mixed"], local, 2, OMP_NUM_THREADS=threads,
                              MVMC_SR_FIXED_SUM="1", MVMC_SR_GRAM_REFINE="1")
            matched.append(work / "output")
        check_records(matched, ["zvo_out_001.dat", "zvo_SRinfo.dat", "zqp_opt.dat"])

    for kind, phase in (("real", 1), ("complex", 1j)):
        reference = None
        for label, matrix in cases.items():
            pair = phase * matrix
            for mode, cg in (("measure", None), ("direct", 0), ("cg", 1)):
                work = directory / f"{kind}-{label}-{mode}"
                run_case(solver, work, pair, procs, cg)
                if cg is not None:
                    check_update(work, pair, local)
                    continue
                observed = check_observables(work, local)
                # Compare identical streams within each arithmetic mode.
                # No finite sample is required to equal the ensemble mean.
                if reference is None:
                    reference = observed
                np.testing.assert_allclose(observed, reference, rtol=0,
                                           atol=dimer.IDENTITY_TOLERANCE, err_msg=work.name)

        # For a = 49/64 the blocked ratio 1 - a*(1/a) can round away
        # from zero. Include exchanges and a two-row move with a zero
        # component at each end. Check local identities for this new state.
        work = directory / f"{kind}-cancellation"
        ratio = 49.0 / 256
        run_case(solver, work, phase * np.array([[4*ratio, 4], [0, 0]]), procs, path=1)
        check_observables(work, dimer.reference(ratio)[0], ratio)

        # Both diagonal terms are invertible but cancel in the sum. No
        # doublon may ever enter the chain. All hopping estimators vanish.
        work = directory / f"{kind}-node"
        run_case(solver, work, phase * np.array([[1, 1], [1, -1]]), procs, path=1)
        # The local energy and its sampled second moment are both zero.
        # Require the undefined relative variance in exactly column four.
        row = read_energy(work / "output/zvo_out_001.dat")
        if row.tolist() != [[0, 0, 0, None, 0, 0]]:
            raise AssertionError((work.name, row))
        hops, occupations = dimer.read_correlators(work, SEED)
        if np.any(hops) or np.any(occupations):
            raise AssertionError((work.name, hops, occupations))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--no-device", action="store_true",
                      help="Hide devices and verify all measurements fall back to the CPU")
    mode.add_argument("--cuda", action="store_true",
                      help="Check fixed-state GPU measurements and singular CPU fallbacks")
    args = parser.parse_args()
    with TemporaryDirectory(dir=".") as tmp:
        exercise(args.build.resolve(), Path(tmp).resolve(), cuda=args.cuda, no_device=args.no_device)

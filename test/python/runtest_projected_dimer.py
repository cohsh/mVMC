"""Test equivalent regular and partially singular canonical pair states."""
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "skills/mvmc-validation/scripts"))
import hubbard_dimer as dimer
from mvmc_data import read_energy, read_table
from regression import check_mpi_size


SEED = 11
DT, SHIFT = 0.01, 0.01


def check_update(work, pair, local):
    # With only F[1,1] active, the derivative along its physical direction
    # is the doublon indicator divided by |F[0,0]+F[1,1]|. The sampled
    # variance of that indicator cancels from the scalar SR equation.
    # For the singular inputs this derivative comes from a zero Pfaffian.
    rows = read_table(work / "output/zqp_opt.dat", 3 * (2 + pair.size)).reshape(-1, 3)
    if not local.min() < rows[0, 0] < local.max():
        raise AssertionError(f"{work.name}: SR did not visit both energy levels")
    updated = (rows[2:, 0] + 1j * rows[2:, 1]).reshape(pair.shape)
    # Divide by a fixed entry to remove canonical rescaling after the step.
    expected = pair / pair[0, 1]
    expected[1, 1] -= 2 * DT * (local[1] - local[0]) * expected.trace() / (1 + SHIFT)
    np.testing.assert_allclose(updated / updated[0, 1], expected, rtol=0,
                               atol=dimer.IDENTITY_TOLERANCE, equal_nan=False,
                               err_msg=work.name)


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


def run_case(solver, work, pair, procs, cg=None, path=0):
    # SR-CG supports independent chains only. Split a single
    # chain over all ranks for fixed-state and direct SR runs.
    settings = dict(NExUpdatePath=path, NSplitSize=1 if cg else int(procs or 1))
    if cg is not None:
        settings.update(NVMCCalMode=0, NSROptItrStep=1, NSROptItrSmp=1,
                        NSRCG=cg, DSROptStepDt=DT, DSROptStaDel=SHIFT)
    dimer.prepare(work, 512, SEED, pair_matrix=pair, n_mp_trans=2,
                  optimize=[0, 0, 0, 1], settings=settings)
    try:
        dimer.run(solver, work, procs)
        if procs:
            check_mpi_size((work / "run.log").read_text(), procs)
    except subprocess.CalledProcessError:
        print(work.name, (work / "run.log").read_text(), file=sys.stderr)
        raise


def exercise(build, directory):
    solver = build / "src/mVMC/vmc.out"
    procs = os.environ.get("MVMC_MPI_PROCS")
    if procs:
        os.environ["MVMC_TEST_REPORT_SIZE"] = "1"
    local, _, _ = dimer.reference()
    cases = projected_pairs()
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
    with TemporaryDirectory(dir=".") as tmp:
        exercise(Path(sys.argv[1]).resolve(), Path(tmp).resolve())

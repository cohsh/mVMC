"""Measure a fixed two-electron Hubbard dimer and compare with exact energies."""
import argparse
import json
from pathlib import Path
import subprocess
import sys

import numpy as np

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "skills/mvmc-sampling/scripts"))
from diagnose import one_bin, replica_statistics
from mvmc_data import read_green
from nbodyg_exact_oracle import (
    parse_nbodyg_output, write_antiparallel_orbital, write_common_defs, write_nbodyg_def,
)
from regression import mpi_command, update_modpara
from runtest_varbin import write_def


T, U, PAIR = 1.0, 4.0, 0.5
PAIR_MATRIX = np.array([[PAIR, 1.0], [1.0, PAIR]])
IDENTITY_TOLERANCE = 1e-11
SITES = (0, 1)
HOPS = [(i, spin, 1-i, spin) for i in SITES for spin in (0, 1)]
DOUBLONS = [(2, (i, 0, i, 0, i, 1, i, 1)) for i in SITES]


def prepare(work, samples, seed, *, pair_matrix=PAIR_MATRIX, n_mp_trans=1,
            optimize=None, settings=None):
    """Specify one bond with both directions, avoiding periodic image multiplicity."""
    work.mkdir(mode=0o700)
    write_common_defs(work, 2, samples, seed, "Orbital", "orbitalidx.def",
                      n_mp_trans=n_mp_trans)
    update_modpara(work / "modpara.def", dict(settings or {}, Ncond=2))
    write_antiparallel_orbital(work, pair_matrix, complex_type=np.iscomplexobj(pair_matrix),
                               optimize=optimize)
    write_nbodyg_def(work, DOUBLONS)
    terms = [" ".join(map(str, row)) for row in HOPS]
    write_def(work, "trans.def", "NTransfer", len(terms), [f"{row} {T} 0" for row in terms])
    write_def(work, "greenone.def", "NCisAjs", len(terms), terms)
    write_def(work, "coulombintra.def", "NCoulombIntra", 2, [f"{i} {U}" for i in SITES])
    with (work / "namelist.def").open("a") as stream:
        stream.write("Trans trans.def\nCoulombIntra coulombintra.def\nOneBodyG greenone.def\n")


def run(solver, work, mpi_procs=None):
    command = [str(solver), "-e", "namelist.def", "initial.def"]
    if mpi_procs:
        command = mpi_command(mpi_procs, command)
    with (work / "run.log").open("w") as log:
        subprocess.run(command, cwd=str(work), check=True, stdout=log,
                       stderr=subprocess.STDOUT)


def read_correlators(work, seed):
    out = work / "output"
    green = read_green(out / "zvo_cisajs_001.dat")
    density = parse_nbodyg_output(out / "zvo_NBodyG_001.dat")
    if (not np.array_equal(green[:, :4], HOPS)
            or [(n, row) for n, row, value in density] != DOUBLONS):
        raise ValueError(f"Unexpected operator indices for seed {seed}")
    occupations = np.array([value for n, row, value in density])
    if not np.isfinite(occupations).all() or np.any(occupations.real < 0):
        raise ValueError(f"Invalid double occupancy for seed {seed}")
    return green[:, -2:], occupations


def read_measurement(work, seed, local):
    energy = one_bin(work / "output/zvo_out_001.dat")
    green, occupations = read_correlators(work, seed)
    d = float(occupations.real.sum())
    kinetic = -T * complex(*green.sum(axis=0))
    # Both identities hold on the very same samples, even for a short chain.
    discrepancy = max(abs(energy - (kinetic + U*d)),
                      abs(energy - ((1-d)*local[0] + d*local[1])),
                      float(np.abs(occupations.imag).max()), d - 1)
    summary = dict(seed=seed, energy=energy, double_occupancy=d, identity_residual=discrepancy)
    return summary, green, occupations


def reference(pair_ratio=PAIR):
    """Exact reference in the covalent singlet and even doublon basis."""
    h = np.array([[0.0, -2*T], [-2*T, U]])
    psi = np.array([1.0, pair_ratio])
    action = h @ psi
    trial = float((psi @ action) / (psi @ psi))
    return action / psi, trial, float(np.linalg.eigvalsh(h)[0])


def compare(args):
    solver = args.build.resolve() / "src/mVMC/vmc.out"
    if not solver.is_file():
        raise ValueError("Expected src/mVMC/vmc.out under the build directory")
    if len(set(args.seeds)) != len(args.seeds) or not all(0 < s < 2**31 for s in args.seeds):
        raise ValueError("Use distinct positive signed 32-bit seeds")
    if args.samples < 1:
        raise ValueError("Use a positive sample count")
    local, trial, ground = reference()
    args.work.mkdir(mode=0o700, parents=True)
    replicas = []
    for seed in args.seeds:
        work = args.work / f"seed-{seed}"
        prepare(work, args.samples, seed)
        run(solver, work)
        replicas.append(read_measurement(work, seed, local)[0])
    summary = replica_statistics([row["energy"] for row in replicas], args.seeds)
    difference = summary["mean"] - trial
    status = summary["status"]
    if any(row["identity_residual"] > IDENTITY_TOLERANCE for row in replicas):
        status = "identity_failure"
    return dict(status=status, t=T, U=U, pair_ratio=PAIR, samples_per_seed=args.samples,
                fixed_energy=trial, ground_energy=ground, variational_gap=trial-ground,
                measured_minus_fixed=difference, identity_tolerance=IDENTITY_TOLERANCE,
                deviation_in_se=difference / summary["se"] if summary["se"] else None,
                sampling=summary, replicas=replicas)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="CMake build directory")
    parser.add_argument("work", type=Path, help="new directory for all inputs, logs and results")
    parser.add_argument("--samples", type=int, default=2048)
    parser.add_argument("--seeds", type=int, nargs="+", default=[11, 23, 47, 83, 149, 269, 389, 521])
    try:
        result = compare(parser.parse_args())
        print(json.dumps(result, allow_nan=False))
    except (OSError, ArithmeticError, ValueError, AssertionError, subprocess.CalledProcessError) as exc:
        print(json.dumps(dict(status="error", error=str(exc)), allow_nan=False))
        return 2
    return int(result["status"] == "identity_failure")


if __name__ == "__main__":
    sys.exit(main())

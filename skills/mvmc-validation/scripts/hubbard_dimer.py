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
    parse_nbodyg_output, write_common_defs, write_nbodyg_def, write_real_antiparallel_orbital,
)
from regression import update_modpara
from runtest_varbin import write_def


T, U, PAIR = 1.0, 4.0, 0.5
SITES = (0, 1)
HOPS = [(i, spin, 1-i, spin) for i in SITES for spin in (0, 1)]
DOUBLONS = [(2, (i, 0, i, 0, i, 1, i, 1)) for i in SITES]


def prepare(work, samples, seed):
    """Specify one bond with both directions, avoiding periodic image multiplicity."""
    work.mkdir(mode=0o700)
    write_common_defs(work, 2, samples, seed, "Orbital", "orbitalidx.def")
    update_modpara(work / "modpara.def", {"Ncond": 2})
    write_real_antiparallel_orbital(work, np.array([[PAIR, 1.0], [1.0, PAIR]]))
    write_nbodyg_def(work, DOUBLONS)
    terms = [" ".join(map(str, row)) for row in HOPS]
    write_def(work, "trans.def", "NTransfer", len(terms), [f"{row} {T} 0" for row in terms])
    write_def(work, "greenone.def", "NCisAjs", len(terms), terms)
    write_def(work, "coulombintra.def", "NCoulombIntra", 2, [f"{i} {U}" for i in SITES])
    with (work / "namelist.def").open("a") as stream:
        stream.write("Trans trans.def\nCoulombIntra coulombintra.def\nOneBodyG greenone.def\n")


def measure(solver, work, samples, seed, local):
    prepare(work, samples, seed)
    with (work / "run.log").open("w") as log:
        subprocess.run([str(solver), "-e", "namelist.def", "initial.def"],
                       cwd=str(work), check=True, stdout=log, stderr=subprocess.STDOUT)
    out = work / "output"
    energy = one_bin(out / "zvo_out_001.dat")
    green = read_green(out / "zvo_cisajs_001.dat")
    density = parse_nbodyg_output(out / "zvo_NBodyG_001.dat")
    if (not np.array_equal(green[:, :4], HOPS)
            or [(n, row) for n, row, value in density] != DOUBLONS):
        raise ValueError(f"Unexpected operator indices for seed {seed}")
    occupations = np.array([value for n, row, value in density])
    if not np.isfinite(occupations).all() or np.any(occupations.real < 0):
        raise ValueError(f"Invalid double occupancy for seed {seed}")
    d = float(occupations.real.sum())
    kinetic = -T * complex(*green[:, -2:].sum(axis=0))
    # Both identities hold on the very same samples, even for a short chain.
    discrepancy = max(abs(energy - (kinetic + U*d)),
                      abs(energy - ((1-d)*local[0] + d*local[1])),
                      float(np.abs(occupations.imag).max()), d - 1)
    return dict(seed=seed, energy=energy, double_occupancy=d, identity_residual=discrepancy)


def compare(args):
    solver = args.build.resolve() / "src/mVMC/vmc.out"
    if not solver.is_file():
        raise ValueError("Expected src/mVMC/vmc.out under the build directory")
    if len(set(args.seeds)) != len(args.seeds) or not all(0 < s < 2**31 for s in args.seeds):
        raise ValueError("Use distinct positive signed 32-bit seeds")
    if args.samples < 1:
        raise ValueError("Use a positive sample count")
    # Exact reference in the covalent singlet and even doublon basis.
    h = np.array([[0.0, -2*T], [-2*T, U]])
    psi = np.array([1.0, PAIR])
    action = h @ psi
    local = action / psi
    trial = float((psi @ action) / (psi @ psi))
    ground = float(np.linalg.eigvalsh(h)[0])
    args.work.mkdir(mode=0o700, parents=True)
    replicas = [measure(solver, args.work / f"seed-{s}", args.samples, s, local)
                for s in args.seeds]
    summary = replica_statistics([row["energy"] for row in replicas], args.seeds)
    difference = summary["mean"] - trial
    status = summary["status"]
    tolerance = 1e-11
    if any(row["identity_residual"] > tolerance for row in replicas):
        status = "identity_failure"
    return dict(status=status, t=T, U=U, pair_ratio=PAIR, samples_per_seed=args.samples,
                fixed_energy=trial, ground_energy=ground, variational_gap=trial-ground,
                measured_minus_fixed=difference, identity_tolerance=tolerance,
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

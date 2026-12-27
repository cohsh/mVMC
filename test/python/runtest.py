"""Run a Standard, Expert or Lanczos fixture in a clean model directory."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess

import numpy as np

from regression import prepare_expert, mpi_command


def read_vector(path):
    values = np.loadtxt(path, dtype=float)
    if values.ndim != 1 or values.size < 2 or not np.isfinite(values).all():
        raise ValueError("Expected a finite vector with at least two entries in {}".format(path))
    return values


def compare(output, refdir, mode, ranks):
    lanczos = mode == "lanczos"
    actual = read_vector(output / ("zvo_ls_out_001.dat" if lanczos else "zqp_opt.dat"))
    suffix = "_Els.dat" if lanczos else ".dat"
    expected = read_vector(refdir / ("ref_mean" + suffix))
    spread = read_vector(refdir / ("ref_std" + suffix))
    if expected.shape != spread.shape or np.any(spread < 0):
        raise ValueError("Invalid reference uncertainties in {}".format(refdir))
    if actual.size % 3 or (lanczos and actual.size != 3):
        raise ValueError("Incomplete output record in {}".format(output))
    if mode == "expert" and ranks > 1:
        # The Expert MPI smoke fixture has a serial reference.
        if abs(actual[0] - expected[0]) >= max(1e-8, 0.01 * abs(expected[0])):
            raise AssertionError("MPI energy mismatch: {} vs {}".format(actual[0], expected[0]))
        return
    # The first two entries are Re/Im energy or Lanczos energy and variance.
    delta = np.abs(actual[:2] - expected[:2])
    if np.any((delta >= 3 * spread[:2]) & (delta >= 1e-8)):
        raise AssertionError("Observed {}, expected {} with spread {}".format(
            actual[:2], expected[:2], spread[:2]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("model")
    parser.add_argument("--mode", choices=("standard", "expert", "lanczos"), default="standard")
    parser.add_argument("--ranks", type=int, default=1)
    args = parser.parse_args()
    if args.ranks < 1 or Path(args.model).name != args.model or args.model in ("", ".", ".."):
        parser.error("Expected a model name and a positive rank count")
    root = Path.cwd()
    data = root / "data" / args.model
    work = root / "work" / args.model
    if args.mode == "expert":
        command = prepare_expert(data, work, ranks=args.ranks)
    else:
        if work.exists():
            shutil.rmtree(work)
        work.mkdir(parents=True)
        definition = data / "StdFace.def"
        if args.ranks > 1:
            # The Standard MPI reference distributions are from one chain.
            # Split its projection and sample work without multiplying the
            # number of chains, draws or samples contributing to each step.
            source = definition.read_text()
            definition = work / "StdFace.def"
            definition.write_text(source + "\nNSplitSize = {}\n".format(args.ranks))
        command = [str(root.parents[1] / "src/mVMC/vmc.out"), "-s", str(definition)]
        initial = data / ("zqp_opt.dat" if args.mode == "lanczos" else "initial.def")
        if args.mode == "lanczos" or initial.is_file():
            command.append(str(initial))
        if args.ranks > 1:
            command = mpi_command(args.ranks, command)
    if args.ranks > 1:
        result = subprocess.run(command, cwd=str(work), stdout=subprocess.PIPE,
                                env=dict(os.environ, MVMC_TEST_REPORT_SIZE="1"),
                                universal_newlines=True)
        print(result.stdout, end="")
        result.check_returncode()
        sizes = [line for line in result.stdout.splitlines() if line.startswith("MVMC_MPI_SIZE ")]
        if sizes != ["MVMC_MPI_SIZE {}".format(args.ranks)]:
            raise AssertionError("Expected {} MPI ranks, observed {}".format(args.ranks, sizes))
    else:
        subprocess.check_call(command, cwd=str(work))
    compare(work / "output", data / "ref", args.mode, args.ranks)


if __name__ == "__main__":
    main()

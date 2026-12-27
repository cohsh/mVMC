"""Shared process and fixture handling for mVMC regression tests."""
import os
import math
from pathlib import Path
import shlex
import shutil


def copy_defs(src, dst):
    for definition in Path(src).glob("*.def"):
        shutil.copy(definition, dst)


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


def update_modpara(filename, updates):
    found = set()
    lines = []
    with open(filename) as f:
        for line in f:
            words = line.split()
            if words and words[0] in updates:
                lines.append("{:<15} {}\n".format(words[0], updates[words[0]]))
                found.add(words[0])
            else:
                lines.append(line)

    for key, value in updates.items():
        if key not in found:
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

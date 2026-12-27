"""Shared process and fixture handling for mVMC regression tests."""
import os
from pathlib import Path
import shlex
import shutil


def copy_defs(src, dst):
    for definition in Path(src).glob("*.def"):
        shutil.copy(definition, dst)


def mpi_command(procs, command):
    configured = os.environ.get("MVMC_MPIEXEC")
    if configured:
        launcher = [configured] if os.path.isfile(configured) else shlex.split(configured)
    else:
        launcher = [shutil.which("mpiexec") or shutil.which("mpirun")]
    if not launcher or not launcher[0]:
        raise RuntimeError("MPI launcher was not found")
    flag = os.environ.get("MVMC_MPIEXEC_NUMPROC_FLAG") or "-np"
    return launcher + [flag, str(procs)] + command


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
    return mpi_command(ranks, command) if int(ranks or 1) > 1 else command

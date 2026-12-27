from __future__ import print_function

"""Both SR solvers must skip empty systems on every rank.

Use a fully fixed fixture or a diagonal cut that excludes even the largest
diagonal. Direct SR writes eight fields, CG also records the solver status.
"""
from regression import check_mpi_size, prepare_expert
from runtest import read_vector
import os
import re
import subprocess
import sys


MODES = {
    "optflag": ("SRCG_NoActiveParameter", {"NSRCG": "1"}, True),
    "optflag_diagscale": ("SRCG_NoActiveParameter", {"NSRCG": "2"}, True),
    "diagcut": ("HubbardChain_SpinJastrow",
                {"NSRCG": "1", "NStore": "1", "DSROptRedCut": "2.0",
                 "NSROptItrStep": "4", "NSROptItrSmp": "2", "NVMCWarmUp": "2",
                 "NVMCSample": "20", "NSPGaussLeg": "2"}, False),
}

for mode in ("optflag", "diagcut"):
    model, settings, compare = MODES[mode]
    MODES["direct_" + mode] = model, dict(settings, NSRCG="0"), compare

CRASH = re.compile(
    r"AddressSanitizer|LeakSanitizer|UndefinedBehaviorSanitizer|"
    r"runtime error:|Segmentation fault|Bus error|core dumped|BLAS error")


def check_srinfo(path, cg):
    rows = 0
    with open(path) as f:
        for line in f:
            if line.startswith("#"):
                continue
            cols = line.split()
            if not cols:
                continue
            rows += 1
            if len(cols) != 8 + int(cg):
                raise AssertionError("unexpected SRinfo width: " + line.rstrip())
            msize = int(cols[1])
            rmax = float(cols[6])
            imax = int(cols[7])
            info = int(cols[8]) if cg else 0
            if msize != 0 or rmax != 0.0 or imax != -1 or info != 0:
                raise AssertionError(
                    "unexpected SRinfo row (Msize={}, absRmax={}, imax={}, "
                    "info={}): {}".format(msize, rmax, imax, info, line.rstrip()))
    if rows == 0:
        raise AssertionError("zvo_SRinfo.dat has no data rows")
    return rows


def main():
    if len(sys.argv) != 2 or sys.argv[1] not in MODES:
        print("usage: {} <{}>".format(sys.argv[0], "|".join(sorted(MODES))))
        return -1
    mode = sys.argv[1]
    model, updates, compare_initial = MODES[mode]

    rootdir = os.getcwd()
    refdir = os.path.join(rootdir, "data", model)
    workroot = os.path.join(rootdir, "work")
    os.makedirs(workroot, exist_ok=True)
    mpi_procs = os.environ.get("MVMC_MPI_PROCS")
    workdir = os.path.join(
        workroot, "srcg_no_active_{}{}_{}".format(
            mode, "_mpi" if mpi_procs else "", os.getpid()))
    cg = updates["NSRCG"] != "0"
    if mpi_procs:
        os.environ["MVMC_TEST_REPORT_SIZE"] = "1"
        if not cg:
            updates = dict(updates, NSplitSize=mpi_procs)
    command = prepare_expert(refdir, workdir, updates, mpi_procs)
    os.chdir(workdir)
    proc = subprocess.run(command, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, text=True)
    with open("run.log", "w") as f:
        f.write(proc.stdout)

    try:
        if proc.returncode != 0:
            raise AssertionError("exit status {}".format(proc.returncode))
        if CRASH.search(proc.stdout):
            raise AssertionError("crash or sanitizer report")
        if mpi_procs:
            check_mpi_size(proc.stdout, mpi_procs)
        warning = ("SR-CG" if cg else "Direct SR") + " has no active variational parameter"
        if proc.stdout.count(warning) != 1:
            raise AssertionError("expected one warning: {}".format(warning))
        rows = check_srinfo(os.path.join("output", "zvo_SRinfo.dat"), cg)
        if rows != 4:
            raise AssertionError("expected all four optimization steps")
        if compare_initial:
            initial = read_vector("initial.def")
            final = read_vector(os.path.join("output", "zqp_opt.dat"))
            if len(initial) != len(final):
                raise AssertionError("zqp_opt.dat length {} != initial.def {}"
                                     .format(len(final), len(initial)))
            # Triplets (Re, Im, uncertainty).  The first two triplets are
            # <H> and <H^2> (sampling noise, skipped by ReadInitParameter);
            # the parameters start at the third triplet.
            for i in range(6, len(initial), 3):
                if initial[i] != final[i] or initial[i + 1] != final[i + 1]:
                    raise AssertionError(
                        "parameter {} changed: {} {} -> {} {}".format(
                            i // 3, initial[i], initial[i + 1],
                            final[i], final[i + 1]))
    except AssertionError as error:
        print("ERROR: {}".format(error))
        print("---- output begin ----")
        print(proc.stdout)
        print("---- output end ----")
        return -1
    print("OK: mode={} SRinfo rows={}".format(mode, rows))
    return 0


if __name__ == "__main__":
    sys.exit(main())

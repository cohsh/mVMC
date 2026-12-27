from __future__ import print_function

"""NStore must not change SR-CG results.

For NSRCG!=0 the stored-O path is always taken, so NStore=0 and NStore=1
must give identical zqp_opt.dat.  NSRCG=2 (SR-CG with diagonal scaling) with
NStore=0 used to be accepted while the storage was allocated only for
NSRCG==1 (Julia-mVMC #56); this test pins the accepted combinations:

  NSRCG=1 NStore=0  ==  NSRCG=1 NStore=1
  NSRCG=2 NStore=0  ==  NSRCG=2 NStore=1   (and the DiagScale remark is printed)

Use --invalid to check collective error handling before the SR solve.
Set MVMC_MPI_PROCS to run every case through MPI.
"""

import math
import os
import shutil
import subprocess
import sys

from regression import prepare_expert

COMMON_MODPARA_UPDATES = {
    "NSROptItrStep": 6,
    "NSROptItrSmp": 2,
    "NVMCWarmUp": 2,
    "NVMCSample": 100,
    "NSPGaussLeg": 2,
    "NSROptCGMaxIter": 1000,
}

DIAGSCALE_REMARK = "remark: use preconditioned CG (Diag Scale)"


def read_opt(path):
    with open(path) as f:
        values = [float(x) for x in f.read().split()]
    if not values:
        raise RuntimeError("{} is empty".format(path))
    return values


def run_case(rootdir, refdir, workroot, name, updates, fault=None, expected=None):
    workdir = os.path.join(workroot, name)
    cmd = prepare_expert(refdir, workdir, updates, os.environ.get("MVMC_MPI_PROCS"))
    env = os.environ.copy()
    if fault:
        env["MVMC_MEASUREMENT_FAULT"] = fault
    proc = subprocess.run(cmd, cwd=workdir, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, text=True, env=env)
    with open(os.path.join(workdir, "run.log"), "w") as f:
        f.write(proc.stdout)
    output = os.path.join(workdir, "output", "zqp_opt.dat")
    if expected:
        if (proc.returncode == 0 or expected not in proc.stdout or
                "Finish calculation." in proc.stdout or os.path.exists(output)):
            raise AssertionError("{} did not reject {} before output:\n{}".format(
                name, fault, proc.stdout))
        return
    if proc.returncode != 0:
        print(proc.stdout)
        raise RuntimeError("{} failed with exit code {}".format(name, proc.returncode))
    return read_opt(output), proc.stdout


def invalid_measurements(rootdir, refdir, workroot):
    """One broken rank must invalidate the step before OO or the SR solve."""
    rank = int(os.environ.get("MVMC_MPI_PROCS", 1)) - 1
    fsz = os.path.join(rootdir, "data", "HubbardChain_fsz_SpinJastrow")
    for kind, reason in (("rebuild", "matrix rebuild failed"),
                         ("green", "nonfinite Green function")):
        run_case(rootdir, refdir, workroot, "physical_" + kind, dict(COMMON_MODPARA_UPDATES,
                 NVMCCalMode=1, NDataQtySmp=1), "{}:0:{}:3".format(kind, rank),
                 "invalid observable measurement on parent rank {} at sample 3: {}".format(
                     rank, reason))
    cases = (
        # No previous O column on step zero. On step one the old column
        # is finite, so a check for nonfinite values alone cannot suffice.
        ("first", refdir, 1, 0, "rebuild", 0, 0),
        ("stale", refdir, 2, 1, "skip", 1, 50),
        ("last_complex", fsz, 1, 1, "rebuild", 0, 99),
        ("nonfinite", fsz, 2, 0, "derivative", 0, 7),
        ("direct", refdir, 0, 1, "skip", 0, 2),
        ("direct_stream", refdir, 0, 0, "skip", 0, 2),
        ("zero_total", refdir, 1, 0, "zero_total", 0, -1),
    )
    if rank > 0:
        # The second rank has no assigned samples. It must participate in
        # the complete batch check and reach the global weight check.
        cases += (("empty_rank", refdir, 0, 1, "zero_total", 0, -1),)
    for name, data, cg, store, kind, step, sample in cases:
        updates = dict(COMMON_MODPARA_UPDATES, NSRCG=cg, NStore=store)
        if data == fsz:
            updates["NSPGaussLeg"] = 1
        if name == "empty_rank":
            updates.update(NSplitSize=2, NVMCSample=1)
        target_rank = -1 if kind == "zero_total" else rank
        fault = "{}:{}:{}:{}".format(kind, step, target_rank, sample)
        if kind == "zero_total":
            expected = "invalid total measurement weight"
        else:
            reason = {"derivative": "nonfinite logarithmic derivative",
                      "rebuild": "matrix rebuild failed",
                      "skip": "missing contribution"}[kind]
            expected = "invalid SR measurement on parent rank {} at sample {}: {}".format(
                rank, sample, reason)
        run_case(rootdir, data, workroot, name, updates, fault, expected)


def compare(label, left, right, tol):
    if len(left) != len(right):
        print("{} length mismatch: {} vs {}".format(label, len(left), len(right)))
        return 1
    max_abs_diff = 0.0
    for a, b in zip(left, right):
        if math.isnan(a) or math.isinf(a) or math.isnan(b) or math.isinf(b):
            print("{} non-finite value: {} vs {}".format(label, a, b))
            return 1
        max_abs_diff = max(max_abs_diff, abs(a - b))
    if max_abs_diff > tol:
        print("{} mismatch: max_abs_diff={:.3e}".format(label, max_abs_diff))
        return 1
    print("{} OK: max_abs_diff={:.3e}".format(label, max_abs_diff))
    return 0


def main():
    invalid = sys.argv[2:] == ["--invalid"]
    if len(sys.argv) != 2 and not invalid:
        print("usage: {} <model name> [--invalid]".format(sys.argv[0]))
        return -1

    model = sys.argv[1]
    rootdir = os.getcwd()
    refdir = os.path.join(rootdir, "data", model)
    suffix = "_mpi" if os.environ.get("MVMC_MPI_PROCS") else ""
    if invalid:
        suffix += "_invalid"
    workroot = os.path.join(rootdir, "work",
                            "{}_nsrcg_nstore{}".format(model, suffix))
    if os.path.exists(workroot):
        shutil.rmtree(workroot)
    os.makedirs(workroot)
    if invalid:
        invalid_measurements(rootdir, refdir, workroot)
        return 0

    cases = {}
    for nsrcg in (1, 2):
        for nstore in (0, 1):
            name = "cg{}_store{}".format(nsrcg, nstore)
            cases[name] = dict(COMMON_MODPARA_UPDATES, NSRCG=nsrcg, NStore=nstore)

    results = {}
    logs = {}
    for name in sorted(cases):
        results[name], logs[name] = run_case(rootdir, refdir, workroot, name, cases[name])

    result = 0
    for name in ("cg2_store0", "cg2_store1"):
        if DIAGSCALE_REMARK not in logs[name]:
            print("{}: missing '{}'".format(name, DIAGSCALE_REMARK))
            result = 1
    # Same arithmetic path, so the results are expected to be identical.
    tol = 1.0e-12
    result |= compare("NSRCG=1: NStore=0 vs NStore=1", results["cg1_store0"], results["cg1_store1"], tol)
    result |= compare("NSRCG=2: NStore=0 vs NStore=1", results["cg2_store0"], results["cg2_store1"], tol)
    return -1 if result else 0


if __name__ == "__main__":
    sys.exit(main())

from __future__ import print_function

"""NStore must not change SR-CG results.

For NSRCG!=0 the stored-O path is always taken, so NStore=0 and NStore=1
must give identical zqp_opt.dat.  NSRCG=2 (SR-CG with diagonal scaling) with
NStore=0 used to be accepted while the storage was allocated only for
NSRCG==1 (Julia-mVMC #56); this test pins the accepted combinations:

  NSRCG=1 NStore=0  ==  NSRCG=1 NStore=1
  NSRCG=2 NStore=0  ==  NSRCG=2 NStore=1   (and the DiagScale remark is printed)

Use --invalid to check collective error handling before the SR solve.
Use --gram to compare stored-column solvers with one streaming direct step
and check that rejected solves preserve the ordinary CG or direct result.
Set MVMC_MPI_PROCS to run every case through MPI.
"""

import math
import os
import re
import shutil
import subprocess
import sys

from mvmc_data import read_srinfo
from regression import expert_model, check_mpi_size, prepare_expert, sr_solver_steps
from runtest import read_vector

COMMON_MODPARA_UPDATES = {
    "NSROptItrStep": 6,
    "NSROptItrSmp": 2,
    "NVMCWarmUp": 2,
    "NVMCSample": 100,
    "NSPGaussLeg": 2,
    "NSROptCGMaxIter": 1000,
}

DIAGSCALE_REMARK = "remark: use preconditioned CG (Diag Scale)"


def run_case(rootdir, refdir, workroot, name, updates, fault=None, expected=None,
             *, solver=None):
    workdir = os.path.join(workroot, name)
    cmd = prepare_expert(refdir, workdir, updates, os.environ.get("MVMC_MPI_PROCS"))
    env = os.environ.copy()
    env.pop("MVMC_SR_SOLVER", None)
    if solver:
        env["MVMC_SR_SOLVER"] = solver
        env["MVMC_TEST_REPORT_SIZE"] = "1"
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
            raise AssertionError("{}: expected failure before output ({})\n{}".format(
                name, expected, proc.stdout))
        return None, proc.stdout
    if proc.returncode != 0:
        print(proc.stdout)
        raise RuntimeError("{} failed with exit code {}".format(name, proc.returncode))
    if solver and os.environ.get("MVMC_MPI_PROCS"):
        check_mpi_size(proc.stdout, int(os.environ.get("MVMC_MPI_PROCS", 1)))
    return read_vector(output), proc.stdout


def invalid_measurements(rootdir, refdir, workroot, fsz):
    """One broken rank must invalidate the step before OO or the SR solve."""
    rank = int(os.environ.get("MVMC_MPI_PROCS", 1)) - 1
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


def stored_solvers(rootdir, refdir, workroot, components=1):
    """A fixed seed gives the same batch before the first parameter update."""
    base = dict(COMMON_MODPARA_UPDATES, NSROptItrStep=1, NSROptItrSmp=1,
                NStore=0, NVMCInterval=4, NVMCSample=6, DSROptCGTol=1e-10)

    if components == 2:
        base["NSPGaussLeg"] = 1

    def step(name, updates, cg, mode=None, *, singular=False):
        values, log = run_case(rootdir, refdir, workroot, name, dict(updates, NSRCG=cg),
                               solver=mode, expected="Error: StcOpt info=" if singular else None)
        history, _ = read_srinfo(os.path.join(workroot, name, "output", "zvo_SRinfo.dat"),
                                 cg=bool(cg))
        if len(history) != 1 or history[0, 1] <= 0:
            raise AssertionError("{}: expected one active SR system".format(name))
        row = history[0]
        if not cg and sum(row[1:4]) != 2 * row[0]:
            raise AssertionError("{}: inconsistent direct SR slots: {}".format(name, row))
        if singular:
            error = re.search(r"Error: StcOpt info=([1-9]\d*) step=0\b", log)
            if not error:
                raise AssertionError("{}: missing failed factorization".format(name))
            # No update exists. Compare the failing pivot instead.
            values = [int(error[1])]
        elif row[6] == 0 or len(values) != 3 * (row[0] + 2):
            raise AssertionError("{}: expected one nontrivial SR update".format(name))
        if cg and updates["NSROptCGMaxIter"] == 1 and row[8] != -2:
            raise AssertionError("{}: expected the one-iteration CG limit".format(name))
        reports = sr_solver_steps(log.splitlines(), history, updates["NVMCSample"])
        if len(reports) != int(mode is not None):
            raise AssertionError("{}: unexpected solver reports {}".format(name, reports))
        return values, row, reports[0] if reports else None

    def fallback(reason, updates, mode="sample", *, singular=False):
        cg = int(mode != "auto-direct")
        solver = "cg" if cg else "direct"
        name = "{}_{}_{}".format(solver, mode, reason)
        reference, before, _ = step(name + "_reference", updates, cg, singular=singular)
        actual, after, report = step(name, updates, cg, mode, singular=singular)
        expected = dict(method=solver, active=int(before[1]), samples=updates["NVMCSample"],
                        reason=reason)
        if report != expected:
            raise AssertionError("Expected {}, got {}".format(expected, report))
        if (compare(name, reference, actual, 1e-12) or
                compare(name + " SRinfo", before, after, 0.0)):
            raise AssertionError("{} changed the fallback result".format(name))
        return reference, before

    one_iteration = dict(base, DSROptCGTol=1e-30, NSROptCGMaxIter=1,
                         NSRCGFallback=0, NSRCGAbortOnFail=0)
    stored = dict(base, NStore=1, reweight=0)
    ranks = int(os.environ.get("MVMC_MPI_PROCS", 1))

    # A streaming reference forms the full covariance independently of
    # the packed matrix. Compare the energy moments and every parameter.
    def solved(expected, settings, cg, mode, reference, before):
        name = "{}_{}_{}".format(expected, mode, cg)
        actual, after, report = step(name, settings, cg, mode)
        active = int(before[1])
        columns = components * ranks * settings["NVMCSample"]
        if (not report or report["method"] != expected or report["active"] != active or
                report.get("ranks", 1) != ranks or report.get("components", 1) != components or
                report.get("order") != min(active, columns) or
                report["residual"] >= active * settings["DSROptCGTol"]):
            raise AssertionError("{}: unexpected solver or residual: {}".format(name, report))
        if compare(name, reference, actual, 1e-9):
            raise AssertionError("{} differs from direct SR".format(name))
        if not cg and compare(name + " SRinfo", before, after, 1e-9):
            raise AssertionError("{} changed direct SR diagnostics".format(name))

    def compare_cg(expected, settings):
        reference, before, _ = step(expected + "_reference", settings, 0)
        for cg, mode in ((1, expected), (2, "auto")):
            solved(expected, settings, cg, mode, reference, before)
        return reference, before

    extended = ranks > 1 or components == 2
    batch = dict(base, NVMCSample=3 if ranks > 1 else 6, reweight=int(not extended))
    # With 161 active directions the serial complex case needs at
    # least 322 real columns for automatic parameter-space selection.
    if ranks == 1 and components == 2:
        fallback("dimensions", dict(base, NVMCSample=128), "auto")
    parameter_samples = 192 if components == 2 else 128
    compare_cg("direct", dict(base, NVMCSample=parameter_samples))
    reference, before = compare_cg("sample", batch)
    if extended:
        distributed = dict(batch, NStore=1)
        solved("sample", distributed, 0, "auto", reference, before)
        fallback("residual", dict(distributed, DSROptCGTol=1e-30), "auto-direct")
        fallback("residual", dict(one_iteration, NVMCSample=batch["NVMCSample"]))
        fallback("residual", dict(one_iteration, NVMCSample=parameter_samples), "direct")
        return

    # Reuse the unmodified NStore=0 solve as an independent reference.
    reference, before = fallback("storage", dict(stored, NStore=0), "auto-direct")
    if 2 * stored["NVMCSample"] > before[1]:
        raise AssertionError("The fixture no longer exercises the small sample system")
    solved("sample", stored, 0, "auto-direct", reference, before)
    fallback("unsupported", dict(stored, reweight=1), "auto-direct")
    fallback("dimensions", dict(stored, NVMCSample=96), "auto-direct")
    fallback("residual", dict(stored, DSROptCGTol=1e-30), "auto-direct")
    # With a single sample every variance is exactly on the zero cutoff.
    # Repeat selection from dense moments and preserve the failing pivot.
    fallback("cutoff", dict(stored, NVMCSample=1), "auto-direct", singular=True)
    # With zero shift the centered covariance has rank at most M - 1.
    # The original direct solve must fail without writing a checkpoint.
    # A positive shift that disappears in 1 + shift has the same rank.
    fallback("shift", dict(stored, DSROptStaDel=1e-20), "auto-direct", singular=True)

    # Force rejection after factorization. A single CG iteration from zero
    # must match the ordinary CG trajectory even after the matrix was reused.
    fallback("residual", one_iteration)
    fallback("shift", dict(one_iteration, DSROptStaDel=0))
    # Six samples pass the original dimension and iteration guards. The
    # two Woodbury products and residual check exceed this short CG budget.
    fallback("cost", dict(one_iteration, NSROptCGMaxIter=4), mode="auto")
    # The alternate solver reuses the column matrix, but its first update
    # must still start from zero after a failed unpreconditioned solve.
    scaled, _, _ = step("scaled", one_iteration, 2)
    retry, _, _ = step("retry", dict(one_iteration, NSRCGFallback=1), 1)
    if compare("CG retry", scaled, retry, 1e-12):
        raise AssertionError("Diagonal CG retry differs from a fresh attempt")


def main():
    invalid = sys.argv[2:] == ["--invalid"]
    gram = sys.argv[2:] == ["--gram"]
    model, rootdir, refdir = expert_model(sys.argv, ("--invalid", "--gram"))
    fsz = os.path.join(rootdir, "data", "HubbardChain_fsz_SpinJastrow")
    suffix = "_mpi" if os.environ.get("MVMC_MPI_PROCS") else ""
    if invalid:
        suffix += "_invalid"
    if gram:
        suffix += "_gram"
    workroot = os.path.join(rootdir, "work",
                            "{}_nsrcg_nstore{}".format(model, suffix))
    if os.path.exists(workroot):
        shutil.rmtree(workroot)
    os.makedirs(workroot)
    if invalid:
        invalid_measurements(rootdir, refdir, workroot, fsz)
        return 0
    if gram:
        stored_solvers(rootdir, refdir, workroot)
        stored_solvers(rootdir, fsz, os.path.join(workroot, "complex"), components=2)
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

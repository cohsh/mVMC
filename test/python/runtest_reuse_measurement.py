"""Count every projected dimer visit in SR and fixed-state measurement."""
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

import numpy as np

from regression import sr_visits
from runtest_projected_dimer import (check_observables, check_records, check_update,
                                     dimer, projected_pairs, run_case)


def check_counts(work, reuse, stream):
    totals = sr_visits(work)
    mode = "MVMC_STREAM_SR" if stream else "MVMC_REUSE_MEASUREMENT" if reuse == 1 else "unreported"
    if totals["mode"] != mode:
        raise AssertionError((work.name, totals))
    if stream or reuse == 1:
        if (totals["steps"] != 1 or (totals["reused"] > 0) != (reuse != 0)
                or (totals["shared"] > 0) != stream):
            raise AssertionError((work.name, totals))
        return totals


def fixed_visits(solver, directory, blocked, pairs, local):
    for name in ("regular", "mixed", "singular"):
        for invert in (0, 1):
            outputs = []
            for stream in (0, 1, "checked"):
                work = directory / f"fixed-{name}-{invert}-{stream}"
                with patch.dict(os.environ, MVMC_STREAM_FIXED=str(stream),
                                MVMC_CHARGE_INVERSION=str(invert)):
                    run_case(solver, work, pairs[name], None, path=1)
                check_observables(work, local)
                visits = sr_visits(work)
                if stream == "checked" and not blocked:
                    # The mixed state also visits configurations where
                    # both components are invertible. Only the singular
                    # fixture has a zero component on every visit.
                    if (visits["mode"] != "MVMC_STREAM_CHECKED" or
                            (name == "regular" and not visits["checked"]) or
                            (name == "singular" and visits["checked"])):
                        raise AssertionError((work.name, visits))
                elif stream and not blocked:
                    if (visits["mode"] != "MVMC_STREAM_FIXED" or not visits["shared"]
                            or (name == "regular" and not (visits["rebuilt"] and visits["reused"]))):
                        raise AssertionError((work.name, visits))
                elif visits["mode"] != "unreported":
                    raise AssertionError((work.name, visits))
                outputs.append(work / "output")
            check_records(outputs, ("zvo_out_001.dat", "zvo_cisajs_001.dat", "zvo_NBodyG_001.dat"))


def exercise(solver, directory, blocked):
    local = dimer.reference()[0]
    pairs = projected_pairs()
    fixed_visits(solver, directory, blocked, pairs, local)
    # Keep complex initialization in every arm. Even a tiny imaginary
    # component disqualifies an otherwise real checkpoint.
    for factor in (1 + 0j, 1 + 1e-17j):
        results = []
        for enabled in (0, 1):
            work = directory / f"real-checkpoint-{factor.imag}-{enabled}"
            with patch.dict(os.environ, MVMC_FIXED_REAL=str(enabled)):
                run_case(solver, work, pairs["mixed"] * factor, None)
            results.append(check_observables(work, local))
            selected = "MVMC_FIXED_REAL selected" in (work / "run.log").read_text()
            if selected != (enabled and not blocked and not factor.imag):
                raise AssertionError(work.name)
        np.testing.assert_allclose(*results, atol=dimer.IDENTITY_TOLERANCE, rtol=0)
    buffered = {}
    for name, pair, cg in (("direct", pairs["regular"], 0),
                           ("accumulate", pairs["regular"], 0),
                           ("cg", pairs["mixed"], 1),
                           ("complex", 1j * pairs["singular"], 0)):
        outputs = []
        visits = {}
        for reuse, stream in ((0, 0), (1, 0), (0, 1), (1, 1), (None, 0), (None, 1)):
            work = directory / f"{name}-{reuse}-{stream}"
            with patch.dict(os.environ, MVMC_STREAM_SR=str(stream)):
                if reuse is None:
                    os.environ.pop("MVMC_REUSE_MEASUREMENT", None)
                else:
                    os.environ["MVMC_REUSE_MEASUREMENT"] = str(reuse)
                run_case(solver, work, pair, None, cg, store=int(name != "accumulate"))
            counts = check_counts(work, reuse if name != "complex" else 0,
                                  bool(stream and not blocked and name != "complex"))
            visits[reuse, stream] = counts
            if name in ("direct", "accumulate") and counts and counts["rebuilt"] < 2:
                raise AssertionError("Regular dimer did not exercise fallback rebuilds")
            check_update(work, pair, local)
            outputs.append(work / "output")
        if name != "complex":
            buffered[name] = visits[1, 0]["reused"]
        if not blocked and name != "complex":
            consecutive = visits[1, 1]["reused"]
            if name == "accumulate":
                if buffered[name] != consecutive:
                    raise AssertionError("Unstored derivatives must use only the preceding visit")
            elif buffered[name] <= consecutive:
                raise AssertionError("No returns beyond the preceding configuration")
            if visits[None, 1] != visits[1, 1]:
                raise AssertionError("Automatic reuse changed the streaming counts")
        check_records(outputs, ("zvo_out_001.dat", "zvo_var_001.dat", "zvo_SRinfo.dat", "zqp_opt.dat"))
    if buffered["direct"] <= buffered["accumulate"]:
        raise AssertionError("Stored columns did not reuse any nonconsecutive states")


if __name__ == "__main__":
    with TemporaryDirectory(dir=".") as tmp:
        exercise(Path(sys.argv[1]).resolve() / "src/mVMC/vmc.out", Path(tmp).resolve(),
                 sys.argv[2:] == ["1"])

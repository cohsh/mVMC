"""Repeated projected dimer visits must contribute once per sample to SR."""
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

from regression import read_time, sr_visits
from runtest_projected_dimer import check_update, dimer, projected_pairs, run_case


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


def exercise(solver, directory, blocked):
    local = dimer.reference()[0]
    pairs = projected_pairs()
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
        for filename in ("zvo_out_001.dat", "zvo_var_001.dat", "zvo_SRinfo.dat", "zqp_opt.dat"):
            records = [(output / filename).read_bytes() for output in outputs]
            if not records[0] or len(set(records)) != 1:
                raise AssertionError(f"{name}: empty or different {filename}")
        counts = [read_time(output / "zvo_time_001.dat") for output in outputs]
        if not counts[0] or any(row != counts[0] for row in counts[1:]):
            raise AssertionError(f"{name}: sampling counters changed")
    if buffered["direct"] <= buffered["accumulate"]:
        raise AssertionError("Stored columns did not reuse any nonconsecutive states")


if __name__ == "__main__":
    with TemporaryDirectory(dir=".") as tmp:
        exercise(Path(sys.argv[1]).resolve() / "src/mVMC/vmc.out", Path(tmp).resolve(),
                 sys.argv[2:] == ["1"])

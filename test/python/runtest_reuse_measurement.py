"""Repeated projected dimer visits must contribute once per sample to SR."""
import os
from pathlib import Path
import re
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

from regression import read_definition_count, read_time
from runtest_projected_dimer import check_update, dimer, projected_pairs, run_case


def check_counts(work, reuse, stream):
    reports = [line for line in (work / "run.log").read_text().splitlines()
               if line.startswith(("MVMC_REUSE_MEASUREMENT ", "MVMC_STREAM_SR "))]
    if not (stream or reuse):
        if reports:
            raise AssertionError((work.name, reports))
        return
    # This fixture runs one SR step, with both repeated and changed states.
    if len(reports) != 1:
        raise AssertionError((work.name, reports))
    prefix = "MVMC_STREAM_SR" if stream else "MVMC_REUSE_MEASUREMENT"
    match = re.fullmatch(prefix + r" samples=(\d+) reused=(\d+)(?: shared=(\d+))? rebuilt=(\d+)",
                         reports[0])
    if not match:
        raise AssertionError(reports[0])
    count, reused, shared, rebuilt = map(int, match.groups("0"))
    if (count != read_definition_count(work / "modpara.def", "NVMCSample")
            or (reused > 0) != reuse or (shared > 0) != stream
            or reused + shared + rebuilt != count):
        raise AssertionError((work.name, reports))
    return rebuilt


def exercise(solver, directory, blocked):
    local = dimer.reference()[0]
    pairs = projected_pairs()
    for name, pair, cg in (("direct", pairs["regular"], 0),
                           ("cg", pairs["mixed"], 1),
                           ("complex", 1j * pairs["singular"], 0)):
        outputs = []
        for reuse, stream in ((0, 0), (1, 0), (0, 1), (1, 1)):
            work = directory / f"{name}-{reuse}-{stream}"
            with patch.dict(os.environ, MVMC_REUSE_MEASUREMENT=str(reuse),
                            MVMC_STREAM_SR=str(stream)):
                run_case(solver, work, pair, None, cg)
            rebuilt = check_counts(work, bool(reuse and name != "complex"),
                                   bool(stream and not blocked and name != "complex"))
            if name == "direct" and rebuilt is not None and rebuilt < 2:
                raise AssertionError("Regular dimer did not exercise fallback rebuilds")
            check_update(work, pair, local)
            outputs.append(work / "output")
        for filename in ("zvo_out_001.dat", "zvo_var_001.dat", "zvo_SRinfo.dat", "zqp_opt.dat"):
            records = [(output / filename).read_bytes() for output in outputs]
            if not records[0] or len(set(records)) != 1:
                raise AssertionError(f"{name}: empty or different {filename}")
        counts = [read_time(output / "zvo_time_001.dat") for output in outputs]
        if not counts[0] or any(row != counts[0] for row in counts[1:]):
            raise AssertionError(f"{name}: sampling counters changed")


if __name__ == "__main__":
    with TemporaryDirectory(dir=".") as tmp:
        exercise(Path(sys.argv[1]).resolve() / "src/mVMC/vmc.out", Path(tmp).resolve(),
                 sys.argv[2:] == ["1"])

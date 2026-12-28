"""Repeated projected dimer visits must contribute once per sample to SR."""
import os
from pathlib import Path
import re
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

from regression import read_definition_count
from runtest_projected_dimer import check_update, dimer, projected_pairs, run_case


def check_counts(work, active):
    reports = [line for line in (work / "run.log").read_text().splitlines()
               if line.startswith("MVMC_REUSE_MEASUREMENT ")]
    if not active:
        if reports:
            raise AssertionError((work.name, reports))
        return
    # This fixture runs one SR step, with both repeated and changed states.
    if len(reports) != 1:
        raise AssertionError((work.name, reports))
    match = re.fullmatch(r"MVMC_REUSE_MEASUREMENT samples=(\d+) reused=(\d+) rebuilt=(\d+)",
                         reports[0])
    if not match:
        raise AssertionError(reports[0])
    count, reused, rebuilt = map(int, match.groups())
    if (count != read_definition_count(work / "modpara.def", "NVMCSample")
            or reused < 1 or rebuilt < 2 or reused + rebuilt != count):
        raise AssertionError((work.name, reports))


def exercise(solver, directory):
    local = dimer.reference()[0]
    pairs = projected_pairs()
    for name, pair, cg in (("direct", pairs["regular"], 0),
                           ("cg", pairs["mixed"], 1),
                           ("complex", 1j * pairs["singular"], 0)):
        outputs = []
        for enabled in ("0", "1"):
            work = directory / f"{name}-{enabled}"
            with patch.dict(os.environ, MVMC_REUSE_MEASUREMENT=enabled):
                run_case(solver, work, pair, None, cg)
            check_counts(work, enabled == "1" and name != "complex")
            check_update(work, pair, local)
            outputs.append(work / "output")
        for filename in ("zvo_out_001.dat", "zvo_var_001.dat", "zvo_SRinfo.dat", "zqp_opt.dat"):
            before, after = [(output / filename).read_bytes() for output in outputs]
            if not before or before != after:
                raise AssertionError(f"{name}: empty or different {filename}")


if __name__ == "__main__":
    with TemporaryDirectory(dir=".") as tmp:
        exercise(Path(sys.argv[1]).resolve() / "src/mVMC/vmc.out", Path(tmp).resolve())

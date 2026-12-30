"""Exercise the fixed-state reference, process accounting and precision report."""
import json
import math
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch


SKILLS = Path(__file__).resolve().parents[2] / "skills"
PERF = SKILLS / "mvmc-performance/scripts"
DIMER = SKILLS / "mvmc-validation/scripts/hubbard_dimer.py"


def run(script, *args, status=0):
    proc = subprocess.run([sys.executable, str(script), *map(str, args)],
                          stdout=subprocess.PIPE, universal_newlines=True)
    if proc.returncode != status:
        raise AssertionError((script.name, proc.returncode, proc.stdout))
    return json.loads(proc.stdout)


def exercise(build, directory):
    result = run(DIMER, build, directory / "dimer", "--samples", 512,
                 "--seeds", 11, 23, 47, 83)
    if (not math.isclose(result["fixed_energy"], -0.8)
            or not math.isclose(result["ground_energy"], 2 - 2*math.sqrt(2))
            or result["status"] == "identity_failure"):
        raise AssertionError(result)
    single = run(DIMER, build, directory / "single", "--samples", 64, "--seeds", 11)
    if single["status"] != "inconclusive" or single["sampling"]["se"] is not None:
        raise AssertionError(single)
    run(DIMER, build, directory / "invalid", "--seeds", 11, 11, status=2)
    tool = PERF / "measure.py"
    # A short-lived process can have a coarsely accounted RSS, especially
    # on systems with large pages. Observe the real wait4 record used by
    # the timer so that the byte conversion has an independent oracle.
    sys.path.insert(0, str(PERF))
    from measure import measure
    wait4 = os.wait4
    peaks = []

    def observe_child(pid, options):
        result = wait4(pid, options)
        peaks.append(result[2].ru_maxrss)
        return result

    size = 16 * 1024 * 1024
    log = directory / "memory.log"
    command = [sys.executable, "-c", f"data = b'x' * {size}; print(len(data))"]
    with log.open("xb") as stream, patch.object(os, "wait4", observe_child):
        measured = measure(command, directory, stream)
    peak, = peaks
    unit = 1024 if sys.platform.startswith("linux") else 1
    if (measured["exit_code"] or peak <= 0 or measured["max_rss_bytes"] != peak * unit
            or measured["wall_seconds"] <= 0 or log.read_text().strip() != str(size)):
        raise AssertionError((measured, peak))
    failed = run(tool, "--cwd", directory, "--log", directory / "failed.log",
                 "--", sys.executable, "-c", "raise SystemExit(7)", status=1)
    if failed["exit_code"] != 7:
        raise AssertionError(failed)


def check_report(directory):
    # Synthetic costs and means give an exact scaling and SE control.
    cases = []
    for label, threads, wall in (("a", 1, 4), ("b", 4, 2)):
        replicas = []
        for seed, energy in ((11, -3), (23, -1)):
            index = label + str(seed)
            record = dict(seed=seed, cost=index+".json", energy=index+".dat")
            (directory / record["cost"]).write_text(json.dumps(
                dict(wall_seconds=wall, max_rss_bytes=4096, exit_code=0)))
            (directory / record["energy"]).write_text(f"{energy} 0 10 1 0 0\n")
            replicas.append(record)
        cases.append(dict(name=label, ranks=1, threads=threads, binary_id="A", replicas=replicas))
    spec = dict(workload="control", independent_fixed_state=True, fixed_work=True,
                samples_per_replica=10, cases=cases)
    manifest = directory / "experiment.json"

    def compare(status=0):
        manifest.write_text(json.dumps(spec))
        return run(PERF / "report.py", manifest, "--target-se", "0.5", status=status)

    report = compare()
    candidate = report["cases"][1]
    if (candidate["speedup"] != 2 or candidate["parallel_efficiency"] != 0.5
            or not math.isclose(candidate["projected_seconds"], 16)):
        raise AssertionError(report)
    cases[1]["binary_id"] = "B"
    different = compare()["cases"][1]
    assert different["speedup"] == 2 and different["parallel_efficiency"] is None
    for confirmed in (False, None):
        if confirmed is None:
            del spec["fixed_work"]
        else:
            spec["fixed_work"] = confirmed
        held = compare()
        assert held["status"] == "inconclusive"
        for case in held["cases"]:
            assert case["wall_seconds"] > 0 and case["replicas"]["se"] == 1
            assert case["speedup"] is None and case["parallel_efficiency"] is None
            assert case["projected_seconds"] is None and case["seconds_times_se_squared"] is None
    spec["fixed_work"] = True
    spec["independent_fixed_state"] = False
    if compare()["status"] != "inconclusive":
        raise AssertionError("Unconfirmed independence was accepted")
    cases[0]["replicas"][1]["seed"] = 11
    compare(status=2)


if __name__ == "__main__":
    with TemporaryDirectory(dir=".") as tmp:
        exercise(Path(sys.argv[1]).resolve(), Path(tmp).resolve())
        check_report(Path(tmp).resolve())

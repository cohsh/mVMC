"""Check the configured CTest inventory before selecting mVMC regressions."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "test/python"))
from regression import require_cuda_unset
from check_gc_refinement_inventory import (
    check_refinement, enabled_properties, parse_inventory, properties, refinement_names,
)


AREAS = {
    "build": ("Build_Inventory", "SerialMPI_Unit"),
    "input": ("Input_Reader_Check", "Regression_Nonfinite_Comparison"),
    "sampling": ("InitialSample_Unit", "ChainTableau_Unit", "Sampler_Component_Repair_Unit", "UpdateWeight_Unit"),
    "projection": ("Projection_Update_Unit", "Spin_Quadrature_Unit"),
    "pfaffian": ("ClassicPfaffianLegacyExecutionAB_Unit", "FullSkewRecovery_Unit",
                 "Pfapack_Interface_Unit"),
    "green": ("GCGreen_Unit", "NBodyOperator_Unit"),
    "sr": ("SR_ReuseMeasurement", "SR_InvalidMeasurement", "SR_StoredSolvers"),
    "benchmark": ("Benchmark_Paired_Protocol", "Benchmark_Study", "Benchmark_Workflow"),
    "cuda": ("FullSkewRecovery_CUDA", "ProjectedDimer_CUDA", "SRCG_Product_CUDA"),
}
COMMIT_CHECKS = ("Version_Option", "HubbardChain", "HubbardChain_cmp", "ProjectedDimer_np1")


def inventory(directory):
    if not (directory / "CTestTestfile.cmake").is_file():
        raise ValueError(f"Expected a configured top-level testing build in {directory}")
    raw = subprocess.check_output(["ctest", "--show-only=json-v1"], cwd=str(directory))
    return parse_inventory(raw)


def mpi_selection(tests, serial):
    """Include new registrations, reactivated tests and changed launch modes."""
    required = {name for name, t in serial.items() if properties(t).get("DISABLED")}
    if not required:
        raise ValueError("No disabled tests in the serial reference. Check build order.")
    missing = required.difference(tests)
    if missing:
        raise ValueError("Absent from MPI inventory: " + ", ".join(sorted(missing)))
    selected = set(required)
    for name, test in tests.items():
        props = properties(test)
        command = test.get("command", [])
        env = props.get("ENVIRONMENT", [])
        if (name not in serial or re.search(r"_mpi(?:_|$)", name, re.I)
                or "requires_mpi" in props.get("LABELS", [])
                or any(e.startswith("MVMC_MPI_PROCS") for e in env)
                or "--mpiexec" in command
                or ("--np" in command and int(command[command.index("--np") + 1]) > 1)
                or (command and Path(command[0]).name in ("mpiexec", "mpirun"))):
            selected.add(name)
    return sorted(selected)


def groups(tests):
    props = {name: properties(test) for name, test in tests.items()}
    enabled = {name for name, p in props.items() if not p.get("DISABLED")}

    def label(key):
        return {name for name in enabled if key in props[name].get("LABELS", [])}

    cuda = label("cuda")
    long = label("long") - cuda
    return dict(disabled=set(tests) - enabled, cuda=cuda, long=long,
                routine=enabled - cuda - long)


def compare(tests, previous):
    before = groups(previous)["routine"]
    after = groups(tests)["routine"]
    return dict(added=sorted(tests.keys() - previous.keys()),
                removed=sorted(previous.keys() - tests.keys()),
                entered_routine=sorted(after - before), left_routine=sorted(before - after))


def select(tests, tier, areas, names):
    buckets = groups(tests)
    focus = set(names)
    for area in areas:
        focus.update(AREAS[area])
    if tier in ("routine", "release"):
        if focus:
            raise ValueError("Use a separate focused run for areas, names or MPI differences")
        focus = buckets["routine"].copy()
        if tier == "release":
            expected = {n for n in refinement_names("off") if "_Statistics_" in n}
            missing = expected - buckets["long"]
            if missing:
                raise ValueError("Missing long statistics: " + ", ".join(sorted(missing)))
            focus.update(buckets["long"])
    if not focus:
        raise ValueError("Empty selection. Specify an area or exact test names for focused runs")
    if tier == "commit":
        focus.update(COMMIT_CHECKS)
    missing = focus - tests.keys()
    if missing:
        raise ValueError("Absent tests: " + ", ".join(sorted(missing)))
    selected = []
    for index, (name, test) in enumerate(tests.items(), 1):
        if name in focus:
            props = enabled_properties(test)
            selected.append(dict(index=index, name=name, labels=props.get("LABELS", []),
                                 processors=props.get("PROCESSORS", 1)))
    return dict(tier=tier, status="planned", registered=len(tests),
                inventory={k: len(v) for k, v in buckets.items()},
                count=len(selected), tests=selected)


# CTest 3.20 predates JUnit output. Count only complete CTest success lines.
PASSED = re.compile(r"^\s*\d+/\d+ Test\s+#\d+: (.+?)\s+\.*\s+Passed\s+(\d+(?:\.\d+)?) sec\s*$")


def results(plan, lines, stream):
    passed = {}
    repeated = set()
    for line in lines:
        stream.write(line)
        match = PASSED.match(line)
        if match:
            name, seconds = match.groups()
            if name in passed:
                repeated.add(name)
            passed[name] = float(seconds)
    expected = {item["name"] for item in plan["tests"]}
    durations = sorted(passed.items(), key=lambda item: (-item[1], item[0]))
    report = dict(passed=len(passed), unconfirmed=sorted(expected - passed.keys()),
                  unexpected=sorted(passed.keys() - expected), repeated=sorted(repeated),
                  summed_test_seconds=sum(passed.values()), slowest=durations[:20])
    if "changes" in plan:
        added = set(plan["changes"]["added"]).intersection(passed)
        report.update(added_passed=len(added), added_test_seconds=sum(passed[n] for n in added))
    return report


def check_log(lines, expected):
    """Inspect output hidden by CTest without copying solver logs into the report."""
    seen = set()
    errors = set()
    current = None
    for line in lines:
        header = re.match(r"^\s*\d+/\d+ Testing: (.+)$", line)
        if header:
            current = header.group(1).strip()
            seen.add(current)
        if "PMIX ERROR:" in line:
            errors.add(current if current in expected else "unassigned")
    return dict(log_complete=seen == expected, pmix_errors=sorted(errors))


def run(directory, plan, jobs, stream):
    require_cuda_unset()
    if "MVMC_MPI_PROCS" in os.environ:
        raise ValueError("Unset MVMC_MPI_PROCS before running CTest")
    # Use the ordered inventory from this build, including disabled positions.
    # A singleton range plus explicit indices avoids a suite-sized regular expression.
    first, *rest = [str(item["index"]) for item in plan["tests"]]
    command = ["ctest", "--output-on-failure", "--no-tests=error",
               "-I", ",".join([first, first, "1"] + rest)]
    if jobs is not None:
        command += ["--parallel", str(jobs)]
    log = directory / "Testing/Temporary/LastTest.log"

    def log_version():
        if log.is_file():
            st = log.stat()
            return st.st_ino, st.st_size, st.st_mtime_ns

    previous = log_version()
    start = time.monotonic()
    with subprocess.Popen(command, cwd=str(directory), stdout=subprocess.PIPE,
                          universal_newlines=True, errors="replace") as child:
        evidence = results(plan, child.stdout, stream)
    evidence.update(elapsed_seconds=time.monotonic() - start, exit_code=child.returncode,
                    requested_jobs=jobs)
    if log.is_file() and log_version() != previous:
        with log.open(errors="replace") as lines:
            evidence.update(check_log(lines, {item["name"] for item in plan["tests"]}))
    else:
        evidence.update(log_complete=False, pmix_errors=[])
    incomplete = not evidence["log_complete"] or any(
        evidence[key] for key in ("unconfirmed", "unexpected", "repeated", "pmix_errors"))
    plan.update(result=evidence, status="failed" if child.returncode else
                "incomplete" if incomplete else "passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("tests", nargs="*", help="Exact CTest names")
    parser.add_argument("--tier", choices=("edit", "commit", "routine", "release"),
                        default="edit", help="Focused, focused plus physics, CPU or CPU with long statistics")
    parser.add_argument("--area", choices=sorted(AREAS), action="append", default=[],
                        help="Include focused checks for this area (repeatable)")
    parser.add_argument("--compare-build", type=Path, help="Report registration and routine membership changes")
    parser.add_argument("--mpi-against", type=Path, metavar="SERIAL_BUILD",
                        help="Include MPI cases relative to a matching build without MPI")
    parser.add_argument("--refinement", choices=("on", "off"), metavar="MPI",
                        help="Also check the refinement inventory for MPI on or off")
    parser.add_argument("--run", action="store_true", help="Run the selected tests")
    parser.add_argument("--jobs", type=int, help="Concurrent CTest slots within the allocation")
    parser.add_argument("--json", action="store_true", help="Print the plan and any results as JSON")
    args = parser.parse_args()
    if args.jobs is not None and (args.jobs < 1 or not args.run):
        parser.error("--jobs requires --run and a positive slot count")
    directory = args.build.resolve()
    stream = sys.stderr if args.json else sys.stdout
    try:
        tests = inventory(directory)
        names = set(args.tests)
        if args.mpi_against:
            serial = inventory(args.mpi_against.resolve())
            names.update(mpi_selection(tests, serial))
            if names & groups(tests)["cuda"]:
                raise ValueError("Use matching CPU builds for the MPI comparison")
        if args.refinement:
            print(check_refinement(tests, args.refinement), file=stream)
        plan = select(tests, args.tier, args.area, names)
        if args.compare_build:
            plan["changes"] = compare(tests, inventory(args.compare_build.resolve()))
        if args.run:
            run(directory, plan, args.jobs, stream)
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        parser.error(str(error))
    if args.json:
        print(json.dumps(plan))
    else:
        if not args.run and args.tier in ("edit", "commit"):
            for item in plan["tests"]:
                print(item["name"], "labels", item["labels"], "processors", item["processors"])
        print(json.dumps({k: v for k, v in plan.items() if k != "tests"}, indent=2))
    if args.run and plan["status"] != "passed":
        raise SystemExit(1)


if __name__ == "__main__":
    main()

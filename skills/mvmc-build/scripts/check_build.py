"""Check the configured CTest inventory before selecting mVMC regressions."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile


def inventory(directory):
    if not (directory / "CTestTestfile.cmake").is_file():
        raise ValueError(f"Expected a configured top-level testing build in {directory}")
    raw = subprocess.check_output(["ctest", "--show-only=json-v1"], cwd=str(directory))
    records = json.loads(raw)["tests"]
    tests = {test["name"]: test for test in records}
    if len(tests) != len(records):
        raise ValueError(f"Ambiguous CTest names in {directory}")
    return tests, raw


def properties(test):
    return {p["name"]: p["value"] for p in test.get("properties", [])}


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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("tests", nargs="*", help="Exact CTest names")
    parser.add_argument("--mpi-against", type=Path, metavar="SERIAL_BUILD",
                        help="Include MPI cases relative to a matching build without MPI")
    parser.add_argument("--refinement", choices=("on", "off"), metavar="MPI",
                        help="Also check the refinement inventory for MPI on or off")
    parser.add_argument("--run", action="store_true", help="Run the selected tests")
    parser.add_argument("--json", action="store_true", help="Print the inventory as JSON")
    args = parser.parse_args()
    if not args.tests and not args.mpi_against:
        parser.error("Specify test names or --mpi-against")
    directory = args.build.resolve()
    names = list(dict.fromkeys(args.tests))
    try:
        tests, raw = inventory(directory)
        if args.mpi_against:
            serial, _ = inventory(args.mpi_against.resolve())
            names = sorted(set(names).union(mpi_selection(tests, serial)))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.error(str(error))
    stream = sys.stderr if args.json else sys.stdout
    if args.refinement:
        checker = Path(__file__).resolve().parents[3] / "test/python/check_gc_refinement_inventory.py"
        with tempfile.TemporaryDirectory(dir=str(directory)) as tmp:
            manifest = Path(tmp) / "inventory.json"
            manifest.write_bytes(raw)
            subprocess.check_call([sys.executable, str(checker), str(manifest),
                                   "--mpi", args.refinement], stdout=stream)
    selected = []
    for name in names:
        test = tests.get(name)
        if test is None:
            parser.error("Test is absent: " + name)
        props = properties(test)
        if props.get("DISABLED") or not test.get("command"):
            parser.error("Disabled or missing executable: " + name)
        selected.append(dict(name=name, labels=props.get("LABELS", []),
                             processors=props.get("PROCESSORS", 1)))
    if args.json:
        print(json.dumps(dict(count=len(selected), tests=selected)))
    else:
        for item in selected:
            print(item["name"], "labels", item["labels"], "processors", item["processors"])
    if args.run:
        pattern = "^(" + "|".join(map(re.escape, names)) + ")$"
        subprocess.check_call(["ctest", "--output-on-failure", "--no-tests=error",
                               "-R", pattern], cwd=str(directory), stdout=stream)


if __name__ == "__main__":
    main()

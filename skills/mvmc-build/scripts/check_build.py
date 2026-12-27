"""Check the configured CTest inventory before selecting mVMC regressions."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("tests", nargs="+", help="Exact CTest names")
    parser.add_argument("--refinement", choices=("on", "off"), metavar="MPI",
                        help="Also check the refinement inventory for MPI on or off")
    parser.add_argument("--run", action="store_true", help="Run the selected tests")
    args = parser.parse_args()
    directory = args.build.resolve()
    if not (directory / "CTestTestfile.cmake").is_file():
        parser.error("Choose a configured top-level build directory with Testing=ON")
    inventory = subprocess.check_output(["ctest", "--show-only=json-v1"], cwd=str(directory))
    tests = {test["name"]: test for test in json.loads(inventory)["tests"]}
    if args.refinement:
        checker = Path(__file__).resolve().parents[3] / "test/python/check_gc_refinement_inventory.py"
        with tempfile.TemporaryDirectory(dir=str(directory)) as tmp:
            manifest = Path(tmp) / "inventory.json"
            manifest.write_bytes(inventory)
            subprocess.check_call([sys.executable, str(checker), str(manifest),
                                   "--mpi", args.refinement])
    for name in args.tests:
        test = tests.get(name)
        if test is None:
            parser.error("Test is absent: " + name)
        props = {p["name"]: p["value"] for p in test.get("properties", [])}
        if props.get("DISABLED") or not test.get("command"):
            parser.error("Disabled or missing executable: " + name)
        print(name, "labels", props.get("LABELS", []), "processors", props.get("PROCESSORS", 1))
    if args.run:
        pattern = "^(" + "|".join(map(re.escape, args.tests)) + ")$"
        subprocess.check_call(["ctest", "--output-on-failure", "--no-tests=error",
                               "-R", pattern], cwd=str(directory))


if __name__ == "__main__":
    main()

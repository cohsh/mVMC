#!/usr/bin/env python3
"""Fail CI if the exact-input backend silently omits its regression tests."""
import argparse
import json
from pathlib import Path


def parse_inventory(raw):
    records = json.loads(raw)["tests"]
    tests = {test["name"]: test for test in records}
    if len(tests) != len(records):
        raise ValueError("Ambiguous CTest names")
    return tests


def properties(test):
    return {p["name"]: p["value"] for p in test.get("properties", [])}


def enabled_properties(test):
    props = properties(test)
    if props.get("DISABLED") or not test.get("command"):
        raise ValueError("Disabled or missing executable: " + test["name"])
    return props


def refinement_names(mpi):
    expected = {"GCLanczos_Refinement_Unit", "GCLanczos_Refinement_FinalSteps"}
    expected |= {"GCLanczos_FiniteSpin_" + name for name in
                 ("Oracle", "Convergence", "Replay", "Initial", "Fault", "Refined", "Contract", "Sample")}
    expected |= {"GCLanczos_FiniteSpin_Statistics_" + name for name in
                 ("general", "triplet", "maximal", "multi", "pbc_k1", "apbc_k1")}
    if mpi == "on":
        expected |= {"GCLanczos_FiniteSpin_" + name + "_mpi"
                     for name in ("Layouts", "Fault", "Refined")}
        expected |= {f"GCLanczos_Refinement_Unit_np{n}_mpi" for n in (2, 3)}
        expected |= {f"GCLanczos_Refinement_FinalSteps_np{n}_mpi"
                     for n in (2, 3, 4)}
    return expected


def check_refinement(tests, mpi):
    expected = refinement_names(mpi)
    actual = {name: t for name, t in tests.items()
              if name.startswith(("GCLanczos_Refinement_", "GCLanczos_FiniteSpin_"))}
    if set(actual) != expected:
        raise ValueError(f"Refinement inventory mismatch: {sorted(actual)}; "
                         f"expected {sorted(expected)}")
    for name, test in actual.items():
        props = enabled_properties(test)
        if name.startswith("GCLanczos_FiniteSpin_"):
            labels = props.get("LABELS", [])
            command = test["command"]
            if name.endswith("_mpi"):
                if "requires_mpi" not in labels or props.get("PROCESSORS") != 4:
                    raise ValueError(f"Missing MPI scheduling properties: {name}")
            elif name.endswith(("_Fault", "_Refined")) and "--no-mpi" not in command:
                raise ValueError(f"Serial test may launch multiple MPI ranks: {name}")
            if "_Statistics_" in name and not (
                    "long" in labels and "gc_finite_spin_statistics" in labels and
                    props.get("RUN_SERIAL") and props.get("TIMEOUT", 0) >= 1800):
                raise ValueError(f"Missing statistics scheduling properties: {name}")
    return f"Refinement inventory: {len(actual)} enabled tests"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("inventory", type=Path)
    parser.add_argument("--mpi", choices=("on", "off"), required=True)
    args = parser.parse_args()
    try:
        tests = parse_inventory(args.inventory.read_bytes())
        print(check_refinement(tests, args.mpi))
    except (OSError, ValueError, KeyError) as error:
        raise SystemExit(str(error))


if __name__ == "__main__":
    main()

"""Check one Standard or Expert case through the mVMC input reader."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile


MARKER = "MVMC_INPUT_CHECK_V1 "
LIMITS = [
    "Physical intent, phase conventions and restart parameter ordering",
    "Projected support, numerical conditioning, convergence and mixing",
    "Runtime memory, output permissions and parallel execution",
]


def check(build, work, *, standard=None, expert=None, initial=None, opt_trans=False):
    """Check one input with the built solver in the caller's workspace."""
    if (standard is None) == (expert is None):
        raise ValueError("Select one Standard or Expert input")
    binary = build.resolve() / "src/mVMC"
    solver = str(binary / "vmc.out")
    env = dict(os.environ, TMPDIR=str(work), TMP=str(work), TEMP=str(work))
    report = dict(status="unverified", stage="solver", diagnostics=[],
                  unchecked=LIMITS, settings=None)

    def invoke(cmd, directory):
        return subprocess.run(cmd, cwd=str(directory), env=env,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              encoding="utf-8", errors="replace")

    try:
        # An older executable must never be allowed to start sampling.
        help_run = invoke([solver, "-h"], work)
        if help_run.returncode or "--check" not in help_run.stdout:
            report["diagnostics"].append("A working vmc.out with --check is required.")
            return report

        if standard:
            report["stage"] = "standard"
            namelist = work / "namelist.def"
            generated = invoke([str(binary / "vmcdry.out"), str(standard.resolve())], work)
            if generated.returncode or not namelist.is_file():
                report["diagnostics"].append(generated.stdout or "No namelist.def was generated.")
                if generated.returncode > 0:
                    report["status"] = "failed"
                return report
            report["diagnostics"].extend(line for line in generated.stdout.splitlines()
                                         if "warning" in line.lower())
        else:
            # Expert file references are relative to the case directory.
            # The C reader suppresses output creation in check mode.
            namelist = expert.absolute()

        report["stage"] = "expert"
        command = [solver, "--check", "-e"]
        if opt_trans:
            command.append("-o")
        command.extend(["--", namelist.name])
        if initial:
            command.append(str(initial.resolve()))
        read = invoke(command, namelist.parent)
        if read.returncode:
            report["status"] = "failed" if read.returncode > 0 else "unverified"
            report["diagnostics"].append(read.stdout or "The solver exited without a diagnostic.")
            return report
        records = []
        for line in read.stdout.splitlines():
            if line.startswith(MARKER):
                records.append(json.loads(line[len(MARKER):]))
            elif "warning" in line.lower() or "remark:" in line.lower():
                report["diagnostics"].append(line)
        if len(records) != 1 or not isinstance(records[0], dict) or "NPara" not in records[0]:
            raise ValueError("Missing or ambiguous mVMC input-check result")
        report["settings"] = records[0]
        report["status"] = "passed"
    except (OSError, ValueError) as error:
        report["diagnostics"].append(str(error))
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", required=True, type=Path, help="CMake build directory")
    cases = parser.add_mutually_exclusive_group(required=True)
    cases.add_argument("--standard", type=Path, metavar="STDFACE")
    cases.add_argument("--expert", type=Path, metavar="NAMELIST")
    parser.add_argument("--initial", type=Path, help="Restart file relative to the invoking directory")
    parser.add_argument("--opt-trans", action="store_true", help="Enable the solver's -o option")
    parser.add_argument("--work-root", type=Path, default=Path.cwd(),
                        help="Parent for temporary files (default: current directory)")
    parser.add_argument("--json", action="store_true", help="Print a machine-readable report")
    args = parser.parse_args()
    try:
        with tempfile.TemporaryDirectory(dir=str(args.work_root.resolve())) as tmp:
            report = check(args.build, Path(tmp), standard=args.standard, expert=args.expert,
                           initial=args.initial, opt_trans=args.opt_trans)
    except OSError as error:
        report = dict(status="unverified", stage="workspace", diagnostics=[str(error)],
                      unchecked=LIMITS, settings=None)
    if args.json:
        print(json.dumps(report, sort_keys=True, allow_nan=False))
    else:
        print("Input check", report["status"], "at", report["stage"])
        for line in report["diagnostics"]:
            print(line)
        for name, value in (report["settings"] or {}).items():
            print(name, "=", value)
        for item in report["unchecked"]:
            print("Unchecked -", item)
    return {"passed": 0, "failed": 1, "unverified": 2}[report["status"]]


if __name__ == "__main__":
    sys.exit(main())

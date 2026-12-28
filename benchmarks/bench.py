"""Record, replay and compare paired mVMC benchmarks."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from provenance import ROOT, SOLVER_OPTIONS, VERSIONS, encoded, source_pin


EXIT = {"invalid": 2, "regression": 1, "inconclusive": 3, "within_budget": 0}


def study(directories, out):
    from study import summarize
    result = summarize(directories, out)
    print(encoded(dict(status=result["status"], report=str(out / "study.json"),
                       **{key: len(result[key]) for key in ("runs", "comparisons", "regressions")})))
    return EXIT[result["status"]]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_subparsers(dest="action", required=True)
    pin = actions.add_parser("pin", help="Export source checks for an archive build")
    pin.add_argument("revision")
    pin.add_argument("--repo", type=Path, default=ROOT)
    pin.add_argument("--dependencies", type=Path, help="Checkout with the pinned dependencies")
    run = actions.add_parser("run", help="Measure paired builds, compare and write reports")
    run.add_argument("--resume", action="store_true", help="Verify and extend an interrupted trial journal")
    run.add_argument("suite", choices=("standard", "smoke", "large", "scaling"))
    run.add_argument("--candidate-option", action="append", default=[], choices=tuple(SOLVER_OPTIONS),
                     help="Request an experimental solver option on the candidate only (repeatable)")
    run.add_argument("--version", choices=VERSIONS, default=VERSIONS[-1])
    run.add_argument("--reference", choices=("upstream", "stable", "before"), default="upstream")
    source = run.add_mutually_exclusive_group(required=True)
    source.add_argument("--base", type=Path, help="CMake build for a fresh paired measurement")
    source.add_argument("--reuse-upstream", type=Path, help="Retained direct run for a daily comparison")
    run.add_argument("--candidate", type=Path, required=True, help="Candidate CMake build")
    for name in ("base", "candidate"):
        run.add_argument("--" + name + "-pin", type=Path, help="Source pin for an archive build")
        run.add_argument("--" + name + "-id", required=name == "candidate", help="Expected full revision")
    run.add_argument("--out", type=Path, required=True, help="New result directory")
    keep = actions.add_parser("retain", help="Preserve an earlier upstream build beside its trials")
    keep.add_argument("out", type=Path)
    keep.add_argument("--base", type=Path, required=True)
    keep.add_argument("--base-pin", type=Path)
    replay = actions.add_parser("report", aliases=["compare"], help="Rebuild the paired report")
    replay.add_argument("out", type=Path)
    replay.add_argument("--candidate-id", help="Require this full measured revision")
    analyze = actions.add_parser("study", help="Compare controls, algorithm combinations and costs")
    analyze.add_argument("directories", nargs="+", type=Path)
    analyze.add_argument("--out", required=True, type=Path)
    export = actions.add_parser("archive", help="Add a validated result to the local public history")
    export.add_argument("out", type=Path)
    export.add_argument("--public-base", required=True)
    export.add_argument("--public-candidate", required=True)
    pages = actions.add_parser("pages", help="Render the verified history and highlights")
    pages.add_argument("--candidate-id", required=True, help="Full develop revision to evaluate")
    pages.add_argument("--repo", type=Path, default=ROOT, help="Checkout with the current develop branch")
    pages.add_argument("--public-revision", action="append", default=[])
    args = parser.parse_args()
    if args.action == "pin":
        print(encoded(source_pin(args.repo, args.revision, args.dependencies or args.repo)))
        return 0
    if args.action == "archive":
        from history import archive
        print(archive(args.out, args.public_base, args.public_candidate))
        return 0
    if args.action == "pages":
        from pages import render
        coverage = render(args.candidate_id, args.repo, args.public_revision)
        print(encoded(coverage))
        return 0 if coverage["standard"] == "measured" else 2
    out = args.out.resolve()
    if args.action == "study":
        return study(args.directories, out)
    if args.action == "retain":
        from baseline import retain
        print(encoded(dict(conditions=retain(out, args.base.resolve(), args.base_pin))))
        return 0
    if args.action == "run":
        from campaign import start
        if not args.resume:
            out.mkdir(mode=0o700, parents=True)
        start(args, out)
    from results import report
    result = report(out, args.candidate_id)
    if (args.action == "run" and args.reference == "upstream" and args.base
            and result["status"] != "invalid"):
        from baseline import retain
        retain(out, args.base.resolve(), args.base_pin, result=result)
    print(json.dumps({"status": result["status"], "cases": len(result["cases"]),
                      "method": result["method"], "reused": result.get("reused"),
                      "reference": result["reference"], "candidate": result["candidate"],
                      "report": str(out / "report.json")}))
    return EXIT[result["status"]]


if __name__ == "__main__":
    os.umask(0o077)
    try:
        sys.exit(main())
    except (ValueError, KeyError, OSError, TypeError, ArithmeticError, RuntimeError,
            subprocess.CalledProcessError, AssertionError) as error:
        print(encoded(dict(status="invalid", error=str(error))), file=sys.stderr)
        sys.exit(2)

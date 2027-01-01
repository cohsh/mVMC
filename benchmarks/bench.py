"""Record, replay and compare paired mVMC benchmarks."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from workflow import focus, measure, variants
from provenance import PUBLIC_SUITES, ROOT, SOLVER_OPTIONS, VERSIONS, encoded, source_pin, toolkit
from regression import cuda_batches, cuda_hops, cuda_sr, sr_solvers, sr_visits


EXIT = {"invalid": 2, "regression": 1, "inconclusive": 3, "within_budget": 0}


def study(directories, out):
    from study import summarize
    result = summarize(directories, out)
    print(encoded(dict(status=result["status"], report=str(out / "study.json"),
                       **{key: len(result[key]) for key in ("runs", "comparisons", "regressions")})))
    return EXIT[result["status"]]


def algorithms(run):
    run.add_argument("--candidate-option", action="append", default=[], choices=tuple(SOLVER_OPTIONS),
                     help="Request an experimental solver option on the candidate only (repeatable)")


def selection(parser):
    parser.add_argument("--since", help="Select from changes since this revision (default: first parent)")
    parser.add_argument("--changed", action="append", default=[], help="Relative changed file, repeatable")
    parser.add_argument("--sweep", action="store_true", help="Include defaults and every compatible subset")


def version(parser):
    parser.add_argument("--version", choices=VERSIONS, default=VERSIONS[-1])


def measurement(run, suites):
    run.add_argument("--resume", action="store_true", help="Verify and extend an interrupted trial journal")
    run.add_argument("suite", choices=suites)
    algorithms(run)
    version(run)
    run.add_argument("--reference", choices=("upstream", "stable", "before"), default="upstream")
    for name in ("base", "candidate"):
        run.add_argument("--" + name + "-pin", type=Path, help="Source pin for an archive build")
        run.add_argument("--" + name + "-id", required=name == "candidate", help="Expected full revision")
    run.add_argument("--out", type=Path, required=True, help="New result directory")


def device_build(device):
    device.add_argument("--build", type=Path, required=True, help="Single CUDA-enabled CMake build")
    device.add_argument("--pin", type=Path, help="Source pin for an archive build")
    device.add_argument("--out", type=Path, required=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__, fromfile_prefix_chars="@")
    actions = parser.add_subparsers(dest="action", required=True)
    pin = actions.add_parser("pin", help="Export source checks for an archive build")
    pin.add_argument("revision")
    pin.add_argument("--repo", type=Path, default=ROOT)
    pin.add_argument("--dependencies", type=Path, help="Checkout with the pinned dependencies")
    run = actions.add_parser("run", help="Measure paired builds, compare and write reports")
    measurement(run, (*PUBLIC_SUITES, "mixing"))
    source = run.add_mutually_exclusive_group(required=True)
    source.add_argument("--base", type=Path, help="CMake build for a fresh paired measurement")
    source.add_argument("--reuse-upstream", type=Path, help="Retained direct run for a daily comparison")
    run.add_argument("--candidate", type=Path, required=True, help="Candidate CMake build")
    import chain_pilot
    import chain_precision
    profile = actions.add_parser("profile", help="Rank experiments for a single recorded workload")
    profile.add_argument("source", type=Path, help="Completed campaign directory or chain precision JSON")
    profile.add_argument("--case", help="One case in a completed campaign")
    profile.add_argument("--proposals", type=Path, help="JSON array of speedup-toolkit proposals")
    profile.add_argument("--ledger", type=Path, help="JSON array of attempted experiments with unique IDs")
    device_build(chain_precision.add_parser(actions))
    audit = actions.add_parser("chain-audit", help="Audit all ordered traces in a completed validation panel")
    audit.add_argument("directory", type=Path)
    audit.add_argument("--series-tool", type=Path, required=True)
    audit.add_argument("--jobs", type=int, default=1)
    audit.add_argument("--out", type=Path, required=True)
    observe = actions.add_parser("chain-checkpoints", help="Test the energy plateau of paired training runs")
    device_build(observe)
    observe.add_argument("cpu", type=Path)
    observe.add_argument("gpu", type=Path)
    observe.add_argument("--chains", type=int, required=True, help="Training walkers")
    from hubbard_sr import INITIAL_WARMUP
    observe.add_argument("--samples", type=int, choices=(196608, 393216, 786432, 1572864), default=196608)
    observe.add_argument("--warmup", type=int, default=INITIAL_WARMUP,
                         help="Initial discarded intervals per observer at every checkpoint")
    observe.add_argument("--observation-seed", type=int, required=True)
    device_build(chain_pilot.add_parser(actions))
    for name, purpose in (("cuda-chains", "Compare CPU and CUDA ensembles at fixed total sample count"),
                          ("cuda-hops-bench", "Compare sampling and measurement hop products"),
                          ("cuda-sr-gram", "Compare CPU and CUDA sample-space SR"),
                          ("cuda-sr-validate", "Compare library and fixed-order SR-CG products"),
                          ("cuda-sr-bench", "Pair separate CPU and GPU SR-CG processes")):
        device = actions.add_parser(name, help=purpose)
        device.set_defaults(resume=False, device_trial=True)
        if name in ("cuda-sr-gram", "cuda-hops-bench", "cuda-chains"):
            if name == "cuda-chains":
                chain_pilot.add_options(device)
            else:
                device.add_argument("--size", type=int, required=True, choices=(8, 12, 16))
                device.add_argument("--samples", type=int, required=True, help="Samples per SR step or measurement bin")
                device.add_argument("--blas-threads", type=int, required=True, help="Requested BLAS workers")
            device.add_argument("--threads", type=int, required=True, help="OpenMP threads per process")
            device.set_defaults(diagonal=name != "cuda-chains")
            if name == "cuda-chains":
                device.add_argument("--chains", type=int, nargs="+", default=[1, 4, 16, 64],
                                    help="Distinct positive chain counts dividing --samples")
                device.add_argument("--sr", action="store_true",
                                    help="Run three direct SR updates instead of two fixed-state bins")
            elif name == "cuda-hops-bench":
                device.add_argument("--fixed", action="store_true",
                                    help="Measure two bins at fixed parameters with four spin points")
                device.add_argument("--phase", choices=("sample", "measure", "both"), default="both")
                control = device.add_mutually_exclusive_group()
                control.add_argument("--control", choices=("native", "ordered"), default="native")
                control.add_argument("--previous-build", type=Path,
                                     help="Compare the same GPU phase in an earlier CUDA build")
                device.add_argument("--previous-pin", type=Path,
                                    help="Source pin for an archived previous build")
        else:
            device.add_argument("--size", type=int, required=True, choices=(6, 8, 12))
            device.add_argument("--diagonal", action="store_true", help="Use NSRCG=2 on both arms")
        device_build(device)
        if name == "cuda-sr-validate":
            device.add_argument("--unit-tol", action="store_true",
                                help="Tighten the CG recurrence tolerance on both processors")
        else:
            device.add_argument("--resume", action="store_true", help="Recheck and finish missing pairs")
    from toolchain import add_arguments
    auto = actions.add_parser("auto", help="Verify local sources, prepare builds, measure and study")
    measurement(auto, (*PUBLIC_SUITES, "focus"))
    add_arguments(auto)
    selection(auto)
    plan = actions.add_parser("focus", help="Plan focused suites and algorithm variants without running")
    plan.add_argument("--repo", type=Path, default=ROOT)
    plan.add_argument("--until", default="HEAD")
    version(plan)
    selection(plan)
    algorithms(plan)
    keep = actions.add_parser("retain", help="Preserve an earlier upstream build beside its trials")
    keep.add_argument("out", type=Path)
    keep.add_argument("--base", type=Path, required=True)
    keep.add_argument("--base-pin", type=Path)
    trace = actions.add_parser("trajectory", help="Compare matching direct SR or SR-CG optimization histories")
    trace.add_argument("base", type=Path)
    trace.add_argument("candidate", type=Path)
    version(trace)
    for name, reader, detail in (("visits", sr_visits, "measurement rebuild counts"),
                                 ("solvers", sr_solvers, "SR solver choices and residuals"),
                                 ("cuda-hops", cuda_hops, "sampling and energy hop products"),
                                 ("cuda-sr", cuda_sr, "GPU SR-CG products and accepted solves"),
                                 ("cuda-batches", cuda_batches, "GPU and CPU measurement counts")):
        audit = actions.add_parser(name, help=f"Check {detail} in solver trial directories")
        audit.set_defaults(reader=reader)
        audit.add_argument("directories", nargs="+", type=Path)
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
    pages.add_argument("--refresh", action="store_true",
                       help="Refresh the layout of the unchanged published measurements")
    pages.add_argument("--candidate-id", required=True, help="Full develop revision to evaluate")
    pages.add_argument("--repo", type=Path, default=ROOT, help="Checkout with the current develop branch")
    pages.add_argument("--public-revision", action="append", default=[])
    args = parser.parse_args()
    if args.action == "profile":
        from profiling import review
        print(encoded(review(args.source, args.case, args.proposals, args.ledger)))
        return 0
    if args.action in ("run", "auto", "chain-pilot") or getattr(args, "device_trial", False):
        toolkit()
    if args.action == "chain-audit":
        from panel_diagnostics import audit
        result = audit(args.directory, args.series_tool, args.jobs, args.out)
        print(encoded(result))
        return 0 if result["status"] == "estimated" else EXIT["inconclusive"]
    if args.action == "chain-precision":
        result = chain_precision.run(args)
        print(encoded(result))
        return 0 if result["status"] in ("reached", "consistent") else EXIT["inconclusive"]
    if args.action == "chain-checkpoints":
        from hubbard_sr import validate
        result = validate(args)
        print(encoded(result))
        return 0 if result["status"] == "plateau" else EXIT["inconclusive"]
    if args.action == "chain-score":
        result = chain_pilot.score(args.pilot, args.trial)
        print(encoded(result))
        return 0 if result["gpu_advantage"] else EXIT["inconclusive"]
    if args.action == "chain-pilot":
        print(encoded(chain_pilot.run(args)))
        return 0
    if args.action == "trajectory":
        from observables import trajectory
        result = trajectory(args.base, args.candidate, args.version)
        print(encoded(result))
        return 0 if result["matches"] else 1
    if hasattr(args, "reader"):
        records = [args.reader(path) for path in args.directories]
        print(encoded(records))
        if any(row["mode"] == "unreported" or row.get("accelerated") == 0 or
               (row["mode"] == "MVMC_CUDA_HOPS" and
                any(not s["device"] or s["fallback"] for p in ("sample", "measure") for s in row[p])) or
               ("matched" in row and (max(row["matched"], row["device_steps"]) != len(row["steps"]) or
                                      row["cg"]["failed_or_retried"])) for row in records):
            return EXIT["inconclusive"]
        return 0
    if args.action == "focus":
        print(encoded(dict(focus(args.repo, args.since, args.until, args.changed, version=args.version),
                           variants=variants(args.candidate_option, args.sweep))))
        return 0
    if args.action == "pin":
        print(encoded(source_pin(args.repo, args.revision, args.dependencies or args.repo)))
        return 0
    if args.action == "archive":
        from history import archive
        print(archive(args.out, args.public_base, args.public_candidate))
        return 0
    if args.action == "pages":
        from pages import render
        coverage = render(args.candidate_id, args.repo, args.public_revision, refresh=args.refresh)
        print(encoded(coverage))
        return 0 if coverage["standard"] == "measured" else 2
    out = args.out = args.out.resolve()
    if getattr(args, "device_trial", False):
        from campaign import start
        if not args.resume:
            out.mkdir(mode=0o700, parents=True)
        result = start(args, out)
        print(encoded(result))
        if args.action == "cuda-sr-validate":
            return 0 if result["status"] == "matched" else EXIT["inconclusive"]
        return EXIT[result["status"]]
    if args.action == "auto":
        from workflow import automate
        return study(automate(args), out)
    if args.action == "study":
        return study(args.directories, out)
    if args.action == "retain":
        from baseline import retain
        print(encoded(dict(conditions=retain(out, args.base.resolve(), args.base_pin))))
        return 0
    if args.action == "run":
        result = measure(args)
    else:
        from results import report
        result = report(out, args.candidate_id)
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

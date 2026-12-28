"""Plan focused suites and reproducible combinations of solver options."""
from copy import copy
from itertools import product
from pathlib import Path
import re

from provenance import (SOLVER_OPTIONS, candidate_settings, commit_id, digest, encoded,
                        output, require)

SUITES = ("standard", "smoke", "large", "scaling")
FOCUS = {
    "smoke": r"pfaff|pfupdate|matrix|spin|projection|/qp|green|grn|ham|sampl|backflow|lanczos|krylov|gc_|dimer|readdef|vmcmake|vmccal|gauleg|legendre",
    "large": r"pfaff|pfupdate|matrix|/sr|stcopt|stoch|sampl|vmcmake|vmccal|memory|workspace|slater|deriv|storage|woodbury",
    "scaling": r"mpi|openmp|thread|collective|parallel|distributed|communicat|scalapack|/omp|pdposv|splitloop",
}


def focus(repo, since=None, until="HEAD", changed=()):
    """Return recommendations without exposing filenames or patch contents."""
    reasons = {"standard": "fixed upstream comparison"}
    parallel = False
    if changed:
        require(not since and until == "HEAD", "Choose a Git range or explicit changed files")
    else:
        require((repo / ".git").exists(), "Focus needs a checkout or --changed")
        def resolve(ref):
            return commit_id(output("git", "rev-parse", "--verify", "--end-of-options",
                                    ref + "^{commit}", cwd=repo))
        end = resolve(until)
        span = [resolve(since or end + "^"), end, "--"]
        cmd = ["git", "diff", "--no-ext-diff", "--no-textconv", "--no-renames"]
        changed = output(*cmd, "--name-only", "-z", *span, cwd=repo).rstrip("\0").split("\0")
        patch = output(*cmd, "-U0", *span, "src/mVMC", cwd=repo)
        parallel = bool(re.search(r"^[+-].*\b(?:MPI_|omp[ _]|OPENMP)", patch, re.M | re.I))
    for name in changed:
        require(not Path(name).is_absolute() and ".." not in Path(name).parts,
                "Use repository-relative paths")
        for suite, pattern in FOCUS.items():
            if re.search(pattern, name.lower()):
                reasons[suite] = "changed workload or solver path"
    if parallel:
        reasons["scaling"] = "parallel code changed"
    return dict(suites=[k for k in SUITES if k in reasons], reasons=reasons)


def variants(options, sweep):
    """Each solver variable has one default and zero or more alternative values."""
    require(len(set(options)) == len(options), "Repeated candidate option")
    if not sweep:
        candidate_settings(options)
        return [sorted(options)]
    require(options, "Use --candidate-option with --sweep")
    groups = {}
    for option in sorted(options):
        groups.setdefault(SOLVER_OPTIONS[option][0], [None]).append(option)
    return sorted((sorted(filter(None, entry)) for entry in product(*groups.values())),
                  key=lambda group: (len(group), group))


def measure(args):
    """Use the same runner and retention rules for manual and automated builds."""
    from baseline import retain
    from campaign import start
    from results import recorded_plan, report
    out = args.out
    automatic = args.action == "auto"
    if not args.resume:
        out.mkdir(mode=0o700, parents=True)
    if args.resume and automatic and (out / "completed.json").exists():
        plan = recorded_plan(out)
        require(plan["suite"] == args.suite and plan["reference"] == args.reference and
                plan.get("candidate_options", []) == sorted(args.candidate_option) and
                plan.get("reused") == getattr(args._stored, "identity", None) and
                plan["builds"] == args._selected, "Completed run differs from selected builds")
    else:
        start(args, out)
    result = report(out, args.candidate_id)
    if args.reference == "upstream" and args.base and result["status"] != "invalid":
        retain(out, args.base.resolve(), args.base_pin, result=result)
        if automatic:
            from toolchain import remember
            remember(args, out)
    return result


def automate(args):
    from toolchain import prepare
    from metadata_schema import load_unique
    from run_checkpoint import checkpoint
    from workloads import recipe
    options = variants(args.candidate_option, args.sweep)
    if args.suite == "focus":
        selection = focus(args.candidate_source, args.since,
                          "HEAD" if args.changed else args.candidate_id, args.changed)
        suites = selection["suites"]
    else:
        require(not (args.since or args.changed), "Use auto focus to select by change")
        suites = [args.suite]
    require(len(suites) == 1 or not args.import_control,
            "Seed each suite separately before running a multi-suite focus plan")
    spec = dict(schema=1, candidate=commit_id(args.candidate_id), base=args.base_id,
                version=args.version, reference=args.reference, fresh=args.fresh,
                suites={s: digest(recipe(args.version, s)) for s in suites}, variants=options)
    path = args.out / "workflow.json"
    if args.resume:
        require(encoded(load_unique(path)) == encoded(spec), "Changed workflow on resume")
    else:
        args.out.mkdir(mode=0o700, parents=True)
        checkpoint(path, spec)
    directories = []
    selections = {}
    for suite, group in product(suites, options):
        child = copy(args)
        child.suite, child.candidate_option = suite, group
        child.out = args.out / (suite + "-" + ("+".join(group) or "default"))
        require(not child.out.is_symlink(), "Unexpected campaign link")
        child.resume = args.resume and child.out.exists()
        prepared = prepare(child)
        # The first direct run can supply the stored control for all later
        # variants. A changed build in the middle of a sweep is inadmissible.
        require(selections.setdefault(suite, prepared._selected) == prepared._selected,
                "Build selection changed within a sweep")
        measure(prepared)
        directories.append(child.out)
    return directories

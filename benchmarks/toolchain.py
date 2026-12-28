"""Prepare local benchmark builds and select a verified upstream control."""
from copy import copy
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import mkdtemp

from provenance import (ROOT, candidate_settings, commit_id, describe_build, digest,
                        output, reference_id, require, source_pin, verify_source)
from baseline import Stored
from campaign import MEASURE
from environment import build_fields, hardware
from metadata_schema import load_unique
from regression import sha256_file
from run_checkpoint import ANALYSIS_TOOLS, analysis_tools, checkpoint
from workloads import recipe

sys.path.insert(0, str(ROOT / "skills/mvmc-build/scripts"))
from check_build import inventory


def add_arguments(parser):
    for arm in ("base", "candidate"):
        parser.add_argument("--" + arm + "-source", type=Path, required=True,
                            help="Local checkout or extracted archive with a source pin")
    parser.add_argument("--base-build", type=Path,
                        help="Require this existing reference build or its retained results")
    parser.add_argument("--import-control", type=Path,
                        help="Seed the cache from a retained run of --base-build")
    parser.add_argument("--cache", type=Path, required=True, help="Private persistent build cache")
    parser.add_argument("--cmake-arg", action="append", default=[], metavar="DEFINITION",
                        help="Shared setting, e.g. --cmake-arg=-DCONFIG=gcc (repeatable)")
    parser.add_argument("--jobs", type=int, help="Parallel jobs for the build only")
    parser.add_argument("--fresh", action="store_true",
                        help="Time both arms again, keeping verified binaries")


def definition_parts(item):
    match = re.fullmatch(r"-D([A-Za-z_]\w*)(?::[A-Za-z]+)?=(.*)", item)
    require(match, "Expected --cmake-arg=-DNAME=VALUE")
    return match.groups()


def definitions(settings):
    required = dict(GIT_SUBMODULE_UPDATE="OFF", Testing="ON", CMAKE_BUILD_TYPE="Release")
    values = {}
    for item in settings:
        name, value = definition_parts(item)
        require(name not in values, "Repeated CMake setting")
        require(name not in required or value == required[name], "Conflicting benchmark build setting")
        require(name not in ("STDFACE_DIR", "Require_BLIS", "CMAKE_HOME_DIRECTORY",
                             "CMAKE_CACHEFILE_DIR"),
                "Cannot override pinned build inputs")
        values[name] = item
    for name, value in dict(required, USE_GEMMT="OFF", PFAFFIAN_BLOCKED="OFF").items():
        values.setdefault(name, f"-D{name}={value}")
    # The bundled BLIS fallback downloads an artifact during configuration.
    def setting(name):
        return values.get(name, "").partition("=")[2]

    if any(setting(k).upper() not in ("OFF", "0", "FALSE", "NO") for k in
           ("USE_GEMMT", "PFAFFIAN_BLOCKED")):
        require(re.search("Intel10|FLA", setting("BLA_VENDOR")) or
                re.search("mkl|blis", setting("BLAS_LIBRARIES")),
                "Blocked or GEMMT builds require local MKL or BLIS")
    return [values[name] for name in sorted(values)]


def checked_source(root, pin_path, expected):
    """Check both sides before configuring either one."""
    root = root.resolve()
    if (root / ".git").exists():
        require(output("git", "rev-parse", "HEAD", cwd=root) == expected, "Checkout revision mismatch")
        pin = source_pin(root, expected, root)
        if pin_path:
            require(pin == load_unique(pin_path), "Source pin differs from checkout")
    else:
        require(pin_path, "An extracted archive requires a source pin")
        pin = load_unique(pin_path)
        require(pin["revision"] == expected, "Archive revision mismatch")
    verify_source(root, pin)
    return pin


def configure(source, directory, settings, jobs, candidate):
    targets = ["vmc.out", "vmcdry.out"]
    if candidate:
        targets.extend(ANALYSIS_TOOLS)
    parallel = ["--parallel"] + ([str(jobs)] if jobs else [])
    with (directory / "build.log").open("x") as log:
        for command in (["cmake", "-S", str(source), "-B", str(directory), *settings],
                        ["cmake", "--build", str(directory), *parallel, "--target", *targets]):
            result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT)
            require(result.returncode == 0, "CMake failed, see the private build log")
    require(inventory(directory), "No CTest inventory for the configured build")


def artifacts(directory, candidate, fields, requested=()):
    """Bind the cache to the actual compilers and candidate analysis tools."""
    cache = directory / "CMakeCache.txt"
    compilers = {}
    expected = dict(map(definition_parts, requested))
    actual = {}
    with cache.open() as stream:
        for line in stream:
            key = line.partition(":")[0]
            if requested and (key in expected or key in
                              ("CMAKE_CACHEFILE_DIR", "CMAKE_HOME_DIRECTORY", "STDFACE_DIR")):
                require(key not in actual, "Ambiguous reference build setting")
                actual[key] = line.partition("=")[2].rstrip("\r\n")
            if key in ("CMAKE_C_COMPILER", "CMAKE_CXX_COMPILER", "CMAKE_Fortran_COMPILER"):
                path = shutil.which(line.partition("=")[2].strip())
                require(path and key not in compilers, "Missing or ambiguous configured compiler")
                compilers[key] = sha256_file(path)
    if requested:
        require(Path(actual["CMAKE_CACHEFILE_DIR"]).resolve() == directory,
                "Reference CMake directory was relocated")
        if actual.get("STDFACE_DIR"):
            require(Path(actual["STDFACE_DIR"]).resolve() ==
                    Path(actual["CMAKE_HOME_DIRECTORY"]).resolve() / "src/StdFace",
                    "Reference build overrides the pinned dependency")
        for name, wanted in expected.items():
            require(actual.get(name) == wanted, "Reference build setting differs: " + name)
    require(len(compilers) == 3, "Incomplete compiler inventory")
    libraries = {path for key, value in fields.items() if key.endswith("_LIBRARIES")
                 for path in value.split(";") if path.endswith(".a") and Path(path).is_absolute()}
    static = sorted(sha256_file(path) for path in libraries)
    items = dict(configuration=sha256_file(cache), toolchain=digest([compilers, static]))
    if candidate:
        items.update(analysis_tools(directory, required=True))
    return items


def member(args, arm, pin, machine, settings, key, pending=None):
    source = getattr(args, arm + "_source").resolve()
    candidate = arm == "candidate"
    root = args.cache / ("build-" + key)
    root.mkdir(mode=0o700, exist_ok=True)
    index = root / "verified.json"

    def inspect(directory, external=False):
        if external:
            for item in ("CMakeCache.txt", "src/mVMC/vmc.out", "src/mVMC/vmcdry.out"):
                path = directory / item
                require(path.is_file() and path.resolve() == path, "Missing or linked reference artifact")
            dry = directory / "src/mVMC/vmcdry.out"
            inputs = (source / name for name in pin["files"] if name.startswith("src/StdFace/")
                      or name in ("src/mVMC/vmcdry.c", "src/mVMC/version.c", "src/mVMC/include/version.h"))
            require(dry.stat().st_mtime_ns >= max(p.stat().st_mtime_ns for p in inputs),
                    "Reference input generator predates its sources")
        fields = build_fields(directory)
        require(Path(fields["CMAKE_HOME_DIRECTORY"]).resolve() == source and
                fields["Testing"] == "ON" and fields["CMAKE_BUILD_TYPE"] == "Release",
                "Unexpected CMake source or profile")
        extra = artifacts(directory, candidate, fields, settings if external else ())
        description = describe_build(directory, {}, machine, getattr(args, arm + "_pin"))
        require(description["revision"] == pin["revision"] and
                description["source_digest"] == digest(pin["files"]) and
                description["submodules"] == pin["submodules"], "Source changed during build")
        return dict(build=description, files=extra,
                    directory=str(directory) if external else directory.name)

    # External builds remain in place. Bind each imported location to its
    # first observed images even if a later run requests a different recipe.
    def binding(directory):
        return args.cache / ("import-" + digest(str(directory)) + ".json")

    if pending is not None:
        directory = args.base_build.resolve()
        entry = inspect(directory, external=True)
        witness = binding(directory)
        if witness.exists():
            require(load_unique(witness) == entry, "Previously imported reference build changed")
        else:
            pending[witness] = entry
        pending[index] = entry
        return directory, entry["build"], entry["files"]["toolchain"]

    if index.exists():
        entry = load_unique(index)
        directory = root / entry["directory"]
        external = Path(entry["directory"]).is_absolute()
        if external:
            require(not candidate and load_unique(binding(directory)) == entry,
                    "Unregistered external build")
        else:
            require(directory.resolve().parent == root, "Invalid cached build location")
        try:
            if entry == inspect(directory, external):
                return directory, entry["build"], entry["files"]["toolchain"]
        except (ValueError, OSError, KeyError, subprocess.CalledProcessError):
            pass
        print("Cached build failed verification, rebuilding separately", file=sys.stderr)
    directory = Path(mkdtemp(dir=root, prefix="cmake-"))
    configure(source, directory, settings, args.jobs, candidate)
    entry = inspect(directory)
    checkpoint(index, entry)
    return directory, entry["build"], entry["files"]["toolchain"]


def prepare(options):
    args = copy(options)
    require(args.jobs is None or args.jobs > 0, "Build job count must be positive")
    if args.import_control:
        require(args.base_build and args.reference == "upstream" and not args.fresh,
                "Import requires an existing upstream build and a daily comparison")
    candidate_settings(args.candidate_option)
    settings = definitions(args.cmake_arg)
    plan = recipe(args.version, args.suite)
    expected = reference_id(plan["policy"], args.reference, args.base_id)
    base = checked_source(args.base_source, args.base_pin, expected)
    target = checked_source(args.candidate_source, args.candidate_pin, commit_id(args.candidate_id))
    require(base["submodules"] == target["submodules"], "Different dependency revisions")
    args.cache = args.cache.resolve()
    args.cache.mkdir(parents=True, exist_ok=True, mode=0o700)
    require(args.cache.stat().st_uid == os.getuid() and not args.cache.stat().st_mode & 0o077,
            "Use an owner-only benchmark cache")
    machine = hardware()
    # Only digests of build settings enter private cache keys.
    inputs = {k: os.environ.get(k) for k in (
        "CC", "CXX", "FC", "CFLAGS", "CXXFLAGS", "FFLAGS", "CPPFLAGS", "LDFLAGS",
        "CMAKE_PREFIX_PATH", "LIBRARY_PATH", "CPATH", "CMAKE_GENERATOR")}
    cmake = shutil.which("cmake")
    require(cmake, "CMake is required to prepare local builds")
    common = digest([machine, settings, inputs, sha256_file(cmake)])
    base_key = digest(["base", common, base, str(args.base_source.resolve())])
    imported = None
    pending = {}
    if args.base_build is not None:
        imported = member(args, "base", base, machine, settings, base_key, pending)
    candidate_key = digest(["candidate", common, target, str(args.candidate_source.resolve())])
    args.candidate, candidate, tools = member(args, "candidate", target, machine, settings,
                                              candidate_key)
    recipe_id = digest(plan)
    timer = sha256_file(MEASURE)
    control = digest([common, base, recipe_id, timer, tools,
                      candidate["environment_id"], candidate["linkage"]])
    args._control_index = args.cache / ("control-" + control + ".json")
    selection = args.cache / ("selection-" + digest(str(args.out.resolve())) + ".json")
    saved = None
    if getattr(args, "resume", False):
        require(selection.is_file(), "Missing original build selection for resume")
        saved = load_unique(selection)
        record = saved["stored"]
    elif args.import_control:
        record = control_entry(args.import_control)
    elif args.reference == "upstream" and not args.fresh and args._control_index.exists():
        record = load_unique(args._control_index)
    else:
        record = None
    args.base = args.reuse_upstream = args._stored = None
    if record:
        require(args.reference == "upstream" and not args.fresh, "Conflicting control method")
        args.reuse_upstream = Path(record["directory"])
        args._stored = Stored(args.reuse_upstream, recipe_id, expected)
        reference = args._stored.build
        require(all(reference[key] == candidate[key] for key in ("environment_id", "linkage")),
                "Stored and current build environments differ")
        require(not imported or reference == imported[1], "Stored and requested reference builds differ")
        base_tools = imported[2] if imported else tools
        require(args._stored.timer == timer and args._stored.identity["plan"] == record["plan"] and
                reference["source_digest"] == digest(base["files"]) and
                reference["submodules"] == base["submodules"], "Stored control does not match")
        args.base_pin = None
    else:
        args.base, reference, base_tools = imported or member(
            args, "base", base, machine, settings, base_key)
    require(base_tools == tools, "Different compiler or static library images")
    choice = dict(control=control, stored=record, reference=args.reference, base=reference,
                  candidate=candidate, options=sorted(args.candidate_option))
    if saved:
        require(choice == saved, "Build or measurement conditions changed since interruption")
    else:
        checkpoint(selection, choice)
    for path, entry in pending.items():
        checkpoint(path, entry)
    if args.import_control:
        require(record == control_entry(args.import_control), "Different imported control")
        if not saved:
            checkpoint(args._control_index, record)
    args._selected = dict(base=reference, candidate=candidate)
    return args


def control_entry(out):
    record = load_unique(out / "retained.json")
    plan = load_unique(out / "plan.json")
    require(record["plan"] == digest(plan), "Retained plan changed")
    return dict(directory=str(out.resolve()), plan=record["plan"])


def remember(args, out):
    """Index a newly retained direct run without replacing any trial data."""
    require(args.reference == "upstream" and args.base, "Expected a fresh upstream control")
    checkpoint(args._control_index, control_entry(out))

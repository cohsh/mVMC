"""Bind benchmark trials to source trees, binary images and build conditions."""
from functools import cache
import json
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
VERSIONS = ("v1", "v2")
CORE_SUITES = ("standard", "smoke", "large", "scaling")
PUBLIC_SUITES = (*CORE_SUITES, "spin-correlations", "models")


for directory in ("test/python", "skills/mvmc-performance/scripts", "skills/mvmc-sampling/scripts",
                  "skills/mvmc-validation/scripts", "skills/mvmc-input/scripts",
                  "skills/mvmc-analysis/scripts"):
    sys.path.insert(0, str(ROOT / directory))
from regression import sha256_file, sha256_text


def require(condition, message):
    if not condition:
        raise ValueError(message)


def public_suites(version):
    require(version in VERSIONS, "Unknown suite version")
    return CORE_SUITES if version == "v1" else PUBLIC_SUITES


# Explicit candidate experiments leave the base executable untouched.
SOLVER_OPTIONS = {
    "spin": ("MVMC_COMPRESS_SPIN", "1"),
    "reuse": ("MVMC_REUSE_MEASUREMENT", "1"),
    "no-reuse": ("MVMC_REUSE_MEASUREMENT", "0"),
    "stream": ("MVMC_STREAM_SR", "1"),
    "stream-fixed": ("MVMC_STREAM_FIXED", "1"),
    "checked-fixed": ("MVMC_STREAM_FIXED", "checked"),
    "small-skew": ("MVMC_SMALL_SKEW", "1"),
    "cg-panels": ("MVMC_CG_PANELS", "1"),
    "green-products": ("MVMC_GREEN_PRODUCTS", "1"),
    "fixed-field": ("MVMC_FIXED_FIELD", "1"),
    "fixed-real": ("MVMC_FIXED_REAL", "1"),
    "pair": ("MVMC_PAIR_DETERMINANT", "1"),
    **{"sr-" + method: ("MVMC_SR_SOLVER", method)
       for method in ("cg", "direct", "sample", "auto", "auto-direct")},
}


def candidate_settings(options):
    settings = {}
    for key in options:
        require(key in SOLVER_OPTIONS, "Unknown candidate algorithm")
        name, value = SOLVER_OPTIONS[key]
        require(name not in settings, "Conflicting candidate algorithms")
        settings[name] = value
    return settings


def encoded(value):
    return json.dumps(value, sort_keys=True, separators=(",", ":"), allow_nan=False)


def digest(value):
    return sha256_text(encoded(value))


@cache
def toolkit():
    """Bind the benchmark process to one installed release without fetching it."""
    try:
        import speedup_toolkit
        pin = speedup_toolkit.load_json((ROOT / "benchmarks" / "speedup-toolkit.json").read_bytes())
        speedup_toolkit.require_pin(pin)
    except (ImportError, AttributeError) as exc:
        raise RuntimeError("Run python3 benchmarks/install_tools.py in the benchmark environment") from exc
    return speedup_toolkit, digest(pin)


def check_toolkit(*plans):
    """Legacy reports have no pin. Never pair a legacy and a pinned plan."""
    pins = [plan.get("engine", {}).get("speedup-toolkit") for plan in plans]
    if any("speedup-toolkit" in plan.get("engine", {}) for plan in plans):
        identity = toolkit()[1]
        require(all(pin == identity for pin in pins), "Different benchmark toolkit")


def read(path):
    return json.loads(path.read_text())


def protocol(version=VERSIONS[-1]):
    require(version in VERSIONS, "Unknown suite version")
    policy = {}
    for name in VERSIONS:
        policy.update(read(ROOT / "benchmarks" / name / "protocol.json"))
        if name == version:
            return policy


def save(path, value):
    path.write_text(json.dumps(value, indent=2, sort_keys=True, allow_nan=False) + "\n")


def commit_id(value):
    require(isinstance(value, str) and re.fullmatch("[0-9a-f]{40}", value),
            "Expected a full, lowercase Git commit ID")
    return value


def reference_id(policy, reference, override=None):
    """Only the stable and pre-change controls can move."""
    if reference == "before":
        return commit_id(override)
    require(reference in ("stable", "upstream"), "Unknown reference")
    if reference == "upstream":
        require(override in (None, policy["upstream"]), "Upstream is fixed")
    return commit_id(policy[reference] if override is None else override)


def output(*command, **kwargs):
    return subprocess.check_output(list(map(str, command)), text=True, **kwargs).strip()


def source_pin(repo, revision, dependencies):
    """Export object IDs only. An archive build needs no private Git history."""
    revision = commit_id(revision)
    blobs, pins = {}, {}

    def add(directory, ref, prefix, paths):
        listing = output("git", "ls-tree", "-r", "-z", ref, "--", *paths, cwd=directory)
        for item in listing.rstrip("\0").split("\0"):
            meta, name = item.split("\t", 1)
            mode, kind, oid = meta.split()
            if kind == "commit":
                pins[name] = oid
            else:
                require(mode in ("100644", "100755"), "Unexpected source file type")
                blobs[prefix + name] = oid

    require(output("git", "cat-file", "-t", revision, cwd=repo) == "commit",
            "Source object must be a commit")
    add(repo, revision, "", ("CMakeLists.txt", "cmake", "config",
                             "download_blis_artifact.cmake", "src", "tool"))
    for name, paths in (("src/StdFace", ("CMakeLists.txt", "LICENSE", "src", "samples")),
                        ("src/pfapack", ("fortran", "LapackLicence"))):
        add(dependencies / name, pins[name], name + "/", paths)
    return dict(revision=revision, submodules=pins, files=blobs)


def verify_source(root, pin):
    commit_id(pin["revision"])
    files = pin["files"]
    require({"CMakeLists.txt", "src/mVMC/vmcmain.c", "src/StdFace/CMakeLists.txt"}
            <= files.keys(), "Incomplete source manifest")
    for name in files:
        path = root / name
        require(root in path.resolve().parents and not path.is_symlink() and path.is_file(),
                f"Missing or relocated build input {name}")
    ids = output("git", "hash-object", "--no-filters", "--stdin-paths",
                 input="".join(f"{root / name}\n" for name in files), cwd=root).splitlines()
    require(len(ids) == len(files), "Incomplete object ID list")
    for name, oid in zip(files, ids):
        # git archive expands the tracked export-subst marker. Accept only
        # the pinned commit with its exact newline in place of that marker.
        if (name == "cmake/git_archive.txt" and oid != files[name] and
                (root / name).read_bytes() == (pin["revision"] + "\n").encode("ascii")):
            oid = output("git", "hash-object", "--stdin", input="$Format:%H$\n", cwd=root)
        require(oid == files[name], f"Build input differs from the Git revision: {name}")


def verified_build(build, cache, pin_path):
    source = Path(cache["CMAKE_HOME_DIRECTORY"]).resolve()
    if pin_path:
        pin = read(pin_path)
    else:
        pin = source_pin(source, output("git", "rev-parse", "HEAD", cwd=source), source)
    verify_source(source, pin)
    files = {name: build / "src/mVMC" / name for name in ("vmc.out", "vmcdry.out")}
    require(all(p.is_file() and os.access(p, os.X_OK) for p in files.values()),
            "Build both vmc.out and vmcdry.out before benchmarking")
    require(files["vmc.out"].stat().st_mtime_ns >= max(
        (source / f).stat().st_mtime_ns for f in pin["files"] if f.startswith("src/mVMC/")),
        "Rebuild after changing the source tree")
    return source, pin, files


def describe_build(build, environments, machine, pin_path=None, *, cuda=False):
    from environment import build_fields, metadata
    cache = build_fields(build, cuda=cuda)
    source, pin, files = verified_build(build, cache, pin_path)
    environment, signature = metadata(build, files["vmc.out"], cache, machine)
    identifier = "env-" + digest(environment)[:24]
    require(environments.setdefault(identifier, environment) == environment,
            "Environment identity collision")
    header = (source / "src/mVMC/include/version.h").read_text()
    parts = [re.search(r"#define\s+MVMC_VERSION_" + key + r"\s+(\d+)", header)
             for key in ("MAJOR", "MINOR", "PATCH")]
    return dict(revision=pin["revision"], source_digest=digest(pin["files"]),
                version=".".join(m[1] for m in parts) if all(parts) else "unknown",
                binaries={k: sha256_file(path) for k, path in files.items()},
                submodules=pin["submodules"], environment_id=identifier,
                linkage=signature)

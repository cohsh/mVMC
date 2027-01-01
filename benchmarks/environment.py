"""Collect selected numeric facts and product identifiers, never system dumps."""
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys

from metadata_schema import CPU, ENVIRONMENT, FLAG, GPU, LIBRARIES, UNKNOWN, VERSION, validate
from provenance import digest, output, require
from regression import cmake_fields, cmake_enabled, sha256_file


def query(*cmd):
    if not shutil.which(cmd[0]):
        return ""
    try:
        return output(*cmd, stderr=subprocess.DEVNULL)
    except (OSError, subprocess.CalledProcessError, UnicodeError):
        return ""


def version(text):
    return text if VERSION(text) else UNKNOWN


def product(test, text):
    return text if test(text) else UNKNOWN


def topology():
    rows = query("lscpu", "-p=CPU,CORE,SOCKET,NODE")
    return [tuple(map(int, row.split(","))) for row in rows.splitlines()
            if re.fullmatch(r"\d+,\d+,\d+,\d+", row)]


def accelerators():
    # Query only product, capacity and driver. Do not ask for a device ID.
    devices = []
    if shutil.which("nvidia-smi"):
        data = query("nvidia-smi", "--query-gpu=name,memory.total,driver_version",
                     "--format=csv,noheader,nounits")
        for line in data.splitlines():
            fields = [t.strip() for t in line.split(",")]
            if len(fields) == 3:
                name, size, driver = fields
                devices.append(dict(product=product(GPU, name), driver=version(driver),
                                    vram_mib=int(size) if size.isdecimal() else UNKNOWN))
    for path in Path("/sys/class/drm").glob("card[0-9]*/device/mem_info_vram_total"):
        try:
            size = int(path.read_text())
            name = path.parent / "product_name"
            driver = Path("/sys/module/amdgpu/version")
            devices.append(dict(product=product(GPU, name.read_text().strip()) if name.is_file()
                                else UNKNOWN, vram_mib=size // 2**20 if size > 0 else UNKNOWN,
                                driver=version(driver.read_text().strip()) if driver.is_file()
                                else UNKNOWN))
        except (OSError, ValueError):
            continue
    return devices


def hardware():
    import numpy as np
    name = memory = UNKNOWN
    system = platform.system()
    if system == "Linux":
        with open("/proc/cpuinfo") as stream:
            for line in stream:
                if line.startswith("model name"):
                    name = line.partition(":")[2].strip()
                    break
        with open("/proc/meminfo") as stream:
            for line in stream:
                if line.startswith("MemTotal:"):
                    memory = int(line.split()[1]) // 1024
                    break
    if system == "Darwin":
        name = query("sysctl", "-n", "machdep.cpu.brand_string")
        size = query("sysctl", "-n", "hw.memsize")
        if size.isdecimal():
            memory = int(size) // 2**20
    cpus = topology()
    nodes = sorted({node for _, _, _, node in cpus})
    cores = {(socket, core) for _, core, socket, _ in cpus}
    numa = [len({(s, c) for _, c, s, n in cpus if n == node}) for node in nodes]
    devices = accelerators()
    return dict(cpu=product(CPU, name),
                architecture=product(ENVIRONMENT["architecture"], platform.machine()),
                os=product(ENVIRONMENT["os"], system),
                os_version=version(platform.release().partition("-")[0]),
                physical_cores=len(cores) or UNKNOWN, sockets=len({s for s, _ in cores}) or UNKNOWN,
                logical_cpus=len(cpus) or UNKNOWN, numa_nodes=len(nodes) or UNKNOWN,
                numa_cores=numa, memory_mib=memory,
                available_cpus=sorted(os.sched_getaffinity(0)) if hasattr(os, "sched_getaffinity") else [],
                gpus=devices, visible_gpus=len(devices) or UNKNOWN,
                python=version(platform.python_version()), numpy=version(np.__version__))


def build_fields(build, *, cuda=False):
    """Read the selected CMake fields for CPU runs or a separate CUDA diagnostic."""
    selected = {"CMAKE_HOME_DIRECTORY", "CMAKE_BUILD_TYPE", "Testing", "USE_SCALAPACK",
                "USE_GEMMT", "PFAFFIAN_BLOCKED", "MVMC_GC_REFINEMENT", "BLAS_LIBRARIES",
                "MVMC_CUDA",
                "LAPACK_LIBRARIES", "SCALAPACK_LIBRARIES"}
    selected.update("CMAKE_CACHE_" + part + "_VERSION" for part in ("MAJOR", "MINOR", "PATCH"))
    selected.update("CMAKE_" + lang + "_FLAGS" + suffix
                    for lang in ENVIRONMENT["compilers"] for suffix in ("", "_RELEASE"))
    if cuda:
        selected.add("CUDA_cublas_LIBRARY")
    cache = cmake_fields(build, selected)
    # Existing suites describe CPU execution only. Keep the same identity
    # for older builds without this option and new builds with it disabled.
    option = cache.pop("MVMC_CUDA", "OFF").upper()
    if cuda:
        require(cmake_enabled(option), "CUDA diagnostics require a CUDA build")
    else:
        require(option in ("OFF", "NO", "FALSE", "0"),
                "CPU benchmarks require a build without CUDA support")
    return cache


def compilers(build, cache):
    result, signatures = {}, {}
    for lang, schema in ENVIRONMENT["compilers"].items():
        compiler = "CMAKE_" + lang + "_COMPILER"
        ident = release = UNKNOWN
        for path in (build / "CMakeFiles").glob("*/CMake" + lang + "Compiler.cmake"):
            with path.open() as stream:
                for line in stream:
                    if line.startswith("set(" + compiler + "_ID "):
                        ident = product(schema["kind"], line.split('"')[1])
                    if line.startswith("set(" + compiler + "_VERSION "):
                        release = version(line.split('"')[1])
        flags = []
        for path in (build / "src").rglob("flags.make"):
            with path.open() as stream:
                for line in stream:
                    if line.startswith(lang + "_FLAGS ="):
                        flags.extend(line.partition("=")[2].split())
        if not flags:
            for suffix in ("", "_RELEASE"):
                flags.extend(cache.get("CMAKE_" + lang + "_FLAGS" + suffix, "").split())
        # The private equality check includes unfamiliar optimization flags.
        # Export only recognized, self-contained switches.
        signatures[lang] = digest(sorted({f for f in flags if f.startswith(
            ("-O", "-f", "-m", "-q", "-x", "-std=", "-ipo", "-Ofast", "-no-ftz"))}))
        result[lang] = dict(kind=ident, version=release, flags=sorted(set(filter(FLAG, flags))))
    return result, signatures


def dynamic_paths(exe):
    if sys.platform == "darwin":
        paths = [Path(line.strip().split(" (")[0])
                 for line in output("otool", "-L", exe).splitlines()[1:]]
    else:
        rows = output("ldd", exe).splitlines()
        require(not any("not found" in row for row in rows), "Unresolved shared library")
        paths = [Path(row.split("=>")[-1].split()[0]) for row in rows if row.strip()]
    return [p for p in paths if p.is_absolute() and p.is_file()]


PROVIDERS = {
    "openblas": ("blas", "OpenBLAS"), "blas": ("blas", "BLAS"),
    "lapack": ("lapack", "LAPACK"), "scalapack": ("scalapack", "ScaLAPACK"),
    "mkl_core": ("mkl", "MKL"), "mkl_scalapack": ("scalapack", "MKL"),
    "mpi": ("mpi", "MPI"), "gomp": ("openmp", "GNU OpenMP"),
    "iomp": ("openmp", "Intel OpenMP"), "omp": ("openmp", "LLVM OpenMP"),
    "fftw": ("fftw", "FFTW"), "elpa": ("elpa", "ELPA"), "blis": ("blis", "BLIS"),
    "mpfr": ("mpfr", "MPFR"), "gmp": ("gmp", "GMP"), "cudart": ("cuda", "CUDA"),
    "amdhip64": ("rocm", "ROCm"), "cublas": ("cublas", "cuBLAS"),
    "cusolver": ("cusolver", "cuSOLVER"), "cufft": ("cufft", "cuFFT"),
    "rocblas": ("rocblas", "rocBLAS"), "rocsolver": ("rocsolver", "rocSOLVER"),
    "nccl": ("nccl", "NCCL"), "rccl": ("rccl", "RCCL")}


def libraries(exe, cache):
    records = {k: dict(provider=UNKNOWN, version=UNKNOWN, evidence=UNKNOWN) for k in LIBRARIES}
    linked = dynamic_paths(exe)
    require(linked, "Cannot identify dynamic libraries")
    loaded = Path(cache.get("CUDA_cublas_LIBRARY", ""))
    late = loaded.is_file() and loaded.resolve() not in {p.resolve() for p in linked}
    paths = linked + [loaded] * late
    for path in paths:
        for prefix, (name, provider) in PROVIDERS.items():
            if not path.name.lower().startswith("lib" + prefix):
                continue
            release = version(query("rpm", "-qf", "--qf", "%{VERSION}", path.resolve()))
            if name == "mpi":
                launcher = path.resolve().parent.parent / "bin/mpiexec"
                line = query(str(launcher), "--version")
                match = re.search(r"\(Open (?:MPI|OpenRTE)\)\s+(\d+\.\d+\.\d+)", line)
                if match:
                    provider, release = "Open MPI", version(match[1])
            records[name] = dict(provider=provider, version=release,
                                 evidence="linked" if path in linked else "configured")
            break
    for name in ("blas", "lapack"):
        if records[name]["evidence"] != UNKNOWN:
            continue
        configured = cache.get(name.upper() + "_LIBRARIES", "").lower()
        for pattern, family in (("mkl", "mkl"), ("openblas", "blas"), ("blis", "blis")):
            if pattern in configured and records[family]["evidence"] == "linked":
                records[name] = dict(records[family], evidence="configured")
    if records["mkl"]["evidence"] == "linked":
        link = exe.parent / "CMakeFiles/vmc.out.dir/link.txt"
        if link.is_file() and "-lmkl" in link.read_text():
            for name in ("blas", "lapack"):
                if records[name]["evidence"] == UNKNOWN:
                    records[name] = dict(records["mkl"], evidence="configured")
    records["pfapack"] = dict(provider="PFAPACK", version=UNKNOWN, evidence="bundled")
    return records, digest(sorted(sha256_file(p) for p in paths))


def metadata(build, exe, cache, machine):
    tools, switches = compilers(build, cache)
    libs, dependencies = libraries(exe, cache)
    cmake = version(".".join(cache.get("CMAKE_CACHE_" + k + "_VERSION", "")
                             for k in ("MAJOR", "MINOR", "PATCH")))
    options = {name: cache.get(key, UNKNOWN) for name, key in (
        ("scalapack", "USE_SCALAPACK"), ("gemmt", "USE_GEMMT"),
        ("blocked", "PFAFFIAN_BLOCKED"), ("testing", "Testing"),
        ("refinement", "MVMC_GC_REFINEMENT"))}
    public = dict(machine, schema=1, compilers=tools, cmake=cmake, libraries=libs,
                  build=cache["CMAKE_BUILD_TYPE"], **options)
    return validate(public, ENVIRONMENT), dict(switches=switches, libraries=dependencies)


def placement(case, logs, policy, settings, rank_records):
    from metadata_schema import PLACEMENT
    from regression import check_mpi_size
    requested = case["ranks"]
    combined = "\n".join(logs)
    observed = UNKNOWN
    if requested > 1 or "MVMC_MPI_SIZE " in combined:
        check_mpi_size(combined, requested)
        observed = requested
    elif not rank_records:
        observed = 1  # One direct process, independently of MPI availability.
    local = 1
    if rank_records:
        require(sorted(r["rank"] for r in rank_records) == list(range(requested)),
                "Missing or repeated launcher rank")
        require(all(r["size"] in (None, requested) and r["exit_code"] == 0
                    for r in rank_records), "Rank count or exit mismatch")
        sizes = {r["local_size"] for r in rank_records}
        local = sizes.pop() if len(sizes) == 1 else None
    nodes = requested // local if local and requested % local == 0 else UNKNOWN
    masks = []
    teams = []
    for log in logs:
        group = {}
        for thread, size, mask in re.findall(r"^MVMC_TEAM\s+(\d+)\s+(\d+)\s+([0-9,-]+)\s*$",
                                             log, flags=re.MULTILINE):
            require(int(size) == case["threads"], "Observed OpenMP team size differs")
            cpus = set()
            for interval in mask.split(","):
                edges = list(map(int, interval.split("-")))
                cpus.update(range(edges[0], edges[-1] + 1))
            group[int(thread)] = sorted(cpus)
        if group:
            require(sorted(group) == list(range(case["threads"])), "Incomplete team record")
            masks.extend(group[i] for i in range(len(group)))
            teams.append(len(group))
    threads = teams[0] if len(teams) == requested else UNKNOWN
    cores = UNKNOWN
    if masks and nodes == 1 and threads != UNKNOWN:
        physical = {cpu: (socket, core) for cpu, core, socket, _ in topology()}
        bindings = [{physical.get(c) for c in mask} for mask in masks]
        if all(len(b) == 1 and None not in b for b in bindings):
            cores = len(set.union(*bindings))
            require(cores == requested * threads, "Threads share physical cores")
    result = dict(ranks=requested, ranks_observed=observed, nodes=nodes,
                  ranks_per_node=local or UNKNOWN, threads=case["threads"],
                  threads_observed=threads, cores_used=cores,
                  blas_threads=policy["blas_threads"], blas_threads_observed=UNKNOWN,
                  transport="single-node" if nodes == 1 else UNKNOWN,
                  binding="close", places="cores", thread_masks=masks, gpu_count=0,
                  gpu_assignment=[], precision=("complex-binary64" if settings["complex_arithmetic"]
                                               else "binary64"))
    return validate(result, PLACEMENT)

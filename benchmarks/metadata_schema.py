"""Closed schemas for portable benchmark records. No values are coerced."""
import json
import math
import re

from provenance import PUBLIC_SUITES

UNKNOWN = "unknown"


def one_of(*items):
    return lambda x: type(x) is str and x in items


def matches(pattern):
    return lambda x: type(x) is str and re.fullmatch(pattern, x, re.ASCII) is not None


def known_or_unknown(test):
    return lambda x: x == UNKNOWN or test(x)


def count(x):
    return type(x) is int and 0 <= x < 2**53


def positive(x):
    return count(x) and x > 0


def finite(x):
    return type(x) in (int, float) and math.isfinite(x)


def validate(value, spec):
    """Reject extra keys and mismatched JSON types without echoing their values."""
    if isinstance(spec, dict):
        if type(value) is not dict or value.keys() != spec.keys():
            raise ValueError("Unexpected or missing record fields")
        for key, item in spec.items():
            validate(value[key], item)
    elif isinstance(spec, list):
        if type(value) is not list:
            raise ValueError("Expected an array")
        for item in value:
            validate(item, spec[0])
    elif not spec(value):
        raise ValueError("Unsupported value in benchmark record")
    return value


def load_unique(path):
    def unique(pairs):
        data = dict(pairs)
        if len(data) != len(pairs):
            raise ValueError("Duplicate field")
        return data
    return json.loads(path.read_text(), object_pairs_hook=unique)


VERSION = known_or_unknown(matches(r"[0-9]{1,4}(?:\.[0-9]{1,4}){0,2}"))
CPU = known_or_unknown(matches(
    r"AMD EPYC [0-9A-Z]{4,5}(?: [0-9]{1,3}-Core Processor)?|"
    r"Intel\(R\) Xeon\(R\) (?:CPU |Platinum |Gold |Silver |Bronze )?[E0-9][0-9A-Z-]{3,9}"
    r"(?: v[0-9])?(?: CPU)?(?: @ [0-9]\.[0-9]{2}GHz)?|"
    r"Apple M[1-9](?: (?:Pro|Max|Ultra))?|(?:Fujitsu )?A64FX"))
GPU = known_or_unknown(matches(
    r"NVIDIA (?:Tesla )?(?:[ABHVLT][0-9]{1,3}[A-Z]?)(?:[- ](?:SXM[0-9]?|PCIE|PCIe|NVL|[0-9]{1,3}GB)){0,3}|"
    r"AMD Instinct MI[0-9]{2,3}[A-Z]?"))
FLAG = matches(
    r"-O(?:[0-3sg]|fast)|-DNDEBUG|-f(?:no-)?(?:openmp|iopenmp|PIC|fast-math|"
    r"unsafe-math-optimizations|finite-math-only|math-errno|associative-math|"
    r"trapping-math|signed-zeros|strict-aliasing|unroll-loops|tree-vectorize|"
    r"vectorize|protect-parens|reciprocal-math|omit-frame-pointer|lto|"
    r"default-real-8|default-integer-8)|-qopenmp|-xHost|-no-ftz|-ftz|"
    r"-fp-model=(?:precise|strict|fast|consistent)|-ffp-contract=(?:on|off|fast)|"
    r"-m(?:arch|cpu|tune)=(?:native|generic|x86-64(?:-v[234])?|znver[1-6]|"
    r"skylake(?:-avx512)?|haswell|neoverse-[nv][1-3]|a64fx)|"
    r"-m(?:no-)?(?:avx2?|avx512f|fma)|-std=(?:gnu|c)(?:\+\+)?(?:90|99|11|14|17|20|23)")
COMPILER = dict(kind=one_of("GNU", "Clang", "AppleClang", "Intel", "IntelLLVM",
                            "NVHPC", "Fujitsu", "Cray", UNKNOWN),
                version=VERSION, flags=[FLAG])
LIBRARIES = ("mpi", "openmp", "blas", "lapack", "scalapack", "fftw", "mkl", "elpa",
             "pfapack", "blis", "cuda", "rocm", "cublas", "cusolver", "cufft",
             "rocblas", "rocsolver", "nccl", "rccl", "mpfr", "gmp")
LIBRARY = dict(provider=one_of("Open MPI", "MPICH", "Intel MPI", "Cray MPICH", "MPI",
                               "GNU OpenMP", "Intel OpenMP", "LLVM OpenMP", "OpenBLAS",
                               "BLAS", "LAPACK", "ScaLAPACK", "FFTW", "MKL", "ELPA",
                               "PFAPACK", "BLIS", "CUDA", "ROCm", "cuBLAS", "cuSOLVER",
                               "cuFFT", "rocBLAS", "rocSOLVER", "NCCL", "RCCL",
                               "MPFR", "GMP", UNKNOWN),
               version=VERSION, evidence=one_of("linked", "bundled", "configured", UNKNOWN))
SWITCH = one_of("ON", "OFF", UNKNOWN)
OPTIONAL_COUNT = known_or_unknown(count)
OPTIONAL_POSITIVE = known_or_unknown(positive)
ENVIRONMENT = dict(
    schema=lambda x: type(x) is int and x == 1,
    cpu=CPU, sockets=OPTIONAL_POSITIVE, physical_cores=OPTIONAL_POSITIVE,
    logical_cpus=OPTIONAL_POSITIVE, numa_nodes=OPTIONAL_POSITIVE,
    numa_cores=[positive], memory_mib=OPTIONAL_POSITIVE, available_cpus=[count],
    gpus=[dict(product=GPU, vram_mib=OPTIONAL_POSITIVE, driver=VERSION)],
    visible_gpus=OPTIONAL_COUNT,
    os=one_of("Linux", "Darwin", UNKNOWN), os_version=VERSION,
    architecture=one_of("x86_64", "aarch64", "arm64", "ppc64le", UNKNOWN),
    python=VERSION, numpy=VERSION, cmake=VERSION,
    compilers={lang: COMPILER for lang in ("C", "CXX", "Fortran")},
    libraries={name: LIBRARY for name in LIBRARIES},
    build=one_of("Release"), scalapack=SWITCH,
    gemmt=SWITCH, blocked=SWITCH,
    testing=SWITCH, refinement=one_of("ON", "OFF", "AUTO", UNKNOWN))
PLACEMENT = dict(
    ranks=positive, ranks_observed=OPTIONAL_POSITIVE, threads=positive,
    threads_observed=OPTIONAL_POSITIVE, blas_threads=positive,
    blas_threads_observed=OPTIONAL_POSITIVE, nodes=OPTIONAL_POSITIVE,
    ranks_per_node=OPTIONAL_POSITIVE, cores_used=OPTIONAL_POSITIVE,
    transport=one_of("single-node", "InfiniBand", "Ethernet", "Slingshot", UNKNOWN),
    binding=one_of("close", "spread", "false", UNKNOWN),
    places=one_of("cores", "threads", "sockets", UNKNOWN),
    thread_masks=[[count]], gpu_count=OPTIONAL_COUNT, gpu_assignment=[count],
    precision=one_of("binary64", "complex-binary64", "mixed", UNKNOWN))


def optional(spec):
    def valid(value):
        if value is None:
            return True
        validate(value, spec)
        return True
    return valid


def seconds(value):
    return finite(value) and value > 0


def nonnegative(value):
    return finite(value) and value >= 0


ID = matches(r"[0-9a-f]{64}")
ENVIRONMENT_ID = matches(r"env-[0-9a-f]{24}")
DECISION = one_of("within_budget", "regression", "inconclusive", "invalid")
OBSERVABLE = one_of("energy", "green", "density", "spin", "double_occupancy", "final_energy")
STATISTICS = dict(observable=OBSERVABLE, mean=finite, replicas=positive, se=optional(seconds),
                  target=optional(seconds), tau_int_bins=optional(seconds),
                  effective_bins=optional(seconds), ordered_chains=count,
                  measured_seconds=optional(seconds), projected_seconds=optional(seconds),
                  status=one_of("reached", "inconclusive", "descriptive"))
COST = dict(wall_seconds=[seconds], peak_rss_bytes=[positive], proposals=[count],
            rss_scope=one_of("local_process", "largest_rank"), statistics=[STATISTICS],
            timers=[dict(number=count, seconds=nonnegative)],
            speedup=optional(seconds), efficiency=optional(seconds))
INPUT = dict(sites=positive, electrons=count, parameters=count, projections=positive,
             spin_points=count, translations=lambda x: type(x) is int and abs(x) < 2**31,
             warmup=count, interval=positive, samples=positive, bins=positive, steps=count,
             sr=one_of("direct", "cg", "off"), seeds=[positive], input_ids=[ID],
             trial_state=ID, placement=PLACEMENT)
DIFFERENCE = dict(quantity=one_of("moments", "energies", "parameters", "green", "density",
                                  "spin", "dimer", "lanczos", "cisajs", "cisajscktalt"), maximum=nonnegative)
EXACT = dict(ground=finite, trial=finite, variational_gap=finite,
             identity_residual=nonnegative, measured_minus_trial=finite)


def record_schema(cases, revisions, dependencies, schema=1):
    from provenance import SOLVER_OPTIONS

    variant = {"candidate_options": [one_of(*SOLVER_OPTIONS)]} if schema == 2 else {}
    """The caller supplies independently verified public revision and case sets."""
    build = dict(revision=one_of(*revisions), version=VERSION, solver=ID, generator=ID,
                 dependencies={key: one_of(*values) for key, values in dependencies.items()})
    row = dict(name=one_of(*cases), stage=one_of("generation", "optimization", "measurement"),
               status=DECISION, input=optional(INPUT), standard_input=optional(ID),
               time_check=DECISION, memory_check=DECISION, differences=[DIFFERENCE],
               base=optional(COST), candidate=optional(COST), reference_energy=optional(EXACT),
               holds=[one_of("convergence", "precision", "placement", "incomplete", "noise",
                             "numerics", "accuracy", "repeatability")])
    return dict(schema=lambda x: type(x) is int and x in (1, 2) and x == schema,
                date=matches(r"20[0-9]{2}-[01][0-9]-[0-3][0-9]"),
                finished_utc=matches(r"20[0-9]{2}-[01][0-9]-[0-3][0-9]T[0-2][0-9]:[0-5][0-9]:[0-5][0-9]Z"),
                version=VERSION, suite=one_of(*PUBLIC_SUITES),
                reference=one_of("upstream", "stable", "before"),
                recipe=ID, engine=ID, environment=ENVIRONMENT_ID, base=build, candidate=build,
                method=one_of("paired-alternating-wait4", "paired-concurrent-seeds-wait4"), warmups=positive, repetitions=positive,
                wall_budget=seconds, memory_budget=seconds, atol=nonnegative, rtol=nonnegative,
                rows=[row], **variant)

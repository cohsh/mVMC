"""Count how often the ensemble diagnostics flag synthetic walkers of known behavior."""
import argparse
from collections import Counter
import json
import math
from multiprocessing import Pool
from pathlib import Path

import numpy as np

from diagnose import SIGNIFICANCE
from ensemble import diagnose_ensemble

# A report with many tests asks more of each of them than three sigma.
LEVELS = (SIGNIFICANCE, 1e-4, 1e-5, 1e-6)


def walkers(rng, chains, visits, inefficiency, shape):
    """Draw stationary autoregressive traces with a known statistical inefficiency.

    The square of a Gaussian trace has a chi-square marginal, like a squared
    order parameter that fluctuates around zero. Also return the exact
    standard deviation of one chain mean.
    """
    rho = (inefficiency - 1) / (inefficiency + 1)
    # Squaring a Gaussian trace squares its autocorrelation.
    phi = math.sqrt(rho) if shape == "square" else rho
    x = np.empty((chains, visits))
    x[:, 0] = rng.standard_normal(chains)
    noise = rng.standard_normal((chains, visits)) * math.sqrt(1 - phi * phi)
    for t in range(1, visits):
        x[:, t] = phi * x[:, t-1] + noise[:, t]
    variance = 2 if shape == "square" else 1
    finite = 2 * rho * (1 - rho**visits) / (visits * (1 - rho)**2)
    return (x * x if shape == "square" else x), math.sqrt(variance * (inefficiency - finite) / visits)


def disturb(values, scale, defect, size):
    """Add one known departure, sized in standard deviations of a chain mean."""
    chains, visits = values.shape
    half = visits // 2
    if defect == "offset":
        # One walker stays displaced.
        values[0] += size * scale
    elif defect == "jump":
        # One walker moves at the midpoint. Its mean changes by the size.
        values[0, -half:] += 2 * size * scale
    else:
        # Every walker starts displaced. The ensemble mean changes by the
        # size in its own standard errors.
        values[:, :half] += 2 * size * scale / math.sqrt(chains)


def trial(job):
    args, index = job
    rng = np.random.default_rng([args.seed, index])
    data, scales = {}, {}
    for inefficiency, shape in args.observable:
        name = f"{shape}-{inefficiency:g}"
        data[name], scales[name] = walkers(rng, args.chains, args.visits, inefficiency, shape)
        if args.defect:
            disturb(data[name], scales[name], *args.defect)
    report = diagnose_ensemble(data, range(1, args.chains + 1), args.series_tool)
    return dict(status=report["status"], p=report["significance"]["p"], observables={
        name: dict(reasons=item["reasons"], tests=item["tests"], rhat=item["split_rhat"],
                   listed=len(item["diagnostic"]["drift_seeds"]),
                   se=item["between_chain_se"] * math.sqrt(args.chains) / scales[name])
        for name, item in report["observables"].items()})


def summarize(results):
    """Reduce the trials to counts of p-values below each level."""
    def below(values):
        known = [p for p in values if p is not None]
        return [sum(p < level for p in known) for level in LEVELS]

    observables = {}
    for name in results[0]["observables"]:
        rows = [r["observables"][name] for r in results]
        rhat = np.array([row["rhat"] for row in rows])
        observables[name] = dict(
            inconclusive=sum(bool(row["reasons"]) for row in rows),
            reasons=dict(Counter(reason for row in rows for reason in row["reasons"])),
            tests={key: below(row["tests"][key] for row in rows) for key in rows[0]["tests"]},
            listed_walkers=sum(row["listed"] for row in rows),
            split_rhat=dict(mean=float(rhat.mean()), sd=float(rhat.std()), maximum=float(rhat.max())),
            # Between-chain scatter relative to the exact value for clean traces.
            se_ratio=float(np.mean([row["se"] for row in rows])))
    return dict(trials=len(results), levels=list(LEVELS),
                inconclusive=sum(r["status"] != "estimated" for r in results),
                family=below(r["p"] for r in results),
                # Trials in which some walker exceeds three of its own errors.
                listed=sum(any(row["listed"] for row in r["observables"].values()) for r in results),
                observables=observables)


def parser():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--series-tool", type=Path, required=True)
    p.add_argument("--chains", type=int, required=True)
    p.add_argument("--visits", type=int, required=True)
    p.add_argument("--observable", nargs=2, action="append", required=True,
                   metavar=("INEFFICIENCY", "SHAPE"),
                   help="statistical inefficiency above one, then gaussian or square")
    p.add_argument("--defect", nargs=2, metavar=("KIND", "SIZE"),
                   help="offset, jump or drift, sized as described in disturb")
    p.add_argument("--trials", type=int, required=True)
    p.add_argument("--seed", type=int, default=1)
    p.add_argument("--jobs", type=int, default=1)
    return p


def main(argv=None):
    args = parser().parse_args(argv)
    args.observable = [(float(g), shape) for g, shape in args.observable]
    if (min(args.chains, args.trials, args.jobs) < 1 or args.visits < 2
            or any(not g > 1 or shape not in ("gaussian", "square") for g, shape in args.observable)
            or len(set(args.observable)) != len(args.observable)):
        raise ValueError("Invalid ensemble, observable or trial settings")
    if args.defect:
        args.defect = (args.defect[0], float(args.defect[1]))
        if args.defect[0] not in ("offset", "jump", "drift"):
            raise ValueError("Unknown defect")
    jobs = ((args, index) for index in range(args.trials))
    with Pool(args.jobs) as pool:
        results = list(pool.imap_unordered(trial, jobs, chunksize=4))
    settings = dict(chains=args.chains, visits=args.visits, observables=args.observable,
                    defect=args.defect, seed=args.seed)
    return dict(settings=settings, **summarize(results))


if __name__ == "__main__":
    print(json.dumps(main(), indent=2, allow_nan=False))

"""Use the solver's data readers and statistical diagnostics outside timed regions."""
import subprocess

import numpy as np

from provenance import require
from diagnose import acceptance, ordered, read_sr_history
from mvmc_data import (ENERGY_COLUMNS, read_corr, read_energy_bin,
                       read_green, read_table, select_green)
from regression import read_timers


def agree(left, right, policy):
    """Compare corresponding elements, including every intermediate SR energy."""
    require(left.keys() == right.keys(), "Different observable inventories")
    errors = {}
    for key, reference in left.items():
        candidate = right[key]
        require(reference.shape == candidate.shape and reference.size, f"Shape mismatch in {key}")
        delta = np.abs(candidate - reference)
        bound = policy["absolute_tolerance"] + policy["relative_tolerance"] * np.abs(reference)
        require(np.all(np.isfinite(delta)), f"Nonfinite difference in {key}")
        errors[key] = dict(max_abs=float(delta.max()), tolerance_fraction=float((delta / bound).max()))
    return errors


# The derived relative variance is undefined at zero energy.
MOMENTS = [i for i, field in enumerate(ENERGY_COLUMNS) if field != "relative_variance"]


def channel(table, labels):
    selected = select_green(table, labels)
    require(len(selected) == 1, f"Need one occurrence of {labels}")
    return float(selected[0, -2])


def measure_series(case, directory, tools, env, arrays, stored):
    out = directory / "output"
    first = case["fields"]["NDataIdxStart"]
    bins = case["fields"]["NDataQtySmp"]
    series = {"energy": []}
    for name in ("green", "density"):
        if name in case:
            series[name] = []
    for number in range(first, first + bins):
        suffix = f"_{number:03d}.dat"
        row = read_energy_bin(out / ("zvo_out" + suffix))
        series["energy"].append(float(row[0, 0]))
        arrays["moments" + suffix] = row[:, MOMENTS]
        if case["fields"]["NLanczosMode"]:
            arrays["lanczos" + suffix] = read_table(out / ("zvo_ls_out" + suffix))
        for name, stem in (("green", "zvo_cisajs"), ("density", "zvo_cisajscktalt")):
            if name not in case:
                continue
            table = read_green(out / (stem + suffix))
            series[name].append(channel(table, case[name]))
            arrays[name + suffix] = table
    if case.get("kpath"):
        if not stored:
            with (directory / "fourier.log").open("w") as log:
                subprocess.run([str(tools / "greenr2k"), "namelist.def", "geometry.dat"],
                               cwd=directory, stdout=log, stderr=subprocess.STDOUT, check=True, env=env)
        spin = read_corr(out / "zvo_corr.dat", "S.S", (1, 1))
        require(len(spin) == int(case["kpath"].split()[1]) + 1, "Incomplete spin structure factor")
        arrays["spin"] = spin[:, :3]
        series["spin"] = [float(spin[-1, 1])]
    return series


def observe(case, directory, tools, env, diagnostic, seed, *, stored=False):
    out = directory / "output"
    arrays = {}
    counters = out / "zvo_time_001.dat"
    timers = read_timers(out / "zvo_CalcTimer.dat", required=(0,))
    require({2, 3, 4, 41} <= timers.keys(), "Incomplete timing breakdown")
    result = dict(timers=timers)
    fields = case["fields"]
    if case["stage"] == "optimization":
        energy = out / "zvo_out_001.dat"
        history = out / "zvo_SRinfo.dat"
        sr, records = read_sr_history(history, energy=energy, time_log=counters,
                                      expected_steps=fields["NSROptItrStep"], cg=bool(fields["NSRCG"]))
        result["acceptance"] = sr.pop("acceptance")
        result["sr"] = sr
        require(not sr["reasons"], "Incomplete SR history or missing proposals")
        require(not sr["cg_negative_info_steps"], "Negative CG info indicates failure or fallback")
        arrays["energies"] = records[:, MOMENTS]
        arrays["parameters"] = read_table(out / "zqp_opt.dat")
        result["means"] = {"final_energy": sr["last_energy"]}
    else:
        result["acceptance"] = acceptance(counters)
        require(result["acceptance"]["steps"] == fields["NDataQtySmp"], "Incomplete sampling")
        if "dimer" in case:
            from runtest_projected_dimer import dimer, verified_measurement
            local, trial, ground = dimer.reference()
            sample, arrays["dimer"] = verified_measurement(directory, local, seed)
            result["exact"] = dict(ground=ground, trial=trial, variational_gap=trial-ground,
                                   identity_residual=sample["identity_residual"])
            series = {key: [sample[key]] for key in ("energy", "double_occupancy")}
        else:
            series = measure_series(case, directory, tools, env, arrays, stored)
        result["means"] = {name: float(np.mean(values)) for name, values in series.items()}
        if diagnostic and case.get("replicas"):
            result["ordered"] = {name: ordered(values, tools / "mvmc_series", lag_unit="bin")
                                 for name, values in series.items() if len(values) > 1}
            result["series"] = series
    require(not result["acceptance"]["reasons"], "No observed accepted proposals")
    return result, arrays

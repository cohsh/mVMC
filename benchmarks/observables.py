"""Use the solver's data readers and statistical diagnostics outside timed regions."""
import subprocess

import numpy as np

from provenance import digest, protocol, require
from diagnose import acceptance_rows, ordered, read_sr_history
from mvmc_data import (ENERGY_COLUMNS, read_corr, read_energy_bin,
                       read_green, read_srinfo, read_table, select_green)
from regression import modpara_values, read_time, read_timers


def agree(left, right, policy, *, locate=False, inspect=None):
    """Compare corresponding elements, including every intermediate SR energy."""
    require(left.keys() == right.keys(), "Different observable inventories")
    errors = {}
    for key, reference in left.items():
        candidate = right[key]
        require(reference.shape == candidate.shape and reference.size, f"Shape mismatch in {key}")
        delta = np.abs(candidate - reference)
        bound = policy["absolute_tolerance"] + policy["relative_tolerance"] * np.abs(reference)
        require(np.all(np.isfinite(delta)), f"Nonfinite difference in {key}")
        fraction = delta / bound
        errors[key] = dict(max_abs=float(delta.max()), tolerance_fraction=float(fraction.max()))
        if inspect is not None:
            inspect(key, delta, fraction)
        if locate:
            rows = np.flatnonzero(np.any(fraction.reshape(len(delta), -1) > 1, axis=1))
            errors[key]["first_row"] = int(rows[0]) + 1 if len(rows) else None
    return errors


# The derived relative variance is undefined at zero energy.
MOMENTS = [i for i, field in enumerate(ENERGY_COLUMNS) if field != "relative_variance"]


def read_optimization(out, fields):
    result, arrays = {}, {}
    counters = out / "zvo_time_001.dat"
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
    return result, arrays


def trajectory(base, candidate, version):
    """Compare a direct SR or CG pair. The checkpoint can average several final steps."""
    from workloads import input_files
    require(input_files(base) == input_files(candidate), "Different Expert inputs")
    fields = modpara_values(base / "modpara.def")
    cg = int(fields["NSRCG"])
    require(int(fields["NVMCCalMode"]) == 0 and cg in (0, 1, 2), "Expected SR inputs")
    steps = int(fields["NSROptItrStep"])
    policy = protocol(version)

    def read(work):
        out = work / "output"
        data, arrays = read_optimization(out, dict(NSROptItrStep=steps, NSRCG=cg))
        info, _ = read_srinfo(out / "zvo_SRinfo.dat", cg=bool(cg))
        width = 3 * (int(info[0, 0]) + 2)
        states = read_table(out / "zvo_var_001.dat", width)
        require(len(states) == steps and arrays["parameters"].size == width,
                "Incomplete SR parameter history")
        require(data["sr"]["active_min"] > 0, "Empty SR system")
        arrays.update(pre_update=states[:, 6:], sr_info=info)
        if cg:
            arrays["iterations"] = info[:, 8]
        return arrays, read_time(out / "zvo_time_001.dat")

    left, before = read(base)
    right, after = read(candidate)
    require(len(before) == len(after) == steps, "Incomplete sampling counters")
    state_differences = {}

    def inspect(key, delta, fraction):
        # zvo_var contains the state before each update. The single checkpoint
        # record starts with two moment triplets followed by the saved state.
        if key not in ("pre_update", "parameters"):
            return
        rows = steps if key == "pre_update" else 1
        a, b, error, ratio = (v.reshape(rows, -1) for v in (left[key], right[key], delta, fraction))

        def section(first, last, offset):
            columns = np.s_[:, first:last]
            x, y, diff, relative = (v[columns] for v in (a, b, error, ratio))

            def position(mask):
                # One-based file positions, including the two leading triplets.
                row, col = divmod(int(mask.argmax()), mask.shape[1])
                if not mask[row, col]:
                    return None
                item = dict(row=row + 1, column=offset + col + 1,
                            component=("real", "imaginary", "uncertainty")[col % 3],
                            abs_delta=float(diff[row, col]),
                            tolerance_fraction=float(relative[row, col]))
                if offset:
                    item["parameter"] = col // 3 + 1
                else:
                    item["moment"] = ("energy", "second_moment")[col // 3]
                return item

            return dict(max_abs=float(diff.max()), tolerance_fraction=float(relative.max()),
                        first_bit_difference=position(x.view(np.uint64) != y.view(np.uint64)),
                        first_numeric_difference=position(x != y),
                        first_exceedance=position(relative > 1))

        if key == "pre_update":
            state_differences[key] = section(0, None, 6)
            if steps > 1:
                # Row two is the normalized state after the only update
                # guaranteed to start from the common initial parameters.
                state_differences[key]["after_first_step"] = dict(
                    max_abs=float(error[1].max()), tolerance_fraction=float(ratio[1].max()))
        else:
            state_differences["checkpoint_moments"] = section(0, 6, 0)
            state_differences["checkpoint_parameters"] = section(6, None, 6)

    errors = agree(left, right, policy, locate=True, inspect=inspect)
    if cg:
        # Iteration counts are discrete, including for very large iteration limits.
        different = np.flatnonzero(left["iterations"] != right["iterations"])
        if different.size:
            errors["iterations"]["first_row"] = int(different[0]) + 1
    counter = next((a["step"] for a, b in zip(before, after) if a != b), None)
    match = counter is None and all(e["first_row"] is None for e in errors.values())
    result = dict(steps=steps, version=policy["version"], errors=errors, state_differences=state_differences,
                  first_counter_difference=counter, matches=match, convergence="undetermined")
    result["same_initial_records"] = (before[0] == after[0] and all(
        np.array_equal(left[k][0], right[k][0]) for k in ("pre_update", "energies")))
    if cg:
        result["iterations"] = {"base": left["iterations"].astype(int).tolist(),
                                "candidate": right["iterations"].astype(int).tolist()}
    return result


def channel(table, labels):
    selected = select_green(table, labels)
    require(len(selected) == 1, f"Need one occurrence of {labels}")
    return float(selected[0, -2])


def measure_series(case, directory, tools, env, arrays, stored):
    from workloads import green_requests
    out = directory / "output"
    first = case["fields"]["NDataIdxStart"]
    bins = case["fields"]["NDataQtySmp"]
    series = {"energy": []}
    requested = green_requests(case) if case.get("all_one_body") else None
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
            if requested is not None:
                require(np.array_equal(table[:, :-2], requested[name]),
                        f"Missing or reordered {name} operators")
            series[name].append(channel(table, case[name]))
            arrays[name + suffix] = table
    if case.get("all_spin"):
        from spin_correlations import spin_series
        series["spin"] = spin_series(case, directory, arrays)
    elif case.get("kpath"):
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
        optimization, arrays = read_optimization(out, fields)
        result.update(optimization)
    else:
        rows = read_time(counters)
        result["acceptance"] = acceptance_rows(rows)
        if case.get("all_spin") or case.get("check_counters"):
            result["counters_id"] = digest(rows)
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

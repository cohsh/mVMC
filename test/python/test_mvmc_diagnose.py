"""Exercise the diagnostics CLI with ordered observations and malformed records."""
import json
import math
from pathlib import Path
import subprocess
import sys
import tempfile


def check_controls(check, root, params, estimator):
    """Adjust six walkers on a plaquette with slopes fitted on the other five."""
    import numpy as np

    rng = np.random.default_rng(3)
    chains, visits, sites = 7, 8, 4
    work = root / "controls"
    work.mkdir()
    (work / "modpara.def").write_text(params.replace("NVMCSample 8", f"NVMCSample {chains*visits}"))
    # Eighths add exactly, so every sum below holds in each digit.
    energy = rng.integers(-16, 17, (chains, visits)) / 8
    doubles = rng.integers(0, 3, (chains, visits))
    staggered = 2 * rng.integers(doubles - 2, 3 - doubles)
    names = ("kinetic", "charge", "spin", "current")
    controls = rng.integers(-8, 9, (len(names), chains, visits)) / 8
    accepted = [5 + i for i in range(chains)]

    def numbers(values):
        return ",".join(map(repr, np.atleast_1d(values).tolist()))

    def fields(values):
        return " ".join(f"{name}={numbers(row)}" for name, row in zip(names, values))

    sums = controls.sum(axis=2)
    lines = [f"MVMC_CHAINS backend=cpu chains={chains} samples={chains*visits} warmup=1 "
             f"proposals={(chains*visits + chains)*sites} accepted={sum(accepted)} refreshes={chains} "
             "green=0 sr_rows=0 h2d=0 d2h=0"]
    lines += [f"MVMC_WALKER chain={i} seed={31+i} accepted={accepted[i]} doubles={doubles[i].sum()} "
              f"staggered2={(staggered[i]**2).sum()} energy={numbers(energy[i].sum())} {fields(sums[:, i])}"
              for i in range(chains)]
    lines.append(f"MVMC_CONTROL_MEAN samples={chains*visits} {fields(sums.sum(axis=1) / (chains*visits))}")
    for i in range(chains):
        label = f"chain={i} seed={31+i}"
        lines += [f"MVMC_SERIES {label} accepted={accepted[i]} energy={numbers(energy[i])}",
                  f"MVMC_SQUARE {label} side=2 electrons=4 doubles={numbers(doubles[i])} "
                  f"staggered={numbers(staggered[i])}",
                  f"MVMC_CONTROL {label} {fields(controls[:, i])}"]
    log = work / "run.log"
    text = "\n".join(lines) + "\n"
    log.write_text(text)

    raw = dict(energy_per_site=energy / sites, double_occupancy=doubles / sites,
               staggered_z2=staggered**2 / (4 * sites * sites))
    options = ("ensemble", work, "--chains", chains, "--square", 2, "--series-tool", estimator)
    for discard in (0, 2):
        result = check(*options, "--controls", "--discard", discard)
        assert result["seeds"] == list(range(31, 31 + chains)) == result["fit"]["seeds"]
        assert result["fit"]["residual_dof"] == 1 and result["visits_per_chain"] == visits - discard
        kept = controls[:, :, discard:].mean(axis=2).T
        for name, column in zip(names, kept.T):
            assert math.isclose(result["control_means"][name], column.mean(), abs_tol=1e-15)
        for key, trace in raw.items():
            values = trace[:, discard:].mean(axis=1)
            assert math.isclose(result["observables"][key]["mean"], values.mean(), abs_tol=1e-15)
            expected = []
            for i in range(chains):
                # An intercept and four slopes from the six other walkers.
                others = np.arange(chains) != i
                design = np.column_stack([np.ones(chains - 1), kept[others]])
                slopes = np.linalg.lstsq(design, values[others], rcond=None)[0][1:]
                expected.append(values[i] - slopes @ kept[i])
                fitted = [result["fit"]["coefficients"][key][name][i] for name in names]
                np.testing.assert_allclose(fitted, slopes, rtol=1e-9, atol=1e-12)
            adjusted = result["adjusted"]["observables"][key]
            assert math.isclose(adjusted["mean"], np.mean(expected), rel_tol=1e-9, abs_tol=1e-12)
            assert not math.isclose(adjusted["mean"], values.mean(), abs_tol=1e-6)

    # The records of a controlled run are not optional.
    check(*options, fail=True)
    walker = lines[1]
    for old, new in ((walker, walker.replace("doubles=", "doubles=1")),
                     (walker, walker.replace("energy=", "energy=1")), (walker + "\n", ""),
                     ("\n".join(lines[1:1 + chains]) + "\n", ""), ("MVMC_CONTROL_MEAN", "MVMC_CONTROL_MEANS")):
        assert old in text and old != new
        log.write_text(text.replace(old, new, 1))
        check(*options, "--controls", fail=True)


def main(cli, estimator):
    from test_mvmc_ensemble import main as check_ensemble
    check_ensemble(estimator)

    def check(*args, fail=False):
        command = [sys.executable, cli, *map(str, args), "--json"]
        run = subprocess.run(command, stdout=subprocess.PIPE, universal_newlines=True)
        if run.returncode != (2 if fail else 0):
            raise AssertionError((command, run.returncode, run.stdout))
        result = json.loads(run.stdout)
        if fail != (result["status"] == "error"):
            raise AssertionError(result)
        return result

    with tempfile.TemporaryDirectory(dir=".") as tmp:
        root = Path(tmp)
        log = root / "time.dat"
        log.write_text("00000 acc_hop acc_ex acc_lsf n_hop n_ex n_lsf acc_psf n_psf : date\n"
                       "00001 0.5 0 0 20 0 0 1 4: date\n"
                       "00002 1 0 0 80 0 0 0 4: date\n")
        moves = check("acceptance", log)["moves"]
        assert moves["hop"]["rate"] == 0.9 and moves["psf"]["rate"] == 0.5
        assert moves["ex"]["trials"] == 0 and moves["ex"]["rate"] is None
        sr = root / "SRinfo.dat"
        header = "#Npara Msize optCut diagCut sDiagMax sDiagMin absRmax imax"
        row = "4 4 4 0 1 0 -0.5 4"
        sr.write_text(header + "\n" + row + "\n")
        direct = check("sr", sr)
        assert direct["largest_update"] == 0.5 and direct["cg_negative_info_steps"] is None
        eigen = header.replace("sDiag", "sEigen")
        sr.write_text(eigen + "\n" + row + "\n")
        assert check("sr", sr, "--expected-steps", 2)["reasons"]
        sr.write_text(eigen + " info\n" + row + " 0\n")
        check("sr", sr, fail=True)
        sr.write_text(header + " info\n" + row + " 3\n")
        assert check("sr", sr)["cg_negative_info_steps"] == 0
        sr.write_text(header + " info\n" + row + " -3\n4 0 4 4 1 0 0 -1 0\n")
        first, second = root / "bin1.dat", root / "bin2.dat"
        first.write_text("-3 0 10 0.111 0 0\n")
        second.write_text("-1 0 2 1 0 0\n")
        history = root / "history.dat"
        history.write_text(first.read_text() + second.read_text())
        result = check("sr", sr, "--time-log", log, "--energy", history)
        assert result["status"] == "attention" and result["energy_shift"] == 2
        assert result["issues"]["No active parameters"]["first_step"] == 2
        assert result["cg_negative_info_steps"] == 1
        assert "tau_int" not in result and "se" not in result
        check("bins", history, fail=True)
        pair = check("bins", first, second)
        assert pair["se"] is None and pair["lag_unit"] == "bin"
        retained = check("bins", first, second, "--discard", 1)
        assert retained["n"] == 1 and retained["mean"] == -1
        result = check("replicas", first, second, "--seeds", 1, 2, "--target-se", 0.1)
        assert result["mean"] == -2 and math.isclose(result["se"], 1)
        assert result["precision"] == "more sampling needed"
        check("replicas", first, second, "--seeds", 1, 1, fail=True)
        check("replicas", first, first, "--seeds", 1, 2, fail=True)
        bins = [root / f"zvo_out_{i:03d}.dat" for i in (1, 2, 3)]
        for path in bins:
            path.write_text(first.read_text())
        check("bins", bins[0], bins[2], fail=True)
        check("bins", bins[1], bins[0], fail=True)
        log.write_text("00000 acc_hop acc_ex acc_lsf n_hop n_ex n_lsf : date\n"
                       "00001 0 0 0 6 0 0: date\n")
        assert check("acceptance", log)["status"] == "attention"
        log.write_text(log.read_text().replace("00001 0", "00001 nan"))
        check("acceptance", log, fail=True)
        sr.write_text(header + "\n" + row.replace("-0.5", "inf") + "\n")
        check("sr", sr, fail=True)

        series = root / "series.dat"

        def trace(values, *options, fail=False):
            series.write_text("".join(str(x) + "\n" for x in values))
            return check("trace", series, "--series-tool", estimator, *options, fail=fail)

        # Four positive followed by four negative observations. The lag-one
        # signed product sum is 33 and the next lag pair is nonpositive.
        pattern = ([1] * 4 + [-1] * 4) * 8
        result = trace([55] + pattern, "--discard", 1)
        assert result["mean"] == 0 and result["n"] == 64 and result["lag_unit"] == "sample"
        assert math.isclose(result["tau_int"], 65 / 64)
        assert math.isclose(result["effective_samples"], 2048 / 65)
        assert math.isclose(result["se"] ** 2, (65 / 32) / 63)
        other = root / "second.dat"
        other.write_text("".join(str(x + 8) + "\n" for x in pattern))
        trace(pattern)
        both = ("trace", series, other, "--series-tool", estimator, "--seeds")
        assert check(*both, 4, 8)["status"] == "attention"
        check(*both, 4, 4, fail=True)
        short = trace([1, -1] * 6, "--target-se", "1")
        assert short["status"] == "inconclusive" and short["precision"] == "undetermined"
        assert trace([1] * 32)["se"] is None
        assert trace([1, 2, 3])["effective_samples"] is None
        drift = trace(pattern + [x + 20 for x in pattern])
        assert drift["equilibration"] == "possible drift" and drift["se"] is None
        trace([0, 1, 2], "--discard", 3, fail=True)
        trace([1, "nan", 3], fail=True)
        trace(["1 2", "3 4"], fail=True)

        params = root / "modpara.def"
        params.write_text("NVMCCalMode 1\nNDataQtySmp 1\nNVMCSample 8\nNVMCWarmUp 1\n"
                          "RndSeed 31\nNVMCInterval 1\nNsite 4\n")
        (root / "run.log").write_text(
            "MVMC_CHAINS backend=cpu chains=2 samples=8 warmup=1 proposals=40 "
            "accepted=10 refreshes=2 green=0 sr_rows=0 h2d=0 d2h=0\n" + "".join(
                f"MVMC_SERIES chain={i} seed={31+i} accepted=5 energy=0,{values}\n"
                f"MVMC_SQUARE chain={i} seed={31+i} side=2 electrons=4 "
                "doubles=0,1,2,0 staggered=4,2,0,-4\n"
                for i, values in enumerate(("-4,-8,-12", "-8,-12,-16"))))
        ensemble = ("ensemble", root, "--chains", 2, "--series-tool", estimator, "--discard", 1)
        assert set(check(*ensemble)["observables"]) == {"energy_per_site"}
        result = check(*ensemble, "--square", 2)
        assert result["status"] == "inconclusive" and result["seeds"] == [31, 32]
        assert result["visits_per_chain"] == 3 and result["sites"] == 4
        assert "reversal" not in result
        assert "reversal" in check("ensemble", root, "--chains", 2, "--square", 2,
                                   "--series-tool", estimator)
        # Controls need the square observables and the solver's control records.
        check(*ensemble, "--controls", fail=True)
        check(*ensemble, "--square", 2, "--controls", fail=True)
        observables = result["observables"]
        assert observables["energy_per_site"]["mean"] == -2.5
        assert observables["double_occupancy"]["mean"] == .25
        assert math.isclose(observables["staggered_z2"]["mean"], 5 / 48)
        check(*ensemble, "--square", 4, fail=True)
        check_controls(check, root, params.read_text(), estimator)
        params.write_text(params.read_text().replace("NVMCCalMode 1", "NVMCCalMode 0")
                          + "NSROptItrStep 1\n")
        check(*ensemble, fail=True)


if __name__ == "__main__":
    main(*sys.argv[1:])

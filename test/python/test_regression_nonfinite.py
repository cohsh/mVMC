"""Exercise regression drivers with controlled solver output."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from unittest.mock import patch

from regression import modpara_values, read_timers, solver_command, update_modpara


def check_helpers(root):
    params = root / "modpara.def"
    params.write_text("seed 1\nrbm1 x\nmode 3\nsamples 20")
    update_modpara(params, {"seed": 9, "mode": None, "new": 1}, ("rbm",))
    assert modpara_values(params) == {"seed": "9", "samples": "20", "new": "1"}
    original = params.read_bytes()
    try:
        update_modpara(params, {"absent": 3}, require_existing=True)
    except AssertionError:
        assert params.read_bytes() == original
    else:
        raise AssertionError("Missing required field was inserted")
    timers = root / "timers.dat"
    timers.write_text("All [0] 1.0\nLocal [41] 1e-4\nOther [95] 0.0\n")
    assert read_timers(timers, required=(41,)) == {0: 1.0, 41: 0.0001, 95: 0.0}
    for data in ("", "nan", "inf", "-1", "0", "1\nAgain [41] 1"):
        timers.write_text("Local [41] " + data + "\n")
        try:
            read_timers(timers, required=(41,))
        except (ValueError, RuntimeError):
            continue
        raise AssertionError("Accepted invalid timer " + data)


def main():
    reference = ["vmc.out", "-e", "namelist.def"]
    with patch.dict(os.environ, MVMC_MPI_SINGLETON="0", MVMC_MPIEXEC="launch",
                    MVMC_MPIEXEC_NUMPROC_FLAG="-n"):
        assert solver_command(None, reference) == reference
        os.environ["MVMC_MPI_SINGLETON"] = "1"
        for ranks in (1, 2):
            assert solver_command(ranks, reference) == ["launch", "-n", str(ranks)] + reference
        assert solver_command(1, reference, launcher="override")[0] == "override"
    drivers = Path(__file__).resolve().parent
    with tempfile.TemporaryDirectory(dir=".") as tmp:
        root = Path(tmp).resolve()
        check_helpers(root)
        wd = root / "test/python"
        refs = wd / "data/probe/ref"
        refs.mkdir(parents=True)
        (refs.parent / "StdFace.def").touch()
        row = " ".join(["1"] * 12) + "\n"
        (refs / "ref_mean.dat").write_text(row)
        (refs / "ref_std.dat").write_text(" ".join(["0.01"] * 12) + "\n")
        (refs / "ref_mean_Els.dat").write_text("1 1 1\n")
        (refs / "ref_std_Els.dat").write_text("0.01 0.01 0.01\n")
        (root / "equal.dat").write_text(row)
        solver = root / "src/mVMC/vmc.out"
        solver.parent.mkdir(parents=True)
        solver.write_text(
            '#!/bin/sh\n'
            'mkdir -p output || exit 1\n'
            'cp "$PROBE_DATA" output/zqp_opt.dat || exit 1\n'
            'head -n 1 "$PROBE_DATA" | cut -d " " -f 1-3 > output/zvo_ls_out_001.dat\n'
            'case "$2" in\n'
            '  */StdFace_CG.def) cp "$PROBE_CONTROL" output/zqp_opt.dat ;;\n'
            'esac\n'
        )
        solver.chmod(0o755)
        env = dict(os.environ, MVMC_MPI_SINGLETON="0", PROBE_DATA=str(root / "probe.dat"),
                   PROBE_CONTROL=str(root / "equal.dat"))
        launcher = root / "launcher"
        launcher.write_text(
            '#!/bin/sh\n'
            'test "$1" = "-n" && test "$2" = 4 || exit 2\n'
            'echo "MVMC_MPI_SIZE ${PROBE_SIZE:-$2}"\n'
            'shift 2\nexec "$@"\n'
        )
        launcher.chmod(0o755)
        env.update(MVMC_MPIEXEC=str(launcher), MVMC_MPIEXEC_NUMPROC_FLAG="-n")

        def check(args, success, **extra):
            run = subprocess.run([sys.executable, str(drivers / args[0]), "probe"] + args[1:],
                                 cwd=str(wd), env=dict(env, **extra),
                                 stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            if (run.returncode == 0) != success:
                raise AssertionError((args, run.returncode, run.stdout))

        probe = root / "probe.dat"
        mpi = ["runtest.py", "--ranks", "4"]
        for value in ("1", "3", "nan", "inf"):
            probe.write_text(" ".join([value] * 12) + "\n")
            for args in (["runtest.py"], ["runtest_sr.py"], mpi,
                         ["runtest.py", "--mode", "expert"],
                         ["runtest.py", "--mode", "lanczos"]):
                check(args, value == "1")
        probe.write_text(row)
        check(mpi, False, PROBE_SIZE="1")
        for broken in ("1", "1 1", "1 1 nan", "1 1 1\n1 1 1"):
            probe.write_text(broken + "\n")
            check(["runtest.py"], False)
        probe.write_text(row)
        for broken in ("nan 1", "1 -1", "1"):
            (refs / "ref_std.dat").write_text(broken + "\n")
            check(["runtest.py"], False)


if __name__ == "__main__":
    main()

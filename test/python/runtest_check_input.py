"""Check the production input path without generating solver outputs."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from regression import update_modpara
from runtest_varbin import prepare_case, write_def


SOURCE = Path(__file__).resolve().parents[2]
CHECK = SOURCE / "skills/mvmc-input/scripts/check_input.py"


def exercise(vmc, work):
    expert = work / "case"
    prepare_case(expert, complex_type=1, gutz_count=1, mode=0)
    initial = expert / "initial.def"
    namelist = expert / "namelist.def"
    modpara = expert / "modpara.def"
    # Even an output path outside the case must remain untouched.
    update_modpara(modpara, {"OutputDir": "../unwritten"})
    cli = [sys.executable, str(CHECK), "--build", str(vmc.parents[2]), "--json"]

    def check(status, *args):
        before = {file.name: file.read_bytes() for file in expert.iterdir()}
        result = subprocess.run(cli + list(map(str, args)), cwd=str(work),
                                capture_output=True, text=True)
        report = json.loads(result.stdout)
        code = {"passed": 0, "failed": 1, "unverified": 2}[status]
        if result.returncode != code or report["status"] != status or not report["unchecked"]:
            raise AssertionError((result, report))
        if status != "passed" and (report["settings"] or not report["diagnostics"]):
            raise AssertionError(report)
        if before != {file.name: file.read_bytes() for file in expert.iterdir()}:
            raise AssertionError("Input files changed")
        if set(work.iterdir()) != {expert}:
            raise AssertionError("The checker left generated files behind")
        return report["settings"]

    square = SOURCE / "samples/Standard/Hubbard/square/StdFace.def"
    standard = check("passed", "--standard", square)
    if (standard["Nsite"], standard["electrons"], standard["2Sz"]) != (8, 8, 0):
        raise AssertionError(standard)
    options = ["--expert", namelist, "--initial", initial]
    checked = check("passed", *options)
    if checked["NPara"] != 17 or not checked["complex_arithmetic"]:
        raise AssertionError(checked)
    check("unverified", *options, "--build", work / "missing")
    original = modpara.read_text()
    for name, value in (("NVMCWarmUp", -1), ("NVMCWarmUp", 0.5),
                        ("NVMCWarmUp", 2147483647), ("NVMCInterval", 536870912),
                        ("NExUpdatePath", 7), ("NExUpdatePath", 3)):
        update_modpara(modpara, {name: value})
        check("failed", *options)
        modpara.write_text(original)
    update_modpara(modpara, {"NVMCWarmUp": 0})
    check("passed", *options)
    update_modpara(modpara, {"NMPTrans": 2})
    check("failed", *options)
    update_modpara(modpara, {"NMPTrans": 1})
    with namelist.open("a") as stream:
        stream.write("InGutzwiller values.def\n")
    write_def(expert, "values.def", "NGutzwillerIdx", 1, ["0 0 1"])
    check("failed", *options)
    write_def(expert, "values.def", "NGutzwillerIdx", 1, ["0 0 0"])
    check("passed", *options)
    initial.write_text("0 0 0\n")
    check("failed", *options)

    # Direct -s would generate definitions in the caller's directory.
    run = subprocess.run([str(vmc), "-c", "-s", str(square)], cwd=str(work),
                         capture_output=True, text=True)
    if run.returncode == 0 or "vmcdry.out" not in run.stderr or set(work.iterdir()) != {expert}:
        raise AssertionError(run)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(dir=os.getcwd()) as directory:
        exercise(Path(sys.argv[1]).resolve(), Path(directory))

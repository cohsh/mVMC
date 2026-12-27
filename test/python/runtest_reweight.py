from __future__ import print_function

from regression import prepare_expert
import os
import subprocess
import sys

import numpy as np
from pathlib import Path
from runtest import compare


def check_finite_output(filename):
    if not os.path.exists(filename):
        print("ERROR: {} was not generated".format(filename))
        return -1

    data = np.loadtxt(filename, dtype="float").astype("float")
    if data.size == 0:
        print("ERROR: {} is empty".format(filename))
        return -1
    if not np.all(np.isfinite(data)):
        print("ERROR: {} contains non-finite values".format(filename))
        return -1
    return 0


def main():
    if len(sys.argv) == 1:
        print("usage: {} <model name>".format(sys.argv[0]))
        return -1

    rootdir = os.getcwd()
    model = sys.argv[1]
    refdir = os.path.join(rootdir, "data", model)
    workdir = os.path.join(rootdir, "work", model + "_reweight")
    cmd = prepare_expert(refdir, workdir, {"reweight": 1})
    os.chdir(workdir)
    proc = subprocess.run(
        cmd,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        universal_newlines=True,
    )
    with open("reweight_test.log", "w") as f:
        f.write(proc.stdout)
    if proc.returncode != 0:
        print(proc.stdout)
        return proc.returncode

    compare(Path("output"), Path(refdir) / "ref", "expert", 1)
    return check_finite_output(os.path.join("output", "zvo_out_001.dat"))


if __name__ == "__main__":
    sys.exit(main())

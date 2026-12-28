"""Check the solver's actual spin grids on all half-filled six-site states."""
import os
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

import numpy as np

from grandcanonical_spin_oracle import raw_finite_spin, read_qp_dump
from runtest_nsrcg_nstore import COMMON_MODPARA_UPDATES, run_case


def measure(root, tmp, enabled, order):
    fixture = root / "data/HubbardChain_SpinJastrow"
    fields = dict(COMMON_MODPARA_UPDATES, NSROptItrStep=1, NSROptItrSmp=1,
                  NSPGaussLeg=8)
    name = "compressed" if enabled else "original"
    path = tmp / name / "grid.dat"
    with patch.dict(os.environ, MVMC_COMPRESS_SPIN=str(int(enabled)),
                    MVMC_GC_SPIN_QP_DUMP=str(path)):
        params, log = run_case(root, fixture, tmp, name, fields)
    grid = read_qp_dump(path)
    if grid["gauss"] != order or (enabled and "requested=8 effective=2" not in log):
        raise AssertionError(f"{name} did not use {order} points")
    # One translation suffices. The degree bound holds separately for
    # every translated matrix, including nonsymmetric complex entries.
    nodes = grid["nodes"][:order]
    rng = np.random.default_rng(1729)
    pair = rng.uniform(-1, 1, (6, 6)) + 1j * rng.uniform(-1, 1, (6, 6))
    states = raw_finite_spin(pair, nodes)
    amplitudes = [value for mask, value in states.items() if bin(mask).count("1") == 6]
    if len(amplitudes) != 400 or not np.isfinite(amplitudes).all() or not any(amplitudes):
        raise AssertionError("Incomplete or degenerate oracle")
    return params, amplitudes


if __name__ == "__main__":
    with TemporaryDirectory(dir=".") as directory:
        args = Path.cwd(), Path(directory).resolve()
        control, expected = measure(*args, False, 8)
        candidate, actual = measure(*args, True, 2)
        np.testing.assert_allclose(actual, expected, atol=2e-13, rtol=0, equal_nan=False)
        np.testing.assert_allclose(candidate, control, atol=1e-10, rtol=0, equal_nan=False)

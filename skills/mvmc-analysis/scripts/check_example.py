"""Check the analysis CLI against the normal four-site Greenr2k_Tool case."""
import argparse
from contextlib import redirect_stdout
from io import StringIO
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

import numpy as np

import extract
from mvmc_data import ENERGY_COLUMNS, read_energy, read_energy_bin, read_green, write_table


def rows(*args):
    stream = StringIO()
    with redirect_stdout(stream):
        extract.main([*map(str, args), "--format", "json"])
    record = json.loads(stream.getvalue())
    values = np.asarray(record["rows"])
    if values.shape[1] != len(record["columns"]) or not np.isfinite(values).all():
        raise AssertionError("invalid JSON table for {}".format(args))
    return values


def check_readers():
    first = "0 0 0 nan 0 0\n"
    assert read_energy_bin(StringIO(first)).tolist() == [[0, 0, 0, None, 0, 0]]
    np.testing.assert_raises(ValueError, read_energy_bin, StringIO(first + first))
    rows = "0 0 1 1 2 0\n1 1 0 0 3 0\n0 0 1 1 4 0\n"
    matches = read_green(StringIO(rows), [0, 0, 1, 1])
    np.testing.assert_array_equal(matches[:, -2], [2, 4])
    for labels in ([1, 0, 0, 1], [0, 0]):
        np.testing.assert_raises(ValueError, read_green, StringIO(rows), labels)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--svg", action="store_true", help="also check SVG rendering")
    args = parser.parse_args()
    check_readers()
    out = args.output
    energy = rows("energy", out / "zvo_out_001.dat")
    if energy.shape != (1, 6):
        raise AssertionError("expected one measurement bin")
    # n_up squared equals n_up on every configuration.
    up = rows("green", out / "zvo_cisajs_001.dat", "--indices", 0, 0, 0, 0)
    square = rows("green", out / "zvo_cisajscktalt_001.dat", "--indices", *([0] * 8))
    np.testing.assert_allclose(square[:, -2:], up[:, -2:], rtol=0, atol=1e-12)
    table = out / "zvo_corr.dat"
    channel = rows("corr", table, "--channel", "S.S", "--orbitals", 1, 1)
    if channel.shape != (5, 5):
        raise AssertionError("expected five points along the four-site path")
    np.testing.assert_array_equal(channel, np.loadtxt(table, usecols=(0, 11, 12, 23, 24)))
    node = read_energy(StringIO("0 0 0 nan 0 0\n1 0 1 0 0 0"))
    stream = StringIO()
    with redirect_stdout(stream):
        write_table(node, ENERGY_COLUMNS, label="Total energy", fmt="json")
    if json.loads(stream.getvalue())["rows"] != [[0, 0, 0, None, 0, 0], [1, 0, 1, 0, 0, 0]]:
        raise AssertionError("only the undefined relative variance should be missing")
    for malformed in ("1 2 3", "1 0 1 nan 0 0", "inf 0 1 1 0 0", "0 1 1 nan 0 0",
                      "0 0 0 inf 0 0", "0 0 nan nan 0 0", "0 0 1 nan nan 0"):
        np.testing.assert_raises(ValueError, read_energy, StringIO(malformed))
    if args.svg:
        with TemporaryDirectory(dir=".") as directory:
            svg = Path(directory) / "spin.svg"
            rows("corr", table, "--svg", svg)
            if ET.parse(svg).getroot().tag != "{http://www.w3.org/2000/svg}svg":
                raise AssertionError("expected an SVG document")
    print("Four-site analysis checks passed")


if __name__ == "__main__":
    main()

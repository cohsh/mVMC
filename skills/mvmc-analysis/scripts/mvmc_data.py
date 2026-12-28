"""Shared readers for ordinary mVMC output and greenr2k path tables."""

import json
from pathlib import Path
import re
import sys

import numpy as np


ENERGY_COLUMNS = ("energy_real", "energy_imag", "second_moment", "relative_variance",
                  "sz", "sz_squared")
PATH_COLUMNS = ("k_length", "real", "imag", "file_se_real", "file_se_imag")


def _read_table(path, width, *, energy=False):
    """Keep rows in file order and identify invalid entries before any selection."""
    data = np.loadtxt(path, ndmin=2)
    if data.size == 0:
        raise ValueError("{} contains no numeric records".format(path))
    if width is not None and data.shape[1] != width:
        raise ValueError("{} has {} columns, expected {}".format(path, data.shape[1], width))
    bad = ~np.isfinite(data)
    if energy:
        # The relative variance has no denominator at exactly zero energy.
        # Keep the bin and mark just that field missing for JSON and NumPy.
        missing = (data[:, 0] == 0) & (data[:, 1] == 0) & np.isnan(data[:, 3])
        if missing.any():
            data = np.ma.array(data, copy=False)
            data[missing, 3] = np.ma.masked
            bad[missing, 3] = False
    if bad.any():
        row, col = np.unravel_index(bad.argmax(), bad.shape)
        raise ValueError("{} has a nonfinite value at record {}, column {}".format(
            path, row + 1, col + 1))
    return data


def read_table(path, width=None):
    """Read a finite numeric table."""
    return _read_table(path, width)


def read_srinfo(path, *, cg=None):
    """Read the direct, eigenvalue or CG header and its matching data rows."""
    with Path(path).open() as stream:
        header = stream.readline().lstrip("#").split()
        prefix = ["Npara", "Msize", "optCut", "diagCut"]
        direct = prefix + ["sDiagMax", "sDiagMin", "absRmax", "imax"]
        eigen = prefix + ["sEigenMax", "sEigenMin", "absRmax", "imax"]
        has_info = header == direct + ["info"]
        if not has_info and header not in (direct, eigen):
            raise ValueError("Expected the direct or CG SRinfo format")
        if cg is not None and has_info != cg:
            raise ValueError("SR history differs from the requested solver")
        table = read_table(stream, len(header))
    counts = table[:, :4]
    indices = table[:, 7:]
    if (np.any(counts < 0) or np.any(counts != np.floor(counts)) or
            np.any(indices != np.floor(indices)) or np.any(table[:, 4] < table[:, 5])):
        raise ValueError("Invalid SR counts, indices or extrema")
    return table, has_info


def read_energy(path):
    """Mask only undefined relative variance at exactly zero mean energy."""
    return _read_table(path, len(ENERGY_COLUMNS), energy=True)


def read_energy_bin(path):
    """Require one fixed-state measurement and retain all six fields."""
    table = read_energy(path)
    if len(table) != 1:
        raise ValueError("Expected one fixed-state bin per file. Analyze optimization histories with sr.")
    return table


def select_green(data, indices):
    """Select all occurrences of an ordered operator in a validated table."""
    labels = data[:, :-2]
    if len(indices) != labels.shape[1]:
        raise ValueError("supply all {} indices in operator order".format(labels.shape[1]))
    selected = data[np.all(labels == indices, axis=1)]
    if not len(selected):
        raise ValueError("requested Green function is absent")
    return selected


def read_green(path, indices=None):
    """Preserve the ordered labels, including any repeated requests."""
    data = read_table(path)
    labels = data[:, :-2]
    if labels.shape[1] not in (4, 8):
        raise ValueError("expected four or eight indices and a complex value")
    if (np.any(labels < 0) or np.any(labels != np.floor(labels))
            or np.any(labels[:, 1::2] > 1)):
        raise ValueError("invalid site or spin index in {}".format(path))
    return data if indices is None else select_green(data, indices)


def _path_columns(path):
    """Read one-based column indices emitted by output_cor in greenr2k.F90."""
    pairs = {}
    current = None
    with path.open() as stream:
        for line in stream:
            line = line.strip()
            if not line:
                continue
            if not line.startswith("#"):
                break
            match = re.fullmatch(r"#\s*Orbital\s+(\d+)\s+to Orbital\s+(\d+)", line)
            if match:
                pair = tuple(map(int, match.groups()))
                if min(pair) < 1 or pair in pairs:
                    raise ValueError("invalid or duplicate orbital pair")
                current = pairs[pair] = {}
            elif current is not None:
                for name, fields in re.findall(r"([A-Za-z.+-]+)\[([^]]+)\]", line):
                    indices = tuple(map(int, fields.split(",")))
                    if len(indices) != 4 or name in current:
                        raise ValueError("expected one set of four columns per mVMC channel")
                    current[name] = indices
    if not pairs or any(len(channels) != 6 for channels in pairs.values()):
        raise ValueError("missing or incomplete mVMC greenr2k header")
    return pairs


def read_corr(path, channel, pair):
    headers = _path_columns(Path(path))
    data = read_table(path)
    used = [i for channels in headers.values() for group in channels.values() for i in group]
    if sorted(used) != list(range(2, data.shape[1] + 1)):
        raise ValueError("header indices do not match the numeric columns")
    if np.any(np.diff(data[:, 0]) < 0):
        raise ValueError("decreasing path distance")
    if channel not in headers.get(tuple(pair), {}):
        raise ValueError("requested channel or orbital pair is absent")
    selected = data[:, [0] + [i - 1 for i in headers[tuple(pair)][channel]]]
    if np.any(selected[:, 3:] < 0):
        raise ValueError("negative standard error")
    return selected


def write_table(values, columns, *, label, fmt="tsv"):
    if fmt == "json":
        print(json.dumps(dict(label=label, columns=columns, rows=values.tolist()),
                         allow_nan=False))
    else:
        np.savetxt(sys.stdout, values, fmt="%.17g", delimiter="\t",
                   header=label + "\n" + "\t".join(columns))

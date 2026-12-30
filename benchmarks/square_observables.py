"""Fixed-state Hubbard observables from ordinary two-body Green functions."""
from itertools import combinations_with_replacement
from math import fsum

import numpy as np

from provenance import protocol, require
from mvmc_data import read_energy_bin, read_green, read_table
from regression import modpara_values
from runtest_greenr2k import read_index_file, write_index_file


def square_geometry(work, L):
    """Match the row-major checkerboard used by the per-visit diagnostics."""
    require(type(L) is int and L >= 2 and L % 2 == 0, "Expected an even square lattice")
    fields = {key.casefold(): value for key, value in modpara_values(work / "modpara.def").items()}
    # Expert input defaults to 2Sz = -1, which does not fix the spin sector.
    require(int(fields.get("nvmccalmode", 0)) == 1 and int(fields.get("ngrandcanonical", 0)) == 0
            and int(fields.get("2sz", -1)) == 0 and int(fields.get("nsite", 0)) == L*L,
            "Expected a fixed canonical square state with explicit 2Sz = 0")
    lines = (work / "geometry.dat").read_text().splitlines()
    coordinates = [(x, y, 0, 0) for y in range(L) for x in range(L)]
    require(np.array_equal(read_table(lines[4:7], 3), np.diag([L, L, 1])) and
            np.array_equal(read_table(lines[7:], 4), coordinates),
            "Expected one site per cell in the order x + L*y")

    return coordinates


def _operators(work, L):
    a, b = [], []
    for site, (x, y, _, _) in enumerate(square_geometry(work, L)):
        up, down = (site, 0, site, 0), (site, 1, site, 1)
        if (x + y) % 2:
            b.append(up + down)
        else:
            a.extend((up, down))
    upper = [first + second for first, second in combinations_with_replacement(a, 2)]
    return np.asarray(upper + b), len(upper)


def prepare_square(work, L):
    """Replace the two-body requests before either timing or tracing the run."""
    rows, _ = _operators(work, L)
    path = work / "greentwo.def"
    header, _ = read_index_file(path)
    require(len(header) == 5 and header[1].split(), "Incomplete greentwo.def header")
    write_index_file(path, header, rows, header[1].split()[0])


def read_square(work, L, step=1):
    """Return E/N, mean double occupancy and the longitudinal peak Szz(pi,pi)/N."""
    rows, upper = _operators(work, L)
    require(type(step) is int and step >= 0, "Invalid fixed-state file index")
    suffix = f"_{step:03d}.dat"
    out = work / "output"
    energy, = read_energy_bin(out / ("zvo_out" + suffix))
    data = read_green(out / ("zvo_cisajscktalt" + suffix))
    require(np.array_equal(data[:, :-2], rows), "Missing or reordered square density products")
    atol = protocol("v2")["absolute_tolerance"]
    require(abs(energy[1]) <= atol and np.all(np.abs(data[:, -1]) <= atol),
            "Unexpected imaginary energy or density product")
    require(abs(energy[4]) <= atol and abs(energy[5]) <= atol, "Nonzero total spin projection")
    values = data[:, -2]
    require(np.all((values >= -atol) & (values <= 1 + atol)), "Invalid density product")
    same_site = rows[:, 0] == rows[:, 4]
    opposite = rows[:, 1] != rows[:, 5]
    sites = L*L
    doubles = fsum(values[same_site & opposite]) / sites
    # With equal spin populations, M = sum_i (-1)^(x+y) (n_up - n_down)
    # equals twice the spin imbalance on A. In its square only off-diagonal
    # products occur twice. The B rows contribute solely to double occupancy.
    weights = np.where(opposite[:upper], -2, np.where(same_site[:upper], 1, 2))
    peak = fsum(weights * values[:upper]) / (sites*sites)
    require(-atol <= peak <= 0.25 + atol, "Invalid squared staggered spin per site")
    return dict(energy_per_site=float(energy[0]) / sites, double_occupancy=doubles,
                staggered_z2=peak)

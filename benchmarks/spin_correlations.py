"""All-origin spin correlations of a frozen 8 by 8 Heisenberg state.

The full variational cell permits nonuniform states. A single reference
site cannot determine their structure factor. Keep both transverse
orientations for each unordered pair and use the spin-half constraint
to reconstruct the longitudinal correlation from up occupations.
"""
import numpy as np

from mvmc_data import read_green, read_table
from provenance import protocol, require
from runtest_greenr2k import read_index_file, write_index_file


SIDE = 8
SITES = SIDE * SIDE
NAME = "heisenberg-8x8-fixed"
PAIR_I, PAIR_J = np.triu_indices(SITES, 1)


def recipe(standard_plan, smoke_plan):
    """Use twice the standard bin count for split-chain diagnostics."""
    standard, = [c for c in standard_plan["cases"] if c["name"] == "hubbard-4x2-fixed"]
    spin, = [c for c in smoke_plan["cases"]
             if c["name"] == "heisenberg-4x4"]
    fields = dict(spin["fields"], NVMCSample=standard["fields"]["NVMCSample"],
                  NDataQtySmp=2 * standard["fields"]["NDataQtySmp"])
    # Match the standard absolute SE per site for energy. Spin uses the
    # conventional per-site structure factor, with local moment 3/4.
    targets = dict(energy=standard["targets"]["energy"] * SITES / standard["expect"]["Nsite"],
                   spin=standard["targets"]["spin"])
    expected = dict(spin["expect"], Nsite=SITES, NLocalSpin=SITES, electrons=SITES,
                    NExUpdatePath=2, NQPFull=fields["NSPGaussLeg"], NSPStot=0,
                    general_orbitals=0, NGrandCanonical=0, **{"2Sz": 0})
    case = dict(spin, all_spin=True, concurrent_seeds=True, name=NAME, workload=NAME, fields=fields, expect=expected,
                standard=dict(L=SIDE, W=SIDE, Lsub=SIDE, Wsub=SIDE),
                orbital_seed=standard_plan["policy"]["orbital_seed"], replicas=True,
                seeds=standard["seeds"], targets=targets)
    return dict(suite="spin-correlations", policy=standard_plan["policy"], cases=[case])


def _operators():
    """Use the spin-preserving fermion ordering accepted by both solvers."""
    one = [(i, 0, i, 0) for i in range(SITES)]
    two = []
    for i, j in zip(PAIR_I, PAIR_J):
        two.append((*one[i], *one[j]))
        for s in (0, 1):
            two.append((i, s, j, s, j, 1 - s, i, 1 - s))
    return np.asarray(one), np.asarray(two)


def write_operators(directory):
    for name, rows in zip(("greenone.def", "greentwo.def"), _operators()):
        path = directory / name
        header, _ = read_index_file(path)
        write_index_file(path, header, rows, header[1].split()[0])


def _displacements(directory):
    """Map upper-triangle site pairs using the actual StdFace site order."""
    lines = (directory / "geometry.dat").read_text().splitlines()
    box = read_table(lines[4:7], 3)
    sites = read_table(lines[7:], 4)
    require(np.array_equal(box, np.diag([SIDE, SIDE, 1])) and
            sites.shape == (SITES, 4) and np.all(sites[:, 2:] == 0) and
            np.array_equal(sites, np.floor(sites)), "Expected a square spin lattice")
    xy = sites[:, :2].astype(int) % SIDE
    require(len(np.unique(xy, axis=0)) == SITES, "Missing or duplicate lattice site")
    return (xy[PAIR_J] - xy[PAIR_I]) % SIDE


def structure_factor(up, pairs, displacements, policy, energy):
    """Compute S(q) = sum_ij exp(i q.(r_i-r_j)) <S_i.S_j> / N for one bin.

    greenr2k expects a reference cell and reports averages over bins.
    Here the displacement average includes every origin in each bin.
    The per-site convention gives S(q) equal to N times the normalized
    greenr2k spin channel for a translation-invariant state.
    The moment and bond identities hold before any statistical averaging.
    """
    density, forward, reverse = pairs.reshape(-1, 3).T
    zz = density - 0.5 * (up[PAIR_I] + up[PAIR_J]) + 0.25
    atol = policy["absolute_tolerance"]
    row_sum = sum(np.bincount(sites, zz, SITES) for sites in (PAIR_I, PAIR_J))
    require(abs(up.sum() - SITES / 2) <= atol and np.all(np.abs(row_sum + 0.25) <= atol),
            "Fixed-Sz sum rule failed")
    # At distinct sites S_i^+ S_j^- is minus the ordered exchange row.
    dot = zz - 0.5 * (forward + reverse)
    correlation = np.zeros((SIDE, SIDE))
    correlation[0, 0] = 0.75 * SITES
    for delta in (displacements, -displacements):
        np.add.at(correlation, tuple(delta.T), dot)
    # J = 1. The two positive unit displacements count each bond once.
    require(np.isclose(correlation[1, 0] + correlation[0, 1], energy, atol=atol,
                       rtol=policy["relative_tolerance"]), "Bond energy disagrees with solver")
    spin = np.fft.fft2(correlation / SITES)
    require(np.all(np.abs(spin.imag) <= atol) and
            abs(spin.real.sum() - 0.75 * SITES) <= atol, "Spin moment sum rule failed")
    return spin.real


def spin_series(case, directory, arrays):
    """Retain every Green function and wave vector for paired comparisons."""
    policy = protocol("v2")
    labels = _operators()
    displacements = _displacements(directory)
    fields = case["fields"]
    trace = []
    for index in range(fields["NDataQtySmp"]):
        suffix = "_{:03d}.dat".format(fields["NDataIdxStart"] + index)
        channels = []
        for stem, expected in zip(("cisajs", "cisajscktalt"), labels):
            data = read_green(directory / "output" / ("zvo_" + stem + suffix))
            require(np.array_equal(data[:, :-2], expected), "Missing or reordered spin operators")
            require(np.all(np.abs(data[:, -1]) <= policy["absolute_tolerance"]),
                    "Unexpected imaginary correlation in a real state")
            arrays[stem + suffix] = data[:, -2:].copy()
            channels.append(data[:, -2])
        spin = structure_factor(*channels, displacements, policy, arrays["moments" + suffix][0, 0])
        arrays["spin" + suffix] = spin
        trace.append(float(spin[SIDE // 2, SIDE // 2]))
    return trace

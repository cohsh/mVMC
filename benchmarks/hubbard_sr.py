"""A real half-filled Hubbard training trajectory, separate from the fixed CPU suites."""
import numpy as np

from provenance import require
from regression import parse_norbitalidx


def configure(case, args, chains):
    require(args.size == 12 and not args.sr, "--optimize requires --size 12 and excludes --sr")
    seed = getattr(args, "training_seed", None)
    if seed is not None:
        require(0 < seed <= 2**31 - chains, "Invalid training seed range")
        case["seeds"] = [seed]
    case["standard"].update(Lsub=2, Wsub=2)
    case.update(add={"phase0": 180}, training=dict(field=1.0, noise=1.e-4))
    case["fields"].update(NSROptItrStep=120, NSROptItrSmp=1, NStore=1, DSROptStepDt=0.02)
    case["expect"]["NPara"] = 625


def occupied_product(directory, lattice, field):
    """Multiply occupied projectors for opposite staggered fields on the signed hopping graph."""
    n = lattice.nsite
    kinetic = np.zeros((2, n, n))
    for i, s, j, t, value, imag in np.loadtxt(directory / "trans.def", skiprows=5):
        require(s == t and not imag, "Expected real spin-conserving hopping")
        kinetic[int(s), int(i), int(j)] -= value
    h, partner = kinetic
    require(np.array_equal(h, h.T) and np.array_equal(h, partner), "Inconsistent spin sectors")
    staggered = np.diag([(-1)**sum(lattice.coordinates(i)) for i in range(n)])
    result = np.eye(n)
    for mass in (-field, field):
        levels, vectors = np.linalg.eigh(h + mass * staggered)
        require(levels[n//2-1] < 0 < levels[n//2], "Gapless starting determinant")
        occupied = vectors[:, :n//2]
        result = result @ (occupied @ occupied.T)
    return result


def initialize(directory, case):
    """Use the generated signed orbital map and one Jastrow class per reflected displacement."""
    from grandcanonical_ap_oracle import AP, P, Lattice, jastrow_classes
    from nbodyg_exact_oracle import write_initial
    from runtest_bf import write_orbital_opt_flags
    from runtest_varbin import write_def

    size = case["standard"]["L"]
    lattice = Lattice((size, size), (AP, P))
    n = lattice.nsite
    write_def(directory, "gutzwilleridx.def", "NGutzwillerIdx", 1,
              [f"{i} 0" for i in range(n)] + ["0 1"], 0)
    classes, count = jastrow_classes(lattice)
    # Number by first encounter. Fix the longest displacement to remove
    # the constant shift of the pair interaction at fixed particle number.
    order = {}
    rows = [f"{i} {j} {order.setdefault(label, len(order))}" for (i, j), label in classes.items()]
    fixed = order[classes[0, lattice.site((size//2, size//2))]]
    rows.extend(f"{i} {int(i != fixed)}" for i in range(count))
    write_def(directory, "jastrowidx.def", "NJastrowIdx", count, rows, 0)
    path = directory / "orbitalidx.def"
    total = parse_norbitalidx(path)
    pairs = occupied_product(directory, lattice, case["training"]["field"])
    values = np.full(total, np.nan)
    mapping = np.loadtxt(path, dtype=int, skiprows=5, max_rows=n*n)
    require(mapping.shape == (n*n, 4), "Incomplete signed orbital map")
    for i, j, slot, sign in mapping:
        require(0 <= i < n and 0 <= j < n and 0 <= slot < total and abs(sign) == 1,
                "Invalid orbital entry")
        value = sign * pairs[i, j]
        require(np.isnan(values[slot]) or abs(values[slot] - value) < 1.e-10,
                "Initial pair matrix violates a signed orbital tie")
        if np.isnan(values[slot]):
            values[slot] = value
    require(np.isfinite(values).all(), "Unmapped orbital")
    write_orbital_opt_flags(path, n, total, 1)
    rng = np.random.Generator(np.random.PCG64(case["orbital_seed"]))
    values += case["training"]["noise"] * rng.normal(size=total)
    write_initial(directory, [0.] * (1 + count) + list(values))

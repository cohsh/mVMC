"""Exercise definition counts and Green function spin labels through vmc.out."""
from itertools import product
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from unittest.mock import patch

from nbodyg_exact_oracle import apply_ops, nbody_ops, state_from_sites, write_initial
from regression import read_time, update_modpara
from runtest_lanczos2_projected_ed import TRANSLATIONS, write_translation_projection
from runtest_lanczos2_real_ed import real_orbitals
from runtest_nbodyg import parse_complex_rows
from runtest_varbin import prepare_case, write_def


def definition(work, key, count, rows):
    filename = key.lower() + ".def"
    write_def(work, filename, "N" + key, count, rows)
    names = work / "namelist.def"
    if key not in [line.split()[0] for line in names.read_text().splitlines()]:
        with names.open("a") as stream:
            stream.write(f"{key} {filename}\n")


def run(work, command, error=None):
    result = subprocess.run(command, cwd=work, capture_output=True, text=True)
    if "AddressSanitizer" in result.stderr or "runtime error:" in result.stderr:
        raise AssertionError(f"{work.name}: {result.stderr}")
    output = work / "output/zvo_var_007.dat"
    if error is None:
        if result.returncode == 0 and output.is_file():
            return output.read_text().split()[6:]  # variational parameter triplets
    elif result.returncode == 1 and error in result.stderr and not output.exists():
        return
    raise AssertionError(f"{work.name}: exit {result.returncode}, expected {error or 'success'}\n"
                         f"{result.stdout}\n{result.stderr}")


def prepare_green(work, complex_type, **settings):
    prepare_case(work, complex_type, gutz_count=1, mode=1)
    update_modpara(work / "modpara.def", dict(NVMCSample=8, NDataQtySmp=1, **settings))


def direct_green(work, command, sites):
    for key, n in (("OneBodyG", 2), ("TwoBodyG", 4)):
        rows = [" ".join(map(str, row))
                for row in product(sites, (0, 1), repeat=n)]
        definition(work, key, len(rows), rows)
    run(work, command)
    one = parse_complex_rows(work / "output/zvo_cisajs_007.dat", 4)
    two = parse_complex_rows(work / "output/zvo_cisajscktalt_007.dat", 8)
    if len(one) != 8**2 or len(two) != 8**4:
        raise AssertionError("incomplete set of direct Green functions")
    return one, two


def check_value(name, row, value, expected):
    if not abs(value - expected) < 1e-11:
        raise AssertionError(f"{name} {row}: {value} != {expected}")


def check_green_products(root, command, mixed):
    # Four electrons and four holes admit the batched products. The complete
    # two-body table includes spin exchange and hops between four distinct sites.
    def measure(enabled):
        work = root / f"products-{mixed}-{enabled}"
        projection = (dict(NMPTrans=len(TRANSLATIONS)) if mixed else dict(NSPGaussLeg=4))
        prepare_green(work, complex_type=0, Ncond=4, **projection)
        if mixed:
            # Two of the four translations put an up electron on the
            # zero row. Those components must be rebuilt after a hop.
            orbital = real_orbitals()
            orbital[0] = 0
            write_initial(work, [0., *orbital.flat])
            write_translation_projection(work)
        with patch.dict(os.environ, MVMC_GREEN_PRODUCTS=str(enabled)):
            tables = direct_green(work, command, range(4))
        output = work / "output"
        counters = read_time(output / "zvo_time_007.dat")
        return tables, counters, (output / "zvo_out_007.dat").read_bytes()

    reference, control, energy = measure(0)
    tables, counters, result = measure(1)
    if counters != control or not energy or result != energy:
        raise AssertionError("Green products changed sampling counters or energy")
    for table, expected in zip(tables, reference):
        for row, value in table.items():
            check_value("products", row, value, expected[row])
    if not any(len(set(row[::2])) == 4 and abs(value) > 1e-11
               for row, value in tables[1].items()):
        raise AssertionError("no nonzero two-row hop between four distinct sites")


def check_direct_green(work, command, complex_type, local_count):
    # One up and one down electron. With two localized spins and real
    # orbitals the only populated sites form a singlet.
    prepare_green(work, complex_type, Ncond=2 - local_count, NExUpdatePath=local_count)
    sites = range(4)
    write_def(work, "locspn.def", "NlocalSpin", local_count,
              [f"{i} {int(i < local_count)}" for i in sites])
    definition(work, "Trans", 8, [f"{i} {s} {i} {s} 1 0"
                                  for i in sites for s in (0, 1)])
    parameters = [0.]  # zero Gutzwiller parameter
    states = {}
    for i, j in product(sites, repeat=2):
        value = complex(1, complex_type * (2*i-j) / 4)
        parameters.append(value)
        if all((i == k) + (j == k) == 1 for k in range(local_count)):
            states[state_from_sites(4, [i], [j])] = (i, j, value)
    write_initial(work, parameters)
    one, two = direct_green(work, command, sites)

    # The diagonal two-body densities determine the sampled configuration
    # frequencies exactly. Apply each original operator in the Fock basis
    # on those same samples, independently of the production contraction.
    frequencies = {state: two[i, 0, i, 0, j, 1, j, 1]
                   for state, (i, j, _) in states.items()}
    if not abs(sum(frequencies.values()) - 1) < 1e-12:
        raise AssertionError("incorrect total probability in the sampled sector")
    for table in (one, two):
        for row, value in table.items():
            ops = nbody_ops(4, row)
            expected = 0j
            for state, frequency in frequencies.items():
                result = apply_ops(state, ops)
                if result is not None and result[0] in states:
                    target, sign = result
                    ratio = states[target][2] / states[state][2]
                    expected += frequency * sign * ratio.conjugate()
            check_value(work.name, row, value, expected)


def check(root, command):
    transfer = "0 0 1 0 1 0"
    pair = "0 0 0 0"
    product = "0 0 0 0 1 1 1 1"
    reference = None
    for case in ("restart", "named"):
        work = root / case
        prepare_case(work, complex_type=0, gutz_count=1, mode=1)
        # Three input rows map to one pair. TwoBodyGEx contributes another.
        definition(work, "OneBodyG", 3, [pair] * 3)
        definition(work, "TwoBodyGEx", 1, [pair + " 1 1 2 1"])
        definition(work, "CoulombInter", 0, [])
        if case == "named":
            initial = work / "initial.def"
            fields = initial.read_text().split()
            # InOrbital must restore every original value over a different restart.
            rows = [f"{i} {fields[9 + 3*i]} 0" for i in range(16)]
            definition(work, "InOrbital", len(rows), rows)
            fields[9] = "-0.75"
            initial.write_text(" ".join(fields) + "\n")
        values = run(work, command)
        green = (work / "output/zvo_cisajs_007.dat").read_text().strip().splitlines()
        if [row.split()[:4] for row in green] != [pair.split(), "2 1 1 1".split()]:
            raise AssertionError("indirect Green pairs were not deduplicated and mapped in order")
        if case == "restart":
            reference = values
        elif values != reference:
            raise AssertionError("valid InOrbital failed to restore the reference parameters")

    extra = "more than the declared"
    bad_row = "missing or malformed data row"
    bad_spin = "spin index must be 0 or 1 in data row 1"
    bad_count = "expected initial-parameter header count {}, got {}"
    cases = [
        ("trailing-blank", "Trans", 1, [transfer, ""], extra),
        ("short-row", "Trans", 1, ["0 0 1 0 1"], bad_row),
        ("trans-spin-out", "Trans", 1, ["0 -1 1 0 1 0"], bad_spin),
        ("trans-spin-in", "Trans", 1, ["0 0 1 2 0 0"], bad_spin),
        ("zero-with-data", "CoulombIntra", 0, ["0 1"], extra),
        ("extra-pair", "PairHop", 1, ["0 1 1"] * 2, extra),
        ("missing-pair", "CoulombInter", 1, [], bad_row),
        ("extra-interaction", "InterAll", 1, [product + " 1 0"] * 2, extra),
        ("extra-one-body", "OneBodyG", 1, [pair] * 2, extra),
        ("extra-two-body", "TwoBodyG", 1, [product] * 2, extra),
        ("extra-indirect", "TwoBodyGEx", 1, [product] * 2, extra),
        ("extra-ls-transfer", "LsTrans", 1, [transfer] * 2, extra),
        ("ls-spin-out", "LsTrans", 1, ["0 2 1 1 1 0"], bad_spin),
        ("ls-spin-in", "LsTrans", 1, ["0 1 1 -1 1 0"], bad_spin),
        ("extra-ls-interaction", "LsInterAll", 1, [product + " 1 0", ""], extra),
        ("negative-orbital", "InOrbital", -1, [], bad_count.format(16, -1)),
        ("empty-orbital", "InOrbital", 0, [], bad_count.format(16, 0)),
        ("extra-orbital", "InOrbital", 17, [], bad_count.format(16, 17)),
        ("odd-parallel", "InOrbitalParallel", 1, [], bad_count.format(0, 1)),
        ("unexpected-rbm", "InSpinRBM_PhysLayer", 1, [], bad_count.format(0, 1)),
        ("unexpected-dh", "InDH2", 1, [], bad_count.format(0, 1)),
    ]
    for case, key, count, rows, error in cases:
        work = root / case
        prepare_case(work, complex_type=0, gutz_count=1, mode=1)
        if key.startswith("Ls"):
            names = work / "namelist.def"
            names.write_text(names.read_text().replace("CoulombIntra coulombintra.def\n", ""))
            mod = work / "modpara.def"
            mod.write_text(mod.read_text().replace("NLanczosMode 0",
                           "NLanczosMode 1\nNLanczosStep 1\nNLanczosEstimatorMode 1"))
        else:
            # OneBodyG follows the named initializers in the keyword loop.
            definition(work, "OneBodyG", 1, [pair])
        definition(work, key, count, rows)
        run(work, command, f"Error in {key.lower()}.def: {error}")

    for complex_type in (0, 1):
        for local_count in (0, 1, 2):
            check_direct_green(root / f"direct-{complex_type}-{local_count}",
                               command, complex_type, local_count)
    for mixed in (False, True):
        check_green_products(root, command, mixed)

    for key, row, diagnostic in (
            ("OneBodyG", "0 0 0 1", "spin-conserving OneBodyG terms"),
            ("TwoBodyG", "0 0 0 1 1 1 1 0", "spin-conserving TwoBodyG terms"),
            ("TwoBodyG", "0 0 0 0 1 1 1 0", "pair 2 of entry 1"),
            ("TwoBodyGEx", "0 0 0 1 1 1 1 0", "spin-conserving TwoBodyGEx terms"),
            ("TwoBodyGEx", "0 0 0 0 1 1 1 0", "pair 2 of entry 1")):
        for complex_type in (0, 1):
            work = root / f"spin-{key}-{row.replace(' ', '')}-{complex_type}"
            prepare_case(work, complex_type, gutz_count=1, mode=1)
            if key != "TwoBodyGEx":
                update_modpara(work / "modpara.def", {"NLanczosMode": 1})
            definition(work, key, 1, [row])
            run(work, command, diagnostic)

    # Optimization never evaluates Green functions.
    work = root / "unused-spin-labels"
    prepare_case(work, complex_type=0, gutz_count=1, mode=0)
    definition(work, "OneBodyG", 1, ["0 0 0 1"])
    run(work, command)


if __name__ == "__main__":
    command = sys.argv[2:] + [str(Path(sys.argv[1]).resolve()), "-e", "namelist.def", "initial.def"]
    with tempfile.TemporaryDirectory(dir=Path.cwd()) as tmp:
        check(Path(tmp), command)

"""Exercise the CTest selection used by the build skill and CI."""
import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "skills/mvmc-build/scripts"))
from check_build import mpi_selection
from check_gc_refinement_inventory import (
    check_refinement, enabled_properties, parse_inventory, refinement_names,
)


def registration(name, **properties):
    return dict(name=name, command=["driver", "--no-mpi"],
                properties=[dict(name=k, value=v) for k, v in properties.items()])


class Inventory(unittest.TestCase):
    def test_selection(self):
        serial = {"shared": registration("shared"), "inactive": registration("inactive", DISABLED=True)}
        mpi = dict(shared=registration("shared", ENVIRONMENT=["MVMC_MPI_PROCS=4"]),
                   inactive=registration("inactive"), extra=registration("extra"))
        self.assertEqual(mpi_selection(mpi, serial), sorted(mpi))
        with self.assertRaises(ValueError):
            enabled_properties(serial["inactive"])
        del mpi["inactive"]
        with self.assertRaises(ValueError):
            mpi_selection(mpi, serial)

    def test_ambiguous_names(self):
        item = registration("sample")
        with self.assertRaises(ValueError):
            parse_inventory(json.dumps(dict(tests=[item, item])))

    def test_refinement(self):
        for mode, count in (("off", 16), ("on", 24)):
            tests = {name: registration(name, PROCESSORS=4, RUN_SERIAL=True, TIMEOUT=1800,
                                        LABELS=["requires_mpi", "long", "gc_finite_spin_statistics"])
                     for name in refinement_names(mode)}
            self.assertEqual(len(tests), count)
            check_refinement(tests, mode)
            with self.assertRaises(ValueError):
                check_refinement(tests, "off" if mode == "on" else "on")
            name = "GCLanczos_FiniteSpin_Statistics_general"
            tests[name] = registration(name)
            with self.assertRaises(ValueError):
                check_refinement(tests, mode)


if __name__ == "__main__":
    unittest.main()

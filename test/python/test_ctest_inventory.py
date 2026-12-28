"""Exercise the CTest selection used by the build skill and CI."""
import io
import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "skills/mvmc-build/scripts"))
from check_build import AREAS, COMMIT_CHECKS, check_log, compare, mpi_selection, results, select
from check_gc_refinement_inventory import (
    check_refinement, enabled_properties, parse_inventory, refinement_names,
)


def registration(name, **properties):
    return dict(name=name, command=["driver", "--no-mpi"],
                properties=[dict(name=k, value=v) for k, v in properties.items()])


class Inventory(unittest.TestCase):
    def test_focus(self):
        names = AREAS["sr"] + COMMIT_CHECKS
        tests = {name: registration(name) for name in names}
        plan = select(tests, "edit", ["sr"], [names[0]])
        self.assertEqual(plan["status"], "planned")
        self.assertEqual(plan["count"], len(AREAS["sr"]))
        self.assertEqual(select(tests, "commit", ["sr"], [])["count"], len(names))
        for tier, names in (("edit", []), ("commit", []), ("edit", ["absent"]),
                            ("routine", ["ProjectedDimer_np1"])):
            with self.assertRaises(ValueError):
                select(tests, tier, [], names)

    def test_tiers(self):
        tests = dict(inactive=registration("inactive", DISABLED=True),
                     local=registration("local", PROCESSORS=2),
                     device=registration("device", LABELS=["cuda"]))
        plan = select(tests, "routine", [], [])
        self.assertEqual(plan["inventory"], dict(disabled=1, routine=1, cuda=1, long=0))
        self.assertEqual(plan["tests"], [dict(index=2, name="local", labels=[], processors=2)])
        with self.assertRaises(ValueError):
            select(tests, "release", [], [])
        for name in refinement_names("off"):
            if "_Statistics_" in name:
                tests[name] = registration(name, LABELS=["long"])
        self.assertEqual(select(tests, "release", [], [])["count"], 7)
        self.assertEqual(select(tests, "routine", [], [])["count"], 1)
        tests["local"].pop("command")
        with self.assertRaises(ValueError):
            select(tests, "routine", [], [])

    def test_growth_and_partial_execution(self):
        before = dict(old=registration("old"), gone=registration("gone"))
        after = dict(old=registration("old", DISABLED=True), new=registration("new"),
                     optional=registration("optional"))
        plan = select(after, "routine", [], [])
        plan["changes"] = compare(after, before)
        self.assertEqual(plan["changes"], dict(added=["new", "optional"], removed=["gone"],
                                               entered_routine=["new", "optional"],
                                               left_routine=["gone", "old"]))
        line = " 1/2 Test  #2: new ..........   Passed   0.12 sec\n"
        skipped = " 2/2 Test  #3: optional .....***Skipped 0.01 sec\n"
        report = results(plan, [line, skipped], io.StringIO())
        self.assertEqual(report["unconfirmed"], ["optional"])
        self.assertEqual(report["added_test_seconds"], 0.12)
        self.assertEqual(report["slowest"], [("new", 0.12)])
        report = results(plan, [line, line, line.replace("new", "other")], io.StringIO())
        self.assertEqual(report["unexpected"], ["other"])
        self.assertEqual(report["repeated"], ["new"])

    def test_hidden_launcher_errors(self):
        expected = {"first", "second"}
        lines = ["2/8 Testing: second\n", "1/8 Testing: first\n"]
        self.assertEqual(check_log(lines, expected), dict(log_complete=True, pmix_errors=[]))
        self.assertFalse(check_log(lines[:1], expected)["log_complete"])
        lines.extend(["PMIX ERROR: UNREACHABLE\n"] * 2)
        self.assertEqual(check_log(lines, expected)["pmix_errors"], ["first"])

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

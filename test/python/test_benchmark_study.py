"""Replay synthetic paired campaigns through the same study API as the CLI."""
from copy import deepcopy
import unittest

from benchmark_case import BenchmarkCase
import test_benchmark_protocol as protocol
from metadata_schema import ENVIRONMENT, load_unique
from provenance import digest, encoded, save
from regression import sha256_file
from study import summarize
from workloads import generator_id, opportunities, recipe, standard_input


class Study(BenchmarkCase):
    def setUp(self):
        self.root = self.workspace()
        self.out = self.root / "summary"
        self.fixture = protocol.Protocol()
        self.fixture.setUp()
        self.fixed = self.fixture.block["name"]
        self.record("default")

    def record(self, name, options=(), seconds=1, rss=4096, *, change="", stored=False,
               control="default"):
        folder = self.root / name
        folder.mkdir()
        plan = recipe("v1", "standard")
        env = dict.fromkeys(ENVIRONMENT, "unknown")
        env.update(schema=1, build="Release", numa_cores=[], gpus=[], available_cpus=[],
                   cpu="Apple M2" if change == "environment" else "Apple M1",
                   compilers={k: dict(kind="GNU", version="12", flags=[])
                              for k in ENVIRONMENT["compilers"]},
                   libraries={k: dict(provider="unknown", version="unknown", evidence="unknown")
                              for k in ENVIRONMENT["libraries"]})
        eid = "env-" + digest(env)[:24]
        reference = plan["policy"]["upstream"]
        build = dict(revision=reference, environment_id=eid, submodules={}, linkage={},
                     source_digest=digest("source"), binaries={n: digest(n) for n in ("vmc.out", "vmcdry.out")})
        candidate = dict(build, revision="a" * 40)
        if change == "binary":
            candidate["binaries"] = dict(build["binaries"], **{"vmc.out": digest("rebuild")})
        plan.update(recipe_id=digest(plan), reference="upstream", expected=reference,
                    environments={eid: env}, builds=dict(base=build, candidate=candidate),
                    engine={"skills/mvmc-performance/scripts/measure.py": digest("timer")})
        if options:
            plan["candidate_options"] = sorted(options)
        if stored:
            origin = digest(load_unique(self.root / control / "plan.json"))
            plan["reused"] = dict(plan=digest("other") if change == "control" else origin)
        trials = []
        seen = set()
        for block in plan["cases"]:
            key, identity = generator_id(standard_input(block))
            block.update(generation=key, standard_id=identity, inputs=[],
                         placement=deepcopy(self.fixture.block["placement"]))
            if change == "placement":
                block["placement"]["thread_masks"] = [[1]]
            if change == "unknown":
                block["placement"].update(threads_observed="unknown", cores_used="unknown", thread_masks=[])
            if key not in seen:
                seen.add(key)
                data = dict(output_id=identity, cost=self.fixture.pairs[0]["base"]["cost"])
                for step, arms in opportunities(plan):
                    trials.append(dict(name=key, input_id=identity, seed=None, round=step,
                                       order=arms, base=data, candidate=data))
            for seed in block["seeds"]:
                initial = digest("another state" if change == "input" else "initial")
                files = {"initial.def": initial, "modpara.def": digest([seed, block["fields"]])}
                settings = dict(block["fields"], **block["expect"], NMPTrans=1)
                block["inputs"].append(dict(seed=seed, settings=settings, initial=initial,
                                            files=files, input_id=digest(files)))
            for step, arms in opportunities(plan):
                for index, sample in enumerate(block["inputs"]):
                    pair = deepcopy(self.fixture.pairs[index])
                    pair.update(name=block["name"], round=step, order=arms, seed=sample["seed"],
                                input_id=sample["input_id"])
                    for arm in ("base", "candidate"):
                        entry = pair[arm]
                        entry["timers"].update({"3": .4, "4": .2, "41": .15})
                        if block.get("targets"):
                            entry["means"] = {k: 1 + index * .001 for k in block["targets"]}
                        else:
                            entry.update(sr={"convergence": "converged"}, means={"final_energy": 1.0})
                    pair["candidate"]["options"] = sorted(options)
                    pair["candidate"]["cost"].update(wall_seconds=seconds, max_rss_bytes=rss)
                    if change == "spread" and step % 2:
                        for arm in ("base", "candidate"):
                            for metric in ("wall_seconds", "max_rss_bytes"):
                                pair[arm]["cost"][metric] *= 2
                    if change == "numerics":
                        pair["errors"]["moments"]["tolerance_fraction"] = 2
                    if change == "cost":
                        pair["base"]["cost"]["wall_seconds"] += 1
                    trials.append(pair)
        path = folder / "trials.jsonl"
        path.write_text("".join(encoded(p) + "\n" for p in trials))
        plan["trials_digest"] = sha256_file(path)
        save(folder / "plan.json", plan)
        save(folder / "completed.json", dict(plan_digest=sha256_file(folder / "plan.json")))
        return folder

    def test_combined_options(self):
        spin = self.record("spin", ["spin"], .5, 2048, stored=True)
        both = self.record("both", ["spin", "reuse"], .75, 2048, stored=True)
        result = summarize([self.root / "default", spin, both], self.out)
        self.assertEqual(load_unique(self.out / "study.json"), result)
        rows = {(r["from_run"], r["run"]): r for r in result["comparisons"] if r["name"] == self.fixed}
        self.assertEqual(rows[1, 2]["wall_ratio"], 2)
        self.assertEqual(rows[1, 2]["precision"][0]["ratios"]["measured_seconds"], 2)
        for key, groups in result["profiles"].items():
            for value, indices in groups.items():
                for i in indices:
                    self.assertEqual(str(result["comparisons"][i][key]), value)
        self.assertEqual(rows[1, 2]["memory_reduction"], .5)
        self.assertAlmostEqual(rows[1, 3]["wall_ratio"], 4 / 3)
        self.assertEqual(rows[2, 3]["status"], "regression")
        self.assertEqual(rows[2, 3]["bottleneck"]["main"]["name"], "sampling")
        self.assertEqual(rows[2, 3]["precision"][0]["after"]["measured_seconds"], 9)
        self.assertTrue(any(r["name"] == self.fixed for r in result["regressions"]))
        self.assertIn("reuse + spin", (self.out / "study.md").read_text())

    def test_incompatible_campaigns(self):
        for change in ("binary", "environment", "input", "control", "cost", "placement", "numerics"):
            with self.subTest(change=change):
                other = self.record(change, ["spin"], change=change, stored=True)
                result = summarize([self.root / "default", other], self.out)
                row = next(r for r in result["comparisons"] if r["name"] == self.fixed and r["from_run"] == 1)
                self.assertEqual(row["status"], "invalid")
                self.assertTrue(row["reasons"])
                self.assertNotIn("wall_ratio", row)

    def test_stored_and_between_run_budgets_use_all_pairings(self):
        direct = self.record("paired", seconds=2.4, change="spread")
        stored = self.record("stored", ["spin"], seconds=2.4, change="spread",
                             stored=True, control="paired")
        result = summarize([direct, stored], self.out)
        rows = {(r["from_run"], r["run"]): r for r in result["comparisons"] if r["name"] == self.fixed}
        self.assertEqual(rows[None, 1]["time_check"], "regression")
        self.assertEqual(rows[None, 1]["memory_check"], "within_budget")
        for key in ((None, 2), (1, 2)):
            self.assertEqual(rows[key]["time_check"], "inconclusive")
            self.assertEqual(rows[key]["memory_check"], "inconclusive")
        self.assertEqual(rows[None, 1]["wall_ratio"], rows[None, 2]["wall_ratio"])
        self.assertEqual(rows[1, 2]["wall_ratio"], 1)

    def test_unknown_parallel_layout(self):
        default = self.record("one", change="unknown")
        option = self.record("two", ["spin"], change="unknown")
        result = summarize([default, option], self.out)
        row = next(r for r in result["comparisons"] if r["name"] == self.fixed and r["from_run"] == 1)
        self.assertEqual(row["status"], "inconclusive")
        self.assertEqual(row["threads_observed"], "unknown")
        self.assertIn("unconfirmed worker count", row["reasons"])

    def test_missing_reference_and_interrupted_run(self):
        solo = self.record("solo", ["reuse"])
        self.assertEqual(summarize([solo], self.out)["status"], "inconclusive")
        (solo / "completed.json").unlink()
        self.assertEqual(summarize([solo], self.out)["status"], "invalid")


if __name__ == "__main__":
    unittest.main()

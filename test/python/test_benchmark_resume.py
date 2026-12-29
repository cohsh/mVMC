"""Interrupt synthetic benchmark pairs without running a solver or a timer."""
from copy import deepcopy
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import numpy as np

from benchmark_case import BenchmarkCase
import baseline
import campaign
from baseline import Stored
from provenance import digest, read, save
from regression import sha256_file
from results import recorded_pairs, recorded_plan
from workloads import input_files, recipe


class Resume(BenchmarkCase):
    def setUp(self):
        self.out = self.workspace()
        suite = recipe("v2", "standard")
        suite["cases"] = suite["cases"][:1]
        suite["cases"][0]["seeds"] = [17, 23]
        suite["policy"].update(warmups=1, repeats=2)
        self.spec = suite
        self.case = suite["cases"][0]["name"]
        self.args = SimpleNamespace(version="v2", suite="standard", reference="upstream",
                                    candidate_option=["sr-auto"], candidate_id="a" * 40,
                                    candidate=self.out / "candidate",
                                    base=self.out / "base", base_id=None,
                                    base_pin=None, candidate_pin=None, reuse_upstream=None)
        self.calls, self.inspected = [], []
        self.stop = None
        self.value = 1.0
        self.binary = "first"
        self.machine = {"threads": 1}

        def describe(build, environments, system, pin):
            environments["env"] = system
            base = build == self.args.base
            return dict(environment_id="env", linkage={}, submodules={},
                        binaries={"vmc.out": "base" if base else self.binary},
                        revision=suite["policy"]["upstream"] if base else self.args.candidate_id)

        fixtures = patch.multiple(campaign, recipe=lambda *_: deepcopy(suite),
                                  describe_build=describe, hardware=lambda: self.machine,
                                  archived=lambda: (), timed=self.timed, prepare=self.prepare,
                                  observe=self.observe, placement=lambda *args: {"cores": 1, "thread_masks": []})
        fixtures.start()
        self.addCleanup(fixtures.stop)

    @staticmethod
    def prepare(case, seed, folder, template, checker):
        campaign.copy_input(template, folder)
        (folder / "initial.def").write_text("state")
        (folder / "modpara.def").write_text("RndSeed " + str(seed))
        files = input_files(folder)
        return dict(files=files, seed=seed, input_id=digest(files),
                    initial=files["initial.def"], settings={})

    def timed(self, work, command, env, *, cpu=None):
        self.calls.append(work.name)
        (work / "run.log").write_text("started")
        if work.name == self.stop:
            raise KeyboardInterrupt
        if work.parent.name == self.case:
            (work / "measurement").write_text(str(self.value))
        else:
            (work / "namelist.def").write_text("ModPara modpara.def")
        cost = dict(status="completed", exit_code=0, wall_seconds=1.5, max_rss_bytes=256)
        save(work / "cost.json", cost)
        return cost

    def observe(self, case, work, tools, env, diagnostic, seed, *, stored):
        self.inspected.append((work.name, stored))
        value = float((work / "measurement").read_text())
        return dict(timers={0: 1.0, 2: 0.7, 10: 0.1}, means={"energy": value}), {"energy": np.array([value])}

    def complete_control(self):
        source = self.workspace()
        (source / "input").write_text("fixture")
        binaries = {name: source / name for name in ("vmc.out", "vmcdry.out")}
        for name, path in binaries.items():
            path.write_text(name)
        pin = dict(files={"input": sha256_file(source / "input")}, submodules={})
        original = campaign.describe_build

        def describe(build, *args):
            info = original(build, *args)
            if build == self.args.base:
                pin["revision"] = info["revision"]
                info.update(source_digest=digest(pin["files"]),
                            binaries={name: sha256_file(p) for name, p in binaries.items()})
            return info

        with patch.object(campaign, "describe_build", describe):
            campaign.start(self.args, self.out)
        stub = patch.multiple(baseline, build_fields=lambda _: {},
                              verified_build=lambda *_: (source, pin, binaries),
                              verify_source=lambda root, p: self.assertEqual(
                                  sha256_file(root / "input"), p["files"]["input"]))
        stub.start()
        self.addCleanup(stub.stop)
        return recorded_plan(self.out)

    def retain(self):
        return baseline.retain(self.out, self.args.base, None, result={"status": "within_budget"})

    def test_missing_peak_cannot_enter_a_comparison(self):
        for peak in (0, None):
            with self.assertRaises(ValueError):
                campaign.checked_cost(dict(status="completed", exit_code=0,
                                           wall_seconds=1.0, max_rss_bytes=peak))

    def test_interrupted_ensemble(self):
        self.spec["cases"][0]["concurrent_seeds"] = True
        self.stop = "0-23-candidate"
        with patch.object(campaign, "replica_cores", return_value={17: 0, 23: 1}):
            with self.assertRaises(KeyboardInterrupt):
                campaign.start(self.args, self.out)
            self.calls.clear()
            self.stop = None
            self.args.resume = True
            campaign.start(self.args, self.out)
            self.assertCountEqual(self.calls, [f"{r}-{s}-{arm}" for r in range(2)
                                               for s in (17, 23) for arm in ("base", "candidate")])
            self.assertEqual(len(list(recorded_pairs(self.out))), 9)
            self.calls.clear()
            self.args.action = "auto"
            campaign.start(self.args, self.out)
            self.assertFalse(self.calls)

    def test_completed_sweep_rechecks_raw_evidence(self):
        campaign.start(self.args, self.out)
        self.args.action, self.args.resume = "auto", True
        self.calls.clear()
        complete = self.out / "completed.json"
        previous = complete.stat().st_mtime_ns
        campaign.start(self.args, self.out)
        self.assertEqual(previous, complete.stat().st_mtime_ns)
        (self.out / self.case / "input-17" / "initial.def").write_text("changed")
        with self.assertRaisesRegex(ValueError, "Changed prepared inputs"):
            campaign.start(self.args, self.out)
        self.assertFalse(self.calls)

    def test_before_first_checkpoint(self):
        with patch("run_checkpoint.Journal.mark", side_effect=KeyboardInterrupt), self.assertRaises(KeyboardInterrupt):
            campaign.start(self.args, self.out)
        self.assertEqual(self.calls, [])
        started = read(self.out / "plan.json")["started"]
        self.args.resume = True
        campaign.start(self.args, self.out)
        self.assertEqual(recorded_plan(self.out)["started"], started)

    def test_interrupted_retention(self):
        plan = self.complete_control()
        manifest = self.out / "retained.json"
        before = (self.out / "trials.jsonl").read_bytes()
        with patch("baseline.shutil.copyfile", side_effect=KeyboardInterrupt), self.assertRaises(KeyboardInterrupt):
            self.retain()
        dest = self.out / "upstream"
        self.assertFalse(dest.exists())
        # Legacy interrupted copies must survive recovery.
        dest.mkdir()
        (dest / "input").write_text("partial")
        with patch("baseline.checkpoint", side_effect=KeyboardInterrupt), self.assertRaises(KeyboardInterrupt):
            self.retain()
        self.assertFalse(manifest.exists())
        self.assertEqual(next(self.out.glob(".interrupted-*/upstream/input")).read_text(), "partial")
        self.assertEqual(self.retain(), baseline.conditions(plan))
        complete = manifest.read_bytes()
        manifest.write_bytes(complete[:-15])
        self.retain()
        self.assertEqual(manifest.read_bytes(), complete)
        self.assertEqual(next(self.out.glob(".interrupted-*/retained.json")).read_bytes(), complete[:-15])
        self.assertEqual((self.out / "trials.jsonl").read_bytes(), before)

    def test_changed_trial_cannot_be_registered(self):
        self.complete_control()
        path = self.out / self.case / "0-17-base/measurement"
        measured = path.read_bytes()
        path.write_text("changed")
        with self.assertRaisesRegex(ValueError, "Changed upstream trial"):
            self.retain()
        path.write_bytes(measured)
        self.assertEqual(self.retain(), self.retain())
        path.write_text("changed")
        with self.assertRaisesRegex(ValueError, "Stored upstream artifacts changed"):
            self.retain()

    def test_recheck_saved_diagnostics(self):
        plan = self.complete_control()
        self.retain()
        stored = Stored(self.out, plan["recipe_id"], plan["expected"])
        self.assertEqual(stored.engine, plan["engine"])
        case = plan["cases"][0]
        files = case["inputs"][0]["files"]
        for step in (-1, 0, 1):
            pair = stored.pairs[self.case, step, 17]
            with patch("observables.observe", side_effect=self.observe) as observe:
                stored.observations(pair, case, None, files)
                self.assertEqual(observe.call_args[0][4], step == 0)
        pair["base"]["means"]["energy"] += 1
        with patch("observables.observe", side_effect=self.observe), self.assertRaisesRegex(
                ValueError, "Stored numerical diagnostics changed"):
            stored.observations(pair, case, None, files)

    def interrupt(self, name="1-17-base"):
        self.stop = name
        with self.assertRaises(KeyboardInterrupt):
            campaign.start(self.args, self.out)
        self.stop = None
        self.calls.clear()
        self.inspected.clear()
        self.args.resume = True

    def test_recheck_complete_pairs_and_repeat_only_the_interrupted_pair(self):
        self.interrupt()
        started = read(self.out / "plan.json")["started"]
        prefix = (self.out / "trials.jsonl").read_bytes()
        campaign.start(self.args, self.out)
        self.assertEqual(self.calls, ["1-17-candidate", "1-17-base", "1-23-candidate", "1-23-base"])
        self.assertEqual(sum(old for _, old in self.inspected), 8)
        self.assertTrue((self.out / "trials.jsonl").read_bytes().startswith(prefix))
        self.assertEqual(recorded_plan(self.out)["started"], started)
        self.assertEqual(len(list(recorded_pairs(self.out))), 9)
        self.assertEqual(len(list((self.out / self.case).glob(".interrupted-*/1-17-*"))), 2)
        with self.assertRaises(ValueError):
            campaign.start(self.args, self.out)

    def test_generation_and_multiple_interruptions(self):
        self.interrupt("0-candidate")
        self.interrupt("0-23-base")
        campaign.start(self.args, self.out)
        self.assertEqual(self.calls[0], "0-23-base")
        self.assertEqual(len(list(recorded_pairs(self.out))), 9)

    def test_interrupt_between_flush_and_checkpoint(self):
        mark = campaign.Journal.mark

        def interrupted(journal, pending):
            if pending is None and journal.index == 1:
                raise KeyboardInterrupt
            mark(journal, pending)

        with patch.object(campaign.Journal, "mark", interrupted):
            self.interrupt()
        campaign.start(self.args, self.out)
        self.assertEqual(self.calls[0], "0-base")
        self.assertEqual(len(list(recorded_pairs(self.out))), 9)

    def test_replay_restores_anchors(self):
        self.interrupt()
        self.value = 2.0  # Both new arms agree with each other but drift from round zero.
        with self.assertRaisesRegex(ValueError, "Mismatch across repetitions"):
            campaign.start(self.args, self.out)
        self.assertFalse((self.out / "completed.json").exists())
        self.value = 1.0
        self.calls.clear()
        with self.assertRaisesRegex(ValueError, "failed benchmark plan"):
            campaign.start(self.args, self.out)
        self.assertFalse(self.calls)

    def test_ambient_cuda_does_not_change_a_cpu_comparison(self):
        for key in ("MVMC_CUDA_BATCH", "MVMC_CUDA_SR", "MVMC_SR_ORDERED", "MVMC_SR_UNIT_TOL",
                "MVMC_CUDA_HOPS", "MVMC_CUDA_GRAM", "MVMC_SR_FIXED_SUM", "MVMC_SR_GRAM_REFINE"):
            with patch.dict(campaign.os.environ, {key: "1"}), self.assertRaisesRegex(ValueError, key):
                campaign.start(self.args, self.out)
            self.assertFalse((self.out / "trials.jsonl").exists())
        self.assertFalse(self.calls)

    def test_changed_conditions_fail_before_timing(self):
        self.interrupt()
        for obj, name, change in ((self, "binary", "other"), (self, "machine", {"threads": 2}),
                                  (self.args, "candidate_option", []),
                                  (self.args, "candidate_id", "c" * 40)):
            with self.subTest(field=name), patch.object(obj, name, change):
                with self.assertRaises(ValueError):
                    campaign.start(self.args, self.out)
                self.assertFalse(self.calls)

    def test_changed_evidence_never_appends(self):
        self.interrupt()
        parent = self.out / self.case
        trial = parent / "0-17-base"
        for path in (self.out / "prepared.json", self.out / "plan.json",
                     self.out / "trials.jsonl", parent / "inputs.json",
                     parent / "input-17" / "initial.def", trial / "modpara.def",
                     trial / "measurement", trial / "cost.json", trial / "run.log"):
            with self.subTest(record=path.name):
                previous = path.read_bytes()
                path.write_bytes(previous + b"!" if path.suffix else b"3")
                with self.assertRaises(ValueError):
                    campaign.start(self.args, self.out)
                self.assertFalse(self.calls)
                self.assertFalse((self.out / "completed.json").exists())
                path.write_bytes(previous)

    def test_retained_base_is_never_timed(self):
        plan = self.complete_control()
        self.retain()
        stored = Stored(self.out, plan["recipe_id"], plan["expected"])
        self.args.reuse_upstream = self.out
        self.args._stored = stored
        self.out = self.out / "daily"
        self.out.mkdir()
        with patch("observables.observe", side_effect=self.observe):
            self.interrupt("1-17-candidate")
            with patch.object(stored, "identity", {"plan": "other"}), self.assertRaises(ValueError):
                campaign.start(self.args, self.out)
            campaign.start(self.args, self.out)
        self.assertEqual(self.calls, ["1-17-candidate", "1-23-candidate"])
        self.assertEqual(recorded_plan(self.out)["reused"], stored.identity)


if __name__ == "__main__":
    unittest.main()

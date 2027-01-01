"""Check paired performance arithmetic without timing the machine in CI."""
from copy import deepcopy
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest.mock import patch
from tempfile import TemporaryDirectory

import numpy as np

from benchmark_case import BenchmarkCase
from provenance import candidate_settings, digest, encoded, output, reference_id, save, verify_source
from baseline import Stored, conditions, inventory
from regression import sha256_file, write_initial_parameter
from history import stream_ids, verify_streams
from observables import agree, trajectory
from pages import (FEATURED, comparison_rows, device_title, select_results, site_comparison,
                   site_group, statistics_rows, tables_by_device)
from results import budget, evaluate, replay, scaling
from scatter import scatter
from workloads import check_interactions, green_requests, opportunities, recipe, standard_input


class Protocol(BenchmarkCase):
    def setUp(self):
        self.plan = recipe("v1", "standard")
        self.block = next(case for case in self.plan["cases"] if case.get("replicas"))
        self.block["targets"] = {"energy": 0.1}
        self.block["placement"] = dict(
            ranks=1, threads=1, ranks_observed=1, threads_observed=1, cores_used=1,
            blas_threads=1, blas_threads_observed="unknown", nodes=1, ranks_per_node=1,
            transport="single-node", binding="close", places="cores", thread_masks=[[0]],
            gpu_count=0, gpu_assignment=[], precision="binary64")
        self.block["inputs"] = [dict(seed=s, input_id=digest(s), parameters={"NSplitSize": "1"},
                                     files={"modpara.def": digest(s)}) for s in self.block["seeds"]]
        self.pairs = []
        for step, order in opportunities(self.plan):
            for index, seed in enumerate(self.block["seeds"]):
                data = dict(cost=dict(exit_code=0, status="completed", wall_seconds=2,
                                      max_rss_bytes=4096, rss_scope="local process"),
                            acceptance=dict(steps=32, moves={"hop": {"trials": 25}}),
                            timers={"0": 0.75}, means={"energy": 1 + index / 100})
                pair = dict(name=self.block["name"], seed=seed, order=list(order), round=step,
                            input_id=digest(seed), base=data, candidate=deepcopy(data),
                            errors={"moments": {"tolerance_fraction": 0, "max_abs": 0}})
                pair["candidate"]["cost"]["wall_seconds"] = 100 if step < 0 else 1
                self.pairs.append(pair)

    def evaluate(self):
        return evaluate(self.plan, self.block, self.pairs)

    def test_configured_device_library_identity(self):
        from environment import build_fields, libraries
        folder = self.workspace()
        runtime, blas = folder / "libcudart.so", folder / "libcublas.so"
        runtime.write_bytes(b"runtime")
        blas.write_bytes(b"first")
        (folder / "CMakeCache.txt").write_text(
            f"MVMC_CUDA:BOOL=ON\nCUDA_cublas_LIBRARY:FILEPATH={blas}\n")
        fields = build_fields(folder, cuda=True)
        exe = folder / "vmc.out"
        with patch("environment.query", return_value=""), \
             patch("environment.dynamic_paths", return_value=[runtime]) as linked:
            records, before = libraries(exe, fields)
            self.assertEqual(records["cublas"]["evidence"], "configured")
            blas.write_bytes(b"second")
            _, after = libraries(exe, fields)
            self.assertNotEqual(before, after)
            linked.return_value = [runtime, blas]
            records, direct = libraries(exe, fields)
            self.assertEqual(records["cublas"]["evidence"], "linked")
            self.assertEqual(direct, after)

    def test_observed_walker_layout(self):
        from campaign import verified_walkers
        work = self.workspace()
        log = work / "run.log"
        team = "MVMC_TEAM 0 2 3\nMVMC_TEAM 1 2 5\n"
        log.write_text(team)
        args = (work, 4, 2, dict(blas_threads=1))
        steps = [dict(backend="cuda"), dict(backend="cuda")]
        with patch("environment.topology", return_value=[(3, 0, 0, 0), (5, 1, 0, 0)]), \
             patch("campaign.chain_reports", return_value=dict(steps=steps)), \
             patch.dict("os.environ", CUDA_VISIBLE_DEVICES="0"):
            layout, _ = verified_walkers(*args, "cuda")
            self.assertEqual((layout["gpu_count"], layout["thread_masks"]), (1, [[3], [5]]))
            with patch.dict("os.environ", CUDA_VISIBLE_DEVICES="0,1"), self.assertRaises(ValueError):
                verified_walkers(*args, "cuda")
            steps[1]["backend"] = "fallback"
            with self.assertRaises(ValueError):
                verified_walkers(*args, "cuda")
            for step in steps:
                step["backend"] = "cpu"
            layout, _ = verified_walkers(*args, "cpu")
            self.assertEqual(layout["gpu_count"], 0)
            log.write_text("")
            with self.assertRaises(ValueError):
                verified_walkers(*args, "cpu")

    def test_profile_excludes_warmup_and_concurrent_work(self):
        from profiling import campaign_samples
        from results import scored_groups, timer_samples
        for pair in self.pairs:
            pair["candidate"]["timers"] = {"3": 20 if pair["round"] < 0 else .5}
        groups = scored_groups(self.plan["policy"], self.pairs)
        self.assertEqual(timer_samples([[p["candidate"] for p in g] for g in groups])["3"],
                         [.5 * len(self.block["seeds"])] * self.plan["policy"]["repeats"])
        self.block["concurrent_seeds"] = True
        with patch("profiling.recorded_plan", return_value=self.plan), \
             patch("profiling.recorded_pairs", return_value=self.pairs), \
             patch("profiling.replay", return_value=dict(cases=[dict(name=self.block["name"], status="within_budget")])):
            with self.assertRaisesRegex(ValueError, "Concurrent"):
                campaign_samples(self.workspace(), self.block["name"])

    def test_profile_reloads_attempts_and_timings(self):
        from profiling import review
        from results import dispersion
        work = self.workspace()
        source, proposals, ledger = (work / name for name in ("precision.json", "ideas.json", "attempts.json"))
        candidate = dict(time=dispersion([4., 8.]),
                         timers=[{"3": 3., "4": 0., "21": 1.}, {"3": 6., "4": 1.}])
        record = dict(arms=dict(base=dict(time=dispersion([10., 12.])), candidate=candidate),
                      status="inconclusive", reasons=["mixing"])
        save(source, record)
        save(proposals, [dict(id=k, method=k, stage=stage, stage_speedup=f)
                         for k, stage, f in (("x", "sampling", 2), ("y", "sampling", 3),
                                             ("z", "averaging", 10), ("w", "unknown", 20))])
        save(ledger, [dict(id="y")])
        result = review(source, proposals=proposals, ledger=ledger)
        self.assertTrue(result["diagnostic_only"])
        self.assertEqual(result["evidence"]["reasons"], ["mixing"])
        self.assertEqual(result["next_candidate"], "x")
        self.assertEqual(result["unmeasured"], ["z", "w"])
        self.assertEqual(result["excluded"], {"measurement": "zero duration", "averaging": "missing"})
        self.assertEqual(result["stages"]["sampling"]["wall_fraction"]["median"], .75)
        ledger.write_text(encoded([dict(id="x"), dict(id="y")]))
        self.assertIsNone(review(source, proposals=proposals, ledger=ledger)["next_candidate"])
        candidate["time"]["median"] = 9
        source.write_text(encoded(record))
        with self.assertRaisesRegex(ValueError, "timing summary"):
            review(source)

    def device_pairs(self, plan):
        plan["build"] = dict(revision="a"*40)
        case, = plan["cases"]
        seed, = case["seeds"]
        case.update(placement=self.block["placement"], inputs=[dict(seed=seed, input_id=digest(seed))])
        pairs = [p for p in self.pairs if p["seed"] == self.block["seeds"][0]]
        for pair in pairs:
            pair.update(seed=seed, input_id=digest(seed))
        return case, pairs

    def test_training_evidence(self):
        from hubbard_sr import matched_trial
        from run_checkpoint import tree_digest
        root = self.workspace()
        cpu, gpu = (root / "case" / f"0-1-{arm}" for arm in ("base", "candidate"))
        for path in (cpu, gpu):
            path.mkdir(parents=True)
        self.assertIsNone(matched_trial(cpu, gpu, {}, 2))
        save(root / "plan.json", {})
        plan = dict(suite="cuda-chains", chains=2, cases=[dict(training=dict(ordered="dense"),
                    name="case")], trials_digest=digest("trials"), build={})
        result = dict(reasons=[], device_steps=120, expected_steps=120)
        record = dict(round=0, seed=1, artifacts=dict(base=tree_digest(cpu), candidate=tree_digest(gpu)),
                      input_id=digest({}))
        with patch("results.recorded_plan", return_value=plan), \
             patch("results.recorded_pairs", return_value=[record]), \
             patch("device_cg.summarize", return_value=result), \
             patch("workloads.input_files", return_value={}):
            self.assertEqual(matched_trial(cpu, gpu, {}, 2)["ordered"], dict(base=True, candidate=True))
            with self.assertRaises(ValueError):
                matched_trial(gpu, cpu, {}, 2)
            with self.assertRaises(ValueError):
                matched_trial(cpu, gpu, dict(revision="other"), 2)
            (gpu / "extra").write_text("changed")
            with self.assertRaises(ValueError):
                matched_trial(cpu, gpu, {}, 2)

    def test_observation_budget(self):
        from hubbard_sr import INITIAL_WARMUP, OBSERVERS, observation_budget
        previous = 786432
        discard = INITIAL_WARMUP + 2*previous//OBSERVERS + 1
        self.assertEqual(observation_budget(256, 2*previous, discard),
                         dict(NVMCSample=1572864, NVMCWarmUp=33025))
        for samples, warmup in ((previous, 255), (0, discard), (previous-1, discard),
                                (previous, 2**31//(256*OBSERVERS))):
            with self.assertRaises(ValueError):
                observation_budget(256, samples, warmup)

    def test_training_plateau(self):
        from hubbard_sr import progress
        points = [dict(reached=True, mean=144*energy, se=.01) for energy in (-.78, -.85, -.851)]
        self.assertEqual(progress(points, 144)["status"], "plateau")
        for i, change in [(0, dict(mean=-122)), (1, dict(mean=-120)), (2, dict(mean=-119)),
                          (2, dict(se=None, reached=False)), (1, dict(se=.14))]:
            trial = deepcopy(points)
            trial[i].update(change)
            self.assertEqual(progress(trial, 144)["status"], "inconclusive")

    def test_training_protocol(self):
        from campaign import host_chain_settings
        from device_cg import selection
        from regression import chain_reports
        args = SimpleNamespace(size=12, samples=9216, threads=48, blas_threads=24, sr=False,
                               optimize=True, training_seed=None)

        def select():
            return selection(args.size, False, gram=args, chains=144)

        plan = select()
        case, = plan["cases"]
        self.assertEqual((case["stage"], case["expect"]["NPara"]), ("optimization", 625))
        self.assertEqual(case["fields"]["NSROptItrStep"], 120)
        for size, count in ((14, 848), (16, 1105)):
            args.size = size
            large, = select()["cases"]
            self.assertEqual(large["expect"]["NPara"], count)
            self.assertEqual(large["expect"]["Nsite"], size**2)
        args.size = 12
        self.assertIn("phase0 = 180", standard_input(case))
        self.assertIn("MVMC_CHAIN_TRACE", host_chain_settings(144, case, -1))
        self.assertNotIn("MVMC_CHAIN_TRACE", host_chain_settings(144, case, 0))
        args.ordered_sr = "parameter"
        ordered, = select()["cases"]
        self.assertEqual(ordered["fields"]["NSRCG"], 2)
        ordered_env = host_chain_settings(144, ordered, 0)
        self.assertEqual(ordered_env["MVMC_SR_SOLVER"], "direct")
        self.assertEqual(ordered_env["MVMC_SR_FIXED_SUM"], "1")
        from hubbard_sr import ordered_arms
        args.ordered_sr = "cuda"
        native, = select()["cases"]
        self.assertEqual(ordered_arms(native), dict(base=False, candidate=True))
        self.assertNotIn("MVMC_SR_FIXED_SUM", host_chain_settings(144, native, 0))
        self.assertEqual(native["fields"], case["fields"])
        args.ordered_sr = None
        args.training_seed = 101
        self.assertNotEqual(plan["recipe_id"], select()["recipe_id"])
        args.training_seed = 2**31 - 143
        with self.assertRaises(ValueError):
            select()
        args.training_seed = None
        args.sr = True
        with self.assertRaises(ValueError):
            select()
        work = self.workspace()
        fields = dict(case["fields"], RndSeed=101, Nsite=144, NSROptItrStep=1)
        (work / "modpara.def").write_text("".join(f"{k} {v}\n" for k, v in fields.items()))
        log = work / "run.log"
        row = ("MVMC_CHAINS backend=cuda chains=144 samples=9216 warmup=32 proposals=1990656 "
               "accepted=34 refreshes=144 green=0 sr_rows=626 h2d=100 d2h=50\n")
        log.write_text(row)
        self.assertNotIn("energy", chain_reports(work, 144, trace=False))
        with self.assertRaises(ValueError):
            chain_reports(work, 144)
        log.write_text(row.rstrip() + " host_starts=1 ordered=1\n")
        self.assertEqual(chain_reports(work, 144, trace=False)["steps"][0]["host_starts"], 1)
        replay = row.rstrip() + " host_starts=0 ordered=1 deferred=0 replayed=3\n"
        log.write_text(replay)
        self.assertEqual(chain_reports(work, 144, trace=False)["steps"][0]["replayed"], 3)
        extra = "MVMC_CHAIN_SR resident=1 h2d=32 d2h=64\n"
        pending = row.rstrip() + " host_starts=0 ordered=1 deferred=1\n"
        log.write_text(pending + extra)
        step, = chain_reports(work, 144, trace=False)["steps"]
        self.assertEqual((step["resident"], step["h2d"], step["d2h"]), (1, 132, 114))
        for bad in (extra + row, row + extra, pending, pending + extra * 2,
                    pending + extra.replace("h2d=32", "h2d=0"), pending + extra.replace("resident=1", "resident=2"),
                    row.rstrip() + " host_starts=145 ordered=1\n",
                    row.rstrip() + " host_starts=0 ordered=2\n",
                    replay.replace("replayed=3", "replayed=145"), replay.replace("=cuda", "=fallback"),
                    row + row, row.replace("accepted=34", "accepted=1990657"),
                    row + "MVMC_SERIES chain=0 seed=101 accepted=1 energy=0\n"):
            log.write_text(bad)
            with self.assertRaises(ValueError):
                chain_reports(work, 144, trace=False)

    def test_chain_controls(self):
        from regression import chain_reports, require_cuda_unset

        work = self.workspace()
        (work / "modpara.def").write_text(
            "NVMCCalMode 1\nNDataQtySmp 2\nNVMCSample 4\nNVMCWarmUp 1\n"
            "RndSeed 31\nNVMCInterval 1\nNsite 4\n")
        log = work / "run.log"
        header = ("MVMC_CHAINS backend=cpu chains=2 samples=4 warmup=1 proposals=18 "
                  "accepted=5 refreshes=2 green=12 sr_rows=0 h2d=0 d2h=0\n"
                  "MVMC_CHAIN_MIX local_parts=9 attempts=3\n")
        settings = dict(square=2, control=True, local_parts=9, attempts=3)
        timed, traced = "", ""
        for k in (1, -1):
            # Each walker line holds the sums over the two visits traced below.
            sums = "".join(f"MVMC_WALKER chain={i} seed={31+i} accepted={2+i} doubles=1 staggered2=20 "
                           f"energy=-7 kinetic={2*k} charge=1 spin=-2 current=4\n" for i in range(2))
            means = f"MVMC_CONTROL_MEAN samples=4 kinetic={k} charge=5e-1 spin=-1 current=2\n"
            timed += header + sums + means
            traced += header + sums + means
            for i in range(2):
                label = f"chain={i} seed={31+i}"
                traced += (f"MVMC_SERIES {label} accepted={2+i} energy=-4,-3\n"
                           f"MVMC_SQUARE {label} side=2 electrons=4 doubles=0,1 staggered=4,-2\n"
                           f"MVMC_CONTROL {label} kinetic={k-i},{k+i} charge=0,1 spin=-2,0 current=3,1\n")
        log.write_text(traced)
        replay = chain_reports(work, 2, **settings)
        self.assertEqual(replay["controls"], dict(kinetic=[[1, 1, -1, -1], [0, 2, -2, 0]],
                                                  charge=[[0, 1]*2]*2, spin=[[-2, 0]*2]*2,
                                                  current=[[3, 1]*2]*2))
        log.write_text(timed)
        counters = dict(settings, trace=False, counters_only=True)
        recorded = chain_reports(work, 2, **counters)
        self.assertEqual(set(recorded), {"seeds", "steps", "walkers"})
        for result in (replay, recorded):
            self.assertEqual([s["control_means"] for s in result["steps"]],
                             [dict(kinetic=k, charge=.5, spin=-1, current=2) for k in (1, -1)])
            self.assertEqual([s["accepted_by_chain"] for s in result["steps"]], [[2, 3]]*2)
            self.assertEqual([s["walkers"]["kinetic"] for s in result["steps"]], [[2, 2], [-2, -2]])
            # Both bins add up for each walker.
            self.assertEqual(result["walkers"], dict(
                visits=4, doubles=[2, 2], staggered2=[40, 40], energy=[-14, -14],
                kinetic=[0, 0], charge=[2, 2], spin=[-4, -4], current=[8, 8]))
        # An original-stream control has no mixed-proposal record.
        plain = header.splitlines(True)[0].replace("proposals=18", "proposals=24")
        log.write_text(traced.replace(header, plain))
        self.assertEqual(chain_reports(work, 2, square=2, control=True)["controls"], replay["controls"])
        log.write_text(timed)
        for change in (dict(control=False, square=None), dict(square=None), dict(counters_only=False)):
            with self.assertRaises(ValueError):
                chain_reports(work, 2, **dict(counters, **change))
        for old, new in (("samples=4 kinetic", "samples=3 kinetic"), ("spin=-1", "spin=1e999"),
                         ("sr_rows=0", "sr_rows=2"), (means, ""), (means, means * 2),
                         # A timed run can still check every sum that enters a mean or a total.
                         ("charge=1 spin=-2", "charge=2 spin=-2"), ("accepted=3 doubles", "accepted=4 doubles"),
                         ("accepted=3 doubles", "accepted=10 doubles"), ("staggered2=20", "staggered2=21"),
                         ("staggered2=20", "staggered2=36"), ("doubles=1", "doubles=9"),
                         ("WALKER chain=1", "WALKER chain=0"), ("energy=-7", "energy=nan"),
                         (sums.splitlines(True)[1], "")):
            log.write_text(timed.replace(old, new, 1))
            with self.assertRaises(ValueError):
                chain_reports(work, 2, **counters)
        log.write_text(traced)
        with self.assertRaises(ValueError):
            chain_reports(work, 2, **counters)
        # Even an unrequested trace without its mean must not disappear.
        log.write_text("".join(line for line in traced.splitlines(True)
                               if not line.startswith("MVMC_CONTROL_MEAN")))
        with self.assertRaises(ValueError):
            chain_reports(work, 2, **dict(settings, control=False))
        for old, new in (("CONTROL chain=0", "CONTROL chain=1"), ("seed=31 kinetic", "seed=32 kinetic"),
                         ("charge=0,1", "charge=1"), ("spin=-2,0", "spin=nan,0"),
                         ("charge=0,1", "charge=0,1e999"), ("kinetic=-2,0", "kinetic=-2,1"),
                         ("current=3,1", "current=3,2"), ("current=4", "current=5"),
                         ("charge=5e-1", "charge=0.5000000000000001"),
                         ("MVMC_CONTROL chain=1", "unused"), (means, ""),
                         # Every walker sum must reproduce its trace exactly.
                         ("doubles=1 staggered2", "doubles=2 staggered2"), ("staggered2=20", "staggered2=24"),
                         ("energy=-7", "energy=-7.000000000000001"), ("energy=-4,-3", "energy=-4,-2"),
                         ("accepted=2 doubles=1", "accepted=3 doubles=1"), ("doubles=0,1", "doubles=1,1")):
            log.write_text(traced.replace(old, new, 1))
            with self.assertRaises(ValueError):
                chain_reports(work, 2, **settings)
        with patch.dict("os.environ", MVMC_CHAIN_CONTROL="1", clear=True):
            with self.assertRaisesRegex(ValueError, "MVMC_CHAIN_CONTROL"):
                require_cuda_unset()

    def test_chain_reports(self):
        from chain_analysis import summarize_chains
        from device_cg import selection
        from regression import chain_reports
        work = self.workspace()
        args = SimpleNamespace(samples=4, threads=1, blas_threads=1, sr=False)
        plan = selection(8, False, gram=args, chains=2)
        case, pairs = self.device_pairs(plan)
        seed, = case["seeds"]
        fields = dict(case["fields"], RndSeed=seed, Nsite=64)
        (work / "modpara.def").write_text("".join(f"{k} {v}\n" for k, v in fields.items()))
        log = work / "run.log"
        records = "".join(
            f"MVMC_CHAINS backend=cuda chains=2 samples=4 warmup={warm} proposals={trials} "
            f"accepted=5 refreshes=2 green=2 sr_rows=0 h2d=100 d2h=50\n"
            f"MVMC_SERIES chain=0 seed={seed} accepted=2 energy=-3,-2\n"
            f"MVMC_SERIES chain=1 seed={seed + 1} accepted=3 energy=-2,-1\n"
            for warm, trials in [(32, 4352), (1, 384)])
        for old, new in [("4352", "4351"), ("warmup=1", "warmup=2"), ("chain=1", "chain=0"),
                         (f"seed={seed}", "seed=1"), ("accepted=2", "accepted=1"),
                         ("-3,-2", "-3"), ("-3,-2", "-3,nan"), ("cuda", "cpu"),
                         ("refreshes=2", "refreshes=0"), ("h2d=100", "h2d=0"),
                         ("d2h=50", "d2h=0")]:
            log.write_text(records.replace(old, new, 1))
            with self.assertRaises(ValueError):
                chain_reports(work, 2)
        first, last = records.rsplit("h2d=100", 1)
        log.write_text(first + "h2d=0" + last)
        self.assertEqual(chain_reports(work, 2)["steps"][1]["h2d"], 0)
        log.write_text(first.replace("cuda", "fallback", 1).replace("h2d=100 d2h=50", "h2d=0 d2h=0")
                       + "h2d=0" + last)
        with self.assertRaises(ValueError):
            chain_reports(work, 2)
        for arm, body in [("candidate", records), ("base", records.replace("cuda", "cpu")
                          .replace("h2d=100 d2h=50", "h2d=0 d2h=0"))]:
            log.write_text(body)
            for pair in pairs:
                # Four retained samples per walker cannot establish mixing.
                tool = "unused" if pair["round"] == 0 else None
                data = chain_reports(work, 2, series_tool=tool)
                pair[arm].update(chains=data, counters_id="same")
                pair[arm]["acceptance"].update(steps=2, moves={"hop": {"trials": 4736}})
        summary = summarize_chains(plan, pairs)
        self.assertEqual((summary["wall_ratio"], summary["device_steps"]), (2, 12))
        self.assertEqual(summary["arms"]["candidate"]["chains"]["samples"], 48)
        precision = summary["precision"]["candidate"]
        self.assertEqual((precision["n"], precision["per_chain"][0]["n"]), (2, 4))
        self.assertIsNone(precision["seconds_times_se_squared"])
        self.assertNotIn("target", precision)
        with patch.dict(case, targets={"energy": 1.0}):
            held = summarize_chains(plan, pairs)
            self.assertEqual(held["status"], "inconclusive")
            self.assertIsNone(held["precision"]["candidate"]["reached"])
            self.assertIsNone(held["precision"]["base"]["measured_seconds"])
            self.assertEqual(held["wall_ratio"], 2)
        with patch.dict(case, all_one_body=True):
            with self.assertRaisesRegex(ValueError, "workload"):
                summarize_chains(plan, pairs)
            full = deepcopy(pairs)
            for pair in full:
                for arm in ("base", "candidate"):
                    for step in pair[arm]["chains"]["steps"]:
                        step["green"] = 2 * 64**2 + 1
            self.assertTrue(summarize_chains(plan, full)["all_one_body"])
        row = pairs[0]["candidate"]["chains"]["steps"][0]
        for edit in (dict(backend="fallback"), dict(accepted_by_chain=[3, 2])):
            with patch.dict(row, edit):
                self.assertIsNone(summarize_chains(plan, pairs)["wall_ratio"])
        with patch.dict(row, green=0):
            with self.assertRaisesRegex(ValueError, "workload"):
                summarize_chains(plan, pairs)
        pairs[-1]["candidate"]["chains"]["energy"][0][1] += 0.1
        self.assertIsNone(summarize_chains(plan, pairs)["wall_ratio"])

        # Optimization steps use different wave functions and cannot be pooled.
        case["stage"] = "optimization"
        case["fields"].update(NVMCCalMode=0, NSROptItrStep=2)
        for pair in pairs:
            pair["trajectory"] = {"matches": True}
            for arm in ("base", "candidate"):
                pair[arm]["sr"] = {}
                for step in pair[arm]["chains"]["steps"]:
                    step.update(green=0, sr_rows=6177)
        pairs[-1]["candidate"]["chains"]["energy"][0][1] = -2
        result = summarize_chains(plan, pairs)
        self.assertNotIn("precision", result)
        self.assertEqual(result["convergence"], "undetermined")
        self.assertEqual(result["wall_ratio"], 2)

    def test_validation_panel_inputs(self):
        from chain_precision import (QUANTITIES, panel_settings, panel_values, walker_counts,
                                     _window_means)
        from control_variates import CONTROLS, adjust_observables, cross_fit
        args = SimpleNamespace(seed=292, chains=8, control_chains=None, visits=[32, 16],
                               validation_panel=(4, 2), controls=True)
        self.assertEqual(panel_settings(args), dict(blocks=4, extra=2, stride=8))
        self.assertEqual(walker_counts(8), dict(base=8, candidate=8))
        self.assertEqual(walker_counts(8, 12), dict(base=12, candidate=8))
        # Blocks step by the larger of the two walker counts.
        for control, stride in ((12, 12), (6, 8), (8, 8)):
            wider = SimpleNamespace(**dict(vars(args), control_chains=control))
            self.assertEqual(panel_settings(wider)["stride"], stride)
        for change in (dict(controls=False), dict(seed=2**31-31), dict(validation_panel=(1, 2)),
                       dict(validation_panel=(4, 0)), dict(visits=[32, 15]),
                       dict(seed=2**31-40, control_chains=12)):
            with self.assertRaises(ValueError):
                panel_settings(SimpleNamespace(**dict(vars(args), **change)))
        panel_settings(SimpleNamespace(**dict(vars(args), seed=2**31-40)))
        self.assertIsNone(panel_settings(SimpleNamespace(**dict(vars(args), validation_panel=None))))
        values = np.arange(8*18.).reshape(8, 18)
        means, ratios = _window_means(dict(main=dict(value=values[:, :-2]), late=dict(value=values[:, 2:])))
        np.testing.assert_equal(means["main"]["value"], values[:, :-2].mean(axis=1))
        np.testing.assert_equal(means["late"]["value"], values[:, 2:].mean(axis=1))
        self.assertEqual(ratios["late"], ratios["main"])

        # Eight walkers, eighteen visits and four sites. Each window is
        # adjusted with slopes fitted on its own walker means.
        rng = np.random.default_rng(5)
        controls = {c: rng.standard_normal((8, 18)) for c in CONTROLS}
        energy = 4 * (rng.standard_normal((8, 18)) + controls["kinetic"])
        history = dict(seeds=list(range(292, 300)), energy=energy.tolist(), controls=controls,
                       double_occupancy=(.25 + .125 * controls["charge"]).tolist(),
                       staggered_z2=rng.random((8, 18)).tolist())
        raw = dict(energy_per_site=energy / 4, double_occupancy=np.asarray(history["double_occupancy"]),
                   staggered_z2=np.asarray(history["staggered_z2"]))
        totals = {q: float(v.mean()) for q, v in raw.items()}
        plain = panel_values(history, 4, totals, 2, False)
        self.assertEqual(set(plain), {"base"})
        np.testing.assert_equal(plain["base"]["late"]["staggered_z2"], raw["staggered_z2"][:, 2:])
        both = panel_values(history, 4, totals, 2, True)
        self.assertEqual(set(both), {"raw", "candidate"})
        np.testing.assert_equal(both["raw"]["main"]["energy_per_site"], raw["energy_per_site"][:, :-2])
        for label, window in (("main", slice(None, -2)), ("late", slice(2, None))):
            cut = {k: v[:, window] for k, v in {**raw, **controls}.items()}
            fit = cross_fit({k: v.mean(axis=1) for k, v in cut.items()}, history["seeds"])
            expected = adjust_observables({q: cut[q] for q in QUANTITIES}, {c: cut[c] for c in CONTROLS},
                                          history["seeds"], fit)
            for q in QUANTITIES:
                np.testing.assert_equal(both["candidate"][label][q], expected[q])
            # The exact double occupancy relation leaves no walker scatter.
            np.testing.assert_allclose(both["candidate"][label]["double_occupancy"], .25, atol=1e-12)
        self.assertFalse(np.array_equal(both["candidate"]["main"]["energy_per_site"][:, 2:],
                                        both["candidate"]["late"]["energy_per_site"][:, :-2]))
        with self.assertRaises(ValueError):
            panel_values(history, 4, dict(totals, energy_per_site=totals["energy_per_site"] + 1), 2, True)

    def test_control_fit_resume_without_refitting(self):
        from chain_precision import QUANTITIES, _control_record, _observer
        from control_variates import CONTROLS, adjust_means, cross_fit
        from diagnose import walker_means
        work = self.workspace()
        with self.assertRaises(ValueError):
            _observer(work)
        path = work / "fit.json"
        rng = np.random.default_rng(3)
        seeds = list(range(31, 39))
        sums = dict(visits=16, doubles=rng.integers(0, 32, 8).tolist(),
                    staggered2=(4 * rng.integers(0, 64, 8)).tolist(),
                    **{key: rng.standard_normal(8).tolist() for key in ("energy", *CONTROLS)})
        history = dict(seeds=seeds, walkers=sums)
        first = _control_record(path, history, 4, False)
        means = walker_means(history, 4)
        self.assertEqual(means["double_occupancy"].tolist(), [d / 64 for d in sums["doubles"]])
        self.assertEqual(means["staggered_z2"].tolist(), [m / 1024 for m in sums["staggered2"]])
        self.assertEqual(means["energy_per_site"].tolist(), [e / 64 for e in sums["energy"]])
        self.assertEqual(means["spin"].tolist(), [c / 16 for c in sums["spin"]])
        fit = cross_fit(means, seeds)
        self.assertEqual(first["fit"], fit)
        adjusted = adjust_means(means, seeds, fit)
        for q in QUANTITIES:
            self.assertAlmostEqual(first["adjusted"][q]["mean"], adjusted[q].mean(), places=14)
            self.assertAlmostEqual(first["adjusted"][q]["se"], adjusted[q].std(ddof=1) / 8**.5, places=14)
        self.assertGreater(first["fit_seconds"], 0)
        # A replay keeps the recorded slopes and cost.
        with patch("chain_precision.cross_fit", side_effect=AssertionError):
            self.assertEqual(_control_record(path, history, 4, True), first)
            with self.assertRaises(ValueError):
                _control_record(path, dict(history, seeds=list(range(21, 29))), 4, True)

    def test_panel_links_stored_control(self):
        from campaign import finish
        from chain_precision import QUANTITIES, stored_control, validate_panel
        from provenance import encoded
        from run_checkpoint import Journal, exclusive
        args = SimpleNamespace(seed=200, chains=8, size=4)
        targets = dict.fromkeys(QUANTITIES, 1.)
        live = []

        def trial(args, template, build, arm, work, policy, replay, traced, *, traces):
            seed = int((template / "modpara.def").read_text().split()[1])
            if not replay:
                live.append(work.name)
                work.mkdir()
                (work / "run.log").write_text(f"{build} {seed}")
            traces.update(seeds=list(range(seed, seed + 8)), text=(work / "run.log").read_text())
            return dict(placement={}, counters=dict(accepted=seed), means=dict.fromkeys(QUANTITIES, 0.))

        def values(history, sites, means, extra, controls):
            stream = np.random.default_rng(len(history["text"]) * history["seeds"][0])
            window = {k: {q: stream.normal(size=(8, 4)) for q in QUANTITIES} for k in ("main", "late")}
            return dict(raw=window, candidate=window) if controls else dict(base=window)

        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            templates = {k: root / f"template-{k}" for k in ("base", "candidate")}
            for path in templates.values():
                path.mkdir()
                (path / "modpara.def").write_text("RndSeed 200\n")

            def panel(name, candidate, control=None, blocks=4, **changes):
                case = dict(size=4, seed=200, chains=8, threads=1, warmup=1, visits=dict(base=4, candidate=4),
                            targets=targets, files=dict(base=dict(a="1"), candidate=dict(a="2")),
                            controls="leave-one-walker-out", panel=dict(blocks=blocks, extra=1, stride=8))
                case.update(changes)
                builds = dict(base="control", candidate=candidate)
                plan = dict(suite="chain-panel", cases=[case], policy={}, builds=builds,
                            started="2026-01-01T00:00:00+00:00")
                stored = stored_control(control, plan) if control else None
                out = root / name
                out.mkdir()
                live.clear()
                with (exclusive(out, False), patch("chain_precision._trial", trial),
                      patch("chain_precision.panel_values", values)):
                    journal = Journal(out, plan, False)
                    result = validate_panel(args, plan, builds, templates, out, journal, stored)
                    journal.finish()
                    finish(out, plan)
                return result

            first = panel("first", "old")
            self.assertEqual(len(live), 8)
            second = panel("second", "newer", root / "first")
            # The control runs once and every candidate block is measured.
            self.assertEqual(live, ["block-0-base"] + [f"block-{i}-candidate" for i in range(4)])
            for i in range(1, 4):
                self.assertTrue((root / f"second/block-{i}-base/run.log").samefile(
                    root / f"first/block-{i}-base/run.log"))
            for q in QUANTITIES:
                arms = [r["assessment"]["quantities"][q]["arms"] for r in (first, second)]
                self.assertEqual(encoded(arms[0]["base"]), encoded(arms[1]["base"]))
                self.assertNotEqual(encoded(arms[0]["candidate"]), encoded(arms[1]["candidate"]))
            panel("shorter", "newer", root / "second", blocks=2)
            for change in (dict(blocks=5), dict(threads=2), dict(warmup=2), dict(visits=dict(base=8, candidate=4)),
                           dict(files=dict(base=dict(a="3"), candidate=dict(a="2"))), dict(control_chains=6)):
                with self.assertRaisesRegex(ValueError, "another control"):
                    panel("rejected", "newer", root / "first", **change)
            # A control that the device no longer reproduces stops at the first block.
            with patch.object(np.random, "default_rng", lambda seed, make=np.random.default_rng: make(seed + 1)):
                with self.assertRaisesRegex(ValueError, "differs from the stored panel"):
                    panel("drifted", "newer", root / "first")
            (root / "first/block-2-base/run.log").write_text("control 999")
            with self.assertRaisesRegex(ValueError, "Changed stored control"):
                panel("damaged", "newer", root / "first")

    def test_panel_warning_overlap(self):
        from panel_diagnostics import _counts
        records = [dict(flags=dict(raw=dict(main=dict(spin=[1, 2]), late=dict(spin=[2, 3])))),
                   dict(flags=dict(raw=dict(main=dict(spin=[4]), late=dict(spin=[]))))]
        self.assertEqual(_counts(records, "raw", "spin"), dict(main=3, late=2, both=1))

    def test_control_fit_charge(self):
        from chain_precision import QUANTITIES, summarize
        args = SimpleNamespace(chains=8, control_chains=None, visits=[16, 16], seed=200, controls=True,
                               size=4, local_parts=8, repeats=2)
        targets = dict.fromkeys(QUANTITIES, .1)
        stats = dict(seeds=list(range(200, 208)), observables={
            q: dict(mean=0., per_chain=[dict(mean=0., seed=s, late_minus_early=0.) for s in range(200, 208)],
                    between_chain_se=.08, within_chain_se=.07, structural=[],
                    tests=dict(mean_half_shift=.5, extreme_mean=.5, extreme_shift=.5))
            for q in QUANTITIES})
        means = dict.fromkeys(QUANTITIES, 0.)
        controls = dict(kinetic=0., charge=0., spin=0., current=0.)
        fit = dict(seeds=stats["seeds"])
        mixed = dict(deepcopy(stats), adjusted=deepcopy(stats), control_means=controls, fit=fit,
                     correction_check=dict(structural=[], tests=dict.fromkeys(QUANTITIES, .5)))
        trial = dict(means=means, counters=dict(control_means=controls))
        estimate = {q: dict(mean=0., se=.08) for q in QUANTITIES}
        # Each repeated estimate pays for its own fit.
        pairs = [dict(base=dict(trial, cost=dict(wall_seconds=8., max_rss_bytes=40)),
                      candidate=dict(trial, cost=dict(wall_seconds=2., max_rss_bytes=50),
                                     fit=fit, adjusted=estimate, fit_seconds=cost))
                 for cost in (.5, 1.5)]

        def replay(pairs=pairs, args=args, base=stats):
            with patch("chain_precision.chain_ensemble", side_effect=[base, mixed]) as ensemble:
                result = summarize(args, Path("."), Path("."), targets, pairs)
            self.assertIsNone(ensemble.call_args_list[0].kwargs["fit"])
            self.assertIs(ensemble.call_args_list[1].kwargs["fit"], fit)
            result["walkers"] = [call.args[1] for call in ensemble.call_args_list]
            return result
        result = replay()
        self.assertEqual(result.pop("walkers"), [8, 8])
        # A control with six walkers of its own is compared as an independent sample.
        fewer = deepcopy(stats)
        fewer["seeds"] = stats["seeds"][:6]
        for item in fewer["observables"].values():
            item["per_chain"] = [dict(row, mean=(-1.)**i) for i, row in enumerate(item["per_chain"][:6])]
        for item in (*mixed["observables"].values(), *mixed["adjusted"]["observables"].values()):
            for i, row in enumerate(item["per_chain"]):
                row["mean"] = .5 * (-1.)**i
        uneven = replay(args=SimpleNamespace(**dict(vars(args), control_chains=6)), base=fewer)
        self.assertEqual(uneven.pop("walkers"), [6, 8])
        self.assertEqual((uneven["status"], uneven["significance"]["tests"]), ("reached", 36))
        for check in (uneven["paired_check"], uneven["arms"]["candidate"]["paired_check"]):
            self.assertEqual([item["n"] for item in check["quantities"].values()], [[6, 8]] * 3)
            self.assertEqual(set(check["tests"].values()), {1.})
        for item in (*mixed["observables"].values(), *mixed["adjusted"]["observables"].values()):
            for row in item["per_chain"]:
                row["mean"] = 0.
        self.assertFalse(result["fixed_visits"])
        self.assertEqual(result["arms"]["candidate"]["time"]["values"], [2.5, 3.5])
        self.assertEqual(result["qualified_budget_ratio"], 8 / 3)
        self.assertEqual(result["arms"]["candidate"]["rss"]["median"], 50)
        self.assertEqual(result["arms"]["candidate"]["production_time"]["median"], 2)
        self.assertEqual(result["arms"]["candidate"]["fit_seconds"]["median"], 1)
        self.assertEqual(result["arms"]["candidate"]["adjusted_se"], dict.fromkeys(QUANTITIES, .08))
        self.assertNotIn("fit_seconds", result["arms"]["base"])
        # Thirty calibrated tests: nine for each set of walkers and three corrections.
        # Constant walkers leave no reversal test and no paired shift.
        self.assertEqual((result["status"], result["reasons"], result["local_warnings"]),
                         ("reached", [], []))
        self.assertEqual(result["significance"]["tests"], 30)
        # A reason that holds without a test stops the comparison at once.
        for record, label in ((stats, "base"), (mixed, "Unadjusted"), (mixed["adjusted"], "candidate")):
            record["observables"]["staggered_z2"]["structural"] = ["drift"]
            held = replay()
            self.assertIsNone(held["qualified_budget_ratio"])
            self.assertIn(f"{label} staggered_z2: drift", held["reasons"])
            self.assertEqual(label != "Unadjusted", f"{label} Unresolved or excessive uncertainty "
                             "in staggered_z2" in held["reasons"])
            record["observables"]["staggered_z2"]["structural"] = []
        mixed["correction_check"]["structural"] = ["drift"]
        self.assertEqual(replay()["reasons"], ["drift"])
        mixed["correction_check"]["structural"] = []
        # One test beyond three sigma decides nothing among thirty. It
        # decides once it stays beyond that level after allowing for all.
        from diagnose import SIGNIFICANCE
        for record, name in ((stats["observables"]["energy_per_site"], "base.energy_per_site.extreme_mean"),
                             (mixed["observables"]["double_occupancy"],
                              "unadjusted.double_occupancy.extreme_mean"),
                             (mixed["adjusted"]["observables"]["staggered_z2"],
                              "candidate.staggered_z2.extreme_mean"),
                             (mixed["correction_check"], "correction.energy_per_site")):
            values = record["tests"]
            key = name.rsplit(".", 1)[1]
            values[key] = SIGNIFICANCE / 29
            held = replay()
            self.assertEqual((held["status"], held["local_warnings"]), ("reached", [name]))
            self.assertEqual(held["qualified_budget_ratio"], 8 / 3)
            values[key] = SIGNIFICANCE / 31
            held = replay()
            self.assertEqual(held["reasons"], [f"{name} exceeds the family-wise three-sigma level"])
            self.assertEqual(held["significance"]["smallest"], name)
            self.assertIsNone(held["qualified_budget_ratio"])
            self.assertIsNone(held["paired_timing"])
            values[key] = .5
        # The traced replay and every repeat must describe the same estimate.
        for key, value in (("fit", dict(seeds=[1])), ("adjusted", {q: dict(mean=1., se=.08) for q in QUANTITIES})):
            changed = [pairs[0], dict(pairs[1], candidate=dict(pairs[1]["candidate"], **{key: value}))]
            with self.assertRaises(ValueError):
                replay(changed)
        shifted = {q: dict(mean=1., se=.08) for q in QUANTITIES}
        with self.assertRaises(ValueError):
            replay([dict(p, candidate=dict(p["candidate"], adjusted=shifted)) for p in pairs])
        mixed["control_means"] = dict(controls, charge=1.)
        with self.assertRaises(ValueError):
            replay()

    def test_joint_precision(self):
        from chain_precision import assess, QUANTITIES
        targets = dict.fromkeys(QUANTITIES, .1)
        items = {k: dict(between_chain_se=.06, within_chain_se=.08, structural=[]) for k in targets}
        stats = dict(observables=items)
        measured = assess(stats, targets, 5)
        self.assertEqual(measured["measured_seconds"], 5)
        self.assertAlmostEqual(measured["quantities"]["staggered_z2"]["projected_seconds"], 3.2)
        for key in targets:
            # A reason beyond the calibrated tests leaves the error unresolved.
            for change in (dict(between_chain_se=None), dict(between_chain_se=.11),
                           dict(within_chain_se=None), dict(within_chain_se=.11),
                           dict(structural=["drift"])):
                changed = dict(items)
                changed[key] = dict(items[key], **change)
                held = assess(dict(stats, observables=changed), targets, 5)
                self.assertIsNone(held["measured_seconds"])
                self.assertEqual(held["reasons"], [f"Unresolved or excessive uncertainty in {key}"])
                self.assertEqual(held["status"], "inconclusive")

    def test_chain_energy_target(self):
        from chain_analysis import energy_precision
        policy = recipe("v2", "large")["policy"]
        n = policy["minimum_replicas"]
        report = dict(seeds=list(range(n)), ordered=[
            dict(mean=i % 2, n=100, se=0.6, status="estimated", reasons=[]) for i in range(n)])
        reached = energy_precision(report, 2, policy, True, 0.2)
        self.assertTrue(reached["reached"])
        self.assertEqual(reached["measured_seconds"], 2)
        missed = energy_precision(report, 2, policy, True, 0.1)
        self.assertFalse(missed["reached"])
        self.assertIsNone(missed["measured_seconds"])
        self.assertGreater(missed["projected_seconds"], 2)
        self.assertEqual(reached["seconds_times_se_squared"], missed["seconds_times_se_squared"])
        invalid = energy_precision(report, 2, policy, False, 0.2)
        self.assertIsNone(invalid["projected_seconds"])
        self.assertIsNone(invalid["reached"])

    def test_chain_advantage(self):
        from chain_pilot import advantage, rank_teams
        timings = []
        for n, times in ((2, (0.1, 7, 8, 9)), (4, (90, 6, 5, 7))):
            for r, value in enumerate(times, -1):
                cost = dict(status="completed", exit_code=0, wall_seconds=value, max_rss_bytes=64)
                timings.append(dict(threads=n, round=r, cpu=dict(cost=cost, placement=n)))
        best, table = rank_teams([2, 4], timings)
        self.assertEqual(best, 4)
        pilot = table["4"]["wall"]["median"]
        self.assertEqual(pilot, 6)
        cpu = dict(se=0.1, target=0.15, reached=True, seconds_times_se_squared=0.08)
        gpu = dict(cpu, seconds_times_se_squared=0.04)
        paired = dict(candidate_over_base=[0.5]*6)
        trial = dict(reasons=[], precision=dict(base=cpu, candidate=gpu),
                     arms=dict(base=dict(wall_seconds=8), candidate=dict(wall_seconds=4)),
                     time_check=paired, wall_ratio=2)
        ok = advantage(trial, pilot)
        self.assertTrue(ok["gpu_advantage"])
        self.assertAlmostEqual(ok["conservative_precision_ratio"], 1.5)
        self.assertFalse(advantage(trial, 4)["gpu_advantage"])
        for section, key, value in ((gpu, "reached", None), (gpu, "seconds_times_se_squared", 0.07),
                                    (paired, "candidate_over_base", [0.5]*5 + [1.01]),
                                    (trial, "reasons", ["Incomplete chain offload"])):
            with patch.dict(section, {key: value}):
                self.assertFalse(advantage(trial, pilot)["gpu_advantage"])

    def test_chain_matrix(self):
        from device_cg import selection
        from observables import measure_series
        args = SimpleNamespace(samples=256, threads=2, blas_threads=1, sr=False)

        def choose(**edits):
            with patch.dict(vars(args), edits):
                return selection(4, False, gram=args, chains=16)

        default = choose()
        self.assertEqual(default, choose(energy_se=None, all_one_body=False))
        plan = choose(all_one_body=True)
        target = choose(all_one_body=True, energy_se=0.25)
        self.assertEqual(len({p["recipe_id"] for p in (default, plan, target)}), 3)
        self.assertEqual(target["cases"][0]["targets"]["energy"], 0.25)
        for bad in (0, -1, float("inf"), float("nan")):
            with self.assertRaises(ValueError):
                choose(energy_se=bad)
        for option in (dict(all_one_body=True), dict(energy_se=1)):
            with self.assertRaises(ValueError):
                choose(sr=True, **option)

        case, = plan["cases"]
        rows = green_requests(case)
        self.assertEqual(rows["density"], [case["density"]])
        self.assertEqual(len(rows["green"]), 512)
        self.assertEqual(len(set(map(tuple, rows["green"]))), 512)
        self.assertTrue(all(0 <= i < 16 and 0 <= j < 16 and s == t in (0, 1)
                            for i, s, j, t in rows["green"]))
        work = self.workspace()
        out = work / "output"
        out.mkdir()
        for number in ("001", "002"):
            (out / f"zvo_out_{number}.dat").write_text("-1 0 1 0 0 0\n")
            for stem, key in (("cisajs", "green"), ("cisajscktalt", "density")):
                np.savetxt(out / f"zvo_{stem}_{number}.dat", [r + [0, 0] for r in rows[key]])
        arrays = {}
        measure_series(case, work, None, None, arrays, False)
        original = arrays["green_002.dat"]
        self.assertEqual(original.shape, (512, 6))
        changed = original.copy()
        changed[-1, -1] = 0.01
        self.assertGreater(agree({"g": original}, {"g": changed}, plan["policy"])["g"]["tolerance_fraction"], 1)
        for damaged in (original[:-1], original[::-1], np.vstack((original[:-1], original[0]))):
            np.savetxt(out / "zvo_cisajs_002.dat", damaged)
            with self.assertRaisesRegex(ValueError, "green operators"):
                measure_series(case, work, None, None, {}, False)

    def test_cuda_sr_fixed_work(self):
        from device_cg import selection, summarize
        for size, suite in ((6, "standard"), (8, "large")):
            self.assertEqual(selection(size, False)["recipe_id"], digest(recipe("v2", suite)))
        plan = selection(12, True)
        case, pairs = self.device_pairs(plan)
        self.assertEqual(case["fields"]["NSRCG"], 2)
        self.assertEqual(case["standard"]["nelec"], 144)
        self.assertEqual(plan["suite"], "cuda-sr")
        for pair in pairs:
            pair["trajectory"] = {"matches": True}
            pair["base"].update(cuda_sr=dict(mode="unreported"), sr={})
            steps = [dict(result="device", scaled=1, parts=1, residual=1e-13) for _ in range(3)]
            pair["candidate"].update(cuda_sr=dict(device_steps=3, cg=dict(failed_or_retried=0),
                                                  steps=steps), sr={})
        report = summarize(plan, pairs)
        self.assertEqual((report["wall_ratio"], report["device_steps"]), (2, 18))
        self.assertEqual(report["arms"]["candidate"]["placement"]["gpu_count"], 1)
        self.assertEqual(case["placement"]["gpu_count"], 0)
        self.assertEqual(report["outcomes"], {"device": 18})
        self.assertEqual(report["max_device_residual"], 1e-13)
        with self.assertRaisesRegex(ValueError, "preconditioner"):
            with patch.dict(steps[-1], scaled=0):
                summarize(plan, pairs)
        for data, field, value in ((pairs[0]["candidate"]["cuda_sr"], "device_steps", 0),
                                   (pairs[1]["trajectory"], "matches", False),
                                   (pairs[2]["errors"]["moments"], "tolerance_fraction", 2)):
            old, data[field] = data[field], value
            held = summarize(plan, pairs)
            self.assertIsNone(held["wall_ratio"])
            self.assertEqual(held["status"], "inconclusive")
            data[field] = old
        with self.assertRaises(ValueError):
            summarize(plan, pairs[:-1])

        # A successful sample-space solve can still use CPU fallback.
        options = SimpleNamespace(samples=4096, threads=4, blas_threads=8)
        gram = selection(16, True, gram=options)
        large, = gram["cases"]
        self.assertEqual((large["expect"]["NPara"], large["fields"]["NVMCSample"],
                          large["threads"], gram["policy"]["blas_threads"]), (98432, 4096, 4, 8))
        self.assertNotEqual(gram["recipe_id"], plan["recipe_id"])
        plan["cuda_gram"] = True
        for pair in pairs:
            for arm, backend in (("base", "cpu"), ("candidate", "device")):
                rows = [dict(gram=backend, method="sample", order=case["fields"]["NVMCSample"],
                             gram_seconds=0.25, workspace_bytes=256, residual=1e-13)
                        for _ in range(3)]
                pair[arm]["solver"] = dict(gram_steps=rows)
        report = summarize(plan, pairs)
        self.assertEqual(report["arms"]["candidate"]["gram_seconds"]["median"], 0.75)
        self.assertEqual(report["device_steps"], 18)
        self.assertEqual(report["wall_ratio"], 2)
        with patch.dict(rows[0], order=2 * case["fields"]["NVMCSample"]):
            self.assertIsNone(summarize(plan, pairs)["wall_ratio"])
        pairs[0]["candidate"]["solver"]["gram_steps"][0]["gram"] = "fallback"
        self.assertIsNone(summarize(plan, pairs)["wall_ratio"])
        pairs[-1]["candidate"]["solver"] = {}
        self.assertEqual(summarize(plan, pairs)["device_steps"], 15)

    def test_hop_phases(self):
        from device_cg import hop_steps, selection, summarize
        def record(mode):
            data = dict(mode="MVMC_CUDA_HOPS")
            for phase in ("sample", "measure"):
                use_gpu = mode in ("both", phase)
                row = dict(calls=3, host=0 if use_gpu else 3, fallback=0,
                           device=3 if use_gpu else 0, terms=3, skipped=1, workspace_bytes=64 if use_gpu else 0)
                data[phase] = [row]
            return dict(hops=data)

        for mode in ("sample", "measure", "both"):
            pair = dict(base=record("cpu"), candidate=record(mode))
            spec = dict(phase=mode, control="ordered")
            self.assertEqual(hop_steps(pair, spec, 1), 1)
            pair["base"]["hops"]["sample"][0]["terms"] += 1
            self.assertEqual(hop_steps(pair, spec, 1), 0)
            spec["control"] = "native"
            with self.assertRaises(ValueError):
                hop_steps(pair, spec, 1)
            pair["base"]["hops"] = dict(mode="unreported")
            self.assertEqual(hop_steps(pair, spec, 1), 1)
            phase = "measure" if mode == "both" else mode
            pair["candidate"]["hops"][phase][0].update(device=2, fallback=1)
            self.assertEqual(hop_steps(pair, spec, 1), 0)

        options = SimpleNamespace(samples=4, threads=1, blas_threads=1,
                                  phase="both", fixed=True, control="native")
        plan = selection(12, True, gram=options)
        self.assertNotIn("cuda_gram", plan)
        self.assertNotIn("cuda_sr", plan)
        case, pairs = self.device_pairs(plan)
        self.assertEqual((case["expect"]["NQPFull"], case["standard"]["nelec"]), (4, 144))
        for pair in pairs:
            gpu = record("both")["hops"]
            for phase in ("sample", "measure"):
                gpu[phase] *= case["fields"]["NDataQtySmp"]
            pair["base"].update(hops=dict(mode="unreported"), counters_id="same")
            pair["candidate"].update(hops=gpu, counters_id="same")
        result = summarize(plan, pairs)
        self.assertEqual((result["wall_ratio"], result["device_steps"]), (2, 12))
        self.assertNotIn("reuses", result["arms"]["candidate"]["hops"]["sample"])
        for pair in pairs:
            for phase, uploads in (("sample", 1), ("measure", 3)):
                for row in pair["candidate"]["hops"][phase]:
                    row.update(inverse_uploads=uploads, inverse_bytes=32 * uploads,
                               reuses=3 - uploads, h2d_calls=uploads, h2d_bytes=48 * uploads,
                               d2h_calls=3, d2h_bytes=48, blocking_copies=3)
        totals = summarize(plan, pairs)["arms"]["candidate"]["hops"]
        self.assertEqual(totals["sample"]["reuses"], 24)
        self.assertEqual(totals["measure"]["inverse_bytes"], 12 * 3 * 32)
        old = record("both")["hops"]["sample"][0]
        with patch.dict(pairs[0]["candidate"]["hops"]["sample"][0], old, clear=True):
            with self.assertRaisesRegex(ValueError, "mixed CUDA hop transfer"):
                summarize(plan, pairs)
        # A previous build can lack telemetry. Both solver processes
        # must still offload exactly the requested work in every bin.
        plan["previous"] = dict(revision="b"*40)
        plan["hops"]["control"] = "previous"
        for pair in pairs:
            control = record("both")["hops"]
            for phase in ("sample", "measure"):
                control[phase] *= case["fields"]["NDataQtySmp"]
            pair["base"]["hops"] = control
        earlier = summarize(plan, pairs)
        self.assertEqual(earlier["previous_revision"], "b"*40)
        self.assertEqual(earlier["arms"]["base"]["placement"]["gpu_count"], 1)
        self.assertNotIn("reuses", earlier["arms"]["base"]["hops"]["sample"])
        self.assertEqual(earlier["wall_ratio"], 2)
        with patch.dict(pairs[0]["base"]["hops"]["sample"][0], device=2, fallback=1):
            self.assertIsNone(summarize(plan, pairs)["wall_ratio"])
        pairs[0]["candidate"]["counters_id"] = "changed"
        self.assertIsNone(summarize(plan, pairs)["wall_ratio"])

    def test_candidate_options(self):
        options = ["spin", "sr-auto"]
        self.assertEqual(candidate_settings(options),
                         {"MVMC_COMPRESS_SPIN": "1", "MVMC_SR_SOLVER": "auto"})
        self.assertEqual(candidate_settings(["sr-auto-direct"]),
                         {"MVMC_SR_SOLVER": "auto-direct"})
        self.assertEqual(candidate_settings(["small-skew", "cg-panels"]),
                         {"MVMC_SMALL_SKEW": "1", "MVMC_CG_PANELS": "1"})
        self.assertEqual(candidate_settings(["no-reuse"]), {"MVMC_REUSE_MEASUREMENT": "0"})
        for methods in (["sr-sample", "sr-direct"], ["sr-auto", "sr-auto-direct"], ["reuse", "no-reuse"]):
            with self.assertRaises(ValueError):
                candidate_settings(methods)
        self.plan["candidate_options"] = options
        for trial in self.pairs:
            trial["candidate"]["options"] = options
        self.assertEqual(self.evaluate()["status"], "within_budget")
        for arm, changed in (("candidate", ["spin"]), ("base", ["reuse"])):
            trial = self.pairs[0][arm]
            trial["options"] = changed
            with self.assertRaisesRegex(ValueError, "Solver options"):
                self.evaluate()
            trial["options"] = options

    def test_time_and_precision(self):
        result = self.evaluate()
        self.assertEqual(result["status"], "within_budget")
        self.assertEqual(result["wall_ratio"], 2)
        observed = result["precision"]["candidate"]["energy"]
        self.assertEqual(observed["n"], 12)
        self.assertEqual(observed["measured_seconds"], 12)
        self.assertAlmostEqual(observed["projected_seconds"], 12 * (observed["se"] / 0.1)**2)
        self.block["targets"]["energy"] = 1e-8
        held = self.evaluate()
        self.assertEqual(held["status"], "inconclusive")
        self.assertIsNone(held["precision"]["base"]["energy"]["measured_seconds"])

    def test_constant_and_drifting_runs(self):
        for pair in self.pairs:
            pair["candidate"]["means"]["energy"] = 2
        self.assertEqual(self.evaluate()["status"], "inconclusive")
        for pair in self.pairs:
            pair["base"]["ordered"] = dict(energy=dict(n=32, status="inconclusive",
                reasons=["Unresolved drift"], effective_samples=None))
        held = self.evaluate()["precision"]["base"]["energy"]
        self.assertIsNone(held["measured_seconds"])
        self.assertIsNone(held["projected_seconds"])

    def test_replica_scatter(self):
        for pair in self.pairs:
            pair["candidate"]["ordered"] = dict(energy=dict(
                n=32, status="estimated", reasons=[], se=0.0001, effective_samples=16, tau_int=1))
        result = self.evaluate()
        energy = result["precision"]["candidate"]["energy"]
        self.assertEqual(energy["status"], "inconclusive")
        self.assertGreater(energy["se"], 3 * energy["within_chain_se"])
        self.assertIsNone(energy["measured_seconds"])
        self.assertIsNone(energy["projected_seconds"])

    def test_separate_sampling_trajectories(self):
        plan = recipe("v2", "mixing")
        block, = plan["cases"]
        block.update(inputs=self.block["inputs"], placement=self.block["placement"])
        self.assertEqual(block["seeds"], self.block["seeds"])
        bins = block["fields"]["NDataQtySmp"]
        for pair in self.pairs:
            del pair["errors"]
            pair["candidate"]["inversions"] = dict(attempts=40, accepted=4)
            for arm in ("base", "candidate"):
                data = pair[arm]
                data["acceptance"]["steps"] = bins
                value = data["means"]["energy"] + (0.1 if arm == "candidate" else 0)
                data["means"] = dict.fromkeys(block["targets"], value)
                data["ordered"] = dict.fromkeys(block["targets"], dict(
                    n=bins, status="estimated", reasons=[], se=0.1, effective_samples=64, tau_int=1))
                data["series"] = dict.fromkeys(block["targets"], [value - 0.1, value + 0.1]*(bins//2))
        row = evaluate(plan, block, self.pairs)
        self.assertEqual(row["status"], "inconclusive")
        self.assertNotIn("wall_ratio", row)
        self.assertEqual(row["arms"]["candidate"]["inversions"]["accepted"], 4*len(block["seeds"]))
        self.assertEqual(len(row["precision"]["base"]["density"]["bin_ranges"]), len(block["seeds"]))
        with self.assertRaisesRegex(KeyError, "errors"):
            self.evaluate()
        self.pairs[-1]["candidate"]["inversions"]["accepted"] = 41
        with self.assertRaisesRegex(ValueError, "mixing diagnostic"):
            evaluate(plan, block, self.pairs)

    def test_regression_with_unresolved_precision(self):
        self.block["targets"]["energy"] = 1e-8
        for pair in self.pairs:
            pair["candidate"]["cost"]["wall_seconds"] = 4
        result = self.evaluate()
        self.assertEqual(result["status"], "regression")
        self.assertEqual(result["holds"], ["precision"])
        self.assertIsNone(result["precision"]["candidate"]["energy"]["measured_seconds"])

    def test_benchmark_toolkit(self):
        from campaign import engine_files
        from provenance import ROOT, check_toolkit, read
        from results import dispersion
        directory = ROOT / "benchmarks"
        pin = read(directory / "speedup-toolkit.json")
        from install_tools import requirements
        self.assertTrue(requirements()[1].endswith("/" + pin["revision"] + ".zip"))
        self.assertEqual(engine_files()["speedup-toolkit"], digest(pin))
        current = dict(engine={"speedup-toolkit": digest(pin)})
        check_toolkit({}, {})
        check_toolkit(current, current)
        for mismatched in (({}, current), (current, {}), (dict(engine={"speedup-toolkit": None}),)):
            with self.assertRaisesRegex(ValueError, "Different benchmark toolkit"):
                check_toolkit(*mismatched)
        self.assertEqual(dispersion([0, 0, 1], stage=True),
                         dict(median=0, mad=0, values=[0, 0, 1]))
        with self.assertRaises(ValueError):
            dispersion([0, 1])
        with self.assertRaises(ValueError):
            dispersion([None, 1], stage=True)
        with self.assertRaisesRegex(ValueError, "Different benchmark toolkit"):
            replay(dict(self.plan, engine={"speedup-toolkit": "0" * 64}), [])
        self.assertEqual(list(opportunities(self.plan))[:3], [
            (-1, ("candidate", "base")), (0, ("base", "candidate")), (1, ("candidate", "base"))])
        check = budget([2, 4], [1, 3], 1.0, paired=False)
        self.assertEqual(check, dict(status="inconclusive", limit=1.0,
                                     candidate_over_base=[0.5, 1.5, 0.25, 0.75]))

    def test_stored_control_has_no_paired_rounds(self):
        # Alternating costs produce a clear time regression and equal memory
        # within each pair. Neither decision survives arbitrary round matching.
        for pair in self.pairs:
            factor = 1 + pair["round"] % 2
            for arm, seconds in (("base", 10), ("candidate", 12)):
                pair[arm]["cost"].update(wall_seconds=seconds * factor,
                                         max_rss_bytes=4096 * factor)
        direct = self.evaluate()
        self.assertEqual(direct["time_check"]["status"], "regression")
        self.assertEqual(direct["memory_check"]["status"], "within_budget")
        self.plan["reused"] = {"plan": digest("direct")}
        for pair in self.pairs:
            pair["order"] = ["candidate"]
        stored = self.evaluate()
        for metric in ("time_check", "memory_check"):
            repeats = self.plan["policy"]["repeats"]
            self.assertEqual(len(direct[metric]["candidate_over_base"]), repeats)
            self.assertEqual(len(stored[metric]["candidate_over_base"]), repeats**2)
            self.assertEqual(stored[metric]["status"], "inconclusive")
        for key in ("wall_ratio", "memory_reduction", "precision", "arms"):
            self.assertEqual(stored[key], direct[key])

    def test_slowdown_and_noise(self):
        for pair in self.pairs:
            pair["candidate"]["cost"]["wall_seconds"] = 3
        self.assertEqual(self.evaluate()["status"], "regression")
        self.pairs[-1]["candidate"]["cost"]["wall_seconds"] = 1
        # One fast seed does not change the sign of the round's total cost.
        self.assertEqual(self.evaluate()["status"], "regression")
        for pair in self.pairs[-len(self.block["seeds"]):]:
            pair["candidate"]["cost"]["wall_seconds"] = 1
        self.assertEqual(self.evaluate()["status"], "inconclusive")
        for pair in self.pairs:
            pair["candidate"]["cost"]["max_rss_bytes"] *= 2
        self.assertEqual(self.evaluate()["memory_check"]["status"], "regression")

    def test_incomplete_and_changed_work(self):
        for field, value in (("order", []), ("seed", 0), ("input_id", "changed")):
            old = self.pairs[0][field]
            self.pairs[0][field] = value
            with self.assertRaises(ValueError):
                self.evaluate()
            self.pairs[0][field] = old
        self.pairs[-1]["base"]["cost"]["exit_code"] = 1
        with self.assertRaises(ValueError):
            self.evaluate()
        self.pairs.pop()
        with self.assertRaises(ValueError):
            self.evaluate()

    def test_archive_revision_marker(self):
        with TemporaryDirectory(dir=".") as directory:
            root = Path(directory).resolve()
            revision = "a" * 40
            files = {}
            for name in ("CMakeLists.txt", "src/mVMC/vmcmain.c", "src/StdFace/CMakeLists.txt",
                         "cmake/git_archive.txt"):
                path = root / name
                path.parent.mkdir(exist_ok=True, parents=True)
                path.write_bytes(b"$Format:%H$\n")
                files[name] = output("git", "hash-object", "--no-filters", path)
            pin = dict(revision=revision, files=files)
            verify_source(root, pin)
            path.write_text(revision + "\n")
            verify_source(root, pin)
            for wrong in ("b" * 40 + "\n", revision + " extra\n", revision):
                path.write_text(wrong)
                with self.assertRaisesRegex(ValueError, "Build input differs"):
                    verify_source(root, pin)

    def test_archived_streams(self):
        self.plan["recipe_id"] = digest("fixed")
        previous = dict(seeds=self.block["seeds"], input_ids=stream_ids(self.block))
        row = dict(name=self.block["name"], status="inconclusive", input=previous)
        entry = dict(suite=self.plan["suite"], version=self.plan["policy"]["version"],
                     recipe=self.plan["recipe_id"], rows=[row])
        records = [("previous", entry)]
        verify_streams(records, self.plan, self.block)
        previous["input_ids"].reverse()
        with self.assertRaisesRegex(ValueError, "Expert inputs"):
            verify_streams(records, self.plan, self.block)
        entry["version"] = "older"
        verify_streams(records, self.plan, self.block)

    def test_current_upstream_coverage(self):
        policy = self.plan["policy"]
        target, old = "a" * 40, "b" * 40
        with self.assertRaises(ValueError):
            reference_id(policy, "upstream", old)

        def record(day, revision=target, control="upstream", status="within_budget"):
            data = dict(suite="standard", version=policy["version"], environment="one",
                        reference=control, base=dict(revision=policy[control]),
                        candidate=dict(revision=revision), rows=[dict(status=status)],
                        finished_utc=f"2026-01-{day:02d}T12:00:00Z")
            return str(day), data

        old_cpu = record(6, old)
        old_cpu[1]["environment"] = "another"
        old_protocol = record(7)
        old_protocol[1]["version"] = "older"
        other = [record(5, old), record(4, control="stable"), old_cpu, old_protocol]

        def check(records, visible, expected):
            active, coverage = select_results([*records, *other], target, policy)
            self.assertEqual(active, visible)
            self.assertEqual(coverage["standard"], expected)

        check([], [], "not measured")
        current = record(1, status="regression")
        check([current], [current], "measured")
        variant = record(3)
        variant[1]["candidate_options"] = ["reuse", "spin"]
        check([variant], [variant], "not measured")
        for pair in ([variant, current], [current, variant]):
            check(pair, [variant], "measured")
        failed = record(2, status="invalid")
        check([failed, current], [failed], "incomplete")
        check([current, variant, failed], [variant], "incomplete")
        newer = record(8, status="regression")
        check([newer, variant], [newer], "measured")
        with self.assertRaisesRegex(ValueError, "Ambiguous measurement order"):
            select_results([variant, record(3)], target, policy)

        current[1]["environment"] = "two"
        large = record(9)
        large[1]["suite"] = "large"
        check([large, failed, current], [failed, current, large], "incomplete")

    def test_equal_log_axes(self):
        import xml.etree.ElementTree as etree
        plot = scatter([("A", .1, .1, 1), ("B", 1, 1, 1), ("C", 10, 1, 10)])
        root = etree.fromstring(plot)
        positions = [(float(p.get("cx")), float(p.get("cy")))
                     for p in root.iter("{http://www.w3.org/2000/svg}circle")]
        (a, b), (c, d), (e, f) = positions
        self.assertGreater(c, a)
        self.assertAlmostEqual(c-a, b-d, places=2)
        self.assertAlmostEqual(c-a, e-c, delta=.02)
        self.assertEqual(d, f)
        for speed in (1, 2, 5, 10):
            self.assertIn(f">{speed}×</text>", plot)
        self.assertEqual(scatter([]), "")

    def test_device_title(self):
        env = dict(cpu="AMD EPYC 7763 64-Core Processor", gpus=[dict(product="NVIDIA A100")])
        placement = dict(gpu_count=0)
        run = dict(rows=[dict(input=None), dict(input=dict(placement=placement))])
        self.assertEqual(device_title(run, env), "AMD EPYC 7763")
        placement["gpu_count"] = 1
        self.assertEqual(device_title(run, env), "NVIDIA A100 · AMD EPYC 7763")

    def test_tables_keep_environments_separate(self):
        grouped = tables_by_device([("CPU A", "Build 1", "| 1 |"), ("CPU B", "Build 2", "| 2 |"),
                                    ("CPU A", "Build 3", "| 3 |")])
        self.assertEqual(grouped.split("\n\n"),
                         ["### CPU A", "Build 1", "| 1 |", "Build 3", "| 3 |",
                          "### CPU B", "Build 2", "| 2 |"])

        record = dict(environment="one", method="serial", base={"solver": "a"},
                      candidate={"solver": "b"})
        key = site_group("CPU A", record)
        for change in (dict(environment="two"), dict(candidate_options=["reuse"]),
                       dict(candidate={"solver": "c"}), dict(method="concurrent")):
            self.assertNotEqual(key, site_group("CPU A", dict(record, **change)))

    def test_site_selection(self):
        from pages import site_text
        links = site_text("[Run](docs/data/run.json)", "- [Host](docs/data/environments/host.json)")
        for path in ("run.json", "environments/host.json"):
            self.assertIn(f"](https://cohsh.github.io/mVMC/data/{path})", links)

        def rows(suite, *items):
            record = dict(suite=suite, version="2.0.0", rows=[])
            for name, elapsed in items:
                stage = "generation" if name.startswith("generate-") else "measurement"
                row = dict(name=name, stage=stage, input=None, differences=[],
                           status="invalid" if elapsed is None else "within_budget")
                for arm, value in (("base", 1), ("candidate", elapsed)):
                    row[arm] = dict(wall_seconds=[value], peak_rss_bytes=[1024])
                record["rows"].append(row)
            return suite, list(comparison_rows(record))

        self.assertEqual(len(set(FEATURED)), 10)
        standard = rows("standard", ("hubbard-6x6-direct", 2), ("hubbard-4x2-opt", 0.5),
                        ("generate-example", 1.05))
        large = rows("large", ("hubbard-8x8-cg", None))
        smoke = rows("smoke", ("hubbard-dimer-singular", None),
                     ("hubbard-backflow-complex", 1.01), ("heisenberg-4x4", 0.1))
        page = site_comparison([smoke, large, standard])
        self.assertEqual(page.count("<circle "), 2)
        self.assertEqual(page.count("| Case |"), 1)
        self.assertLess(page.index("4×2"), page.index("6×6"))
        self.assertIn("| Hubbard 8×8 SR-CG | —", page)
        self.assertIn("Not comparable", page)
        self.assertIn("Hubbard dimer singular", page)
        self.assertIn("Hubbard BackFlow complex (0.990×)", page)
        self.assertIn("input generation (1 comparison)", page)
        self.assertNotIn("generate-example", page)
        self.assertNotIn("Heisenberg-4×4", page)
        self.assertNotIn("<svg", site_comparison([large]))
        with self.assertRaisesRegex(ValueError, "Duplicate featured"):
            site_comparison([standard, standard])

    def test_model_inputs(self):
        with self.assertRaises(ValueError):
            recipe("v1", "models")
        plan = recipe("v2", "models")
        cases = {case["name"]: case for case in plan["cases"]}
        self.assertEqual(len(cases), 17)
        self.assertEqual(len({standard_input(c) for c in cases.values()}), len(cases))
        for c in cases.values():
            self.assertEqual(c["stage"], "measurement")
            self.assertEqual(c["orbital_seed"], plan["policy"]["orbital_seed"])
            self.assertEqual(c["seeds"], [plan["policy"]["single_seed"]])
            self.assertTrue(c["interactions"])
            self.assertEqual(bool(c.get("complex_pairs")), bool(c["expect"]["complex_arithmetic"]))
        self.assertIn("nelec = 32\n", standard_input(cases["hubbard-doped-6x6"]))
        self.assertIn("J' = 0.5\n", standard_input(cases["majumdar-ghosh-32"]))
        xxz = standard_input(cases["xxz-chain-32"])
        self.assertNotIn("J =", xxz)
        self.assertIn("Jz = 1.5\n", xxz)
        for key, value in (("J", 1), ("Jz", float("inf")), ("unknown", 0)):
            with self.assertRaises(ValueError):
                standard_input(dict(cases["heisenberg-chain-32"], add={key: value}))
        root = self.workspace()
        (root / "namelist.def").write_text("Exchange bonds.def\n")
        (root / "bonds.def").write_text("NExchange 32\n")
        check_interactions(root, {"Exchange": 32})
        for counts in ({"Exchange": 31}, {"Hund": 32}):
            with self.assertRaises(ValueError):
                check_interactions(root, counts)

    def test_full_pair_matrix(self):
        with TemporaryDirectory(dir=".") as tmp:
            root = Path(tmp)
            (root / "gutzwilleridx.def").write_text("NGutzwillerIdx 0\n")
            (root / "jastrowidx.def").write_text("NJastrowIdx 0\n")
            out = root / "initial.def"
            starts = {}
            for suite in ("standard", "large", "scaling"):
                for case in recipe("v2", suite)["cases"]:
                    if "orbital_seed" not in case:
                        continue
                    n = case["expect"]["Nsite"]
                    (root / "orbitalidx.def").write_text(f"NOrbitalIdx {n*n}\n")
                    write_initial_parameter(out, root, orbital_seed=case["orbital_seed"])
                    if n not in starts:
                        starts[n] = out.read_bytes()
                        matrix = np.loadtxt(out)[6::3].reshape(n, n)
                        self.assertEqual(np.linalg.matrix_rank(matrix), n)
                    self.assertEqual(starts[n], out.read_bytes())
            self.assertEqual(set(starts), {36, 64})
            (root / "orbitalidx.def").write_text("NOrbitalIdx 4\n")
            (root / "parallel.def").write_text("NOrbitalIdx 3\n")
            (root / "namelist.def").write_text("# OrbitalParallel disabled.def\nOrbitalParallel parallel.def\n")
            with self.assertRaises(ValueError):
                write_initial_parameter(out, root, complex_pairs=True)
            write_initial_parameter(out, root, orbital_seed=123, complex_pairs=True)
            pairs = np.loadtxt(out)[6:].reshape(-1, 3)
            self.assertEqual(len(pairs), 4 + 2 * 3)
            self.assertTrue(np.all(pairs[:, 1] != 0))
            self.assertTrue(np.all(pairs[:, 2] == 0))

    def test_stored_upstream(self):
        upstream = self.plan["policy"]["upstream"]
        recipe_id = digest(self.plan)
        self.plan.update(reference="upstream", recipe_id=recipe_id, cases=[self.block],
                         builds=dict(base=dict(revision=upstream)), environments={},
                         finished="2026-01-01T12:00:00Z",
                         engine={"skills/mvmc-performance/scripts/measure.py": digest("timer")})
        with TemporaryDirectory(dir=".") as tmp:
            root = Path(tmp)
            (root / "upstream").mkdir()
            files = root / "case/0-1-base/output"
            files.mkdir(parents=True)
            energy = files / "energy.dat"
            energy.write_text("1\n")
            trials = root / "trials.jsonl"
            trials.write_text("".join(encoded(p) + "\n" for p in self.pairs))
            self.plan["trials_digest"] = sha256_file(trials)
            save(root / "plan.json", self.plan)
            save(root / "completed.json", dict(plan_digest=sha256_file(root / "plan.json")))
            save(root / "retained.json", dict(conditions=conditions(self.plan),
                 plan=digest(self.plan), artifacts=inventory(root)))
            stored = Stored(root, recipe_id, upstream)
            stored.check_case(self.block)
            self.plan["reused"] = stored.identity
            for p in self.pairs:
                p["order"] = ["candidate"]
                self.assertEqual(stored.trial(p), p["base"])
            self.assertTrue(all(arms == ("candidate",) for _, arms in opportunities(self.plan)))
            self.assertEqual(self.evaluate()["wall_ratio"], 2)
            with self.assertRaisesRegex(ValueError, "Different upstream"):
                Stored(root, digest("another workload"), upstream)
            with self.assertRaisesRegex(ValueError, "stored input"):
                stored.trial(dict(self.pairs[0], input_id=digest("another input")))
            self.block["inputs"][0]["seed"] += 1
            with self.assertRaisesRegex(ValueError, "Expert inputs"):
                stored.check_case(self.block)
            energy.write_text("2\n")
            with self.assertRaisesRegex(ValueError, "artifacts changed"):
                Stored(root, recipe_id, upstream)

    def test_precision_inventory(self):
        obs = dict(observable="energy", target=0.01)
        for other in ([], [dict(obs, target=0.02)], [dict(obs, observable="spin")]):
            row = dict(status="inconclusive", base=dict(statistics=[obs]),
                       candidate=dict(statistics=other))
            with self.assertRaises(ValueError):
                list(statistics_rows(row))

    def test_numerical_discrepancy(self):
        def sample(x):
            return {"energy": np.asarray([x])}
        self.pairs[-1]["errors"] = agree(sample(1), sample(1.05), self.plan["policy"])
        with self.assertRaises(ValueError):
            self.evaluate()
        with self.assertRaises(ValueError):
            agree(sample(1), sample(float("nan")), self.plan["policy"])

    def test_cg_trajectory(self):
        base, candidate = self.workspace(), self.workspace()
        for work in (base, candidate):
            (work / "namelist.def").write_text("ModPara modpara.def\n")
            (work / "modpara.def").write_text("NVMCCalMode 0\nNSRCG 1\nNSROptItrStep 2\n")
            out = work / "output"
            out.mkdir()
            (out / "zvo_time_001.dat").write_text(
                "00000 acc_hop acc_ex acc_lsf n_hop n_ex n_lsf\n"
                "1 0.5 0 0 4 0 0\n2 0.5 0 0 4 0 0\n")
            (out / "zvo_out_001.dat").write_text("1 0 1 0 0 0\n" * 2)
            state = "1 0 0 1 0 0 1 0 0\n"
            (out / "zvo_var_001.dat").write_text(state * 2)
            (out / "zqp_opt.dat").write_text(state)
        header = "# Npara Msize optCut diagCut sDiagMax sDiagMin absRmax imax info\n"
        row = "1 1 0 0 1 1 0.01 0 "
        prefix = header + row + "1\n" + row
        (base / "output/zvo_SRinfo.dat").write_text(prefix + "1\n")
        history = candidate / "output/zvo_SRinfo.dat"
        history.write_text(prefix + "1\n")
        self.assertTrue(trajectory(base, candidate, "v2")["matches"])
        states = candidate / "output/zvo_var_001.dat"
        first = "1 0 0 1 0 0 1 -0 0\n"
        states.write_text(first + "1 0 0 1 0 0 1.000000000001 0 0\n")
        result = trajectory(base, candidate, "v2")
        self.assertTrue(result["matches"])
        self.assertTrue(result["same_initial_records"])
        series = result["state_differences"]["pre_update"]
        self.assertGreater(series["after_first_step"]["max_abs"], 0)
        self.assertLess(series["after_first_step"]["tolerance_fraction"], 1)
        signed = series["first_bit_difference"]
        self.assertEqual((signed["row"], signed["column"], signed["abs_delta"]), (1, 8, 0))
        numeric = series["first_numeric_difference"]
        self.assertEqual((numeric["row"], numeric["parameter"], numeric["component"]), (2, 1, "real"))
        self.assertIsNone(series["first_exceedance"])
        states.write_text(first + "1 0 0 1 0 0 1.000000000001 0.001 0\n")
        checkpoint = candidate / "output/zqp_opt.dat"
        checkpoint.write_text("1 0 0 3 0 0 1.01 0 0\n")
        result = trajectory(base, candidate, "v2")
        self.assertFalse(result["matches"])
        details = result["state_differences"]
        failed = details["pre_update"]["first_exceedance"]
        self.assertEqual((failed["row"], failed["column"], failed["component"]), (2, 8, "imaginary"))
        self.assertEqual(details["checkpoint_moments"]["first_exceedance"]["moment"], "second_moment")
        self.assertAlmostEqual(details["checkpoint_parameters"]["max_abs"], 0.01)
        self.assertEqual(details["checkpoint_parameters"]["first_exceedance"]["column"], 7)
        self.assertEqual(result["errors"]["parameters"]["max_abs"], 2)
        states.write_text(state * 2)
        checkpoint.write_text(state)
        history.write_text(prefix + "2\n")
        result = trajectory(base, candidate, "v2")
        self.assertFalse(result["matches"])
        self.assertEqual(result["iterations"], {"base": [1, 1], "candidate": [1, 2]})
        self.assertEqual(result["errors"]["iterations"]["first_row"], 2)
        history.write_text(prefix + "-2\n")
        with self.assertRaisesRegex(ValueError, "Negative CG"):
            trajectory(base, candidate, "v2")

    def test_first_displaced_row(self):
        sample = {"parameters": np.ones((3, 2))}
        other = deepcopy(sample)
        other["parameters"][1:, 1] += [0.01, 0.1]
        for values, row in ((sample, None), (other, 2)):
            errors = agree(sample, values, self.plan["policy"], locate=True)
            self.assertEqual(errors["parameters"]["first_row"], row)

    def test_strong_scaling(self):
        a, b = self.evaluate(), self.evaluate()
        b["name"] = "parallel"
        for arm in b["arms"].values():
            arm.update(workers=4, wall_seconds=arm["wall_seconds"]/2)
        other = deepcopy(self.block)
        other.update(ranks=2, threads=2)
        blocks = {a["name"]: self.block, b["name"]: other}
        scaling(blocks, [a, b])
        self.assertEqual(b["arms"]["base"]["scaling"]["parallel_efficiency"], 0.5)
        other["inputs"][0]["parameters"]["NVMCSample"] = "5"
        scaling(blocks, [a, b])
        self.assertEqual(b["status"], "invalid")


if __name__ == "__main__":
    unittest.main()

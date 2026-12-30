"""Check the CLI planner and campaign boundaries without timing any programs."""
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import numpy as np

from benchmark_case import BenchmarkCase
from provenance import CORE_SUITES, candidate_settings, protocol
from regression import charge_inversions, cuda_batches, cuda_hops, cuda_sr, sr_solvers, sr_visits
import spin_correlations as spin
import workflow


class Workflow(BenchmarkCase):
    def test_spin_structure_factor(self):
        policy = protocol("v2")
        x, y = np.arange(64) % 8, np.arange(64) // 8
        i, j = spin.PAIR_I, spin.PAIR_J
        offsets = np.column_stack((x[j] - x[i], y[j] - y[i])) % 8

        # A Néel product has a staggered longitudinal peak and a flat
        # transverse on-site contribution of 1/2.
        up = (x + y) % 2
        pairs = np.zeros((len(i), 3))
        pairs[:, 0] = up[i] * up[j]
        expected = np.full((8, 8), 0.5)
        expected[4, 4] += 16
        np.testing.assert_allclose(spin.structure_factor(up, pairs, offsets, policy, -32),
                                   expected, rtol=0, atol=1e-14)

        # Horizontal singlets have <S_i.S_j> = -3/4 only within a dimer.
        up = np.full(64, 0.5)
        pairs[:] = (0.25, 0, 0)
        pairs[(x[i] % 2 == 0) & (j == i + 1)] = (0, 0.5, 0.5)
        expected = 0.75 * (1 - np.cos(2 * np.pi * np.arange(8) / 8))
        np.testing.assert_allclose(spin.structure_factor(up, pairs, offsets, policy, -24),
                                   np.broadcast_to(expected[:, None], (8, 8)), rtol=0, atol=1e-14)
        with self.assertRaisesRegex(ValueError, "Bond energy"):
            spin.structure_factor(up, pairs, offsets, policy, 24)
        for invalid in (0.25, np.nan):
            pairs[0, 0] = invalid
            with self.assertRaisesRegex(ValueError, "Fixed-Sz"):
                spin.structure_factor(up, pairs, offsets, policy, -24)

    def test_focus(self):
        self.assertEqual(workflow.focus(None, changed=["README.md"])["suites"], ["standard"])
        selection = workflow.focus(None, changed=["src/mVMC/stcopt_pdposv.c", "src/mVMC/qp.c"])
        self.assertEqual(tuple(selection["suites"]), CORE_SUITES)
        model = ["src/mVMC/calham.c"]
        self.assertIn("models", workflow.focus(None, changed=model)["suites"])
        self.assertNotIn("models", workflow.focus(None, changed=model, version="v1")["reasons"])
        with self.assertRaises(ValueError):
            workflow.focus(None, changed=["../other"])
        repo = self.workspace()
        (repo / ".git").mkdir()
        with patch.object(workflow, "output", side_effect=[
                "a" * 40, "b" * 40, "src/mVMC/average.c", "+#pragma omp parallel"]):
            self.assertIn("scaling", workflow.focus(repo)["suites"])

    def test_inversion_reports(self):
        work = self.workspace()
        (work / "modpara.def").write_text("NDataQtySmp 2\n")
        log = work / "run.log"
        line = "MVMC_CHARGE_INVERSION attempts=4 accepted=1\n"
        log.write_text(line * 2)
        self.assertEqual(charge_inversions(work), dict(attempts=8, accepted=2))
        for invalid in (line, line * 3, line + line.replace("=4", "=0"), line + line[:-3]):
            log.write_text(invalid)
            with self.assertRaises(ValueError):
                charge_inversions(work)

    def test_cuda_inventory(self):
        work = self.workspace()
        params = work / "modpara.def"
        params.write_text("NVMCSample 8\nNDataQtySmp 2\nNVMCCalMode 1\n")
        log = work / "run.log"
        log.write_text("")
        self.assertEqual(cuda_batches(work), {"mode": "unreported"})
        mixed = "MVMC_CUDA_BATCH samples=8 accelerated=6 fallback=2\n"
        cpu = "MVMC_CUDA_BATCH samples=8 accelerated=0 fallback=8\n"
        log.write_text(mixed + cpu)
        self.assertEqual(cuda_batches(work), dict(mode="MVMC_CUDA_BATCH", steps=2, samples=16,
                                                 accelerated=6, fallback=10))
        log.write_text(cpu * 2)
        self.assertEqual(cuda_batches(work)["accelerated"], 0)
        for invalid in (cpu, mixed * 3, mixed[:-3], mixed.replace("=6", "=7") * 2,
                        cpu.replace("=8", "=4") * 2):
            log.write_text(invalid)
            with self.assertRaises(ValueError):
                cuda_batches(work)
        params.write_text("NVMCSample 8\nNDataQtySmp 2\nNVMCCalMode 0\n")
        log.write_text(mixed * 2)
        with self.assertRaises(ValueError):
            cuda_batches(work)

        params.write_text("NVMCSample 8\nNSROptItrStep 2\nNVMCCalMode 0\n")
        self.assertEqual(cuda_batches(work)["accelerated"], 12)

    def test_hop_inventory(self):
        work = self.workspace()
        (work / "modpara.def").write_text("NVMCSample 8\nNSROptItrStep 1\nNVMCCalMode 0\n")
        log = work / "run.log"
        update = ("MVMC_CUDA_HOPS phase=sample calls=7 device=7 host=0 fallback=0 "
                  "skipped=3 terms=7 workspace_bytes=256\n")
        measure = update.replace("sample", "measure").replace("skipped=3 terms=7", "skipped=1 terms=21")
        log.write_text(measure + update)
        self.assertEqual(cuda_hops(work)["measure"][0]["terms"], 21)
        sample = (update.rstrip() + " inverse_uploads=2 inverse_bytes=256 reuses=5 h2d_calls=2 "
                  "h2d_bytes=288 d2h_calls=7 d2h_bytes=224 blocking_copies=7\n")
        batch = (measure.rstrip() + " inverse_uploads=7 inverse_bytes=896 reuses=0 h2d_calls=7 "
                 "h2d_bytes=1176 d2h_calls=7 d2h_bytes=168 blocking_copies=7\n")
        log.write_text(sample + batch)
        self.assertEqual(cuda_hops(work)["sample"][0]["reuses"], 5)
        failed = sample.replace("device=7", "device=6").replace("fallback=0", "fallback=1")
        failed = failed.replace("calls=7 d2h_bytes=224 blocking_copies=7",
                                "calls=6 d2h_bytes=192 blocking_copies=6")
        log.write_text(failed + batch)
        self.assertEqual(cuda_hops(work)["sample"][0]["d2h_calls"], 6)
        for invalid in (update, update + update, update + measure * 2,
                        sample + measure, update + batch,
                        sample.replace(" blocking_copies=7", "") + batch,
                        sample.replace("reuses=5", "reuses=4") + batch,
                        sample.replace("h2d_calls=2", "h2d_calls=1") + batch,
                        sample.replace("h2d_bytes=288", "h2d_bytes=8") + batch,
                        sample.replace("blocking_copies=7", "blocking_copies=1") + batch,
                        sample + sample.replace("sample", "measure").replace("skipped=3", "skipped=1"),
                        (update + measure).replace("calls=7", "calls=6"),
                        (update + measure).replace("terms=7", "terms=8"),
                        (update + measure).replace("skipped=1", "skipped=2"),
                        (update + measure).replace("skipped=1", "skipped=0"),
                        (update + measure).replace("bytes=256", "bytes=0")):
            log.write_text(invalid)
            with self.assertRaises(ValueError):
                cuda_hops(work)

    def test_visit_inventory(self):
        work = self.workspace()
        (work / "modpara.def").write_text("NVMCSample 8\nNSROptItrStep 2\n")
        log = work / "run.log"
        log.write_text("")
        self.assertEqual(sr_visits(work), {"mode": "unreported"})
        line = "MVMC_STREAM_SR samples=8 reused=1 shared=3 rebuilt=4\n"
        log.write_text(line * 2)
        self.assertEqual(sr_visits(work), dict(mode="MVMC_STREAM_SR", samples=16, steps=2,
                                               reused=2, shared=6, rebuilt=8))
        (work / "modpara.def").write_text("NVMCSample 8\nNSROptItrStep 2\nNDataQtySmp 3\n")
        fixed = line.replace("STREAM_SR", "STREAM_FIXED")
        log.write_text(fixed * 3)
        self.assertEqual(sr_visits(work)["steps"], 3)
        checked = fixed.replace("STREAM_FIXED", "STREAM_CHECKED").replace("rebuilt=4", "checked=3 rebuilt=1")
        log.write_text(checked * 3)
        self.assertEqual(sr_visits(work)["checked"], 9)
        reuse = "MVMC_REUSE_MEASUREMENT samples=8 reused=1 rebuilt=7\n"
        log.write_text(reuse * 2)
        self.assertEqual(sr_visits(work)["shared"], 0)
        for invalid in (line, fixed * 2, checked.replace("checked=3", "checked=4") * 3, line + fixed, line * 3, line + reuse, line.replace(" shared=3", "") * 2,
                        line.replace("rebuilt=4", "rebuilt=5") * 2,
                        line.replace("8", "9").replace("1", "2") * 2):
            log.write_text(invalid)
            with self.assertRaises(ValueError):
                sr_visits(work)

    def test_solver_reports(self):
        work = self.workspace()
        (work / "modpara.def").write_text("NVMCSample 8\nNSROptItrStep 2\n")
        (work / "output").mkdir()
        (work / "output/zvo_SRinfo.dat").write_text(
            "# Npara Msize optCut diagCut sDiagMax sDiagMin absRmax imax\n"
            "20 18 20 2 1 0 1 4\n20 12 20 8 1 0 1 8\n")
        log = work / "run.log"
        log.write_text("")
        self.assertEqual(sr_solvers(work), {"mode": "unreported"})
        first = "SR solver: sample active=18 samples=8 order=8 residual=1e-12\n"
        second = "SR solver: direct active=12 samples=8 reason=dimensions\n"
        log.write_text(first + second)
        self.assertEqual(sr_solvers(work), dict(mode="reported", steps=2, max_residual=1e-12,
                                               counts={"sample": 1, "direct/dimensions": 1}))
        gram = first.rstrip() + " gram=device workspace_bytes=1664 gram_seconds=0.05\n"
        log.write_text(gram + second)
        self.assertEqual(sr_solvers(work)["gram_steps"][0]["gram"], "device")
        for bad in (gram.replace("1664", "0"), gram.replace("0.05", "nan"),
                    gram.replace("device", "fallback"), gram.replace("device", "cpu")):
            log.write_text(bad + second)
            with self.assertRaises(ValueError):
                sr_solvers(work)
        distributed = first.replace("order=8", "order=16").rstrip() + " ranks=2\n"
        log.write_text(distributed + second)
        self.assertEqual(sr_solvers(work)["counts"]["sample"], 1)
        parameter = distributed.replace("sample active", "direct active").replace(
            "order=16", "order=18").replace("ranks=2", "ranks=3")
        log.write_text(parameter + second)
        self.assertEqual(sr_solvers(work)["counts"]["direct"], 1)
        complex_step = distributed.replace(" ranks=2", " components=2")
        log.write_text(complex_step + second)
        self.assertEqual(sr_solvers(work)["counts"]["sample"], 1)
        for invalid in ("", second, complex_step.replace("components=2", "components=1"),
                        complex_step.replace("order=16", "order=8"), distributed.replace("ranks=2", "ranks=3"),
                        first.replace("order=8", "order=9"),
                        first.replace("1e-12", "nan"), first.replace("samples=8", "samples=4")):
            log.write_text(invalid + second)
            with self.assertRaises(ValueError):
                sr_solvers(work)

        history = work / "output/zvo_SRinfo.dat"
        header = "# Npara Msize optCut diagCut sDiagMax sDiagMin absRmax imax info\n"
        cg_step = "20 12 20 8 1 0 1 8 11\n"
        history.write_text(header + "20 18 20 2 1 0 1 4 0\n" + cg_step)
        log.write_text(first + second.replace("direct", "cg"))
        self.assertEqual(sr_solvers(work)["cg"], dict(steps=1, failed_or_retried=0, iterations=11))
        log.write_text(first + gram.replace("active=18", "active=12").replace("1664", "1280"))
        with self.assertRaisesRegex(ValueError, "Gram execution"):
            sr_solvers(work)
        log.write_text("")
        self.assertEqual(sr_solvers(work)["cg"]["steps"], 2)
        self.assertEqual(cuda_sr(work), {"mode": "unreported"})
        skipped = "MVMC_CUDA_SR skipped=stored\n"
        accepted = ("MVMC_CUDA_SR active=12 samples=8 parts=2 scaled=1 matrix_bytes=1536 "
                    "workspace_bytes=1792 products=12 iterations=11 residual=1e-14 max_delta=0 "
                    "setup_seconds=0.01 attempt_seconds=0.02 replay_seconds=0.03 result=accepted\n")
        log.write_text(skipped + accepted)
        report = cuda_sr(work)
        self.assertEqual(report["matched"], 1)
        self.assertEqual(report["device_steps"], 0)
        self.assertEqual(report["cg"], dict(steps=1, failed_or_retried=0, iterations=11))
        self.assertEqual(report["steps"][1]["vector_bytes"], 2304)
        log.write_text(skipped + accepted.replace("accepted", "trajectory").replace("delta=0", "delta=1e-14"))
        self.assertEqual(cuda_sr(work)["matched"], 0)
        log.write_text(skipped.replace("stored", "inactive") + accepted)
        with self.assertRaisesRegex(ValueError, "active dimension"):
            cuda_sr(work)
        for broken in (accepted.replace("=12 samples", "=15 samples"),
                       accepted.replace("products=12", "products=11"),
                       accepted.replace("1536", "768"), accepted.replace("1e-14", "nan"),
                       accepted.replace("delta=0", "delta=1e-14"),
                       accepted.replace("0.02", "-1"), accepted + accepted, ""):
            log.write_text(skipped + broken)
            with self.assertRaises(ValueError):
                cuda_sr(work)

        device = (accepted.replace("accepted", "device").replace("delta=0", "delta=nan")
                  .replace("replay_seconds=0.03", "replay_seconds=0"))
        log.write_text(skipped + device)
        self.assertEqual(cuda_sr(work)["device_steps"], 1)
        history.write_text(header + cg_step * 2)
        order = "MVMC_SR_ORDERED active=12 samples=8 lanes=128\n"
        probe = "MVMC_SR_FIRST_PRODUCT max_abs=0 reference_max=2.5\n"
        scale = "MVMC_SR_UNIT_TOL active=12 scale=16\n"
        log.write_text((scale + order + probe + accepted) * 2)
        diagnostic = cuda_sr(work)
        self.assertEqual(diagnostic["ordered_steps"], 2)
        self.assertEqual(diagnostic["rhs_scales"], [16, 16])
        self.assertEqual(diagnostic["steps"][0]["first_product"]["reference_max"], 2.5)
        for invalid in (scale.replace("16", "12") + accepted, scale.replace("12", "11") + accepted,
                        probe + device, order.replace("128", "129") + device,
                        probe * 2 + accepted, probe.replace("2.5", "nan") + accepted):
            log.write_text(invalid + accepted)
            with self.assertRaises(ValueError):
                cuda_sr(work)
        log.write_text(device * 2)
        report = cuda_sr(work)
        self.assertEqual((report["device_steps"], report["matched"]), (2, 0))
        self.assertEqual(report["cg"]["iterations"], 22)
        self.assertEqual(report["steps"][0]["scaled"], 1)
        self.assertIsNone(report["steps"][0]["cpu_info"])
        self.assertIsNone(report["steps"][0]["max_delta"])
        log.write_text(device + device.replace("result=device", "result=residual"))
        self.assertEqual(cuda_sr(work)["device_steps"], 1)
        for broken in (accepted, accepted.replace("accepted", "trajectory"),
                       device.replace("replay_seconds=0", "replay_seconds=0.01"),
                       device.replace("delta=nan", "delta=0"), device.replace("delta=nan", "delta=inf"),
                       device.replace("1e-14", "nan"), device.replace("1e-14", "-1"),
                       device.replace("products=12", "products=11"),
                       device.replace("products=12 iterations=11", "products=13 iterations=12")):
            log.write_text(device + broken)
            with self.assertRaises(ValueError):
                cuda_sr(work)

    def test_solver_alternatives(self):
        choices = ["spin", "reuse", "stream", "sr-cg", "sr-sample"]
        groups = workflow.variants(choices, True)
        self.assertEqual(groups[0], [])
        self.assertEqual(len({tuple(g) for g in groups}), 24)
        self.assertEqual(candidate_settings(["stream"]), {"MVMC_STREAM_SR": "1"})
        for group in groups:
            self.assertEqual(len(candidate_settings(group)), len(group))
        with self.assertRaises(ValueError):
            workflow.variants(choices, False)
        with self.assertRaises(ValueError):
            workflow.variants(["spin", "spin"], True)

    def test_sweep_resume(self):
        args = SimpleNamespace(suite="standard", since=None, changed=[], candidate_option=["spin"],
                               sweep=True, _selected={}, candidate_id="a" * 40, base_id=None, fresh=False,
                               version="v2", reference="upstream", out=self.workspace() / "group",
                               resume=False)
        seen = []

        def visit(job):
            seen.append((job.out.name, job.resume))
            if not job.resume:
                job.out.mkdir()

        with patch("toolchain.prepare", side_effect=lambda job: job), patch.object(
                workflow, "measure", side_effect=visit):
            paths = workflow.automate(args)
            paths[1].rmdir()
            args.resume = True
            self.assertEqual(workflow.automate(args), paths)
            self.assertEqual(seen[-2:], [("standard-default", True), ("standard-spin", False)])
            with patch("workflow.toolkit", return_value=(None, "0" * 64)), patch("toolchain.prepare") as prepare:
                with self.assertRaisesRegex(ValueError, "Changed workflow"):
                    workflow.automate(args)
                prepare.assert_not_called()
            args.fresh = True
            with self.assertRaisesRegex(ValueError, "Changed workflow"):
                workflow.automate(args)
            self.assertEqual(len(seen), 4)


if __name__ == "__main__":
    unittest.main()
